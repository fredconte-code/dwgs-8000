/* Copyright (c) 2026 Conte Audio Lab */
/* DW-8000 voice engine: the OS's control maths (envelopes, CVs, pitch) and models of the DWGS chip and the
 * NJM2069 VCF/VCA. Portable C99, no platform calls: the FM-1 app and the host simulator both drive it.
 *
 * Exact (from the OS v13 disassembly, rea.md): pitch maths, envelopes, velocity codes, cutoff CV sum,
 * MG rates and delay, aftertouch and bender terms, autobend, portamento, unison. Modelled: the VCF/VCA
 * (njm2069.py), the clock vibrato's depth and the digital delay (marked where they are defined). */
#pragma once
#include <stdint.h>

#define DW_RATE 50000          /* the DWGS clock: oscillators, VCF and VCA run at this rate */
#define DW_OUT_RATE 44100      /* the FM-1's audio rate: one resampler after the voice mix */
#define DW_TICK_SAMPLES 348    /* one OS envelope tick (30 slots x 464 E-cycles at 2 MHz = 6.96 ms) at DW_RATE */
#define DW_VOICES 8
#define DW_PROGRAMS 64

/* program parameters in SysEx order (tools/tape_bank.py PARAMETERS) */
enum {
    P_OSC1_OCT, P_OSC1_WAVE, P_OSC1_LEVEL, P_AB_SELECT, P_AB_MODE, P_AB_TIME, P_AB_INT,
    P_OSC2_OCT, P_OSC2_WAVE, P_OSC2_LEVEL, P_INTERVAL, P_DETUNE, P_NOISE, P_ASSIGN, P_PARAM_MEM,
    P_CUTOFF, P_RESO, P_KBD, P_EG_POL, P_EG_INT,
    P_F_ATTACK, P_F_DECAY, P_F_BP, P_F_SLOPE, P_F_SUSTAIN, P_F_RELEASE, P_F_VEL,
    P_A_ATTACK, P_A_DECAY, P_A_BP, P_A_SLOPE, P_A_SUSTAIN, P_A_RELEASE, P_A_VEL,
    P_MG_WAVE, P_MG_FREQ, P_MG_DELAY, P_MG_OSC, P_MG_VCF, P_BEND_OSC, P_BEND_VCF,
    P_DL_TIME, P_DL_FACTOR, P_DL_FEEDBACK, P_DL_MOD_FREQ, P_DL_MOD_INT, P_DL_LEVEL, P_PORTA,
    P_AT_OSC, P_AT_VCF, P_AT_VCA,
    DW_NPARAM
};

typedef struct {
    char name[16];             /* NUL-padded, upper case */
    uint8_t p[DW_NPARAM];
} dw_program_t;

typedef struct {
    const char *name;          /* short, upper case: the screen's label */
    const char *group;         /* OSC 1, OSC 2, VCF, VCF EG, VCA EG, MG, DELAY, AFTER T, KEY */
    uint8_t max;
    uint8_t panel;             /* the DW-8000's parameter number (11..83); 0: not on the panel's grid */
} dw_param_info_t;

extern const dw_param_info_t DW_PARAM[DW_NPARAM];
int dw_param_by_panel(int panel);                          /* parameter index for a panel number, -1 none */
int dw_panel_next(int panel, int dir);                     /* the next panel number that exists, wrapping */
void dw_param_text(int param, int value, char *out);       /* the value as the screen shows it ("16'", "TRI") */
void dw_program_init(dw_program_t *p);                     /* a plain starting sound */
int dw_program_valid(const dw_program_t *p);               /* every value within its range */

/* what the OS ROM and the wave ROMs give the engine: the user's own DW-8000 ROMs (loaded over SysEx, ui/romload.c,
 * or built in by tools/gen_data.py), else DW_OWN_ROM, DWGS-8000's own waves and tables */
typedef struct {
    const uint8_t *waves;      /* 16 waves x 8192 bytes: 8 octave tables each (2048, 2048, 1024, 1024, 512 x 4) */
    uint16_t pitch[384];       /* 0xF950: one octave of phase increments, 3.125 cents a step */
    uint16_t eg_step[32];      /* 0xFD86: attack and slope step per tick */
    uint8_t eg_rate[32];       /* 0xFDC6: decay and release multiplier */
    uint8_t vca_vel[8][16];    /* 0xFE73: VCA velocity codes, per setting and velocity index */
    uint8_t vcf_vel[17];       /* 0xFEE3: VCF velocity codes */
    uint8_t detune[7];         /* 0xFFA6: OSC 2 detune, pitch units */
    uint16_t interval[5];      /* 0xFF9C: OSC 2 interval, pitch units */
    uint8_t mg_rate[32];       /* 0xFEFC: MG and delay-modulation rates */
    uint8_t mg_square[32];     /* 0xFF1C: MG square half-period, ticks */
    uint8_t mg_delay[32];      /* 0xFF3C: MG delay, x4 ticks */
    uint8_t ab_int[32];        /* 0xFDE6: autobend intensity; the start offset is 8x this, pitch units */
    uint8_t ab_time[32];       /* 0xFE06: autobend time; the countdown step is intensity x this / 2 + 1 */
    uint16_t porta[32];        /* 0xFF5C: portamento step, pitch units per pitch update */
    uint16_t dl_atten[16];     /* 0xFFAD: delay feedback and level words for the TC9154AP (dw_tc9154_db) */
    int korg;                  /* 1: from the user's ROMs; 0: DWGS-8000's own */
} dw_rom_t;

