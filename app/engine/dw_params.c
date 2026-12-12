/* Copyright (c) 2026 Conte Audio Lab */
/* The program's parameters: names, ranges, the panel's numbers (ui-reference.md) and how the screen
 * shows each value. */
#include "dw_engine.h"

const dw_param_info_t DW_PARAM[DW_NPARAM] = {
    {"OCTAVE", "OSC 1", 2, 11},     {"WAVEFORM", "OSC 1", 15, 12},  {"LEVEL", "OSC 1", 31, 13},
    {"AB SELECT", "OSC 1", 3, 14},  {"AB MODE", "OSC 1", 1, 15},    {"AB TIME", "OSC 1", 31, 16},
    {"AB INTENS", "OSC 1", 31, 17}, {"OCTAVE", "OSC 2", 2, 21},     {"WAVEFORM", "OSC 2", 15, 22},
    {"LEVEL", "OSC 2", 31, 23},     {"INTERVAL", "OSC 2", 4, 24},   {"DETUNE", "OSC 2", 6, 25},
    {"NOISE", "OSC 2", 31, 26},     {"ASSIGN", "KEY", 3, 0},        {"PARAM MEM", "KEY", 255, 0},
    {"CUTOFF", "VCF", 63, 31},      {"RESONANCE", "VCF", 31, 32},   {"KBD TRACK", "VCF", 3, 33},
    {"EG POLAR", "VCF", 1, 34},     {"EG INTENS", "VCF", 31, 35},   {"ATTACK", "VCF EG", 31, 41},
    {"DECAY", "VCF EG", 31, 42},    {"BREAK PT", "VCF EG", 31, 43}, {"SLOPE", "VCF EG", 31, 44},
    {"SUSTAIN", "VCF EG", 31, 45},  {"RELEASE", "VCF EG", 31, 46},  {"VELOCITY", "VCF EG", 7, 47},
    {"ATTACK", "VCA EG", 31, 51},   {"DECAY", "VCA EG", 31, 52},    {"BREAK PT", "VCA EG", 31, 53},
    {"SLOPE", "VCA EG", 31, 54},    {"SUSTAIN", "VCA EG", 31, 55},  {"RELEASE", "VCA EG", 31, 56},
    {"VELOCITY", "VCA EG", 7, 57},  {"WAVEFORM", "MG", 3, 61},      {"FREQUENCY", "MG", 31, 62},
    {"DELAY", "MG", 31, 63},        {"TO OSC", "MG", 31, 64},       {"TO VCF", "MG", 31, 65},
    {"BEND OSC", "BEND", 12, 66},   {"BEND VCF", "BEND", 1, 67},    {"TIME", "DELAY", 7, 71},
    {"FACTOR", "DELAY", 15, 72},    {"FEEDBACK", "DELAY", 15, 73},  {"MOD FREQ", "DELAY", 31, 74},
    {"MOD INTENS", "DELAY", 31, 75}, {"EFX LEVEL", "DELAY", 15, 76}, {"PORTAMENTO", "PORTA", 31, 77},
    {"OSC MG", "AFTER T", 3, 81},   {"VCF", "AFTER T", 3, 82},      {"VCA", "AFTER T", 3, 83},
};

int dw_param_by_panel(int panel)
{
    int i;
    for (i = 0; i < DW_NPARAM; i++)
        if (DW_PARAM[i].panel == panel)
            return i;
    return -1;
}

int dw_panel_next(int panel, int dir)
{
    int i, p = panel;
    for (i = 0; i < 100; i++) {
        p += dir > 0 ? 1 : -1;
        if (p > 88)
            p = 11;
        if (p < 11)
            p = 88;
        if (dw_param_by_panel(p) >= 0)
            return p;
    }
    return panel;
}

static void put_int(char *o, int v)
{
    char t[8];
    int n = 0;
    if (v < 0) {
        *o++ = '-';
        v = -v;
    }
    do
        t[n++] = (char)('0' + v % 10);
    while ((v /= 10) && n < 7);
    while (n)
        *o++ = t[--n];
    *o = 0;
}

static void put_str(char *o, const char *s)
{
    while ((*o++ = *s++) != 0)
        ;
}

void dw_param_text(int param, int value, char *out)
{
    static const char *const OCT[] = {"16'", "8'", "4'"};
    static const char *const AB_SEL[] = {"OFF", "OSC 1", "OSC 2", "BOTH"};
    static const char *const INTERVAL[] = {"1", "MIN 3", "MAJ 3", "4TH", "5TH"};
    static const char *const KBD[] = {"0", "1/4", "1/2", "1"};
    static const char *const MG_WAVE[] = {"TRI", "SAW UP", "SAW DN", "SQUARE"};
    static const char *const ASSIGN[] = {"POLY 1", "POLY 2", "UNISON 1", "UNISON 2"};
    switch (param) {
    case P_OSC1_OCT:
    case P_OSC2_OCT:
        put_str(out, OCT[value % 3]);
        return;
    case P_OSC1_WAVE:
    case P_OSC2_WAVE:
        put_int(out, value + 1);
        return;
    case P_AB_SELECT:
        put_str(out, AB_SEL[value & 3]);
        return;
    case P_AB_MODE:
        put_str(out, value ? "DOWN" : "UP");
        return;
    case P_INTERVAL:
        put_str(out, INTERVAL[value % 5]);
        return;
    case P_KBD:
        put_str(out, KBD[value & 3]);
        return;
    case P_EG_POL:
        put_str(out, value ? "NEG" : "POS");
        return;
    case P_MG_WAVE:
        put_str(out, MG_WAVE[value & 3]);
        return;
    case P_BEND_VCF:
        put_str(out, value ? "ON" : "OFF");
        return;
    case P_ASSIGN:
        put_str(out, ASSIGN[value & 3]);
        return;
    default:
        put_int(out, value);
    }
}

int dw_program_valid(const dw_program_t *p)
{
    int i;
    for (i = 0; i < DW_NPARAM; i++)
        if (p->p[i] > DW_PARAM[i].max)
            return 0;
    return 1;
}

void dw_program_init(dw_program_t *p)
{
    static const uint8_t INIT[DW_NPARAM] = {
        1, 0, 31, 0, 0, 0, 0,         /* OSC 1: 8', wave 1, full, no autobend */
        1, 0, 0, 0, 0, 0, 0, 0,       /* OSC 2: 8', wave 1, off; poly 1 */
        40, 0, 2, 0, 16,              /* VCF: cutoff 40, kbd 1/2, EG + 16 */
        0, 16, 20, 10, 12, 10, 0,     /* VCF EG */
        0, 10, 31, 31, 31, 8, 0,      /* VCA EG: organ-like with a short release */
        0, 20, 0, 0, 0, 2, 0,         /* MG tri, bend 2 semitones */
        3, 8, 0, 0, 0, 0, 0,          /* delay off (level 0) */
        0, 0, 0,
    };
    int i;
    for (i = 0; i < DW_NPARAM; i++)
        p->p[i] = INIT[i];
    for (i = 0; i < 16; i++)
        p->name[i] = 0;
    put_str(p->name, "INIT");
}
