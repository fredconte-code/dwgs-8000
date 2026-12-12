/* Copyright (c) 2026 Conte Audio Lab */
/* Engine tests: the C ports against the Python models (eg.py, dwgs.py, njm2069.py), and the synth's
 * voice handling. On DWGS-8000's own ROM only (DW_OWN_ROM, no Korg data); the EG references come from eg.py run on
 * its tables. */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "dw_engine.h"
#include "dw_math.h"

static int fails, checks;

#define CHECK(cond, ...)                                                                                              \
    do {                                                                                                              \
        checks++;                                                                                                     \
        if (!(cond)) {                                                                                                \
            fails++;                                                                                                  \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                               \
            printf(__VA_ARGS__);                                                                                      \
            printf("\n");                                                                                             \
        }                                                                                                             \
    } while (0)

static dw_rom_t rom;
static dw_synth_t synth;
static int16_t delay_line[DW_DELAY_MAX];

/* eg.py run(): the key held for `gate` ticks, outputs until idle */
static int eg_run(const uint8_t st[6], int gate, uint8_t *out, int max)
{
    dw_eg_coef_t c;
    dw_eg_t e;
    int t;
    dw_eg_coef(&c, &rom, st);
    dw_eg_init(&e);
    dw_eg_note_on(&e);
    for (t = 0; t < max; t++) {
        if (t == gate)
            dw_eg_note_off(&e);
        out[t] = (uint8_t)dw_eg_tick(&e, &c);
        if (e.stage == EG_IDLE)
            return t + 1;
    }
    return max;
}

static void test_eg_matches_python(void)
{
    /* eg.py on DW_OWN_ROM's tables: outputs after ticks 1, 10, 50, 100, 200, 201, 250, 300, and the run's length */
    static const struct {
        uint8_t st[6];
        uint8_t picks[8];
        int len;
    } REF[] = {
        {{5, 10, 16, 20, 24, 12}, {119, 153, 192, 192, 192, 164, 0, 0}, 480},
        {{0, 31, 31, 0, 31, 31}, {255, 255, 254, 254, 252, 249, 216, 188}, 3129},
        {{12, 3, 28, 7, 4, 20}, {26, 255, 32, 32, 32, 30, 7, 1}, 813},
        {{9, 22, 8, 14, 30, 2}, {52, 228, 140, 94, 68, 16, 0, 0}, 381},
    };
    static const int AT[8] = {0, 9, 49, 99, 199, 200, 249, 299};
    static uint8_t out[6000];
    unsigned r;
    int i;
    for (r = 0; r < sizeof REF / sizeof REF[0]; r++) {
        int len = eg_run(REF[r].st, 200, out, 6000);
        CHECK(len == REF[r].len, "EG %u: %d ticks to idle, eg.py %d", r, len, REF[r].len);
        for (i = 0; i < 8; i++)
            CHECK(out[AT[i]] == REF[r].picks[i], "EG %u tick %d: %d, eg.py %d", r, AT[i] + 1, out[AT[i]],
                  REF[r].picks[i]);
    }
}

static void test_cv_laws(void)
{
    CHECK(fabsf(dw_cutoff_hz(132.0f) - 523.25f) < 0.01f, "cutoff 132 units: %f Hz", dw_cutoff_hz(132.0f));
    CHECK(fabsf(dw_cutoff_hz(156.0f) - 1046.5f) < 0.05f, "24 units an octave: %f Hz", dw_cutoff_hz(156.0f));
    CHECK(dw_keyboard_term(1, 72) == 6, "kbd 1 at C5: %d", dw_keyboard_term(1, 72));
    CHECK(dw_keyboard_term(3, 48) == -24, "kbd 3 at C3: %d", dw_keyboard_term(3, 48));
    CHECK(dw_keyboard_term(2, 60) == 0, "kbd centred on C4");
    CHECK(dw_vcf_eg_cv(255, 31) == 254 && dw_vcf_eg_cv(255, 0) == 0, "VCF EG CV scale");
    CHECK(dw_vca_eg_cv(255, 63) == 251 && dw_vca_eg_cv(255, 253) == 255, "VCA EG CV and its clip");
    CHECK(fabsf(dw_velocity_gain(0x87) - 1.0f) < 1e-6f && fabsf(dw_velocity_gain(0x80) - 8.0f / 15.0f) < 1e-6f,
          "PORT2 codes: k / 15");
}

