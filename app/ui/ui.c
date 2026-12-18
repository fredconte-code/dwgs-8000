/* Copyright (c) 2026 Conte Audio Lab */
/* The screens (ui-reference.md): near-black panels, one accent blue, red seven-segment readouts for
 * PROGRAM / PARAMETER / VALUE, cyan for the VCF envelope and orange for the VCA's.
 *
 * MAIN    the readouts, the parameter's name and value, and a live view for its group: the DWGS wave, the VCF's
 *         response, the two envelopes, the MG, the delay's taps
 * GRID    every parameter by its panel number, as the DW-8000's printed parameter chart
 * ENV     both envelopes large, with their seven settings
 * GLOBAL  master tune, MIDI channel, velocity curve, key assign, hold, stereo, restore bank, Ableton Link, the presets' extras
 * ARP     the arpeggiator: mode, range, tempo (or MIDI clock's), division, gate, latch
 * SEQ     the Euclidean sequencer: four tracks as rows of steps with the playhead, and the clock row
 *
 * ui_prepare computes the curves once a frame; ui_draw then draws any band of rows. */
#include "ui.h"

#include "dw_libc.h"

#include "dw_math.h"
#include "gfx.h"

#define C_BG RGB(7, 8, 11)
#define C_PANEL RGB(18, 21, 27)
#define C_PANEL2 RGB(26, 30, 38)
#define C_LINE RGB(46, 52, 64)
#define C_GRID RGB(30, 35, 44)
#define C_BLUE RGB(52, 148, 255)
#define C_BLUE_DIM RGB(24, 64, 112)
#define C_RED RGB(255, 46, 34)
#define C_RED_OFF RGB(48, 12, 10)
#define C_ORANGE RGB(255, 146, 36)
#define C_CYAN RGB(48, 220, 255)
#define C_TEXT RGB(222, 226, 234)
#define C_GREY RGB(132, 138, 152)
#define C_DIM RGB(72, 78, 92)
#define C_BLACK RGB(0, 0, 0)

#define VIEW_X 4
#define VIEW_Y 104
#define VIEW_W 232
#define VIEW_H 102
#define PLOT_X 10
#define PLOT_W 220

/* ------------------------------------------------------------------ frame state --- */
static struct {
    uint8_t eg[2][PLOT_W];       /* VCF, VCA envelope shapes (0..255) */
    int eg_mark[2][5];           /* stage boundaries in pixels */
    int8_t resp[PLOT_W];         /* VCF response, dB (clipped -60..+20) */
    float fc;
    int fc_x;
    int16_t wave[PLOT_W];        /* the DWGS scope, -127..127 */
    int view;
    char title[32], info[32];
} fr;

enum { VIEW_WAVE, VIEW_FILTER, VIEW_EG, VIEW_MG, VIEW_DELAY, VIEW_BEND, VIEW_TEXT };

static const char *const GROUP_SHORT[8] = {"OSC 1", "OSC 2", "VCF", "VCF EG", "VCA EG", "MG", "DELAY", "AFTER"};

static void int_text(int v, char *o)
{
    char t[12];
    int n = 0, neg = v < 0;
    if (neg)
        v = -v;
    do
        t[n++] = (char)('0' + v % 10);
    while ((v /= 10) && n < 11);
    if (neg)
        *o++ = '-';
    while (n)
        *o++ = t[--n];
    *o = 0;
}

static void cat(char *d, const char *s)
{
    while (*d)
        d++;
    while ((*d++ = *s++) != 0)
        ;
}

static void cat_int(char *d, int v)
{
    char t[12];
    int_text(v, t);
    cat(d, t);
}

static void fixed_text(float v, int decimals, char *o)   /* v >= 0 with 1 or 2 decimals */
{
    int scale = decimals == 2 ? 100 : 10, i = (int)(v * (float)scale + 0.5f);
    char t[8];
    int_text(i / scale, o);
    cat(o, ".");
    t[0] = (char)('0' + (decimals == 2 ? i / 10 % 10 : i % 10));
    t[1] = decimals == 2 ? (char)('0' + i % 10) : 0;
    t[2] = 0;
    cat(o, t);
}

/* ------------------------------------------------------------------ curves --- */
#define EG_SIM 1600

/* the curve between ticks: seq[from + i] is the output after tick i + 1, `start` the level before the first */
static uint8_t eg_at(const uint8_t *seq, int from, int count, float pos, int start)
{
    int i = (int)pos;
    float f = pos - (float)i, a, b;
    a = i == 0 ? (float)start : (float)seq[from + i - 1 < count ? from + i - 1 : count - 1];
    b = (float)seq[from + i < count ? from + i : count - 1];
    return (uint8_t)(a + (b - a) * f + 0.5f);
}

