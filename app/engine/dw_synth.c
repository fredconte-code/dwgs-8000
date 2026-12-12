/* Copyright (c) 2026 Conte Audio Lab */
/* The synth: eight voices of two DWGS oscillators, noise, the NJM2069 VCF and a VCA, run at the DWGS clock
 * (50 kHz), the OS's control tick every 348 samples, then one resampler to 44.1 kHz and the digital delay.
 *
 * Exact, from the OS v13 code (rea.md and the routines named here): oscillator pitch (0xED64, 0xE063),
 * envelopes, velocity codes (0xC9F1), cutoff sum (0xDA50), MG (slot 16: 0xDFBD, rates 0xEF5E), aftertouch and bender
 * terms, the delay-modulation LFO (0xEFA6), portamento (0xDCAE), autobend (0xEE1D, slot 26), unison (0xD212),
 * voice assignment (0xCA1C), delay feedback and level (0xF011, 0xF023).
 * Modelled (constants marked MODEL): the clock vibrato's depth, the delay's time law, and the output stage. */
#include "dw_libc.h"

#include "dw_engine.h"
#include "dw_math.h"

#define PI_F 3.14159265f
#define DRIVE 0.68f                    /* njm2069.py: peak VCF input for one oscillator at level 31 */
#define OUT_GAIN 0.17f                 /* MODEL: the mix to the FM-1's full scale (one voice ~ -16 dBFS, 8 ~ 0 dBFS) */
#define VIBRATO_SEMITONES 1.2f         /* MODEL: the clock modulator's swing for the MG CV's full +-64, fitted to the
                                          factory recordings (rea.md: vibrato depth) */
#define DELAY_MAX_MS 512.0f            /* service manual: delay 4..512 ms */
#define STEREO_LAG_MS 10.0f            /* the right tap's lag, at most */
#define DL_SCALE 16384.0f              /* the delay line in int16: +-2 full scale */
#define SMOOTH 0.04f                   /* the CV hold capacitors: ~0.5 ms at 50 kHz */
/* MODEL: a voice taken while it still sounds (its envelope restarts from 0 at the next tick) or shed: for the next
 * 16 ms (two ticks) its level falls over ~3 ms, so the old note fades instead of being cut (a click: the half
 * millisecond above); it still rises at the usual speed, the new note's attack kept */
#define FADE_SMOOTH 0.007f
#define FADE_SAMPLES 800
#define FADE_FROM 0.001f

static const uint16_t TABLE_OFFSET[8] = {0, 2048, 4096, 5120, 6144, 6656, 7168, 7680};
static const uint8_t TABLE_SHIFT[8] = {21, 21, 22, 22, 23, 23, 23, 23};   /* 32 - log2(table size) */
static const int8_t UNISON_DETUNE[DW_VOICES] = {-3, -2, -1, 0, 1, 2, 3, 0};   /* 0xDCD6..: pitch units a voice */
#define PITCH_START 0x900              /* 0xC168: every voice's pitch at power-on (C4) */
#define PITCH_FLOOR 0x1E               /* 0xDEF4: a pitch pulled below 0 by autobend */

/* ------------------------------------------------------------------ resampler 50k -> 44.1k --- */
#define RS_TAPS 24
#define RS_H (RS_TAPS / 2)
#define RS_PHASES 64
static float rs_kernel[RS_PHASES + 1][RS_TAPS];

static void rs_init(void)
{
    const float fc = 20000.0f / (float)DW_RATE;            /* cycles per input sample */
    int p, j;
    for (p = 0; p <= RS_PHASES; p++) {
        float frac = (float)p / RS_PHASES, sum = 0.0f;
        for (j = 0; j < RS_TAPS; j++) {
            float t = frac - (float)(j - RS_H + 1), a = 2.0f * fc * t;
            float sinc = dw_fabsf(a) < 1e-6f ? 1.0f : dw_sinf(PI_F * a) / (PI_F * a);
            float w = 0.5f + 0.5f * dw_cosf(PI_F * t / (float)(RS_H + 1));
            rs_kernel[p][j] = 2.0f * fc * sinc * w;
            sum += rs_kernel[p][j];
        }
        for (j = 0; j < RS_TAPS; j++)
            rs_kernel[p][j] /= sum;
    }
}

/* ------------------------------------------------------------------ program --- */
static void load_coefs(dw_synth_t *s)
{
    dw_eg_coef(&s->vcf_coef, s->rom, &s->prog.p[P_F_ATTACK]);
    dw_eg_coef(&s->vca_coef, s->rom, &s->prog.p[P_A_ATTACK]);
}