static void test_pitch(void)
{
    /* dwgs.py: an 8' oscillator at A4 is pitch (69 - 24 + 30) * 64; PAI * 50 kHz / 2^18 is 439.8 Hz */
    uint32_t pai = dw_pitch_to_pai(&rom, (69 - 24 + 30) * 64);
    float hz = (float)pai * 50000.0f / 262144.0f;
    CHECK(fabsf(hz - 439.8f) < 0.3f, "A4: %f Hz", hz);
    CHECK(dw_pitch_to_pai(&rom, 0x2100) == 0xF27B, "clamp");
    CHECK(dw_table_for_pai(0xF000) == 7 && dw_table_for_pai(0x100) == 0 && dw_table_for_pai(0x1FF) == 0
              && dw_table_for_pai(0x200) == 1,
          "table from the top bit");
}

/* the frequency of a signal from its upward zero crossings, interpolated */
static float crossing_hz(const float *x, int n, float rate)
{
    int i, first = -1, count = 0;
    float t0 = 0.0f, t1 = 0.0f;
    for (i = 1; i < n; i++)
        if (x[i - 1] < 0.0f && x[i] >= 0.0f) {
            float t = (float)(i - 1) + x[i - 1] / (x[i - 1] - x[i]);
            if (first < 0) {
                first = i;
                t0 = t;
            } else {
                t1 = t;
                count++;
            }
        }
    return count ? (float)count * rate / (t1 - t0) : 0.0f;
}

static void test_vcf(void)
{
    static float y[25000];
    const float fc = 523.25f, g = tanf(3.14159265f * fc / DW_RATE);
    dw_vcf_t f;
    int i;
    float peak = 0.0f, hz, cents;
    /* njm2069.py: resonance 31 self-oscillates within 25 cents of fc; 27 does not */
    memset(&f, 0, sizeof f);
    for (i = 0; i < 25000; i++) {
        y[i] = dw_vcf_step(&f, i == 0 ? 1e-3f : 0.0f, g, dw_resonance_k(31));
        if (i > 12500 && fabsf(y[i]) > peak)
            peak = fabsf(y[i]);
    }
    hz = crossing_hz(y + 12500, 12500, DW_RATE);
    cents = 1200.0f * log2f(hz / fc);
    CHECK(peak > 0.5f, "resonance 31 oscillates: peak %f", peak);
    CHECK(fabsf(cents) < 25.0f, "self-oscillation at %f Hz (%f cents)", hz, cents);
    memset(&f, 0, sizeof f);
    peak = 0.0f;
    for (i = 0; i < 25000; i++) {
        float v = dw_vcf_step(&f, i == 0 ? 1e-3f : 0.0f, g, dw_resonance_k(27));
        if (i > 12500 && fabsf(v) > peak)
            peak = fabsf(v);
    }
    CHECK(peak < 1e-4f, "resonance 27 dies away: peak %g", peak);
    /* small-signal passband: 1 / (1 + k) at k = 3 (njm2069.py response_db) */
    memset(&f, 0, sizeof f);
    {
        float k = 3.0f, out = 0.0f;
        for (i = 0; i < 20000; i++)
            out = dw_vcf_step(&f, 0.01f, tanf(3.14159265f * 5000.0f / DW_RATE), k);
        CHECK(fabsf(out / 0.01f - 1.0f / (1.0f + k)) < 0.005f, "DC gain %f, want %f", out / 0.01f, 1.0f / (1.0f + k));
    }
    CHECK(dw_resonance_k(8) == 0.0f && fabsf(dw_resonance_k(31) - 4.7294f) < 1e-3f, "resonance law");
}