static void eg_curve(const dw_rom_t *rom, const uint8_t *st, uint8_t *out, int *mark)
{
    static uint8_t sim[2][EG_SIM];
    dw_eg_coef_t c;
    dw_eg_t e;
    int t, n[5] = {0, 0, 0, 0, 0}, len[2] = {0, 0}, stage_end[3] = {0, 0, 0}, x, i, sustain;
    float w[5], total = 0.0f, acc = 0.0f;
    int edge[6];
    dw_eg_coef(&c, rom, st);
    dw_eg_init(&e);
    dw_eg_note_on(&e);
    for (t = 0; t < EG_SIM; t++) {             /* key held: attack, decay, slope until the sustain */
        int stage = e.stage;
        sim[0][t] = (uint8_t)dw_eg_tick(&e, &c);
        if (stage == EG_ATTACK && e.stage != EG_ATTACK)
            stage_end[0] = t + 1;
        if (stage == EG_DECAY && e.stage != EG_DECAY)
            stage_end[1] = t + 1;
        if (e.stage == EG_SUSTAIN) {
            stage_end[2] = t + 1;
            break;
        }
    }
    len[0] = t < EG_SIM ? t + 1 : EG_SIM;
    if (!stage_end[0])
        stage_end[0] = len[0];
    if (!stage_end[1])
        stage_end[1] = len[0];
    if (!stage_end[2])
        stage_end[2] = len[0];
    sustain = sim[0][len[0] - 1];
    dw_eg_note_off(&e);
    for (t = 0; t < EG_SIM; t++) {
        sim[1][t] = (uint8_t)dw_eg_tick(&e, &c);
        if (sim[1][t] == 0 || e.stage == EG_IDLE)
            break;
    }
    len[1] = t < EG_SIM ? t + 1 : EG_SIM;
    n[0] = stage_end[0];
    n[1] = stage_end[1] - stage_end[0];
    n[2] = stage_end[2] - stage_end[1];
    n[4] = len[1];
    for (i = 0; i < 5; i++) {                  /* each stage's width grows as the root of its time: readable */
        w[i] = i == 3 ? 0.0f : dw_sqrtf((float)n[i]) + 2.0f;
        total += w[i];
    }
    w[3] = total * 0.22f;
    total += w[3];
    edge[0] = 0;
    for (i = 0; i < 5; i++) {
        acc += w[i];
        edge[i + 1] = (int)(acc / total * PLOT_W + 0.5f);
        mark[i] = edge[i + 1];
    }
    for (x = 0; x < PLOT_W; x++) {
        int s = 0, span, from, count;
        const uint8_t *seq;
        float pos;
        while (s < 4 && x >= edge[s + 1])
            s++;
        if (s == 3) {
            out[x] = (uint8_t)sustain;
            continue;
        }
        span = edge[s + 1] - edge[s] > 0 ? edge[s + 1] - edge[s] : 1;
        pos = (float)(x - edge[s]) * (float)n[s] / (float)span;   /* ticks into the stage */
        seq = s == 4 ? sim[1] : sim[0];
        from = s == 4 ? 0 : s == 0 ? 0 : stage_end[s - 1];
        count = s == 4 ? len[1] : len[0];
        out[x] = eg_at(seq, from, count, pos, s == 0 ? 0 : s == 4 ? sustain : seq[from > 0 ? from - 1 : 0]);
    }
}

static void filter_curve(const dw_app_t *a)
{
    const uint8_t *p = (a->comparing ? &a->stored : &a->edit)->p;
    int sum = 4 * (p[P_CUTOFF] + 1) + dw_keyboard_term(p[P_KBD], 60), x;
    float k = dw_resonance_k(p[P_RESO]);
    sum = sum < 0 ? 0 : sum > 255 ? 255 : sum;
    fr.fc = dw_cutoff_hz((float)sum);
    fr.fc_x = (int)(dw_logf(fr.fc / 20.0f) / dw_logf(1000.0f) * (PLOT_W - 1));
    for (x = 0; x < PLOT_W; x++) {
        float f = 20.0f * dw_powf(1000.0f, (float)x / (PLOT_W - 1)), w = f / fr.fc;
        /* |(1 + jw)^4 + k|: (1 + jw)^2 = (1 - w^2) + 2jw */
        float re2 = 1.0f - w * w, im2 = 2.0f * w;
        float re4 = re2 * re2 - im2 * im2 + k, im4 = 2.0f * re2 * im2;
        float db = -10.0f * dw_log10f(re4 * re4 + im4 * im4 + 1e-12f);
        fr.resp[x] = (int8_t)(db > 20.0f ? 20 : db < -60.0f ? -60 : (int)db);
    }
}

static void wave_curve(const dw_app_t *a, int osc)
{
    const uint8_t *p = (a->comparing ? &a->stored : &a->edit)->p;
    const uint8_t *tbl = a->synth->rom->waves + (p[osc ? P_OSC2_WAVE : P_OSC1_WAVE] & 15) * 8192;   /* table 0 */
    int x;
    for (x = 0; x < PLOT_W; x++)
        fr.wave[x] = (int16_t)(tbl[(x * 2 * 2048 / PLOT_W) & 2047] - 127);
}

static int view_for(int param)
{
    if (param <= P_NOISE)
        return VIEW_WAVE;
    if (param >= P_CUTOFF && param <= P_EG_INT)
        return param == P_EG_INT || param == P_EG_POL ? VIEW_EG : VIEW_FILTER;
    if (param >= P_F_ATTACK && param <= P_A_VEL)
        return VIEW_EG;
    if (param >= P_MG_WAVE && param <= P_MG_VCF)
        return VIEW_MG;
    if (param == P_BEND_OSC || param == P_BEND_VCF)
        return VIEW_BEND;
    if (param >= P_DL_TIME && param <= P_DL_LEVEL)
        return VIEW_DELAY;
    return VIEW_TEXT;
}

static float mg_hz(const dw_rom_t *rom, const uint8_t *p)
{
    const float tick = 30.0f * 464.0f / 2.0e6f;
    if (p[P_MG_WAVE] == 3) {
        int c = rom->mg_square[p[P_MG_FREQ]];
        return 1.0f / (2.0f * (float)(c ? c : 0x200) * tick);
    } else {
        int f = rom->mg_rate[p[P_MG_FREQ]];
        return (float)(f ? f : 256) / (1024.0f * tick);
    }
}

static float delay_ms(const uint8_t *p)        /* as dw_synth.c's delay_tick, with no modulation */
{
    int base = (int)((uint8_t)~(uint8_t)(p[P_DL_FACTOR] << 3) - 0x87) & 0xFF;
    return 512.0f * dw_exp2f((float)p[P_DL_TIME] - 7.0f - (float)base / 120.0f);
}

void ui_prepare(const dw_app_t *a)
{
    const dw_rom_t *rom = a->synth->rom;
    const uint8_t *p = (a->comparing ? &a->stored : &a->edit)->p;
    int param = a->param;
    char t[16];
    eg_curve(rom, &p[P_F_ATTACK], fr.eg[0], fr.eg_mark[0]);
    eg_curve(rom, &p[P_A_ATTACK], fr.eg[1], fr.eg_mark[1]);
    fr.view = view_for(param);
    fr.title[0] = fr.info[0] = 0;
    switch (fr.view) {
    case VIEW_WAVE: {
        int osc = param >= P_OSC2_OCT;
        wave_curve(a, osc);
        cat(fr.title, "DWGS WAVEFORM ");
        int_text(p[osc ? P_OSC2_WAVE : P_OSC1_WAVE] + 1, t);
        cat(fr.title, t);
        cat(fr.info, osc ? "OSC 2" : "OSC 1");
        break;
    }
    case VIEW_FILTER:
        filter_curve(a);
        cat(fr.title, "VCF RESPONSE AT C4");
        int_text((int)(fr.fc + 0.5f), fr.info);
        cat(fr.info, " HZ");
        break;
    case VIEW_EG:
        cat(fr.title, "ENVELOPES");
        break;
    case VIEW_MG:
        cat(fr.title, "MG ");
        dw_param_text(P_MG_WAVE, p[P_MG_WAVE], t);
        cat(fr.title, t);
        fixed_text(mg_hz(rom, p), 2, fr.info);
        cat(fr.info, " HZ");
        break;
    case VIEW_DELAY:
        cat(fr.title, "DIGITAL DELAY");
        int_text((int)(delay_ms(p) + 0.5f), fr.info);
        cat(fr.info, " MS");
        break;
    case VIEW_BEND:
        cat(fr.title, "PITCH BEND");
        break;
    default:
        cat(fr.title, DW_PARAM[param].group);
        break;
    }
}