void dw_synth_program(dw_synth_t *s, const dw_program_t *p)
{
    s->prog = *p;
    load_coefs(s);
}

void dw_synth_param(dw_synth_t *s, int param, int value)
{
    if (param < 0 || param >= DW_NPARAM)
        return;
    if (value < 0)
        value = 0;
    if (value > DW_PARAM[param].max)
        value = DW_PARAM[param].max;
    s->prog.p[param] = (uint8_t)value;
    if (param == P_ASSIGN)
        dw_synth_all_off(s);
    load_coefs(s);
}

void dw_synth_init(dw_synth_t *s, const dw_rom_t *rom, int16_t *delay_buf)
{
    dw_program_t p;
    int i;
    memset(s, 0, sizeof *s);
    s->rom = rom;
    s->tune = 31;
    s->noise = 0x12345678u;
    s->dl_buf = delay_buf;
    if (delay_buf)
        memset(delay_buf, 0, DW_DELAY_MAX * sizeof(int16_t));
    s->mg_phase = 0x8000;
    s->porta_on = 1;
    s->volume = 1.0f;
    s->last_voice = DW_VOICES - 1;
    for (i = 0; i < DW_VOICES; i++) {
        s->v[i].note = -1;
        s->v[i].pitch = PITCH_START;
        dw_eg_init(&s->v[i].vcf_eg);
        dw_eg_init(&s->v[i].vca_eg);
    }
    for (i = 0; i < 128; i++)
        s->pending_off[i] = 0;
    rs_init();
    dw_program_init(&p);
    dw_synth_program(s, &p);
}

/* ------------------------------------------------------------------ notes --- */
static int vel_index(int velocity)         /* MIDI velocity -> the OS's index 1..15 (0xFE53 gives 1..15 by contact time) */
{
    int i = 1 + ((velocity - 1) * 14 + 63) / 126;
    return i < 1 ? 1 : i > 15 ? 15 : i;
}

static int gates_on(const dw_synth_t *s)
{
    int i, n = 0;
    for (i = 0; i < DW_VOICES; i++)
        n += s->v[i].gate;
    return n;
}

/* a key's pitch: a glide from the voice's last pitch when portamento is on (0xCA9C), the autobend restarted */
static void voice_pitch_start(dw_synth_t *s, dw_voice_t *v, int note)
{
    int target = (note - 24) * 64;
    v->note = (int8_t)note;
    if (s->porta_on && s->prog.p[P_PORTA]) {
        v->glide = (int8_t)(target > v->pitch ? 1 : target < v->pitch ? -1 : 0);
    } else {
        v->pitch = target;
        v->glide = 0;
    }
    v->autobend = (uint16_t)(s->rom->ab_int[s->prog.p[P_AB_INT]] * 256);   /* 0xEE36: $B6 */
}

static void voice_start(dw_synth_t *s, dw_voice_t *v, int note, int velocity)
{
    const uint8_t *p = s->prog.p;
    int idx = vel_index(velocity), fs = p[P_F_VEL];
    voice_pitch_start(s, v, note);
    if (v->amp > FADE_FROM)
        v->fade = FADE_SAMPLES;
    v->gate = 1;
    v->vel_index = (uint8_t)idx;
    v->age = ++s->age;
    v->vca_code = s->rom->vca_vel[p[P_A_VEL] & 7][idx];
    v->vcf_code = s->rom->vcf_vel[(36 * fs * (idx + 1)) / 256 + 15 - 2 * fs];   /* setting 0: 0x87 */
    dw_eg_note_on(&v->vcf_eg);
    dw_eg_note_on(&v->vca_eg);
}

/* 0xCA1C: a free voice is one whose key is up, release tail or not. POLY 1 takes the first free voice after the
 * last one used, wrapping to the lowest; POLY 2 the lowest free voice. With every key down, the voice after the last
 * one used is taken ($3A43) */
static dw_voice_t *pick_voice(dw_synth_t *s)
{
    int i, k = -1;
    if (s->prog.p[P_ASSIGN] != ASSIGN_POLY2)
        for (i = s->last_voice + 1; i < DW_VOICES && k < 0; i++)
            if (!s->v[i].busy)
                k = i;
    for (i = 0; i < DW_VOICES && k < 0; i++)
        if (!s->v[i].busy)
            k = i;
    if (k < 0)
        k = (s->last_voice + 1) % DW_VOICES;
    s->last_voice = (uint8_t)k;
    s->v[k].busy = 1;
    return &s->v[k];
}