static void render(float *buf, int n)
{
    dw_synth_render(&synth, buf, (uint32_t)n);
}

static void test_synth_pitch_and_level(void)
{
    static float buf[44100];
    dw_program_t p;
    float hz, peak = 0.0f;
    int i;
    dw_synth_init(&synth, &rom, delay_line);
    dw_program_init(&p);
    p.p[P_OSC1_WAVE] = 15;                     /* the synthetic sine */
    p.p[P_CUTOFF] = 63;
    p.p[P_EG_INT] = 0;
    dw_synth_program(&synth, &p);
    dw_synth_note_on(&synth, 69, 100);
    render(buf, 44100);
    for (i = 22050; i < 44100; i++)
        if (fabsf(buf[i]) > peak)
            peak = fabsf(buf[i]);
    hz = crossing_hz(buf + 22050, 22050, DW_OUT_RATE);
    CHECK(fabsf(hz - 439.8f) < 0.5f, "rendered A4: %f Hz", hz);
    CHECK(peak > 0.05f && peak < 0.5f, "one voice's peak %f", peak);
    dw_synth_note_off(&synth, 69);
    for (i = 0; i < 4; i++)                    /* the release's integer tail runs ~2 s below audibility (eg.py) */
        render(buf, 44100);
    CHECK(dw_synth_voices_on(&synth) == 0, "released voice idle after 4 s: %d on", dw_synth_voices_on(&synth));
}

/* a voice taken while its release still sounds (the sequencer's notes on a long release), or shed when the render
 * runs late: its level goes down over milliseconds, not in the half millisecond of the CV smoothing (a click) */
static void test_no_click_on_steal(void)
{
    static float buf[13230];
    float one, before, worst = 0.0f, amp[882];
    dw_program_t p;
    int i;
    dw_synth_init(&synth, &rom, delay_line);
    dw_program_init(&p);
    p.p[P_ASSIGN] = ASSIGN_POLY2;                  /* the lowest free voice: the same one again */
    p.p[P_A_RELEASE] = 28;
    p.p[P_A_ATTACK] = 16;                         /* a pad: the restarted attack starts from 0 */
    dw_synth_program(&synth, &p);
    dw_synth_note_on(&synth, 48, 100);
    render(buf, 13230);
    dw_synth_note_off(&synth, 48);
    render(buf, 2205);
    render(buf, 2205);
    before = synth.v[0].amp;
    CHECK(before > 0.1f, "the release still loud after 50 ms (%g)", before);
    dw_synth_note_on(&synth, 55, 100);
    CHECK(synth.v[0].note == 55, "the sounding voice taken again");
    for (i = 0; i < 882; i++) {                    /* 20 ms, a sample at a time */
        render(&one, 1);
        amp[i] = synth.v[0].amp;
    }
    for (i = 22; i < 882; i++)                     /* the steepest fall over any 0.5 ms */
        if (amp[i - 22] - amp[i] > worst)
            worst = amp[i - 22] - amp[i];
    CHECK(worst < 0.25f * before, "taken: at most 25%% down in 0.5 ms (%.0f%%)", 100.0f * worst / before);
    dw_synth_note_on(&synth, 60, 100);
    render(buf, 4410);
    before = synth.v[1].amp;
    dw_synth_shed(&synth);
    dw_synth_shed(&synth);
    for (i = 0; i < 44; i++)
        render(&one, 1);
    CHECK(synth.v[1].amp > 0.6f * before, "shed: still %.0f%% after 1 ms", 100.0f * synth.v[1].amp / before);
}

/* the odd voices on another core: the job handed over and run at the wait (the other core's order), or dropped
 * there (run here): the same sound as one core */
static void (*later_fn)(void *);
static void *later_arg;
static int drop_job;
static int later_start(void (*fn)(void *), void *arg)
{
    later_fn = fn;
    later_arg = arg;
    return 1;
}
static int later_wait(void)
{
    if (drop_job)
        return -1;
    later_fn(later_arg);
    return 0;
}