/* ------------------------------------------------------------------ pieces --- */
static void header(const dw_app_t *a, const char *title)
{
    int i;
    char t[8];
    gfx_rect(0, 0, GFX_W, 16, C_PANEL);
    gfx_text(6, 5, "DWGS-8000", C_BLUE, 1);
    gfx_text(12 + gfx_text_w("DWGS-8000", 1), 5, title, C_GREY, 1);
    for (i = 0; i < DW_VOICES; i++) {           /* the voices, lit by their VCA */
        const dw_voice_t *v = &a->synth->v[i];
        int lvl = (int)(v->amp * 255.0f * 1.6f);
        uint16_t c = lvl > 8 ? gfx_mix(C_BLUE_DIM, v->gate ? C_ORANGE : C_BLUE, lvl > 255 ? 255 : lvl) : C_GRID;
        gfx_rect(186 + i * 6, 6, 4, 5, c);
    }
    t[0] = (char)('A' + a->bank_sel);
    t[1] = 0;
    gfx_text(176, 5, t, a->bank_sel ? C_ORANGE : C_BLUE, 1);
}

static void readout(int x, int w, const char *label, const int *glyphs, int n, int lit)
{
    int dw = 15, dh = 26, gap = 6, i, x0;
    gfx_rect(x, 18, w, 56, C_PANEL2);
    gfx_frame(x, 18, w, 56, C_LINE);
    gfx_text_center(x + w / 2, 22, label, C_GREY, 1);
    x0 = x + (w - (n * dw + (n - 1) * gap)) / 2;
    for (i = 0; i < n; i++)
        gfx_seg7(x0 + i * (dw + gap), 36, dw, dh, glyphs[i], lit ? C_RED : C_RED_OFF, C_RED_OFF);
}

static void readouts(const dw_app_t *a)
{
    int g[3], n = dw_program_number(a->prog), panel = DW_PARAM[a->param].panel, v = dw_app_value(a, a->param);
    static const int BANK_GLYPH[DW_BANKS] = {0x77, 0x7C, 0x39, 0x5E, 0x79, 0x71, 0x3D, 0x76};   /* A b C d E F G H */
    g[0] = BANK_GLYPH[a->bank_sel % DW_BANKS];
    g[1] = n / 10;
    g[2] = n % 10;
    readout(4, 74, "PROGRAM", g, 3, 1);
    g[0] = panel / 10;
    g[1] = panel % 10;
    readout(83, 74, "PARAMETER", g, 2, 1);
    if (v >= 100) {
        g[0] = v / 100;
        g[1] = v / 10 % 10;
        g[2] = v % 10;
        readout(162, 74, "VALUE", g, 3, 1);
    } else {
        g[0] = v >= 10 ? v / 10 : ' ';
        g[1] = v % 10;
        readout(162, 74, "VALUE", g, 2, 1);
    }
}

static void name_line(const dw_app_t *a)
{
    char t[24];
    const dw_param_info_t *pi = &DW_PARAM[a->param];
    if (!gfx_band_hits(76, 26))
        return;
    if (a->msg_until) {
        gfx_text(6, 78, a->msg[1], C_BLUE, 1);
        gfx_text(6, 88, a->msg[0], C_TEXT, 2);
        return;
    }
    if (a->prog_shown_until) {
        int n = dw_program_number(a->prog);
        dw_strcpy(t, "PROGRAM  ", sizeof t);
        t[8] = (char)('A' + a->bank_sel);
        t[9] = (char)('0' + n / 10);
        t[10] = (char)('0' + n % 10);
        t[11] = 0;
        gfx_text(6, 78, t, C_BLUE, 1);
        gfx_text(6, 88, (a->comparing ? &a->stored : &a->edit)->name, C_TEXT, 2);
        return;
    }
    gfx_text(6, 78, pi->group, C_BLUE, 1);
    gfx_text(6, 88, pi->name, C_TEXT, 2);
    dw_param_text(a->param, dw_app_value(a, a->param), t);
    gfx_text_right(234, 88, t, C_ORANGE, 2);
}

static void chip(int x, int w, const char *s, int lit, uint16_t col)
{
    if (lit) {
        gfx_rect(x, 214, w, 20, col);
        gfx_text_center(x + w / 2, 221, s, C_BLACK, 1);
    } else {
        gfx_frame(x, 214, w, 20, C_LINE);
        gfx_text_center(x + w / 2, 221, s, C_DIM, 1);
    }
}

static void bottom_row(const dw_app_t *a)
{
    char t[12];
    if (!gfx_band_hits(212, 24))
        return;
    t[0] = 'B';
    t[1] = 'A';
    t[2] = 'N';
    t[3] = 'K';
    t[4] = ' ';
    t[5] = (char)('A' + a->bank_sel);
    t[6] = 0;
    chip(4, 44, t, 1, a->bank_sel ? C_ORANGE : C_BLUE);
    dw_param_text(P_ASSIGN, a->edit.p[P_ASSIGN], t);
    chip(51, 56, t, a->edit.p[P_ASSIGN] != 0, C_BLUE);
    chip(110, 36, "HOLD", a->hold, C_BLUE);
    if (a->write_armed)
        chip(149, 50, "WRITE?", (a->now / 200u) & 1u, C_RED);
    else if (a->comparing)
        chip(149, 50, "COMPARE", 1, C_ORANGE);
    else
        chip(149, 50, "EDIT", a->edited, C_RED);
    t[0] = 'O';
    t[1] = 'C';
    t[2] = 'T';
    t[3] = ' ';
    t[4] = a->set.octave < 0 ? '-' : '+';
    t[5] = (char)('0' + (a->set.octave < 0 ? -a->set.octave : a->set.octave));
    t[6] = 0;
    chip(202, 34, t + 4, a->set.octave != 0, C_BLUE);
}