static int is_unison(const dw_synth_t *s)
{
    return s->prog.p[P_ASSIGN] == ASSIGN_UNISON1 || s->prog.p[P_ASSIGN] == ASSIGN_UNISON2;
}

void dw_synth_note_on(dw_synth_t *s, int note, int velocity)
{
    int mode = s->prog.p[P_ASSIGN];
    if (note < 0 || note > 127)
        return;
    if (velocity <= 0) {
        dw_synth_note_off(s, note);
        return;
    }
    s->pending_off[note] = 0;
    if (!gates_on(s)) {                            /* the MG delay restarts with the first key (0xDFBD) */
        s->mg_delay = (uint16_t)(s->rom->mg_delay[s->prog.p[P_MG_DELAY]] * 4);
        if (s->mg_delay)
            s->mg_phase = 0x8000;
    }
    if (is_unison(s)) {
        /* 0xD212: all eight voices on the newest key. UNISON 1 restarts the envelopes on every key, UNISON 2 only
         * on the first key held (0xD2F7); the autobend restarts either way */
        int i, retrigger;
        if (s->nheld < (int)sizeof s->held)
            s->held[s->nheld++] = (int8_t)note;
        retrigger = mode == ASSIGN_UNISON1 || s->nheld == 1 || !gates_on(s);
        for (i = 0; i < DW_VOICES; i++) {
            if (retrigger)
                voice_start(s, &s->v[i], note, velocity);
            else
                voice_pitch_start(s, &s->v[i], note);
        }
    } else {
        voice_start(s, pick_voice(s), note, velocity);
    }
}

static void release_note(dw_synth_t *s, int note)
{
    int i;
    if (is_unison(s)) {
        int j, k = 0;
        for (j = 0; j < s->nheld; j++)
            if (s->held[j] != note)
                s->held[k++] = s->held[j];
        s->nheld = k;
        if (k && s->v[0].note == note) {           /* MODEL: back to the last key still held, legato */
            for (i = 0; i < DW_VOICES; i++)
                voice_pitch_start(s, &s->v[i], s->held[k - 1]);
            return;
        }
        if (k)
            return;
    }
    for (i = 0; i < DW_VOICES; i++) {             /* the voices of a key up, still held by the pedal */
        dw_voice_t *v = &s->v[i];
        if (v->gate && !v->busy && v->note == note) {
            v->gate = 0;
            dw_eg_note_off(&v->vcf_eg);
            dw_eg_note_off(&v->vca_eg);
        }
    }
}

void dw_synth_note_off(dw_synth_t *s, int note)
{
    int i;
    if (note < 0 || note > 127)
        return;
    if (!is_unison(s))                             /* 0xD523: the lowest voice playing the key is freed */
        for (i = 0; i < DW_VOICES; i++)
            if (s->v[i].busy && s->v[i].note == note) {
                s->v[i].busy = 0;
                break;
            }
    if (s->hold) {                                 /* the voice keeps its envelopes until the pedal goes up */
        s->pending_off[note] = 1;
        return;
    }
    release_note(s, note);
}

void dw_synth_all_off(dw_synth_t *s)
{
    int i;
    s->nheld = 0;
    for (i = 0; i < 128; i++)
        s->pending_off[i] = 0;
    for (i = 0; i < DW_VOICES; i++) {
        dw_voice_t *v = &s->v[i];
        v->gate = 0;
        v->busy = 0;
        dw_eg_note_off(&v->vcf_eg);
        dw_eg_note_off(&v->vca_eg);
    }
}

void dw_synth_panic(dw_synth_t *s)
{
    int i;
    dw_synth_all_off(s);
    for (i = 0; i < DW_VOICES; i++) {
        dw_voice_t *v = &s->v[i];
        v->vcf_eg.stage = v->vca_eg.stage = EG_IDLE;
        v->vcf_eg.level = v->vca_eg.level = 1;
        v->amp = v->amp_target = 0.0f;
        memset(&v->vcf, 0, sizeof v->vcf);
        v->note = -1;
    }
    if (s->dl_buf)
        memset(s->dl_buf, 0, DW_DELAY_MAX * sizeof(int16_t));
}

void dw_synth_shed(dw_synth_t *s)
{
    dw_voice_t *old = 0;
    int i;
    for (i = 0; i < DW_VOICES; i++) {
        dw_voice_t *v = &s->v[i];
        if (v->vca_eg.stage != EG_IDLE && (!old || v->age < old->age))
            old = v;
    }
    if (old) {
        old->gate = 0;
        dw_eg_init(&old->vcf_eg);
        dw_eg_init(&old->vca_eg);
        old->amp_target = 0.0f;
        old->fade = FADE_SAMPLES;
    }
}

