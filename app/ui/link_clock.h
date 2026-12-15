/* Copyright (c) 2026 Conte Audio Lab */
/* Ableton Link as MIDI clock (ui/link_clock.c): the session's timeline turned into 24 clocks a beat, each with its
 * time, so the arpeggiator and the sequencer follow Live as they follow a MIDI clock (dw_app_midi_audio F8, FA, FC).
 *
 * The main loop schedules (dwl_schedule): it asks the timeline, which only the main loop may (fm1-base's plat_link_*),
 * for the clocks of the next DWL_AHEAD_US and puts them in a ring with their time in plat_ticks24's units. The render
 * takes those that are due (dwl_due). The first clock lands on a bar line (a quantum of four beats) and carries an
 * alignment, so the arpeggiator's and the sequencer's counts line up with the session's bars, and a start when the
 * session plays; the session's start and stop (Live's Start Stop Sync) come as a start on the bar line it took effect
 * at (else the next one: Live starts its clips on a bar) and a stop on the next clock scheduled.
 *
 * No 64-bit division: the FM-1's runtime has none (a clock's micro-beat is the beat's plus k x 125000 / 3). */
#pragma once
#include <stdint.h>

#define DWL_RING 32u                    /* clocks scheduled at most: 240 BPM is 96 a second, ~5 in DWL_AHEAD_US */
#define DWL_AHEAD_US 50000              /* how far ahead the main loop schedules */
#define DWL_QUANTUM 4000000             /* a bar: four beats, in micro-beats */
#define DWL_BEAT 1000000

enum { DWL_CLOCK = 1, DWL_START = 2, DWL_STOP = 4, DWL_ALIGN = 8 };   /* ALIGN: the counts from this clock, nothing
                                                                         * started (dw_app_clock_align) */

/* the session's timeline, as fm1-base's plat_link_* give it (main loop) */
typedef struct {
    int64_t (*now)(void);              /* Link's clock, us */
    int64_t (*beat_at)(int64_t us);    /* the session's micro-beat at a time; -1 not running */
    int64_t (*time_at)(int64_t ub);    /* the time of a micro-beat */
    int64_t (*phase)(int64_t ub, int64_t quantum);   /* ub modulo the quantum, in [0, quantum) */
    uint32_t (*t24)(int64_t us);       /* plat_ticks24 at a Link time */
    int (*playing)(void);              /* the session's start / stop */
    int64_t (*play_beat)(void);        /* the micro-beat its last start / stop took effect at */
} dwl_timeline_t;

typedef struct {
    volatile uint32_t t24[DWL_RING];
    volatile uint8_t flags[DWL_RING];
    volatile uint32_t head;            /* written by the main loop */
    volatile uint32_t tail;            /* written by the render */
    volatile int active;               /* following the session: the render drops MIDI clock meanwhile */
    int64_t beat_ub;                   /* the whole beat of the next clock to schedule */
    int k;                             /* that clock in its beat, 0..23 */
    int playing;                       /* the session's start / stop as last seen */
    int64_t start_ub;                  /* a start waiting for this beat; -1 none */
    int stop;                          /* a stop for the next clock */
    int align;                         /* the next clock aligns the counts */
    uint32_t clocks;                   /* clocks scheduled (the tests) */
} dwl_clock_t;

void dwl_init(dwl_clock_t *lc);
/* main loop, each pass: follow 1 while Link runs with a peer in the session; 0 lets go (the ring plays out, and the
 * arpeggiator falls back to its own tempo as it does when MIDI clock stops) */
void dwl_schedule(dwl_clock_t *lc, const dwl_timeline_t *tl, int follow);
/* render: the next clock due by now24 + lead24 (the sound's way out, so it is heard on the beat): its DWL_* flags and
 * taken; 0 none due */
int dwl_due(dwl_clock_t *lc, uint32_t now24, uint32_t lead24);