/* ------------------------------------------------------------------ views --- */
static void plot_eg(int y0, int h, int which, uint16_t col, int bright)
{
    int x, prev = -1, i;
    uint16_t c = bright ? col : gfx_mix(C_PANEL, col, 90);
    for (i = 0; i < 4 && bright; i++)
        gfx_rect(PLOT_X + fr.eg_mark[which][i], y0, 1, h, C_GRID);
    for (x = 0; x < PLOT_W && bright; x++) {     /* the fill first: the line goes over it */
        int y = y0 + h - 1 - fr.eg[which][x] * (h - 1) / 255;
        gfx_rect(PLOT_X + x, y + 1, 1, y0 + h - 1 - y, gfx_mix(C_PANEL, col, 40));
    }
    for (x = 0; x < PLOT_W; x++) {
        int y = y0 + h - 1 - fr.eg[which][x] * (h - 1) / 255;
        if (prev >= 0)
            gfx_line(PLOT_X + x - 1, prev, PLOT_X + x, y, c);
        prev = y;
    }
}

static int newest_voice(const dw_app_t *a)
{
    int i, best = -1;
    uint32_t age = 0;
    for (i = 0; i < DW_VOICES; i++)
        if (a->synth->v[i].vca_eg.stage != EG_IDLE && a->synth->v[i].age >= age) {
            age = a->synth->v[i].age;
            best = i;
        }
    return best;
}

static void live_meter(const dw_app_t *a, int x, int y0, int h)
{
    int v = newest_voice(a);
    int fo = v >= 0 ? a->synth->v[v].vcf_out : 0, ao = v >= 0 ? a->synth->v[v].vca_out : 0;
    gfx_rect(x, y0, 3, h, C_GRID);
    gfx_rect(x + 4, y0, 3, h, C_GRID);
    gfx_rect(x, y0 + h - fo * h / 255, 3, fo * h / 255, C_CYAN);
    gfx_rect(x + 4, y0 + h - ao * h / 255, 3, ao * h / 255, C_ORANGE);
}

static void view(const dw_app_t *a)
{
    const uint8_t *p = (a->comparing ? &a->stored : &a->edit)->p;
    int x, top = VIEW_Y + 14, h = VIEW_H - 20, mid = top + h / 2, i;
    char t[24];
    if (!gfx_band_hits(VIEW_Y, VIEW_H))
        return;
    gfx_rect(VIEW_X, VIEW_Y, VIEW_W, VIEW_H, C_PANEL);
    gfx_frame(VIEW_X, VIEW_Y, VIEW_W, VIEW_H, C_LINE);
    gfx_text(VIEW_X + 6, VIEW_Y + 4, fr.title, C_BLUE, 1);
    gfx_text_right(VIEW_X + VIEW_W - 6, VIEW_Y + 4, fr.info, C_TEXT, 1);
    switch (fr.view) {
    case VIEW_WAVE:
        for (i = 1; i < 4; i++)
            gfx_rect(PLOT_X, top + i * h / 4, PLOT_W, 1, C_GRID);
        gfx_rect(PLOT_X + PLOT_W / 2, top, 1, h, C_GRID);
        for (x = 1; x < PLOT_W; x++)
            gfx_line(PLOT_X + x - 1, mid - fr.wave[x - 1] * (h / 2 - 2) / 127, PLOT_X + x,
                     mid - fr.wave[x] * (h / 2 - 2) / 127, C_BLUE);
        break;
    case VIEW_FILTER: {
        int zero = top + h * 20 / 80;                   /* +20 dB at the top, -60 at the bottom */
        for (i = 0; i < 4; i++) {                       /* 20, 200, 2k, 20k */
            gfx_rect(PLOT_X + i * (PLOT_W - 1) / 3, top, 1, h, C_GRID);
        }
        gfx_rect(PLOT_X, zero, PLOT_W, 1, C_LINE);
        for (x = 0; x < PLOT_W; x++) {
            int y1 = top + (20 - fr.resp[x]) * h / 80;
            gfx_rect(PLOT_X + x, y1, 1, top + h - y1, gfx_mix(C_PANEL, C_BLUE, 50));
        }
        for (x = 1; x < PLOT_W; x++)
            gfx_line(PLOT_X + x - 1, top + (20 - fr.resp[x - 1]) * h / 80, PLOT_X + x, top + (20 - fr.resp[x]) * h / 80,
                     C_BLUE);
        if (fr.fc_x >= 0 && fr.fc_x < PLOT_W)
            gfx_rect(PLOT_X + fr.fc_x, top, 1, h, C_ORANGE);
        gfx_text(PLOT_X + 2, top + h - 9, "20", C_DIM, 1);
        gfx_text(PLOT_X + (PLOT_W - 1) / 3 + 2, top + h - 9, "200", C_DIM, 1);
        gfx_text(PLOT_X + 2 * (PLOT_W - 1) / 3 + 2, top + h - 9, "2K", C_DIM, 1);
        break;
    }
    case VIEW_EG: {
        int vca = a->param >= P_A_ATTACK && a->param <= P_A_VEL;
        plot_eg(top + 2, h - 4, vca ? 0 : 1, vca ? C_CYAN : C_ORANGE, 0);
        plot_eg(top + 2, h - 4, vca ? 1 : 0, vca ? C_ORANGE : C_CYAN, 1);
        gfx_text(VIEW_X + 100, VIEW_Y + 4, "VCF", C_CYAN, 1);
        gfx_text(VIEW_X + 124, VIEW_Y + 4, "VCA", C_ORANGE, 1);
        live_meter(a, VIEW_X + VIEW_W - 12, top + 2, h - 4);
        break;
    }
    case VIEW_MG: {
        int w = p[P_MG_WAVE];
        int mx = a->synth->mg_out;
        for (x = 0; x < PLOT_W - 14; x++) {
            int ph = (x * 2 * 256 / (PLOT_W - 14)) & 255, y;
            int v = w == 0 ? (ph < 128 ? 255 - 2 * ph : 2 * ph - 256) : w == 1 ? 255 - ph : w == 2 ? ph : ph < 128 ? 255 : 0;
            y = top + h - 4 - v * (h - 8) / 255;
            gfx_rect(PLOT_X + x, y, 1, 2, C_BLUE);
        }
        gfx_rect(VIEW_X + VIEW_W - 12, top + 2, 6, h - 4, C_GRID);
        gfx_rect(VIEW_X + VIEW_W - 12, top + 2 + (255 - mx) * (h - 8) / 255, 6, 4, C_ORANGE);
        break;
    }
    case VIEW_DELAY: {
        float ms = delay_ms(p), lvl = dw_delay_gain(a->synth->rom, p[P_DL_LEVEL]);
        float fb = DW_DELAY_FB_MAX * dw_delay_gain(a->synth->rom, p[P_DL_FEEDBACK]);
        float span = 2000.0f;
        gfx_rect(PLOT_X, top + h - 2, PLOT_W, 1, C_LINE);
        gfx_rect(PLOT_X, top + 4, 3, h - 6, C_TEXT);           /* the dry note */
        for (i = 1; i < 64; i++) {
            int xx = (int)((float)i * ms / span * PLOT_W), hh = (int)(lvl * (float)(h - 6));
            float g = 1.0f;
            int k;
            if (xx >= PLOT_W - 2)
                break;
            for (k = 1; k < i; k++)
                g *= fb;
            hh = (int)((float)hh * g);
            if (hh < 1)
                break;
            gfx_rect(PLOT_X + xx, top + h - 2 - hh, 3, hh, C_BLUE);
        }
        gfx_text(PLOT_X, top + h + 2, "0", C_DIM, 1);
        gfx_text_right(PLOT_X + PLOT_W, top + h + 2, "2 S", C_DIM, 1);
        break;
    }
    case VIEW_BEND: {
        int range = p[P_BEND_OSC], b = (a->synth->bend + 8192) * (PLOT_W - 20) / 16384;
        int_text(range, t);
        cat(t, range == 1 ? " SEMITONE" : " SEMITONES");
        gfx_text_center(GFX_W / 2, mid - 20, t, C_TEXT, 2);
        gfx_text_center(GFX_W / 2, mid + 2, p[P_BEND_VCF] ? "BENDS THE VCF TOO" : "VCF NOT BENT", C_GREY, 1);
        gfx_rect(PLOT_X + 10, mid + 24, PLOT_W - 20, 4, C_GRID);
        gfx_rect(PLOT_X + 10 + b - 2, mid + 20, 5, 12, C_ORANGE);
        break;
    }
    default: {
        int y = top + 8;
        for (i = 0; i < DW_NPARAM; i++) {
            if (!dw_streq(DW_PARAM[i].group, DW_PARAM[a->param].group) || !DW_PARAM[i].panel)
                continue;
            int_text(DW_PARAM[i].panel, t);
            gfx_text(PLOT_X + 4, y, t, i == a->param ? C_BLUE : C_DIM, 1);
            gfx_text(PLOT_X + 24, y, DW_PARAM[i].name, i == a->param ? C_TEXT : C_GREY, 1);
            dw_param_text(i, p[i], t);
            gfx_text_right(PLOT_X + PLOT_W - 6, y, t, C_ORANGE, 1);
            y += 14;
        }
        break;
    }
    }
}