static void set_hold(dw_synth_t *s, int on)
{
    int n;
    s->hold = on;
    if (!on)
        for (n = 0; n < 128; n++)
            if (s->pending_off[n]) {
                s->pending_off[n] = 0;
                release_note(s, n);
            }
}

static int fold_note(int note)                     /* manual: notes outside 24..108 move by octaves into it */
{
    while (note < 24)
        note += 12;
    while (note > 108)
        note -= 12;
    return note;
}

/* the DW-8000's MIDI implementation (service manual, "Recognized receive data") */
void dw_synth_midi(dw_synth_t *s, uint8_t st, uint8_t d1, uint8_t d2)
{
    switch (st & 0xF0) {
    case 0x90:
        dw_synth_note_on(s, fold_note(d1 & 0x7F), d2);
        break;
    case 0x80:
        dw_synth_note_off(s, fold_note(d1 & 0x7F));
        break;
    case 0xB0:
        if (d1 == 1)
            s->mod_osc = d2 & 0x7C;
        else if (d1 == 2)
            s->mod_vcf = d2 & 0x7C;
        else if (d1 == 7)
            s->volume = (float)d2 / 127.0f;
        else if (d1 == 64)
            set_hold(s, d2 >= 64);
        else if (d1 == 65)
            s->porta_on = d2 >= 64;
        else if (d1 >= 123 || d1 == 120)            /* all notes off, and the mode messages that imply it */
            dw_synth_all_off(s);
        break;
    case 0xD0:
        s->aftertouch = d1 & 0x7E;                 /* 6 bits */
        break;
    case 0xA0:                                     /* poly pressure: the DW-8000's aftertouch is one value */
        if (d2 > s->aftertouch || d2 == 0)
            s->aftertouch = d2 & 0x7E;
        break;
    case 0xE0:
        s->bend = (int)((uint32_t)d1 | (uint32_t)d2 << 7) - 8192;
        break;
    default:
        break;
    }
}

int dw_synth_voices_on(const dw_synth_t *s)
{
    int i, n = 0;
    for (i = 0; i < DW_VOICES; i++)
        n += s->v[i].vca_eg.stage != EG_IDLE;
    return n;
}

/* ------------------------------------------------------------------ control tick --- */
static uint16_t mg_rate(const dw_synth_t *s)       /* 0xEF5E: the MG phase step a tick */
{
    int f = s->prog.p[P_MG_FREQ], w = s->prog.p[P_MG_WAVE];
    uint32_t a;
    if (w == 3) {
        a = s->rom->mg_square[f];
        return (uint16_t)(a ? a : 0x200);
    }
    a = s->rom->mg_rate[f];
    a = (a ? a : 0x80) << 8;
    a >>= 1;
    if (w)
        a >>= 1;
    return (uint16_t)a;
}

static void mg_tick(dw_synth_t *s)                 /* slot 16 (0xDFBD): $BA */
{
    uint32_t ph = s->mg_phase, r = mg_rate(s);
    if (s->mg_delay) {
        s->mg_delay--;
        s->mg_phase = 0x8000;
        s->mg_dir = 0;
        s->mg_out = 0x80;
        return;
    }
    switch (s->prog.p[P_MG_WAVE]) {
    case 0:                                        /* triangle: up and down */
        if (!s->mg_dir) {
            ph = ph >= r ? ph - r : 0;
            if (ph == 0)
                s->mg_dir = 1;
        } else {
            ph += r;
            if (ph > 0xFFFF) {
                ph = 0xFFFF;
                s->mg_dir = 0;
            }
        }
        break;
    case 1:                                        /* falling ramp in $BA */
        ph = ph >= r ? ph - r : 0xFFFF;
        break;
    case 2:                                        /* rising ramp */
        ph += r;
        if (ph > 0xFFFF)
            ph = 0;
        break;
    default:                                       /* square: toggles every r ticks */
        if (++s->mg_count >= r) {
            s->mg_count = 0;
            ph = (ph >> 8) ? 0 : 0xFF00;
        }
        break;
    }
    s->mg_phase = (uint16_t)ph;
    s->mg_out = (uint8_t)(ph >> 8);
}