static void render_split(const dw_split_t *split, int dropped, uint32_t step, float *out, uint32_t n)
{
    dw_program_t p;
    int k;
    dw_synth_init(&synth, &rom, delay_line);
    dw_synth_split(&synth, split);
    drop_job = dropped;
    dw_program_init(&p);
    p.p[P_DL_LEVEL] = 15;                          /* the delay: its settings change at the ticks */
    p.p[P_DL_FEEDBACK] = 10;
    p.p[P_DL_MOD_INT] = 20;
    dw_synth_program(&synth, &p);
    for (k = 0; k < 8; k++)
        dw_synth_note_on(&synth, 40 + 5 * k, 100);
    for (k = 0; k < (int)n; k += (int)step)        /* blocks that do not line up with the ticks */
        render(out + k, (int)(n - (uint32_t)k < step ? n - (uint32_t)k : step));
}

static void test_split(void)
{
    static float one[8820], two[8820], drop[8820], each[8820];
    static const dw_split_t later = {later_start, later_wait};
    float worst = 0.0f, worst_drop = 0.0f, worst_each = 0.0f;
    int i;
    render_split(0, 0, 300, one, 8820);
    render_split(&later, 0, 300, two, 8820);
    render_split(&later, 1, 300, drop, 8820);
    render_split(0, 0, 1, each, 8820);              /* a sample at a time: the ticks where the samples are pulled */
    for (i = 0; i < 8820; i++) {
        if (dw_fabsf(one[i] - two[i]) > worst)
            worst = dw_fabsf(one[i] - two[i]);
        if (dw_fabsf(one[i] - drop[i]) > worst_drop)
            worst_drop = dw_fabsf(one[i] - drop[i]);
        if (dw_fabsf(one[i] - each[i]) > worst_each)
            worst_each = dw_fabsf(one[i] - each[i]);
    }
    CHECK(worst_each == 0.0f, "blocks of 300 and of 1 the same (%g)", worst_each);
    CHECK(worst == 0.0f, "split: the same as one core (%g)", worst);
    CHECK(worst_drop == 0.0f, "split, the job dropped: the same as one core (%g)", worst_drop);
}

/* STEREO: the left channel is the mono output; with the delay off the right is the same; with it on, the right's
 * first echo comes half the time later, at most 10 ms */
static void stereo_take(int level, int stereo, float *l, float *r, uint32_t n)
{
    dw_program_t p;
    dw_synth_init(&synth, &rom, delay_line);
    dw_program_init(&p);
    p.p[P_A_DECAY] = 8;                            /* a short blip: its echoes stand apart */
    p.p[P_A_SUSTAIN] = 0;
    p.p[P_A_RELEASE] = 0;
    p.p[P_DL_TIME] = 6;                            /* 128 ms */
    p.p[P_DL_FACTOR] = 0;
    p.p[P_DL_FEEDBACK] = 0;
    p.p[P_DL_LEVEL] = (uint8_t)level;
    dw_synth_program(&synth, &p);
    dw_synth_render_lr(&synth, l, stereo ? r : 0, 4410);   /* the delay's clock settles */
    dw_synth_note_on(&synth, 60, 127);
    dw_synth_render_lr(&synth, l, stereo ? r : 0, n);
}

static int onset(const float *x, const float *dry, uint32_t from, uint32_t n)
{
    uint32_t i;
    for (i = from; i < n; i++)
        if (dw_fabsf(x[i] - dry[i]) > 0.002f)
            return (int)i;
    return -1;
}

