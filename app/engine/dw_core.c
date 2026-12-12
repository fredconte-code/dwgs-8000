/* Copyright (c) 2026 Conte Audio Lab */
/* The OS's envelopes and CV laws (port of eg.py), the DWGS pitch maths (dwgs.py) and the NJM2069
 * model (njm2069.py). The Python models are the reference: tests/test_engine.c checks the ports against values they
 * print. */
#include "dw_engine.h"
#include "dw_math.h"

/* ------------------------------------------------------------------ envelope --- */
#define EG_FULL 0xFFFF
#define EG_START 1                     /* note-on restarts the attack from 0x0001 */

static int eg_prescale(int v) { return v < 15 ? 0 : v < 21 ? 1 : 3; }

void dw_eg_coef(dw_eg_coef_t *c, const dw_rom_t *rom, const uint8_t st[6])
{
    c->attack_step = rom->eg_step[st[0] & 31];
    c->decay_rate = rom->eg_rate[st[1] & 31];
    c->decay_prescale = (uint8_t)eg_prescale(st[1]);
    c->break_point = (uint8_t)((st[2] & 31) << 3);
    c->slope_step = rom->eg_step[st[3] & 31];
    c->sustain = (uint8_t)((st[4] & 31) << 3);
    c->release_rate = rom->eg_rate[st[5] & 31];
    c->release_prescale = (uint8_t)eg_prescale(st[5]);
    c->slope_up = st[2] < st[4];
}

void dw_eg_init(dw_eg_t *e)
{
    e->stage = EG_IDLE;
    e->level = EG_START;
    e->decay_count = e->release_count = 0;
}

void dw_eg_note_on(dw_eg_t *e)
{
    e->stage = EG_ATTACK;
    e->level = EG_START;
    e->decay_count = 0;
}

void dw_eg_note_off(dw_eg_t *e)
{
    if (e->stage != EG_IDLE)
        e->stage = EG_RELEASE;         /* from the current level; the release counter keeps its count */
}

static void eg_reach_sustain(dw_eg_t *e, const dw_eg_coef_t *c)
{
    e->level = (int32_t)c->sustain << 8 | EG_SUSTAIN;   /* the OS leaves the stage number in the low byte */
    e->stage = EG_SUSTAIN;
}

int dw_eg_tick(dw_eg_t *e, const dw_eg_coef_t *c)
{
    int32_t level;
    switch (e->stage) {
    case EG_ATTACK:
        level = e->level + c->attack_step;
        if (level > EG_FULL) {
            e->stage = EG_DECAY;
            level = EG_FULL;
        }
        e->level = level;
        break;
    case EG_DECAY:
        if (e->decay_count) {
            e->decay_count--;
            break;
        }
        e->decay_count = c->decay_prescale;
        if ((e->level >> 8) > c->break_point) {
            e->level -= ((e->level >> 8) - c->break_point) * c->decay_rate + 1;
        } else {
            e->level = (int32_t)c->break_point << 8;
            e->stage = c->slope_up ? EG_SLOPE_UP : EG_SLOPE_DOWN;
        }
        break;
    case EG_SLOPE_UP:
        level = e->level + c->slope_step;
        if (level > EG_FULL || (level >> 8) >= c->sustain)
            eg_reach_sustain(e, c);
        else
            e->level = level;
        break;
    case EG_SLOPE_DOWN:
        level = e->level - c->slope_step;
        if (level <= 0 || (level >> 8) <= c->sustain)
            eg_reach_sustain(e, c);
        else
            e->level = level;
        break;
    case EG_RELEASE:
        if (e->release_count) {
            e->release_count--;
            break;
        }
        e->release_count = c->release_prescale;
        level = e->level - (e->level >> 8) * c->release_rate - 1;
        if (level <= 0) {
            e->level = EG_START;
            e->stage = EG_IDLE;
        } else {
            e->level = level;
        }
        break;
    default:
        break;
    }
    return e->level >> 8;
}

int dw_vcf_eg_cv(int output, int intensity) { return (output * (intensity ? intensity * 8 + 7 : 0)) >> 8; }

int dw_vca_eg_cv(int output, int gain)
{
    int v = (output * gain) >> 6;
    return v > 255 ? 255 : v;
}

int dw_keyboard_term(int kbd, int note)
{
    int n = note - 24;
    switch (kbd) {
    case 1:
        return ((n * 128) >> 8) - 18;
    case 2:
        return n - 36;
    case 3:
        return 2 * n - 72;
    default:
        return 0;
    }
}

float dw_velocity_gain(int code) { return (float)((code & 0x80 ? 8 : 0) + (code & 7)) / 15.0f; }