extern const dw_rom_t DW_OWN_ROM;                          /* DWGS-8000's own ROM (dw_tables.c; no Korg data) */
extern const uint8_t DW_OWN_WAVES[16 * 8192];               /* DWGS-8000's own waves (dw_waves.c) */
extern const char *const DW_OWN_WAVE_NAMES[16];
int dw_tc9154_db(uint16_t word);                           /* a delay attenuator word -> attenuation, dB (>= 0) */
float dw_delay_gain(const dw_rom_t *rom, int setting);     /* delay feedback/level setting 0..15 -> linear gain */
#define DW_DELAY_FB_MAX 0.94f  /* MODEL: the feedback loop's gain with the attenuator at 0 dB */


/* ------------------------------------------------------------------ envelope (eg.py) --- */
enum { EG_IDLE, EG_ATTACK, EG_DECAY, EG_SLOPE_UP, EG_SLOPE_DOWN, EG_SUSTAIN, EG_RELEASE };
typedef struct {
    uint16_t attack_step, slope_step;
    uint8_t decay_rate, decay_prescale, release_rate, release_prescale;
    uint8_t break_point, sustain, slope_up;
} dw_eg_coef_t;
typedef struct {
    int32_t level;
    uint8_t stage, decay_count, release_count;
} dw_eg_t;

void dw_eg_coef(dw_eg_coef_t *c, const dw_rom_t *rom, const uint8_t settings[6]);   /* A D BP SL S R */
void dw_eg_init(dw_eg_t *e);                               /* idle, counters at 0 (eg.py Envelope()) */
void dw_eg_note_on(dw_eg_t *e);
void dw_eg_note_off(dw_eg_t *e);
int dw_eg_tick(dw_eg_t *e, const dw_eg_coef_t *c);         /* advance one tick; the output byte (level >> 8) */
int dw_vcf_eg_cv(int output, int intensity);
int dw_vca_eg_cv(int output, int gain);
int dw_keyboard_term(int kbd, int note);
float dw_velocity_gain(int code);                          /* k / 15 for a PORT2 code */
float dw_cutoff_hz(float units);

typedef struct {
    float cal_hz, cal_units, units_per_octave, kbd_scale, reso_slope, reso_threshold, eg_scale;
} dw_model_t;
extern dw_model_t dw_model;                                /* the VCF model's constants (dw_core.c) */

/* ------------------------------------------------------------------ DWGS (dwgs.py) --- */
uint32_t dw_pitch_to_pai(const dw_rom_t *rom, int32_t pitch);
int dw_table_for_pai(uint32_t pai);

/* ------------------------------------------------------------------ VCF (njm2069.py) --- */
typedef struct {
    float s[4], d[4], out;
} dw_vcf_t;
float dw_resonance_k(int setting);
float dw_vcf_step(dw_vcf_t *f, float u, float g, float k);   /* g = tan(pi fc / rate) */

/* ------------------------------------------------------------------ the synth --- */
enum { ASSIGN_POLY1, ASSIGN_POLY2, ASSIGN_UNISON1, ASSIGN_UNISON2 };

typedef struct {
    int8_t note;               /* -1: free */
    uint8_t gate, vel_index;
    uint8_t busy;              /* $69 bit: the key is down (cleared at key up even when the pedal holds the voice) */
    uint32_t age;
    dw_eg_t vcf_eg, vca_eg;
    uint8_t vcf_code, vca_code;
    uint32_t phase[2], pai[2], inc[2];   /* phase: the DWGS's 18 bits on top of 32 */
    int32_t pitch;             /* $3A65 + 2 voice: the current (portamento) pitch, units */
    int8_t glide;              /* $3A4D + voice: +1 up, -1 down, 0 at the key's pitch */
    uint16_t autobend;         /* $3AD5 + 2 voice: counts down to 0; the offset is this >> 5 */
    dw_vcf_t vcf;
    float g, g_target, k, amp, amp_target;
    uint16_t fade;             /* samples left of the slower VCA smoothing: taken or shed while it still sounded */
    uint8_t vcf_out, vca_out;  /* the last EG output bytes (screen) */
} dw_voice_t;

