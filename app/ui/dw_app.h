/* Copyright (c) 2026 Conte Audio Lab */
/* The instrument around the engine: eight banks of 64 programs (the one playing in RAM), the edit buffer with WRITE and COMPARE, the panel's
 * controls, global settings, and a command queue from the UI thread to the audio thread. Portable: the FM-1 app
 * (app/app.c) and the host simulator (host/sim.c) give it the controls, the clock and a store. */
#pragma once
#include <stdint.h>

#include "arp.h"
#include "seq.h"
#include "chord.h"
#include "extras.h"
#include "dw_engine.h"

/* the FM-1's controls (fm1-base plat.h order) */
enum { BTN_FX, BTN_SEL, BTN_ENV, BTN_LFO, BTN_EDIT, BTN_GLO, BTN_HOME, BTN_SAVE, BTN_ARP, BTN_SEQ, BTN_PLAY, BTN_REC,
       BTN_OCTDN, BTN_OCTUP, NBTN };
enum { ENC_SELECT, ENC_ALGO, ENC_PRESET, ENC_K1, ENC_K2, ENC_K3, ENC_K4, NENC };
#define NKEY 27                /* F3 .. G5 */
#define KEY_BASE_NOTE 53

enum { PAGE_MAIN, PAGE_GRID, PAGE_ENV, PAGE_GLOBAL, PAGE_ARP, PAGE_SEQ, PAGE_CHORD, NPAGE };
enum { GLOBAL_TUNE, GLOBAL_MIDI_CH, GLOBAL_VELOCITY, GLOBAL_ASSIGN, GLOBAL_HOLD, GLOBAL_STEREO, GLOBAL_RESTORE,
       GLOBAL_LINK, GLOBAL_EXTRAS, NGLOBAL };   /* (each added after the others: the numbers before kept) */
/* Ableton Link as app.c finds it (dw_app_t link_state): off; on with no Wi-Fi network kept (one is given over USB or
 * the page); looking for the networks kept; joining one (or asking for its address); the last join failed (link_why
 * says why); joined and alone in its session; following a session with peers (the arpeggiator and the sequencer on
 * its clock) */
enum { DW_LINK_OFF, DW_LINK_NO_NET, DW_LINK_SEARCHING, DW_LINK_CONNECTING, DW_LINK_FAILED, DW_LINK_ALONE,
       DW_LINK_FOLLOW };
#define DW_WIFI_STORE 336      /* the Wi-Fi networks kept, fm1-base's record (PLAT_WIFI_STORE_SIZE: app.c checks) */
enum { ARPF_MODE, ARPF_RANGE, ARPF_TEMPO, ARPF_DIV, ARPF_GATE, ARPF_LATCH, NARPF };   /* the ARP page's rows */
/* the SEQ page: a row a track, then the clock row; a track's fields (K1..K4), the clock row's (K1..K3) */
enum { SEQF_STEPS, SEQF_PULSES, SEQF_ROTATE, SEQF_NOTE, NSEQF };
enum { SEQC_TEMPO, SEQC_DIV, SEQC_GATE };
#define SEQ_ROWS (SEQ_TRACKS + 1)
enum { CHORDF_KEY, CHORDF_SCALE, CHORDF_TYPE, CHORDF_VOICING, NCHORDF };   /* the CHORD page's rows (K1..K4) */

#define DW_BANKS 8             /* A .. H */
/* the store's objects: each bank in two halves (an object holds 3840 bytes); banks C .. H after the settings, which
 * came first (an object keeps its number from one release to the next) */
enum { STORE_BANK_A0, STORE_BANK_A1, STORE_BANK_B0, STORE_BANK_B1, STORE_SETTINGS, STORE_BANK_C0,
       NSTORE = STORE_BANK_C0 + 2 * (DW_BANKS - 2) };

typedef struct {
    int (*load)(int obj, void *dst, uint32_t max);         /* bytes loaded, < 0 none */
    int (*save)(int obj, const void *src, uint32_t len);   /* 0 ok */
} dw_store_t;

typedef struct {
    uint32_t magic;
    int8_t tune;               /* -31..+31: OS master tune - 31 */
    uint8_t midi_ch;           /* 0 omni, 1..16 */
    int8_t velocity;           /* the keys' velocity curve, -5..+5 */
    uint8_t bank, prog;        /* the last program played (bank 0..7) */
    int8_t octave;
    arp_cfg_t arp;             /* the arpeggiator's settings (it starts off); its bpm is the instrument's tempo */
    seq_cfg_t seq;             /* the sequencer's pattern (it starts stopped) */
    uint8_t mono;              /* 1: GLOBAL's STEREO off (0, the default: the delay's echoes spread) */
    chord_cfg_t chord;         /* chord mode's key, scale, chord and voicing (it starts off); in what was padding,
                                * zero (C major triads) in settings saved before it */
    uint8_t link;              /* 1: GLOBAL's ABLETON LINK on (Wi-Fi and Link); zero in settings saved before it */
    uint32_t build;            /* the firmware build that saved them: a new one (an install) starts on A11 */
    uint32_t wifi[DW_WIFI_STORE / 4];   /* the Wi-Fi networks kept (fm1-base's record, APP_WIFI_STORE: the data area
                                         * has no room for an object of its own); zeros in settings saved before it */
    uint8_t ignore, rsv[3];    /* 1: GLOBAL's PRESET EXTRAS off; stored only when it is, so an older firmware still
                                * reads the settings otherwise */
} dw_settings_t;