static void test_stereo(void)
{
    static float mono[13230], dry[13230], l[13230], r[13230];
    float worst = 0.0f;
    int i, lag;
    stereo_take(15, 0, mono, 0, 13230);
    stereo_take(15, 1, l, r, 13230);
    for (i = 0; i < 13230; i++)
        if (dw_fabsf(mono[i] - l[i]) > worst)
            worst = dw_fabsf(mono[i] - l[i]);
    CHECK(worst == 0.0f, "stereo: the left channel is the mono output (%g)", worst);
    stereo_take(0, 1, l, r, 13230);
    for (i = 0, worst = 0.0f; i < 13230; i++)
        if (dw_fabsf(l[i] - r[i]) > worst)
            worst = dw_fabsf(l[i] - r[i]);
    CHECK(worst < 0.001f, "stereo, no delay: both channels the same but the level's -66 dB floor (%g)", worst);
    stereo_take(0, 0, dry, 0, 13230);
    stereo_take(15, 1, l, r, 13230);
    lag = onset(r, dry, 2205, 13230) - onset(l, dry, 2205, 13230);
    CHECK(lag > 400 && lag < 480, "stereo: the right echo 10 ms after the left (%d samples)", lag);
}

static void test_voice_assign(void)
{
    static float buf[4410];
    dw_program_t p;
    int n, on;
    dw_synth_init(&synth, &rom, delay_line);
    dw_program_init(&p);
    dw_synth_program(&synth, &p);
    for (n = 0; n < 9; n++)
        dw_synth_note_on(&synth, 48 + n, 100);
    render(buf, 4410);
    on = 0;
    for (n = 0; n < DW_VOICES; n++)
        on += synth.v[n].gate;
    CHECK(on == 8, "poly: 8 voices held, %d", on);
    CHECK(synth.v[0].note == 56, "poly: the 9th key takes the oldest voice (got note %d)", synth.v[0].note);
    dw_synth_all_off(&synth);
    p.p[P_ASSIGN] = ASSIGN_UNISON1;
    dw_synth_program(&synth, &p);
    dw_synth_note_on(&synth, 60, 100);
    dw_synth_note_on(&synth, 64, 100);
    render(buf, 4410);
    for (n = 0, on = 0; n < DW_VOICES; n++)
        on += synth.v[n].gate && synth.v[n].note == 64;
    CHECK(on == 8, "unison 1: 8 voices on the newest key, %d", on);
    dw_synth_note_off(&synth, 64);
    for (n = 0, on = 0; n < DW_VOICES; n++)
        on += synth.v[n].gate && synth.v[n].note == 60;
    CHECK(on == 8, "unison 1: back to the key still held, %d", on);
    dw_synth_note_off(&synth, 60);
    p.p[P_ASSIGN] = ASSIGN_POLY2;
    dw_synth_program(&synth, &p);
    dw_synth_note_on(&synth, 60, 100);
    dw_synth_note_off(&synth, 60);
    dw_synth_note_on(&synth, 60, 100);
    for (n = 0, on = 0; n < DW_VOICES; n++)
        on += synth.v[n].gate && synth.v[n].note == 60;
    CHECK(on == 1, "poly 2: a key again takes its own voice (%d voices on C4)", on);
}

/* run whole control ticks (348 samples at 50 kHz each) */
static void run_ticks(int ticks)
{
    static float buf[DW_TICK_SAMPLES];
    int t;
    for (t = 0; t < ticks; t++)
        render(buf, (int)((float)DW_TICK_SAMPLES * DW_OUT_RATE / DW_RATE));
}

/* portamento (0xDCAE): a glide of rom.porta[setting] units every other tick, from the voice's last pitch; autobend
 * (0xEE1D, slot 26): from 8 x intensity units, down by intensity x time / 2 + 1 (in 1/32 units) each update;
 * unison (0xD212): eight voices detuned -3..+3, UNISON 2 restarts the envelopes on the first key only */