/* ------------------------------------------------------------------ pages --- */
static void page_main(const dw_app_t *a)
{
    header(a, (a->comparing ? &a->stored : &a->edit)->name);
    if (gfx_band_hits(18, 56))
        readouts(a);
    name_line(a);
    view(a);
    bottom_row(a);
}

static void page_grid(const dw_app_t *a)
{
    int row, col;
    char t[24];
    header(a, "PARAMETERS");
    for (row = 0; row < 8; row++) {
        int y = 20 + row * 23;
        if (!gfx_band_hits(y, 23))
            continue;
        gfx_text(3, y + 8, GROUP_SHORT[row], C_BLUE, 1);
        for (col = 0; col < 7; col++) {
            int x = 38 + col * 28, panel = (row + 1) * 10 + col + 1, i = dw_param_by_panel(panel);
            int sel = i == a->param && i >= 0;
            if (i < 0) {
                gfx_rect(x, y, 26, 21, C_BG);
                continue;
            }
            gfx_rect(x, y, 26, 21, sel ? C_BLUE : C_PANEL2);
            int_text(panel, t);
            gfx_text(x + 2, y + 2, t, sel ? C_BLACK : C_DIM, 1);
            dw_param_text(i, dw_app_value(a, i), t);
            if (gfx_text_w(t, 1) > 24) {
                int_text(dw_app_value(a, i), t);
            }
            gfx_text_right(x + 25, y + 12, t, sel ? C_BLACK : C_TEXT, 1);
        }
    }
    if (gfx_band_hits(206, 34)) {
        const dw_param_info_t *pi = &DW_PARAM[a->param];
        if (a->msg_until) {
            gfx_text(6, 206, a->msg[1], C_BLUE, 1);
            gfx_text(6, 218, a->msg[0], C_TEXT, 2);
        } else {
            int_text(pi->panel, t);
            cat(t, " ");
            cat(t, pi->group);
            gfx_text(6, 206, t, C_BLUE, 1);
            gfx_text(6, 218, pi->name, C_TEXT, 2);
            dw_param_text(a->param, dw_app_value(a, a->param), t);
            gfx_text_right(234, 218, t, C_ORANGE, 2);
        }
    }
}