enum { CMD_NOTE_ON, CMD_NOTE_OFF, CMD_PARAM, CMD_MIDI, CMD_TUNE, CMD_ALL_OFF, CMD_PANIC, CMD_HOLD, CMD_ARP_ON,
       CMD_ARP_CFG, CMD_SEQ_ON, CMD_SEQ_CFG, CMD_SEQ_OCTAVE, CMD_MONO, CMD_CHORD_ON, CMD_CHORD_CFG };
typedef struct {
    uint8_t type, a, b, c;
} dw_cmd_t;
#define DW_CMDQ 512u

typedef struct {
    dw_synth_t *synth;
    dw_store_t store;
    dw_program_t bank[DW_PROGRAMS];   /* the bank playing (bank_loaded); the others are in the store */
    uint8_t extras[DW_PROGRAMS][PX_BYTES];   /* and its programs' arpeggiator, sequencer and chords (ui/extras.h) */
    int bank_loaded;           /* -1 none yet */
    px_use_t use;              /* whose set.arp, .seq and .chord are: a preset's, or the player's own (what SAVE on
                                * GLOBAL stores) */
    dw_program_t edit;         /* what plays: the program as loaded, then edited */
    dw_program_t stored;       /* the slot's program, for COMPARE */
    dw_settings_t set;
    int bank_sel, prog;        /* 0..7 (A..H), 0..63 */
    int param;                 /* the selected parameter (index) */
    int page, global_sel, arp_sel, seq_sel, chord_sel;
    int arp_on, seq_on, chord_on;   /* the UI's view; the arpeggiator, sequencer and chords are the audio thread's */
    int edited, comparing, hold;
    uint32_t write_armed;      /* SAVE pressed once: the time; 0 none */
    int restore_bank;          /* GLOBAL's RESTORE BANK: the bank SAVE twice restores (0 A .. 7 H) */
    uint32_t sel_down;         /* when SEL went down (ms | 1); 0 up */
    int sel_turned;            /* PRESET turned while SEL was held (the bank chosen so): its release does nothing more */
    int midi_bank;             /* the last MIDI bank select (CC 0), 0..7: a program change's bank counts from it */
    uint32_t rec_down, edit_down;   /* when REC and EDIT went down (ms | 1); 0 up */
    int rec_keyed;             /* a key pressed while REC was held set the chords' key: its release does nothing more */
    int edit_held;             /* EDIT held long enough: COMPARE toggled, its release does nothing more */
    int mono_audio;            /* the audio thread's copy of set.mono (CMD_MONO) */
    uint32_t now;              /* ms */
    char msg[2][24];
    uint32_t msg_until;
    uint32_t prog_shown_until; /* the program's name over the parameter's, for a moment after a change */
    uint32_t keys;             /* held */
    int8_t key_note[NKEY];
    int dirty;                 /* the screen needs a redraw */
    int factory_banks;
    uint8_t told[DW_NPARAM];   /* the values the computer was last told or told us (dw_app_tx) */
    int told_prog;             /* and the program: bank x 64 + program */
    int told_bank_sent;        /* a program to tell: its bank select sent, its program change next */
    arp_t arp;
    seq_t seq;
    chord_t chord;
    /* the render's load, for the computer (own frame 09): the longest block since it last asked (per mille of the
     * block's time, dw_app_load from the render), the platform's smoothed load (%) and its xruns (app.c's main loop) */
    volatile uint32_t load_peak;
    uint32_t load_avg, xruns;
    /* Ableton Link, from app.c's main loop (DW_LINK_*), its peers and the session's tempo (BPM x 10) */
    int link_state, link_peers, link_bpm10;
    char link_why[24];         /* DW_LINK_FAILED: the Wi-Fi's reason ("wrong password?") */
    /* the sequencer started or stopped by an external transport (MIDI start / stop, Link's): the audio thread counts
     * each and says which, the main loop's view (seq_on) follows it */
    volatile int transport_on;
    volatile uint32_t transport_n;
    uint32_t transport_seen;
    /* audio-thread queue */
    dw_cmd_t q[DW_CMDQ];
    volatile uint32_t q_head, q_tail;
} dw_app_t;