static void delay_tick(dw_synth_t *s)              /* 0xEFA6 and the slot-16 tail: the delay clock CV ($87) */
{
    const uint8_t *p = s->prog.p;
    uint32_t a = s->rom->mg_rate[p[P_DL_MOD_FREQ]], ph;
    int base = (int)((uint8_t)~(uint8_t)(p[P_DL_FACTOR] << 3) - 0x87) & 0xFF, hi, cv;
    float ms;
    a = a ? a << 5 : 0x20u << 8;
    ph = (uint32_t)s->dmod_phase + a;
    if (ph > 0xFFFF)
        s->dmod_dir ^= 1;
    s->dmod_phase = (uint16_t)ph;
    hi = s->dmod_phase >> 8;
    if (!s->dmod_dir)
        hi = 255 - hi;
    cv = ((hi * (p[P_DL_MOD_INT] * 4)) >> 8) + base;
    /* MODEL: TIME picks the memory span, a factor of 2 a step (0xEFD4 sends it to the gate array as a 16-bit
     * thermometer code); the clock CV sets the clock over one octave, 20 kHz at FACTOR 15 and 35..40 kHz at FACTOR 0
     * (the service manual's test programs 16 and 17), so FACTOR fills the octave below each TIME step */
    ms = DELAY_MAX_MS * dw_exp2f((float)p[P_DL_TIME] - 7.0f - (float)cv / 120.0f);
    s->dl_time_target = ms * 0.001f * DW_OUT_RATE;
    /* STEREO (not the DW-8000's): the right channel's tap, its modulation the other way and half its time later, at
     * most 10 ms (the echoes keep their rhythm; a chorus turns stereo) */
    cv = (((255 - hi) * (p[P_DL_MOD_INT] * 4)) >> 8) + base;
    ms = DELAY_MAX_MS * dw_exp2f((float)p[P_DL_TIME] - 7.0f - (float)cv / 120.0f);
    ms += ms * 0.5f < STEREO_LAG_MS ? ms * 0.5f : STEREO_LAG_MS;
    s->dl_time_target_r = ms * 0.001f * DW_OUT_RATE;
    /* feedback (0xF011) and level (0xF023): TC9154AP attenuation from table 0xFFAD */
    s->dl_fb = DW_DELAY_FB_MAX * dw_delay_gain(s->rom, p[P_DL_FEEDBACK]);
    s->dl_level = dw_delay_gain(s->rom, p[P_DL_LEVEL]);
}

/* the pitch update, every other tick for each voice (13.92 ms): the glide's step toward the key (0xDCAE), the
 * autobend's countdown (slot 26, 0xE402) */
static void pitch_update(dw_synth_t *s, dw_voice_t *v)
{
    const uint8_t *p = s->prog.p;
    int32_t target = (v->note - 24) * 64, step = s->rom->porta[p[P_PORTA]];
    int dec = s->rom->ab_int[p[P_AB_INT]] * s->rom->ab_time[p[P_AB_TIME]] / 2 + 1;   /* 0xEE41: $B2 */
    if (v->glide > 0) {
        v->pitch += step;
        if (v->pitch >= target) {
            v->pitch = target;
            v->glide = 0;
        }
    } else if (v->glide < 0) {
        v->pitch -= step;
        if (v->pitch <= target) {
            v->pitch = target;
            v->glide = 0;
        }
    }
    v->autobend = (uint16_t)(v->autobend > dec ? v->autobend - dec : 0);
}