/* the analogue model's constants: the defaults are the derivations in rea.md; the host tools may change
 * them to fit recordings (host/render.c DW_MODEL) */
dw_model_t dw_model = {
    523.25f,                           /* cal_hz: test program 13 (cutoff 32) self-oscillates at C 523 Hz */
    132.0f,                            /* cal_units: 4 x (32 + 1) */
    24.0f,                             /* units_per_octave: program 14 (cutoff 44) at C 2093 Hz */
    1.0f,                              /* kbd_scale: the keyboard term as the OS computes it */
    0.214f,                            /* reso_slope: k per resonance step (njm2069.py, fit to the recordings) */
    8.9f,                              /* reso_threshold */
    1.0f,                              /* eg_scale: the VCF EG's weight in the CV sum (KLM-661: one unit per unit) */
};

float dw_cutoff_hz(float units) { return dw_model.cal_hz * dw_exp2f((units - dw_model.cal_units) / dw_model.units_per_octave); }

/* ------------------------------------------------------------------ DWGS pitch --- */
#define PITCH_PER_OCTAVE 0x300
#define PITCH_CLAMP 0x2100
#define PAI_CLAMP 0xF27B

uint32_t dw_pitch_to_pai(const dw_rom_t *rom, int32_t pitch)
{
    int oct, rem;
    if (pitch < 0)
        pitch = 0;
    if (pitch >= PITCH_CLAMP)
        return PAI_CLAMP;
    oct = pitch / PITCH_PER_OCTAVE;
    rem = pitch % PITCH_PER_OCTAVE;
    return (uint32_t)rom->pitch[(rem & ~1) / 2] >> (10 - oct);
}

int dw_table_for_pai(uint32_t pai)
{
    int bits = 0;
    while (pai) {
        bits++;
        pai >>= 1;
    }
    bits -= 9;
    return bits < 0 ? 0 : bits > 7 ? 7 : bits;
}

/* ------------------------------------------------------------------ NJM2069 --- */
#define STAGE_HEADROOM 8.0f

float dw_resonance_k(int setting)
{
    float k = dw_model.reso_slope * ((float)setting - dw_model.reso_threshold);
    return k > 0.0f ? k : 0.0f;
}

/* tanh(x) / x, the OTA pair's gain at x: a rational fit of tanh (Pade 3/2, exact to 2 % below |x| = 3, where it
 * meets 1 / |x|) */
static inline float ota_slope(float x)
{
    float x2 = x * x;
    if (x2 < 9.0f)
        return (27.0f + x2) / (27.0f + 9.0f * x2);
    return 1.0f / dw_fabsf(x);
}

float dw_vcf_step(dw_vcf_t *f, float u, float g, float k)
{
    float gain[4], tg = 1.0f, to = 0.0f, fb, y4, x;
    int i;
    for (i = 0; i < 4; i++) {
        float gm = g * ota_slope(f->d[i] * (1.0f / STAGE_HEADROOM));
        gain[i] = gm / (1.0f + gm);
        tg *= gain[i];
        to = to * gain[i] + (1.0f - gain[i]) * f->s[i];
    }
    fb = k * ota_slope(f->out);
    y4 = (tg * u + to) / (1.0f + fb * tg);
    x = u - fb * y4;
    for (i = 0; i < 4; i++) {
        float y = gain[i] * x + (1.0f - gain[i]) * f->s[i];
        f->d[i] = x - y;
        f->s[i] = 2.0f * y - f->s[i];
        x = y;
    }
    f->out = x;
    return x;
}

/* ------------------------------------------------------------------ synthetic ROM --- */
#ifndef DW_NO_SYNTHETIC
#include <math.h>                     /* (the synthetic ROM: host builds only, fm1.toml sets DW_NO_SYNTHETIC) */

static const uint16_t TABLE_SIZE[8] = {2048, 2048, 1024, 1024, 512, 512, 512, 512};
static const uint8_t TABLE_HARMONICS[8] = {64, 40, 20, 10, 5, 3, 2, 1};

static float synth_partial(int wave, int h)    /* amplitude of harmonic h of synthetic wave `wave` (not Korg's) */
{
    switch (wave & 7) {
    case 0:
        return 1.0f / (float)h;                                  /* saw */
    case 1:
        return h & 1 ? 1.0f / (float)h : 0.0f;                   /* square */
    case 2:
        return (float)fabs(sin(3.14159265 * h * 0.25)) / (float)h;   /* 25 % pulse */
    case 3:
        return h & 1 ? 1.0f / (float)(h * h) : 0.0f;             /* triangle */
    case 4:
        return h <= 8 ? 1.0f / (float)h : 0.0f;                  /* soft saw */
    case 5:
        return h == 1 || h == 2 || h == 4 || h == 8 ? 0.7f : 0.0f;   /* organ */
    case 6:
        return h % 3 == 1 ? 1.0f / (float)h : 0.0f;              /* hollow */
    default:
        return h == 1 ? 1.0f : 0.0f;                             /* sine */
    }
}