static void test_glide_autobend_unison(void)
{
    dw_program_t p;
    int i, start, step, updates, dec;
    dw_synth_init(&synth, &rom, delay_line);
    dw_program_init(&p);
    p.p[P_ASSIGN] = ASSIGN_UNISON1;
    p.p[P_PORTA] = 20;
    dw_synth_program(&synth, &p);
    CHECK(synth.v[0].pitch == 0x900, "power-on pitch C4 (0x900), got %#x", (unsigned)synth.v[0].pitch);
    dw_synth_note_on(&synth, 48, 100);
    CHECK(synth.v[0].glide == -1, "C3 after C4 glides down");
    start = 0x900;
    step = rom.porta[20];
    run_ticks(10);
    updates = 5;
    i = start - updates * step;
    if (i < (48 - 24) * 64)
        i = (48 - 24) * 64;
    CHECK(synth.v[0].pitch == i, "glide: %d updates of %d units, pitch %d, want %d", updates, step,
          (int)synth.v[0].pitch, i);
    CHECK(synth.v[4].pitch == i, "voices 4..7 update on the other tick (pitch %d)", (int)synth.v[4].pitch);
    run_ticks(2000);
    CHECK(synth.v[0].pitch == (48 - 24) * 64 && synth.v[0].glide == 0, "the glide stops on the key");
    CHECK(synth.v[0].pai[0] < synth.v[3].pai[0] && synth.v[3].pai[0] < synth.v[6].pai[0] &&
              synth.v[3].pai[0] == synth.v[7].pai[0],
          "unison detune -3..+3, voice 7 at 0");
    dw_synth_all_off(&synth);

    p.p[P_PORTA] = 0;
    p.p[P_AB_SELECT] = 1;
    p.p[P_AB_MODE] = 0;
    p.p[P_AB_INT] = 20;
    p.p[P_AB_TIME] = 10;
    p.p[P_ASSIGN] = ASSIGN_POLY1;
    dw_synth_program(&synth, &p);
    dw_synth_note_on(&synth, 60, 100);
    for (i = 0; i < DW_VOICES && synth.v[i].note != 60; i++)
        ;
    CHECK(i < DW_VOICES && synth.v[i].pitch == 36 * 64 && synth.v[i].glide == 0, "portamento 0: no glide");
    CHECK(synth.v[i].autobend == rom.ab_int[20] * 256, "autobend starts at intensity x 256 (%d)",
          synth.v[i].autobend);
    dec = rom.ab_int[20] * rom.ab_time[10] / 2 + 1;
    run_ticks(2);
    CHECK(synth.v[i].autobend == rom.ab_int[20] * 256 - dec, "autobend: one countdown step of %d every 2 ticks (%d)",
          dec, synth.v[i].autobend);
    {
        uint32_t below = synth.v[i].pai[0], osc2 = synth.v[i].pai[1];
        run_ticks(4000);
        CHECK(synth.v[i].autobend == 0, "autobend runs out");
        CHECK(below < synth.v[i].pai[0] && osc2 == synth.v[i].pai[1], "UP: OSC 1 rises to the key, OSC 2 untouched");
    }
    dw_synth_all_off(&synth);

    p.p[P_AB_SELECT] = 0;
    p.p[P_ASSIGN] = ASSIGN_UNISON2;
    dw_synth_program(&synth, &p);
    run_ticks(4000);
    dw_synth_note_on(&synth, 60, 100);
    run_ticks(200);
    dw_synth_note_on(&synth, 64, 100);
    CHECK(synth.v[0].note == 64 && synth.v[0].vca_eg.stage != EG_ATTACK, "unison 2: a second key is legato");
    dw_synth_all_off(&synth);
    p.p[P_ASSIGN] = ASSIGN_UNISON1;
    dw_synth_program(&synth, &p);
    run_ticks(4000);
    dw_synth_note_on(&synth, 60, 100);
    run_ticks(200);
    dw_synth_note_on(&synth, 64, 100);
    CHECK(synth.v[0].note == 64 && synth.v[0].vca_eg.stage == EG_ATTACK, "unison 1: every key restarts the EGs");
}

/* the delay attenuator code (0xFFAD words, TC9154AP): coarse 10 dB and fine 2 dB one-hot fields. The words are the
 * code's shape, written here by hand: setting 15 (0 dB), 11 (-8), 10 (-10), 5 (-24), 0 (-68) */