static void voice_tick(dw_synth_t *s, dw_voice_t *v, int vib_cv, int update_pitch)
{
    const uint8_t *p = s->prog.p;
    const dw_rom_t *rom = s->rom;
    int fo = dw_eg_tick(&v->vcf_eg, &s->vcf_coef), ao = dw_eg_tick(&v->vca_eg, &s->vca_coef);
    int bender = (s->bend + 8192) >> 7, sum, d, at, bend_pitch, k, gain, o;
    int32_t pitch, base[2], ab;
    float units, fc, vib;
    v->vcf_out = (uint8_t)fo;
    v->vca_out = (uint8_t)ao;
    if (v->note < 0)
        return;
    if (update_pitch)
        pitch_update(s, v);
    /* pitch (0xED64, 0xE063): note + tune + 0x161 + octave + bend around 0x300; OSC 2 + interval + detune */
    if (bender == 64)
        bend_pitch = 0x300;
    else if (bender > 64)
        bend_pitch = (bender - 0x3F) * p[P_BEND_OSC] + 0x300;
    else
        bend_pitch = 0x300 - (64 - bender) * p[P_BEND_OSC];
    pitch = v->pitch + s->tune + 0x161 + bend_pitch;
    if (is_unison(s))
        pitch += UNISON_DETUNE[v - s->v];
    base[0] = pitch + (p[P_OSC1_OCT] ? (p[P_OSC1_OCT] == 1 ? 0x300 : 0x600) : 0);
    base[1] = pitch + (p[P_OSC2_OCT] ? (p[P_OSC2_OCT] == 1 ? 0x300 : 0x600) : 0) + rom->interval[p[P_INTERVAL]] +
              rom->detune[p[P_DETUNE]];
    /* autobend (0xDF03): UP starts below the key, DOWN above */
    ab = (v->autobend >> 5) * (p[P_AB_MODE] ? 1 : -1);
    for (o = 0; o < 2; o++)
        if (p[P_AB_SELECT] & (1 << o)) {
            base[o] += ab;
            if (base[o] < 0)
                base[o] = PITCH_FLOOR;
        }
    vib = dw_exp2f((float)(vib_cv - 0x80) / 64.0f * VIBRATO_SEMITONES / 12.0f);
    for (o = 0; o < 2; o++) {
        uint32_t pai = dw_pitch_to_pai(rom, base[o]);
        v->pai[o] = pai;
        v->inc[o] = (uint32_t)((float)(pai << 14) * vib);
    }
    /* cutoff (0xDA50): 4 (cutoff + 1) + keyboard + bender + aftertouch + MG, clipped; plus the EG in analogue */
    d = s->mod_vcf + (s->mg_delay ? 0 : 4 * p[P_MG_VCF]);
    if (d > 128)
        d = 128;
    at = p[P_AT_VCF] ? s->aftertouch >> (4 - p[P_AT_VCF]) : 0;
    sum = 4 * (p[P_CUTOFF] + 1) + dw_roundi(dw_model.kbd_scale * (float)dw_keyboard_term(p[P_KBD], v->note)) + (p[P_BEND_VCF] ? 2 * bender - 128 : 0) + at +
          ((d * s->mg_out) >> 8) - d / 2;
    sum = sum < 0 ? 0 : sum > 255 ? 255 : sum;
    units = (float)sum + (p[P_EG_POL] ? -1.0f : 1.0f) * dw_model.eg_scale * dw_velocity_gain(v->vcf_code) *
                            (float)dw_vcf_eg_cv(fo, p[P_EG_INT]);
    fc = dw_cutoff_hz(units);
    if (fc > 0.45f * DW_RATE)
        fc = 0.45f * DW_RATE;
    v->g_target = dw_tanf(PI_F * fc / DW_RATE);
    v->k = dw_resonance_k(p[P_RESO]);
    /* VCA (0xE390): EG x gain / 64, the gain raised by aftertouch; times the velocity code's k / 15 */
    k = p[P_AT_VCA];
    gain = ((s->aftertouch * k) / 2 + 64) * 0x7F * 2 / 256;
    v->amp_target = (float)dw_vca_eg_cv(ao, gain) / 255.0f * dw_velocity_gain(v->vca_code);
    if (v->vca_eg.stage == EG_IDLE && !v->gate)
        v->amp_target = 0.0f;
}

static void control_tick(dw_synth_t *s)
{
    const uint8_t *p = s->prog.p;
    int i, d, at, vib_cv;
    mg_tick(s);
    delay_tick(s);
    /* the MG CV to the clock modulator (0xE08A..0xE0B6): depth from aftertouch, joystick and MG-OSC */
    at = p[P_AT_OSC] ? s->aftertouch >> (3 - p[P_AT_OSC]) : 0;
    d = at + s->mod_osc + (s->mg_delay ? 0 : 4 * p[P_MG_OSC]);
    if (d >= 128)
        vib_cv = s->mg_out / 2 + 0x40;
    else
        vib_cv = ((((2 * d * s->mg_out) >> 8) - d) >> 1) + 0x80;
    for (i = 0; i < DW_VOICES; i++)
        voice_tick(s, &s->v[i], vib_cv, (i >> 2) == s->pitch_half);
    s->pitch_half ^= 1;
}

/* ------------------------------------------------------------------ audio --- */
/* one voice's samples over a stretch (no control tick inside: its pitch, filter and level targets hold), added to
 * out; it stops where it has fallen silent */
