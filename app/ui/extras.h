/* Copyright (c) 2026 Conte Audio Lab */
/* What a preset keeps beside its sound (ui/extras.c): the arpeggiator, the sequencer, the chords and the tempo, and
 * whether the arpeggiator and the chords are on. Portable: the app keeps the records in the banks' store objects, after
 * the sounds, and gives each program's as it is chosen. */
#pragma once
#include <stdint.h>

#include "arp.h"
#include "chord.h"
#include "seq.h"

enum { PX_ARP = 1, PX_CHORD = 4 };       /* what is on (the sequencer is never: it waits for PLAY) */
typedef struct {                         /* the extras in use, or a preset's */
    arp_cfg_t arp;                       /* its bpm is the instrument's tempo, the sequencer's too */
    seq_cfg_t seq;
    chord_cfg_t chord;
    uint8_t on;                          /* PX_ARP, PX_CHORD */
} px_set_t;

/* the settings by number, for a computer and the .calpreset files (the same numbers in all of our synths): the
 * arpeggiator's, a track's four at PX_TRACK + 4 * track (steps, pulses, rotate, note), the sequencer's clock and the
 * chords' */
enum { PX_ARP_MODE, PX_ARP_RANGE, PX_TEMPO, PX_ARP_DIV, PX_ARP_GATE, PX_ARP_LATCH, PX_TRACK,
       PX_SEQ_DIV = PX_TRACK + 4 * SEQ_TRACKS, PX_SEQ_GATE, PX_KEY, PX_SCALE, PX_TYPE, PX_VOICING, PX_NFIELD };
void px_defaults(px_set_t *s);
int px_get(const px_set_t *s, int field);
int px_set(px_set_t *s, int field, int value);       /* 1 set; 0 out of its range, the settings as they were */
int px_same(const px_set_t *a, const px_set_t *b);

/* a preset's record: the first byte the flags, the range and the latch, then a byte for each of the other settings.
 * Zeros: the preset has none */
#define PX_BYTES 27u
void px_pack(uint8_t *r, const px_set_t *s);
int px_unpack(const uint8_t *r, px_set_t *s);        /* 0: none, or not a record; *s as it was */

/* The player's own extras come back when a preset with extras is left for one without. `own` is what was in use on
 * reaching the program playing, so what was set up to be saved in it stays in it */
typedef struct {
    px_set_t own;
    uint8_t in_preset;                   /* the extras in use are a preset's, not the player's own */
} px_use_t;
void px_use_init(px_use_t *u, const px_set_t *own);
void px_arrive(px_use_t *u, const px_set_t *preset, px_set_t *live);   /* a program reached: its extras, or 0 none */
void px_taken(px_use_t *u);                          /* the extras in use went into a preset, or came from a file */
void px_leave(px_use_t *u, px_set_t *live);          /* the player's own again */
const px_set_t *px_own(const px_use_t *u, const px_set_t *live);