/* A part of the render on another core (the app's: the FM-1's second): start returns 1 when fn(arg) runs there, 0
 * when it does not (the engine then runs it itself); wait returns 0 once it is done, anything else when it was
 * dropped (run here then) */
typedef struct {
    int (*start)(void (*fn)(void *), void *arg);
    int (*wait)(void);
} dw_split_t;

#define DW_CHUNK 128           /* output samples rendered together */
#define DW_ENG_MAX 148         /* their engine samples, at most (440 + 500 x DW_CHUNK) / 441 */

typedef struct {
    const dw_rom_t *rom;
    dw_program_t prog;         /* the edit buffer */
    dw_eg_coef_t vcf_coef, vca_coef;
    dw_voice_t v[DW_VOICES];
    uint32_t age;
    int8_t held[DW_VOICES * 2];   /* unison: the keys held, newest last */
    int nheld;
    uint8_t last_voice;        /* $3A40: the voice the last key went to (POLY 1 starts after it; all busy: steal next) */
    uint8_t pitch_half;        /* the four voices whose pitch update runs this tick (0xDCAE chain, slot 26) */
    uint8_t porta_on;          /* $78: the portamento footswitch, on without one */
    /* performance */
    int bend;                  /* -8192..8191 */
    int mod_osc;               /* joystick up: MG to the oscillators (CC 1, 5 bits), 0..124 */
    int mod_vcf;               /* joystick down: MG to the VCF (CC 2, 5 bits), 0..124 */
    float volume;              /* CC 7, 0..1 */
    int aftertouch;            /* 0..127 */
    int hold;                  /* sustain pedal / PLAY: note-offs wait */
    int tune;                  /* master tune, 0..62, 31 = A 440 (OS $3B57) */
    int8_t pending_off[128];
    /* MG (slot 16) */
    uint16_t mg_phase;         /* $BA */
    uint16_t mg_count;
    uint8_t mg_dir;
    uint8_t mg_out;            /* $BA's high byte */
    uint16_t mg_delay;         /* $BE: ticks until the MG's program depth comes in */
    /* delay modulation LFO ($3B50..$3B53) */
    uint16_t dmod_phase;
    uint8_t dmod_dir;
    /* audio */
    int tick_left;
    uint32_t noise;
    float rs_hist[64];
    int rs_pos;
    uint32_t rs_acc;
    int16_t *dl_buf;           /* the delay line, DW_DELAY_MAX samples at DW_OUT_RATE (the app's memory) */
    uint32_t dl_len, dl_pos;
    float dl_time, dl_time_target, dl_lp, dl_fb, dl_level;
    float dl_time_r, dl_time_target_r, dl_lp_r;   /* stereo: the right channel's tap (dw_synth_render_lr) */
    float out_peak;
    /* a stretch of engine samples between control ticks: the noise, then the even voices' and the odd voices' mix
     * (the odd ones on the other core when there is one) */
    const dw_split_t *split;
    int seg_len;
    float seg_noise[DW_ENG_MAX], seg_even[DW_ENG_MAX], seg_odd[DW_ENG_MAX], eng[DW_ENG_MAX];
} dw_synth_t;

#define DW_DELAY_MAX 24576u    /* 557 ms at 44.1 kHz: the delay's 512 ms and its modulation */

void dw_synth_init(dw_synth_t *s, const dw_rom_t *rom, int16_t *delay_buf);
void dw_synth_program(dw_synth_t *s, const dw_program_t *p);   /* load the edit buffer */
void dw_synth_param(dw_synth_t *s, int param, int value);      /* one parameter changed */
void dw_synth_note_on(dw_synth_t *s, int note, int velocity);
void dw_synth_note_off(dw_synth_t *s, int note);
void dw_synth_all_off(dw_synth_t *s);
void dw_synth_panic(dw_synth_t *s);
void dw_synth_shed(dw_synth_t *s);                            /* silence the oldest sounding voice (CPU overload) */
void dw_synth_midi(dw_synth_t *s, uint8_t status, uint8_t d1, uint8_t d2);
void dw_synth_render(dw_synth_t *s, float *out, uint32_t n);   /* n mono samples at DW_OUT_RATE */
/* in stereo: left the DW-8000's own output, right the same with the delay read at a second tap (its modulation the
 * other way, a little later); r 0: mono into l, as dw_synth_render */
void dw_synth_render_lr(dw_synth_t *s, float *l, float *r, uint32_t n);
void dw_synth_split(dw_synth_t *s, const dw_split_t *split);   /* the odd voices on another core (0: none); after init */
int dw_synth_voices_on(const dw_synth_t *s);