static void voice_render(dw_synth_t *s, dw_voice_t *v, float *out, int len)
{
    const uint8_t *p = s->prog.p;
    const uint8_t *waves = s->rom->waves;
    float g1 = (float)p[P_OSC1_LEVEL] / 31.0f, g2 = (float)p[P_OSC2_LEVEL] / 31.0f;
    int t1 = dw_table_for_pai(v->pai[0]), t2 = dw_table_for_pai(v->pai[1]), j;
    const uint8_t *tbl1 = waves + (p[P_OSC1_WAVE] & 15) * 8192 + TABLE_OFFSET[t1];
    const uint8_t *tbl2 = waves + (p[P_OSC2_WAVE] & 15) * 8192 + TABLE_OFFSET[t2];
    int sh1 = TABLE_SHIFT[t1], sh2 = TABLE_SHIFT[t2];
    uint32_t ph1 = v->phase[0], ph2 = v->phase[1], inc1 = v->inc[0], inc2 = v->inc[1];
    for (j = 0; j < len; j++) {
        float u, y;
        if (v->amp < 1e-5f && v->amp_target == 0.0f && v->vca_eg.stage == EG_IDLE)
            break;                                 /* (it stays silent: nothing raises it before the next tick) */
        u = ((float)tbl1[ph1 >> sh1] - 127.5f) * (1.0f / 127.5f) * g1;
        u += ((float)tbl2[ph2 >> sh2] - 127.5f) * (1.0f / 127.5f) * g2;
        ph1 += inc1;
        ph2 += inc2;
        u = DRIVE * (u + s->seg_noise[j]);
        v->g += (v->g_target - v->g) * SMOOTH;
        if (v->fade) {
            v->fade--;
            v->amp += (v->amp_target - v->amp) * (v->amp_target < v->amp ? FADE_SMOOTH : SMOOTH);
        } else {
            v->amp += (v->amp_target - v->amp) * SMOOTH;
        }
        y = dw_vcf_step(&v->vcf, u, v->g, v->k);
        out[j] += y * v->amp;
    }
    v->phase[0] = ph1;
    v->phase[1] = ph2;
}

/* every other voice from the first (0: the even ones, 1: the odd ones) over the current stretch */
static void voices_render(dw_synth_t *s, int first, float *out)
{
    int i, len = s->seg_len;
    for (i = 0; i < len; i++)
        out[i] = 0.0f;
    for (i = first; i < DW_VOICES; i += 2)
        voice_render(s, &s->v[i], out, len);
}

static void odd_job(void *arg)                     /* on the other core when there is one */
{
    dw_synth_t *s = (dw_synth_t *)arg;
    voices_render(s, 1, s->seg_odd);
}

/* m engine samples into s->eng: stretches between control ticks, the voices split between the cores */
static void engine_render(dw_synth_t *s, int m)
{
    const uint8_t *p = s->prog.p;
    int done = 0, i, n = p[P_NOISE], ncv, len, away;
    float gn;
    ncv = n == 0 ? 0 : n < 22 ? 4 * n + 19 : 16 * n - 241;   /* 0xEDF7 */
    gn = (float)(ncv > 255 ? 255 : ncv) / 248.0f;
    while (done < m) {
        if (s->tick_left <= 0) {
            control_tick(s);
            s->tick_left = DW_TICK_SAMPLES;
        }
        len = m - done < s->tick_left ? m - done : s->tick_left;
        for (i = 0; i < len; i++) {
            s->noise = s->noise * 1664525u + 1013904223u;
            s->seg_noise[i] = gn * ((float)(int32_t)s->noise * (1.0f / 2147483648.0f));
        }
        s->seg_len = len;
        away = s->split && s->split->start(odd_job, s);
        voices_render(s, 0, s->seg_even);
        if (!away || s->split->wait() != 0)
            odd_job(s);
        for (i = 0; i < len; i++)
            s->eng[done + i] = s->seg_even[i] + s->seg_odd[i];
        s->tick_left -= len;
        done += len;
    }
}

void dw_synth_split(dw_synth_t *s, const dw_split_t *split) { s->split = split; }

/* the delay line read t samples back (t clamped, linear between samples); before this sample's write */
static float delay_read(const dw_synth_t *s, float t)
{
    float frac, a, b;
    uint32_t i0;
    int32_t r;
    t = t < 2.0f ? 2.0f : t > DW_DELAY_MAX - 2 ? DW_DELAY_MAX - 2 : t;
    i0 = (uint32_t)t;
    frac = t - (float)i0;
    r = (int32_t)s->dl_pos - (int32_t)i0;
    if (r < 0)
        r += DW_DELAY_MAX;
    a = (float)s->dl_buf[r] * (1.0f / DL_SCALE);
    b = (float)s->dl_buf[r == 0 ? DW_DELAY_MAX - 1 : r - 1] * (1.0f / DL_SCALE);
    return a + (b - a) * frac;
}