static void test_delay_attenuator(void)
{
    static const uint16_t word[5] = {0x8100, 0x8010, 0x4100, 0x2040, 0x0210};
    static const int db[5] = {0, 8, 10, 24, 68};
    int i, last = 1000;
    for (i = 0; i < 5; i++)
        CHECK(dw_tc9154_db(word[i]) == db[i], "TC9154 word %#x: %d dB, want %d", word[i], dw_tc9154_db(word[i]), db[i]);
    for (i = 0; i < 16; i++) {
        int d = dw_tc9154_db(rom.dl_atten[i]);
        CHECK(d < last, "delay attenuation falls with the setting (%d: %d dB)", i, d);
        last = d;
    }
    CHECK(last == 0, "setting 15 is 0 dB");
}

/* 0xCA1C: POLY 1 rotates from the last voice used, POLY 2 takes the lowest free one; a voice is free once its key is
 * up, even while the pedal holds its sound */
static void test_poly_rotation(void)
{
    dw_program_t p;
    dw_synth_init(&synth, &rom, delay_line);
    dw_program_init(&p);
    dw_synth_program(&synth, &p);
    dw_synth_note_on(&synth, 60, 100);
    dw_synth_note_off(&synth, 60);
    dw_synth_note_on(&synth, 62, 100);
    CHECK(synth.v[1].note == 62 && synth.v[1].gate, "poly 1: the next key goes to the next voice");
    dw_synth_note_off(&synth, 62);
    p.p[P_ASSIGN] = ASSIGN_POLY2;
    dw_synth_program(&synth, &p);
    dw_synth_note_on(&synth, 64, 100);
    CHECK(synth.v[0].note == 64 && synth.v[0].gate, "poly 2: the lowest free voice");
    dw_synth_midi(&synth, 0xB0, 64, 127);
    dw_synth_note_off(&synth, 64);
    CHECK(synth.v[0].gate && !synth.v[0].busy, "pedal: the key is up, the voice sounds on, free");
    dw_synth_note_on(&synth, 65, 100);
    CHECK(synth.v[0].note == 65, "poly 2 with the pedal down: the held voice is taken again");
    dw_synth_midi(&synth, 0xB0, 64, 0);
    CHECK(synth.v[0].gate, "pedal up: a key still down keeps its voice");
    dw_synth_note_off(&synth, 65);
    CHECK(!synth.v[0].gate, "key up after the pedal: released");
}

/* the MIDI implementation (service manual): CC 1 to the oscillators' MG, CC 2 to the VCF's, 5 bits; CC 65 the
 * portamento switch; notes outside 24..108 folded by octaves */
static void test_midi_map(void)
{
    dw_program_t p;
    int i;
    dw_synth_init(&synth, &rom, delay_line);
    dw_program_init(&p);
    dw_synth_program(&synth, &p);
    dw_synth_midi(&synth, 0xB0, 1, 127);
    dw_synth_midi(&synth, 0xB0, 2, 66);
    CHECK(synth.mod_osc == 124 && synth.mod_vcf == 64, "CC 1 -> OSC MG %d, CC 2 -> VCF MG %d", synth.mod_osc,
          synth.mod_vcf);
    dw_synth_midi(&synth, 0xB0, 65, 0);
    CHECK(!synth.porta_on, "CC 65 off");
    dw_synth_midi(&synth, 0xB0, 65, 127);
    CHECK(synth.porta_on, "CC 65 on");
    dw_synth_midi(&synth, 0x90, 120, 100);
    for (i = 0; i < DW_VOICES && !synth.v[i].gate; i++)
        ;
    CHECK(i < DW_VOICES && synth.v[i].note == 108, "note 120 plays as 108 (got %d)", i < DW_VOICES ? synth.v[i].note : -1);
    dw_synth_midi(&synth, 0x80, 120, 0);
    CHECK(!synth.v[i].gate, "its note off folds the same way");
}