static void env_panel(const dw_app_t *a, int y, int which)
{
    static const char *const ABBR[7] = {"A", "D", "BP", "SL", "S", "R", "VEL"};
    const uint8_t *p = (a->comparing ? &a->stored : &a->edit)->p;
    int first = which ? P_A_ATTACK : P_F_ATTACK, i;
    uint16_t col = which ? C_ORANGE : C_CYAN;
    char t[8];
    if (!gfx_band_hits(y, 98))
        return;
    gfx_rect(4, y, 232, 98, C_PANEL);
    gfx_frame(4, y, 232, 98, C_LINE);
    gfx_text(10, y + 4, which ? "VCA EG" : "VCF EG", col, 1);
    if (!which) {
        t[0] = p[P_EG_POL] ? '-' : '+';
        int_text(p[P_EG_INT], t + 1);
        gfx_text(56, y + 4, "INT", C_DIM, 1);
        gfx_text(76, y + 4, t, C_TEXT, 1);
    }
    plot_eg(y + 15, 54, which, col, 1);
    for (i = 0; i < 7; i++) {
        int x = 8 + i * 32, sel = a->param == first + i;
        gfx_rect(x, y + 74, 30, 20, sel ? col : C_PANEL2);
        gfx_text(x + 2, y + 76, ABBR[i], sel ? C_BLACK : C_DIM, 1);
        int_text(p[first + i], t);
        gfx_text_right(x + 28, y + 85, t, sel ? C_BLACK : C_TEXT, 1);
    }
}

static void page_env(const dw_app_t *a)
{
    header(a, "ENVELOPES");
    env_panel(a, 19, 0);
    env_panel(a, 119, 1);
    if (gfx_band_hits(219, 21)) {
        char t[24];
        if (a->msg_until) {
            gfx_text(6, 224, a->msg[0], C_TEXT, 1);
            gfx_text(120, 224, a->msg[1], C_BLUE, 1);
        } else {
            int_text(DW_PARAM[a->param].panel, t);
            cat(t, " ");
            cat(t, DW_PARAM[a->param].name);
            gfx_text(6, 224, t, C_TEXT, 1);
            dw_param_text(a->param, dw_app_value(a, a->param), t);
            gfx_text_right(234, 224, t, C_ORANGE, 1);
        }
    }
}

#define GLOBAL_Y 20                            /* GLOBAL's rows: nine of 18 px under the header, then the notes */
#define GLOBAL_ROW 18
#define GLOBAL_INFO_Y (GLOBAL_Y + NGLOBAL * GLOBAL_ROW)
typedef char global_rows_fit[(GLOBAL_INFO_Y <= 182) ? 1 : -1];

static void link_value(const dw_app_t *a, char *t)   /* GLOBAL's ABLETON LINK row */
{
    if (!a->set.link)
        dw_strcpy(t, "OFF", 24);
    else if (a->link_state == DW_LINK_NO_NET)
        dw_strcpy(t, "NO NETWORK", 24);
    else if (a->link_state == DW_LINK_SEARCHING)
        dw_strcpy(t, "SEARCHING", 24);
    else if (a->link_state == DW_LINK_CONNECTING)
        dw_strcpy(t, "CONNECTING", 24);
    else if (a->link_state == DW_LINK_FAILED)
        dw_strcpy(t, "FAILED", 24);
    else if (a->link_state == DW_LINK_FOLLOW) {
        int_text(a->link_peers, t);
        cat(t, a->link_peers == 1 ? " PEER" : " PEERS");
    } else
        dw_strcpy(t, "ON", 24);
}

static void link_info(const dw_app_t *a)       /* under GLOBAL's rows while ABLETON LINK is selected */
{
    char t[48];
    if (!a->set.link) {
        dw_strcpy(t, "ALGO UP: WI-FI AND LINK ON", sizeof t);
    } else if (a->link_state == DW_LINK_FOLLOW) {
        dw_strcpy(t, "TEMPO ", sizeof t);
        cat_int(t, a->link_bpm10 / 10);
        cat(t, ".");
        cat_int(t, a->link_bpm10 % 10);
        cat(t, " BPM, THE SESSION'S");
    } else if (a->link_state == DW_LINK_FAILED) {
        dw_strcpy(t, "WI-FI: ", sizeof t);
        cat(t, a->link_why);
    } else {
        dw_strcpy(t, a->link_state == DW_LINK_NO_NET       ? "NO NETWORK KEPT: JOIN ONE ON THE PAGE"
                     : a->link_state == DW_LINK_SEARCHING  ? "LOOKING FOR THE NETWORKS KEPT"
                     : a->link_state == DW_LINK_CONNECTING ? "JOINING THE NETWORK"
                                                           : "NO PEERS YET: TURN LINK ON IN LIVE",
                  sizeof t);
    }
    gfx_text(10, 184, t, a->link_state == DW_LINK_FAILED && a->set.link ? C_ORANGE : C_TEXT, 1);
    gfx_text(10, 194, "2.4 GHZ WPA2: THE PAGE'S LINK TAB", C_GREY, 1);
    gfx_text(10, 204, "ARP AND SEQ ON THE SESSION'S BEAT", C_GREY, 1);
}