static uint8_t synth_waves[16 * 8192];

void dw_rom_synthetic(dw_rom_t *rom)
{
    int w, t, i, h;
    uint8_t *p = synth_waves;
    for (w = 0; w < 16; w++)
        for (t = 0; t < 8; t++) {
            int n = TABLE_SIZE[t], nh = TABLE_HARMONICS[t];
            float peak = 1e-6f;
            static float buf[2048];
            for (i = 0; i < n; i++) {
                float v = 0.0f;
                for (h = 1; h <= nh; h++)
                    v += synth_partial(w == 15 ? 7 : w, h) * (float)sin(6.28318531 * h * i / n);
                buf[i] = v;
                if (fabsf(v) > peak)
                    peak = fabsf(v);
            }
            for (i = 0; i < n; i++)
                *p++ = (uint8_t)lrintf(127.0f + 127.0f * buf[i] / peak);
        }
    rom->waves = synth_waves;
    for (i = 0; i < 384; i++)
        rom->pitch[i] = (uint16_t)lrint(31037.0 * pow(2.0, i / 384.0));
    for (i = 0; i < 32; i++) {
        uint32_t s = (1u << 16) >> (i < 15 ? i : 15);
        rom->eg_step[i] = (uint16_t)(s > 0xFFFF ? 0xFFFF : s);
        rom->eg_rate[i] = (uint8_t)((256 >> (i / 4)) > 255 ? 255 : 256 >> (i / 4));
        rom->mg_rate[i] = (uint8_t)(i == 31 ? 0 : 1 + (int)(0.3 * i * i * 0.6));
        rom->mg_square[i] = (uint8_t)(i == 0 ? 0 : 512 / (1 + 2 * i) > 255 ? 255 : 512 / (1 + 2 * i));
        rom->mg_delay[i] = (uint8_t)(i * 8 > 255 ? 255 : i * 8);
        rom->ab_int[i] = (uint8_t)lrint(190.0 * pow(i / 31.0, 1.7));
        rom->ab_time[i] = (uint8_t)lrint(1.0 + 250.0 * pow(2.0, -i / 4.0));
        rom->porta[i] = (uint16_t)(i == 0 ? 4000 : lrint(4000.0 / (1.0 + 1.2 * i * i)) + 2);
    }
    for (i = 0; i < 16; i++) {                 /* 4 dB a step, in the TC9154AP's coarse/fine code */
        int db = (15 - i) * 4;
        rom->dl_atten[i] = (uint16_t)((0x8000u >> (db / 10)) | (0x100u >> ((db % 10) / 2)));
    }
    for (w = 0; w < 8; w++)
        for (i = 0; i < 16; i++) {
            int k = w ? 8 + ((i - 8) * w) / 7 : 8;
            k = k < 1 ? 1 : k > 15 ? 15 : k;
            rom->vca_vel[w][i] = (uint8_t)(k >= 8 ? 0x80 | (k - 8) : k);
        }
    for (i = 0; i < 17; i++) {
        int k = i < 1 ? 1 : i > 15 ? 15 : i;
        rom->vcf_vel[i] = (uint8_t)(k >= 8 ? 0x80 | (k - 8) : k);
    }
    for (i = 0; i < 7; i++)
        rom->detune[i] = (uint8_t)(2 * i);
    rom->interval[0] = 0;
    rom->interval[1] = 3 * 64;
    rom->interval[2] = 4 * 64;
    rom->interval[3] = 5 * 64;
    rom->interval[4] = 7 * 64;
    rom->korg = 0;
}
#endif

/* The delay's feedback and level go to a TC9154AP electronic volume (KLM-775 IC8; 0 to -66 dB in 2 dB steps) as one
 * word of two one-hot fields: bits 15..9 a coarse 0, -10 .. -60 dB, bits 8..4 a fine 0, -2 .. -8 dB. The step sizes
 * are inferred from the chip's range and the OS table, which is monotonic only this way */
int dw_tc9154_db(uint16_t word)
{
    int coarse = 0, fine = 0;
    while (coarse < 6 && !(word & (0x8000u >> coarse)))
        coarse++;
    while (fine < 4 && !(word & (0x100u >> fine)))
        fine++;
    return 10 * coarse + 2 * fine;
}

float dw_delay_gain(const dw_rom_t *rom, int setting)
{
    return dw_exp2f(-(float)dw_tc9154_db(rom->dl_atten[setting & 15]) * (3.32192809f / 20.0f));
}