static void test_hold(void)
{
    static float buf[4410];
    dw_program_t p;
    dw_synth_init(&synth, &rom, delay_line);
    dw_program_init(&p);
    dw_synth_program(&synth, &p);
    dw_synth_midi(&synth, 0xB0, 64, 127);
    dw_synth_note_on(&synth, 60, 100);
    dw_synth_note_off(&synth, 60);
    render(buf, 4410);
    CHECK(synth.v[0].gate == 1 || synth.v[1].gate == 1 || synth.v[7].gate == 1, "held by the pedal");
    dw_synth_midi(&synth, 0xB0, 64, 0);
    CHECK(synth.v[0].gate + synth.v[1].gate + synth.v[7].gate == 0, "released with the pedal");
}

static void test_params(void)
{
    char t[16];
    dw_program_t p;
    dw_program_init(&p);
    CHECK(dw_program_valid(&p), "the init program is valid");
    CHECK(dw_param_by_panel(31) == P_CUTOFF && dw_param_by_panel(77) == P_PORTA && dw_param_by_panel(18) < 0,
          "panel numbers");
    CHECK(dw_panel_next(17, 1) == 21 && dw_panel_next(11, -1) == 83 && dw_panel_next(26, 1) == 31, "panel order");
    dw_param_text(P_OSC1_OCT, 0, t);
    CHECK(!strcmp(t, "16'"), "octave text %s", t);
    dw_param_text(P_OSC1_WAVE, 0, t);
    CHECK(!strcmp(t, "1"), "waves count from 1: %s", t);
}

static void test_math(void)
{
    float x, worst[6] = {0, 0, 0, 0, 0, 0};
    for (x = -60.0f; x <= 60.0f; x += 0.0137f) {
        float e = fabsf(dw_exp2f(x) / exp2f(x) - 1.0f);
        worst[0] = e > worst[0] ? e : worst[0];
    }
    for (x = 1e-6f; x < 1e6f; x *= 1.0123f) {
        float e = fabsf(dw_log2f(x) - log2f(x));
        worst[1] = e > worst[1] ? e : worst[1];
    }
    for (x = -50.0f; x <= 50.0f; x += 0.0071f) {
        float e = fabsf(dw_sinf(x) - sinf(x)), c = fabsf(dw_cosf(x) - cosf(x));
        worst[2] = e > worst[2] ? e : worst[2];
        worst[3] = c > worst[3] ? c : worst[3];
    }
    for (x = 0.0001f; x <= 1.45f; x += 0.0003f) {
        float e = fabsf(dw_tanf(x) / tanf(x) - 1.0f);
        worst[4] = e > worst[4] ? e : worst[4];
    }
    for (x = 1e-6f; x < 1e6f; x *= 1.0123f) {
        float e = fabsf(dw_sqrtf(x) / sqrtf(x) - 1.0f);
        worst[5] = e > worst[5] ? e : worst[5];
    }
    CHECK(worst[0] < 1e-6f, "dw_exp2f rel %g", worst[0]);
    CHECK(worst[1] < 4e-6f, "dw_log2f abs %g (a float ulp at 20 is 2e-6)", worst[1]);
    CHECK(worst[2] < 1e-5f && worst[3] < 1e-5f, "dw_sinf %g, dw_cosf %g", worst[2], worst[3]);
    CHECK(worst[4] < 1e-5f, "dw_tanf rel %g", worst[4]);
    CHECK(worst[5] < 1e-6f, "dw_sqrtf rel %g", worst[5]);
}

int main(void)
{
    test_math();
    rom = DW_OWN_ROM;
    test_eg_matches_python();
    test_cv_laws();
    test_pitch();
    test_vcf();
    test_synth_pitch_and_level();
    test_voice_assign();
    test_no_click_on_steal();
    test_split();
    test_stereo();
    test_glide_autobend_unison();
    test_hold();
    test_midi_map();
    test_poly_rotation();
    test_delay_attenuator();
    test_params();
    printf("test_engine: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