static void page_global(const dw_app_t *a)
{
    static const char *const NAME[NGLOBAL] = {"MASTER TUNE", "MIDI CHANNEL", "VELOCITY CURVE", "KEY ASSIGN", "HOLD",
                                              "STEREO", "RESTORE BANK", "ABLETON LINK", "PRESET EXTRAS"};
    int i;
    char t[24];
    header(a, "GLOBAL");
    for (i = 0; i < NGLOBAL; i++) {
        int y = GLOBAL_Y + i * GLOBAL_ROW, sel = i == a->global_sel;
        if (!gfx_band_hits(y, GLOBAL_ROW - 2))
            continue;
        gfx_rect(4, y, 232, GLOBAL_ROW - 2, sel ? C_PANEL2 : C_PANEL);
        if (sel)
            gfx_rect(4, y, 3, GLOBAL_ROW - 2, C_BLUE);
        gfx_text(14, y + 5, NAME[i], sel ? C_TEXT : C_GREY, 1);
        switch (i) {
        case GLOBAL_TUNE:
            if (a->set.tune > 0) {
                t[0] = '+';
                int_text(a->set.tune, t + 1);
            } else {
                int_text(a->set.tune, t);
            }
            break;
        case GLOBAL_MIDI_CH:
            if (a->set.midi_ch)
                int_text(a->set.midi_ch, t);
            else
                dw_strcpy(t, "OMNI", sizeof t);
            break;
        case GLOBAL_VELOCITY:
            if (a->set.velocity > 0) {
                t[0] = '+';
                int_text(a->set.velocity, t + 1);
            } else {
                int_text(a->set.velocity, t);
            }
            break;
        case GLOBAL_ASSIGN:
            dw_param_text(P_ASSIGN, a->edit.p[P_ASSIGN], t);
            break;
        case GLOBAL_HOLD:
            dw_strcpy(t, a->hold ? "ON" : "OFF", sizeof t);
            break;
        case GLOBAL_STEREO:
            dw_strcpy(t, a->set.mono ? "OFF" : "ON", sizeof t);
            break;
        case GLOBAL_LINK:
            link_value(a, t);
            break;
        case GLOBAL_EXTRAS:
            dw_strcpy(t, a->set.ignore ? "OFF" : "ON", sizeof t);
            break;
        default:
            t[0] = (char)('A' + a->restore_bank);
            t[1] = 0;
            break;
        }
        gfx_text_right(228, y + 1, t, C_ORANGE, 2);
    }
    if (gfx_band_hits(GLOBAL_INFO_Y, 240 - GLOBAL_INFO_Y)) {
        if (a->global_sel == GLOBAL_LINK) {
            link_info(a);
        } else if (a->global_sel == GLOBAL_EXTRAS) {
            gfx_text(10, 184, a->set.ignore ? "PRESETS CHANGE THE SOUND ALONE" : "PRESETS BRING THEIR ARP, SEQ, CHORDS", C_TEXT, 1);
            gfx_text(10, 194, a->set.ignore ? "ARP, SEQ AND CHORDS STAY AS THEY ARE" : "AND TEMPO, WHEN SAVED WITH THEM", C_TEXT, 1);
        } else {
            gfx_text(10, 184, a->synth->rom->korg ? "ROM   DW-8000 OS + 4 WAVE ROMS" : "ROM   DWGS-8000 OWN WAVES",
                     C_GREY, 1);
            if (a->factory_banks) {
                dw_strcpy(t, "BANKS ", sizeof t);
                int_text(a->factory_banks, t + 6);
                cat(t, a->factory_banks == 1 ? " FACTORY BANK" : " FACTORY BANKS");
            } else {
                dw_strcpy(t, "BANKS A..H  OWN PRESETS", sizeof t);
            }
            gfx_text(10, 194, t, C_GREY, 1);
            if (!a->msg_until)
                gfx_text(10, 204, "TUNE  1 STEP = 3.1 CENTS", C_GREY, 1);
        }
        if (a->msg_until) {
            gfx_text(10, 208, a->msg[0], C_TEXT, 2);
            gfx_text(10, 226, a->msg[1], C_BLUE, 1);
        } else {
            gfx_text(10, 216, "SELECT: ITEM   ALGO: VALUE", C_DIM, 1);
            gfx_text(10, 228, "SAVE: STORE SETTINGS", C_DIM, 1);
        }
    }
}

static void arp_value(const dw_app_t *a, int field, char *t)
{
    static const char *const MODE[ARP_NMODE] = {"UP", "DOWN", "UP-DOWN", "ORDER", "RANDOM"};
    static const char *const DIV[ARP_NDIV] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
    const arp_cfg_t *c = &a->set.arp;
    switch (field) {
    case ARPF_MODE: dw_strcpy(t, MODE[c->mode], 24); break;
    case ARPF_RANGE:
        int_text(c->range, t);
        cat(t, c->range == 1 ? " OCTAVE" : " OCTAVES");
        break;
    case ARPF_TEMPO:
        if (a->link_state == DW_LINK_FOLLOW) {   /* (Link's clock, the session's tempo) */
            dw_strcpy(t, "LINK", 24);
        } else if (a->seq.ext) {               /* (the sequencer tracks MIDI clock, running or not) */
            dw_strcpy(t, "MIDI CLOCK", 24);
        } else {
            int_text(c->bpm, t);
            cat(t, " BPM");
        }
        break;
    case ARPF_DIV: dw_strcpy(t, DIV[c->div], 24); break;
    case ARPF_GATE:
        int_text(c->gate, t);
        cat(t, "%");
        break;
    default: dw_strcpy(t, c->latch ? "ON" : "OFF", 24); break;
    }
}

static void page_arp(const dw_app_t *a)
{
    static const char *const NAME[NARPF] = {"MODE", "RANGE", "TEMPO", "DIVISION", "GATE", "LATCH"};
    int i;
    char t[24];
    header(a, a->arp_on ? "ARP  ON" : "ARP  OFF");
    for (i = 0; i < NARPF; i++) {
        int y = 22 + i * 28, sel = i == a->arp_sel;
        if (!gfx_band_hits(y, 24))
            continue;
        gfx_rect(4, y, 232, 24, sel ? C_PANEL2 : C_PANEL);
        if (sel)
            gfx_rect(4, y, 3, 24, C_BLUE);
        gfx_text(14, y + 9, NAME[i], sel ? C_TEXT : C_GREY, 1);
        arp_value(a, i, t);
        gfx_text_right(228, y + 5, t, C_ORANGE, 2);
    }
    if (gfx_band_hits(194, 46)) {
        if (a->msg_until) {
            gfx_text(10, 206, a->msg[0], C_TEXT, 2);
            gfx_text(10, 224, a->msg[1], C_BLUE, 1);
        } else {
            gfx_text(10, 198, "SELECT: ITEM   ALGO: VALUE", C_DIM, 1);
            gfx_text(10, 212, "ARP AGAIN: OFF  SAVE: IN THE PRESET", C_DIM, 1);
            gfx_text(10, 226, "KEYS AND MIDI NOTES PLAY IT", C_DIM, 1);
        }
    }
}