/* the right channel's wet signal, read before delay_process writes this sample */
static float delay_right(dw_synth_t *s)
{
    if (!s->dl_buf)
        return 0.0f;
    s->dl_time_r += (s->dl_time_target_r - s->dl_time_r) * 0.0005f;
    s->dl_lp_r += (delay_read(s, s->dl_time_r) - s->dl_lp_r) * 0.55f;
    return s->dl_lp_r * s->dl_level;
}

static float delay_process(dw_synth_t *s, float x)
{
    float t, frac, a, b, wet, fb, lvl, w;
    uint32_t i0;
    int32_t r;
    if (!s->dl_buf)
        return x;
    lvl = s->dl_level;
    fb = s->dl_fb;
    s->dl_time += (s->dl_time_target - s->dl_time) * 0.0005f;   /* the clock glides: pitch bends as it does */
    t = s->dl_time < 2.0f ? 2.0f : s->dl_time > DW_DELAY_MAX - 2 ? DW_DELAY_MAX - 2 : s->dl_time;
    i0 = (uint32_t)t;
    frac = t - (float)i0;
    r = (int32_t)s->dl_pos - (int32_t)i0;
    if (r < 0)
        r += DW_DELAY_MAX;
    a = (float)s->dl_buf[r] * (1.0f / DL_SCALE);
    b = (float)s->dl_buf[r == 0 ? DW_DELAY_MAX - 1 : r - 1] * (1.0f / DL_SCALE);
    wet = a + (b - a) * frac;
    s->dl_lp += (wet - s->dl_lp) * 0.55f;         /* MODEL: the delay's converters at a 20..40 kHz clock */
    w = (x + s->dl_lp * fb) * DL_SCALE;
    s->dl_buf[s->dl_pos] = (int16_t)(w > 32767.0f ? 32767.0f : w < -32768.0f ? -32768.0f : w);
    if (++s->dl_pos >= DW_DELAY_MAX)
        s->dl_pos = 0;
    return x + s->dl_lp * lvl;
}

static float soft_clip(float x)
{
    if (x > 1.5f)
        return 1.0f;
    if (x < -1.5f)
        return -1.0f;
    return x - x * x * x * (4.0f / 27.0f);
}

void dw_synth_render(dw_synth_t *s, float *out, uint32_t n) { dw_synth_render_lr(s, out, 0, n); }

void dw_synth_render_lr(dw_synth_t *s, float *out, float *right, uint32_t n)
{
    while (n) {
        uint32_t c = n < DW_CHUNK ? n : DW_CHUNK, i, e = s->tick_left > 0 ? (uint32_t)s->tick_left : 0u, at;
        int k = 0;
        /* the next control tick runs before engine sample e, while output sample at pulls it: the chunk ends before
         * at, so the delay takes the tick's settings at the sample it always has (at 0: this chunk starts with it,
         * the one after is a tick's 307 output samples away) */
        at = (441u * (e + 1u) - s->rs_acc + 499u) / 500u - 1u;
        if (at > 0u && at < c)
            c = at;
        engine_render(s, (int)((s->rs_acc + 500u * c) / 441u));   /* what the resampler takes for these c */
        for (i = 0; i < c; i++) {
            float y = 0.0f, f;
            const float *k0, *k1, *h;
            int j, ph;
            s->rs_acc += 500;
            while (s->rs_acc >= 441) {
                s->rs_acc -= 441;
                s->rs_pos = (s->rs_pos + 1) & 31;
                s->rs_hist[s->rs_pos] = s->rs_hist[s->rs_pos + 32] = s->eng[k++];   /* twice: the window never wraps */
            }
            f = (float)s->rs_acc * ((float)RS_PHASES / 441.0f);
            ph = (int)f;
            f -= (float)ph;
            k0 = rs_kernel[ph];
            k1 = rs_kernel[ph + 1];
            h = &s->rs_hist[s->rs_pos + 32 - (RS_TAPS - 1)];   /* the 24 newest, oldest first */
            for (j = 0; j < RS_TAPS; j++)
                y += h[j] * (k0[j] + (k1[j] - k0[j]) * f);
            y *= OUT_GAIN;
            if (right) {
                float yr = soft_clip((y + delay_right(s)) * s->volume);
                if (dw_fabsf(yr) > s->out_peak)
                    s->out_peak = dw_fabsf(yr);
                right[i] = yr;
            }
            y = delay_process(s, y) * s->volume;   /* MODEL: CC 7 after the delay */
            y = soft_clip(y);
            if (dw_fabsf(y) > s->out_peak)
                s->out_peak = dw_fabsf(y);
            out[i] = y;
        }
        out += c;
        if (right)
            right += c;
        n -= c;
    }
}