/* build: the firmware's build (fm1-base's FM1B_BUILD): the first start of a new one, after an install, plays A11 */
void dw_app_init(dw_app_t *a, dw_synth_t *synth, const dw_store_t *store, uint32_t build);
void dw_app_time(dw_app_t *a, uint32_t ms);
void dw_app_enc(dw_app_t *a, int enc, int delta);
void dw_app_button(dw_app_t *a, int btn, int down);
void dw_app_key(dw_app_t *a, int key, int down, int velocity);
void dw_app_midi(dw_app_t *a, uint8_t status, uint8_t d1, uint8_t d2);   /* MIDI in (any thread that owns the UI) */
/* MIDI in on the audio thread, the channel already checked: notes (to the arpeggiator when it is on), the other
 * performance messages, and MIDI clock for the arpeggiator and the sequencer; start and continue play the sequencer
 * from its first step, stop stops it (an external transport, as PLAY) */
void dw_app_midi_audio(dw_app_t *a, uint8_t status, uint8_t d1, uint8_t d2);
/* the audio thread: the arpeggiator's and the sequencer's clocks counted from here (a bar line of an external clock,
 * Link's when it takes over), without starting or stopping anything */
void dw_app_clock_align(dw_app_t *a);
/* a render that took permille of its block's time (the render's thread): the longest is kept for own frame 09 */
void dw_app_load(dw_app_t *a, uint32_t permille);
int dw_app_save_wifi(dw_app_t *a);             /* the main loop: set.wifi into the settings stored (0 ok) */
#define DW_SYSEX_DUMP 57u      /* F0 42 3n 03 40, 51 bytes, F7 */
#define DW_SYSEX_MAX (9u + 2u * PX_NFIELD)   /* the longest, a preset's extras */
#define DW_IN_USE 0x7F         /* own frame 0A: the extras in use, not a program's */
/* a DW-8000 SysEx frame (p: the bytes between F0 and F7), or our own: NAME (7D 44 47 06, then 1..15 characters,
 * ASCII 32..95: the edit buffer's program name, for a WRITE REQUEST after it; the page installs a bank so), or 09 the
 * render's load asked for (answered 7D 44 47 09, the longest block since the last ask in per mille of its time and the
 * xruns, 14 bits each low seven first, between them the platform's smoothed load in %; the longest starts again).
 * A preset's extras, as 01 ON VALUE(2) x 28 (ON PX_ARP + PX_CHORD, the values by PX_*'s numbers, high seven first):
 *   0A PP            those of program PP (0-63) of the bank playing, or with 7F the ones in use, asked for: answered
 *                    7D 44 47 0A PP then them, or zeros when it has none
 *   0A 7F 01 ON ..   these in use from now on (answered the same)
 *   0B PP [..]       the edit buffer written to program PP, which then plays: with the extras in use, as SAVE; with 00,
 *                    none; with 01 ON .., these. Answered 7D 44 47 0B PP 00 written, or 01 not
 *   0C               the edit buffer's name asked for (answered with a NAME, 06)
 * The DW-8000's own WRITE REQUEST writes the sound alone: the extras stay while the sound is the one they came with.
 * Returns the reply's length written to out (F0 .. F7, at most DW_SYSEX_MAX bytes), 0 for none, -1 when the frame is
 * not the DW-8000's (nor ours) or not on its channel */
int dw_app_sysex(dw_app_t *a, const uint8_t *p, uint32_t n, uint8_t *out);
/* the panel's changes for the computer (the editor page follows them), from the main loop while it reads: the next
 * message due into out (at most DW_SYSEX_DUMP bytes), its length, 0 none. A PARAMETER CHANGE (F0 42 3n 03 41 offset
 * value F7) for a value changed; a DATA DUMP when several changed at once (COMPARE, a restore); when another program
 * plays, a bank select (3 bytes: Bn 00 bank) then a program change (2 bytes: Cn program), after which the page asks
 * for its dump. What the computer sent is not told back */
int dw_app_tx(dw_app_t *a, uint8_t *out);
void dw_app_audio(dw_app_t *a, float *out, float *right, uint32_t n);  /* the audio thread: the queue, then render
                                                                        * (right 0: mono into out) */
void dw_app_say(dw_app_t *a, const char *l1, const char *l2);
void dw_app_select_param(dw_app_t *a, int param);
void dw_app_set_param(dw_app_t *a, int param, int value);
void dw_app_load_program(dw_app_t *a, int bank, int prog);
int dw_app_extras(const dw_app_t *a);                                    /* the program's: 0 none, 1 others than those
                                                                          * in use, 2 those in use */
int dw_app_value(const dw_app_t *a, int param);                          /* as it plays (COMPARE shows the stored) */
int dw_app_lit_buttons(const dw_app_t *a);                               /* the buttons to light, bit BTN_* */
int dw_program_number(int index);                                        /* 0..63 -> 11..88 */