static void page_chord(const dw_app_t *a)
{
    static const char *const NAME[NCHORDF] = {"KEY", "SCALE", "CHORD", "VOICING"};
    static const char *const KEY[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    const chord_cfg_t *c = &a->set.chord;
    int par = c->scale == CHORD_PAR_MAJOR || c->scale == CHORD_PAR_MINOR, i;
    header(a, a->chord_on ? "CHORDS  ON" : "CHORDS  OFF");
    for (i = 0; i < NCHORDF; i++) {
        int y = 22 + i * 36, sel = i == a->chord_sel;
        const char *v = i == CHORDF_KEY ? (par ? "ANY" : KEY[c->key % 12])
                        : i == CHORDF_SCALE ? CHORD_SCALE_NAME[c->scale % CHORD_NSCALE]
                        : i == CHORDF_TYPE  ? CHORD_TYPE_NAME[c->type % CHORD_NTYPE]
                                            : CHORD_VOICING_NAME[c->voicing % CHORD_NVOICING];
        if (!gfx_band_hits(y, 32))
            continue;
        gfx_rect(4, y, 232, 32, sel ? C_PANEL2 : C_PANEL);
        if (sel)
            gfx_rect(4, y, 3, 32, C_BLUE);
        gfx_text(14, y + 6, NAME[i], sel ? C_TEXT : C_GREY, 1);
        gfx_text(14, y + 19, i == CHORDF_KEY ? "K1" : i == CHORDF_SCALE ? "K2" : i == CHORDF_TYPE ? "K3" : "K4", C_DIM,
                 1);
        gfx_text_right(228, y + 9, v, C_ORANGE, 2);
    }
    if (gfx_band_hits(168, 72)) {
        if (a->msg_until) {
            gfx_text(10, 200, a->msg[0], C_TEXT, 2);
            gfx_text(10, 220, a->msg[1], C_BLUE, 1);
        } else {
            gfx_text(10, 172, "ONE KEY, A WHOLE CHORD OF THE SCALE", C_DIM, 1);
            gfx_text(10, 186, "HOLD REC + A KEY: THE KEY", C_DIM, 1);
            gfx_text(10, 200, "SELECT: ITEM   ALGO OR K1-K4: VALUE", C_DIM, 1);
            gfx_text(10, 214, "REC AGAIN: OFF  SAVE: IN THE PRESET", C_DIM, 1);
            gfx_text(10, 228, "WITH ARP ON IT PLAYS THE CHORDS", C_DIM, 1);
        }
    }
}

static void note_text(int n, char *t)       /* C4 = 60 */
{
    static const char *const NAME[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    dw_strcpy(t, NAME[n % 12], 4);
    cat_int(t, n / 12 - 1);
}

static void seq_track_row(const dw_app_t *a, int i, int y)
{
    static const char *const LABEL[SEQ_TRACKS] = {"A", "B", "C", "D"};
    const seq_track_t *k = &a->set.seq.t[i];
    int sel = i == a->seq_sel, s, w = 196 / k->steps, now = -1;
    char t[24];
    if (w > 12)
        w = 12;
    if (a->seq.running && a->seq.count)
        now = (int)((a->seq.count - 1u) % k->steps);
    gfx_rect(4, y, 232, 40, sel ? C_PANEL2 : C_PANEL);
    if (sel)
        gfx_rect(4, y, 3, 40, C_BLUE);
    gfx_text(13, y + 6, LABEL[i], sel ? C_BLUE : C_GREY, 2);
    int_text(k->steps, t);
    cat(t, " / ");
    cat_int(t, k->pulses);
    cat(t, "   ROT ");
    cat_int(t, k->rotate);
    gfx_text(36, y + 6, t, sel ? C_TEXT : C_GREY, 1);
    note_text(k->note, t);
    gfx_text_right(228, y + 6, t, k->pulses ? C_ORANGE : C_DIM, 1);
    for (s = 0; s < k->steps; s++) {
        int x = 36 + s * w, hit = seq_hit(k, s);
        uint16_t c = hit ? (s == now ? C_TEXT : C_ORANGE) : (s == now ? C_BLUE : C_GRID);
        gfx_rect(x, y + 22, w - 1, 12, c);
        if (!hit && s != now)
            gfx_rect(x + 1, y + 23, w - 3, 10, sel ? C_PANEL2 : C_PANEL);
    }
}

static void page_seq(const dw_app_t *a)
{
    static const char *const DIV[ARP_NDIV] = {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"};
    int i, sel = a->seq_sel == SEQ_TRACKS;
    char t[40], key[8];
    header(a, a->seq_on ? "SEQ  PLAY" : "SEQ  STOP");
    for (i = 0; i < SEQ_TRACKS; i++)
        if (gfx_band_hits(20 + i * 44, 40))
            seq_track_row(a, i, 20 + i * 44);
    if (gfx_band_hits(196, 20)) {
        gfx_rect(4, 196, 232, 20, sel ? C_PANEL2 : C_PANEL);
        if (sel)
            gfx_rect(4, 196, 3, 20, C_BLUE);
        if (a->link_state == DW_LINK_FOLLOW) {
            dw_strcpy(t, "LINK", sizeof t);
        } else if (a->seq.ext) {
            dw_strcpy(t, "MIDI CLK", sizeof t);
        } else {
            int_text(a->set.arp.bpm, t);
            cat(t, " BPM");
        }
        cat(t, "  ");
        cat(t, DIV[a->set.seq.div]);
        cat(t, "  ");
        cat_int(t, a->set.seq.gate);
        cat(t, "%  KEY ");
        note_text(a->seq.key + 12, key);           /* the name only: "C0" without its "0" */
        key[dw_streq(key + 1, "0") ? 1 : 2] = 0;
        cat(t, key);
        if (a->seq.octave) {
            cat(t, a->seq.octave > 0 ? " OCT+" : " OCT");
            cat_int(t, a->seq.octave);
        }
        gfx_text(14, 203, t, sel ? C_TEXT : C_GREY, 1);
    }
    if (gfx_band_hits(220, 20)) {
        if (a->msg_until) {
            dw_strcpy(t, a->msg[0], sizeof t);
            cat(t, " ");
            cat(t, a->msg[1]);
            gfx_text(10, 226, t, C_BLUE, 1);
        } else {
            gfx_text(10, 226, sel ? "K1 TEMPO  K2 DIVISION  K3 GATE" : "K1 STEPS K2 PULSES K3 ROT K4 NOTE", C_DIM,
                     1);
        }
    }
}

void ui_draw(const dw_app_t *a, uint16_t *px, int y0, int h)
{
    int i;
    gfx_band(px, y0, h);
    for (i = 0; i < GFX_W * h; i++)
        px[i] = C_BG;
    switch (a->page) {
    case PAGE_GRID: page_grid(a); break;
    case PAGE_ENV: page_env(a); break;
    case PAGE_GLOBAL: page_global(a); break;
    case PAGE_ARP: page_arp(a); break;
    case PAGE_CHORD: page_chord(a); break;
    case PAGE_SEQ: page_seq(a); break;
    default: page_main(a); break;
    }
}
