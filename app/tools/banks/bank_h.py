# Copyright (c) 2026 Conte Audio Lab
"""Bank H: STUDIO. The everyday studio bank, general purpose and clean: pianos, organs, strings, brass and winds,
basses, the classic synth leads and pads, and a row of plain starting points for programming your own."""
from __future__ import annotations

from preset_kit import (
    BASS,
    BELL,
    BRASS,
    CHOIR,
    CHORUS,
    CLAV,
    EPIANO,
    NARROW,
    ORGAN,
    ORGAN_EG,
    OSC2_OFF,
    PIANO,
    PULSE,
    REED,
    SAW,
    SINE,
    SQUARE,
    STRINGS,
    SYNC,
    P,
)

TITLE = "STUDIO"

BANK = [

    # 11..18: pianos and electric pianos
    # 11 the opener: a struck piano with a 16' body under it, brighter with velocity, a short room
    P("GRAND PIANO", o1=(1, PIANO, 31), o2=(0, PIANO, 18, 0, 1), vcf=(44, 0, 3, 0, 14),
      fe=(0, 23, 10, 25, 0, 16, 4), ae=(0, 26, 18, 28, 0, 16, 5), dl=(6, 3, 3, 0, 0, 4)),
    # a darker, closer piano that sits under a vocal
    P("STUDIO UPRIGHT", o1=(1, PIANO, 31), o2=(1, PIANO, 20, 0, 2), vcf=(36, 0, 3, 0, 16),
      fe=(0, 20, 10, 22, 0, 14, 4), ae=(0, 24, 16, 26, 0, 14, 5)),
    P("MELLOW PIANO", o1=(1, PIANO, 31), o2=(1, SINE, 20, 0, 1), vcf=(32, 0, 3, 0, 12),
      fe=(0, 22, 10, 24, 0, 16, 3), ae=(0, 25, 16, 27, 0, 16, 4)),
    # the stage piano with strings: a piano and a tine an octave up, through the chorus
    P("ELECTRIC GRAND", o1=(1, PIANO, 31), o2=(2, EPIANO, 14, 0, 2), vcf=(46, 2, 3, 0, 12),
      fe=(0, 20, 10, 22, 0, 14, 4), ae=(0, 24, 16, 26, 0, 15, 5), dl=CHORUS),
    # the soft tine electric piano: bell-like when struck hard, round when played gently
    P("SOFT TINE EP", o1=(1, EPIANO, 31), o2=(1, SINE, 20, 0, 1), vcf=(40, 0, 2, 0, 10),
      fe=(0, 20, 10, 22, 2, 16, 4), ae=(0, 26, 18, 28, 0, 18, 5), dl=CHORUS),
    # the reed electric piano: a little bark at the attack when struck hard
    P("REED EP", o1=(1, EPIANO, 31), o2=(1, REED, 14, 0, 1), vcf=(34, 4, 3, 0, 18),
      fe=(0, 14, 8, 18, 4, 12, 5), ae=(0, 22, 16, 24, 0, 14, 4)),
    # a tine piano with a gentle filter tremolo, for ballads
    P("SUITCASE EP", o1=(1, EPIANO, 31), o2=(2, SINE, 12, 0, 2), vcf=(40, 0, 2, 0, 8),
      fe=(0, 20, 10, 22, 2, 16, 3), ae=(0, 25, 16, 27, 0, 18, 5), mg=(0, 18, 0, 0, 4), dl=CHORUS),
    P("STUDIO CLAV", o1=(1, CLAV, 31), o2=(1, NARROW, 16, 0, 1), vcf=(40, 6, 3, 0, 16),
      fe=(0, 12, 6, 16, 2, 8, 4), ae=(0, 18, 14, 22, 0, 8, 4)),

    # 21..28: organs
    # drawbars at 8' and 4', key click from the filter, vibrato from the keys' pressure
    P("DRAWBAR ORGAN", o1=(1, ORGAN, 31), o2=(2, ORGAN, 20, 0, 1), vcf=(50, 0, 3, 0, 4),
      fe=(0, 6, 20, 10, 16, 6, 0), ae=ORGAN_EG, dl=CHORUS, at=(2, 0, 0)),
    # the percussion stop: a bright blip on each note that settles into the drawbars
    P("PERC ORGAN", o1=(1, ORGAN, 31), o2=(2, SINE, 22, 0, 0), vcf=(40, 0, 3, 0, 14),
      fe=(0, 12, 8, 14, 10, 6, 2), ae=ORGAN_EG, dl=CHORUS),
    P("JAZZ ORGAN", o1=(1, ORGAN, 31), o2=(0, SINE, 20, 0, 0), vcf=(44, 0, 3, 0, 6),
      fe=(0, 8, 20, 10, 16, 6, 0), ae=ORGAN_EG, mg=(0, 21, 0, 1, 0), dl=CHORUS),
    P("ROCK ORGAN", o1=(1, ORGAN, 31), o2=(2, SQUARE, 18, 0, 1), vcf=(52, 2, 3, 0, 4),
      fe=(0, 6, 20, 10, 16, 6, 0), ae=ORGAN_EG, dl=CHORUS, at=(2, 1, 0)),
    # a 16' foundation with a fifth above, in a church's echo
    P("PIPE ORGAN", o1=(0, ORGAN, 31), o2=(1, NARROW, 20, 4, 0), vcf=(48, 0, 3, 0, 0),
      fe=(0, 31, 31, 31, 31, 12, 0), ae=(2, 31, 31, 31, 31, 14, 0), dl=(7, 12, 8, 0, 0, 8)),
    P("FLUE PIPES", o1=(1, SINE, 31), o2=(2, SINE, 20, 0, 0), noise=2, vcf=(50, 0, 3, 0, 0),
      fe=(0, 31, 31, 31, 31, 12, 0), ae=(3, 31, 31, 31, 31, 12, 0), dl=(7, 10, 7, 0, 0, 7)),
    # the transistor combo organ of the sixties: square waves and a quick vibrato
    P("COMBO ORGAN", o1=(1, SQUARE, 31), o2=(2, NARROW, 20, 0, 1), vcf=(46, 4, 3, 0, 4),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=ORGAN_EG, mg=(0, 22, 0, 3, 0)),
    # the harmonium: reeds that take a moment to speak
    P("REED ORGAN", o1=(1, REED, 31), o2=(2, REED, 18, 0, 2), vcf=(40, 0, 3, 0, 6),
      fe=(4, 18, 20, 20, 18, 10, 0), ae=(6, 31, 31, 31, 31, 10, 0), dl=CHORUS),

    # 31..38: strings and ensembles
    # the all-purpose string section: strings and a saw, delayed vibrato, the chorus
    P("STRING ENSEMBLE", o1=(1, STRINGS, 31), o2=(1, SAW, 24, 0, 4), vcf=(42, 0, 2, 0, 6),
      fe=(12, 24, 22, 26, 20, 18, 0), ae=(14, 31, 31, 31, 31, 20, 1), mg=(0, 20, 20, 2, 0), dl=CHORUS),
    P("CHAMBER STRINGS", o1=(1, STRINGS, 31), o2=(0, STRINGS, 20, 0, 3), vcf=(38, 0, 2, 0, 8),
      fe=(14, 24, 22, 26, 20, 18, 0), ae=(16, 31, 31, 31, 31, 20, 1), mg=(0, 20, 22, 2, 0),
      dl=(7, 8, 6, 2, 4, 7)),
    P("SLOW STRINGS", o1=(1, STRINGS, 31), o2=(1, STRINGS, 24, 0, 5), vcf=(40, 0, 2, 0, 6),
      fe=(22, 26, 24, 28, 22, 22, 0), ae=(22, 31, 31, 31, 31, 24, 0), dl=CHORUS),
    P("PIZZICATO", o1=(1, STRINGS, 31), o2=(1, PULSE, 16, 0, 2), vcf=(36, 2, 3, 0, 16),
      fe=(0, 12, 4, 14, 0, 10, 3), ae=(0, 16, 6, 18, 0, 12, 4), dl=(6, 6, 4, 0, 0, 5)),
    # the polysynth's strings: two detuned saws, soft and wide
    P("POLY STRINGS", o1=(1, SAW, 31), o2=(1, SAW, 26, 0, 5), vcf=(34, 0, 2, 0, 8),
      fe=(14, 24, 22, 26, 20, 20, 0), ae=(14, 31, 31, 31, 31, 20, 1), dl=CHORUS),
    P("LOW STRINGS", o1=(0, STRINGS, 31), o2=(0, SAW, 22, 0, 3), vcf=(32, 0, 2, 0, 8),
      fe=(14, 24, 22, 26, 20, 20, 0), ae=(14, 31, 31, 31, 31, 20, 1), mg=(0, 19, 22, 2, 0), dl=CHORUS),
    P("STUDIO CHOIR", o1=(1, CHOIR, 31), o2=(1, CHOIR, 22, 0, 4), vcf=(38, 0, 2, 0, 4),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(16, 31, 31, 31, 31, 20, 0), mg=(0, 19, 20, 1, 0), dl=CHORUS),
    # strings and brass together, for a quick orchestral chord
    P("FULL ORCHESTRA", o1=(1, STRINGS, 31), o2=(1, BRASS, 22, 0, 3), vcf=(34, 2, 2, 0, 14),
      fe=(12, 22, 22, 24, 18, 18, 2), ae=(12, 31, 31, 31, 31, 20, 1), mg=(0, 20, 22, 2, 0),
      dl=(7, 10, 8, 3, 6, 8), at=(0, 2, 0)),

    # 41..48: brass and winds
    # the section: brass and a saw, the filter opening with each note, brighter with pressure
    P("BRASS SECTION", o1=(1, BRASS, 31), o2=(1, SAW, 26, 0, 3), vcf=(26, 4, 2, 0, 22),
      fe=(8, 20, 20, 22, 18, 14, 3), ae=(4, 31, 31, 31, 31, 14, 2), at=(0, 2, 0)),
    P("ANALOG BRASS", o1=(1, SAW, 31), o2=(1, SAW, 27, 0, 3), vcf=(22, 4, 2, 0, 26),
      fe=(10, 20, 18, 22, 16, 14, 3), ae=(4, 31, 31, 31, 31, 14, 2), dl=CHORUS, at=(0, 2, 0)),
    # a trumpet that scoops into each note, vibrato coming in late
    P("SOLO TRUMPET", o1=(1, BRASS, 31), o2=(1, REED, 12, 0, 1), ab=(1, 0, 6, 6), vcf=(30, 2, 3, 0, 20),
      fe=(4, 16, 18, 18, 16, 10, 4), ae=(2, 31, 31, 31, 31, 10, 3), mg=(0, 21, 22, 2, 0), at=(2, 2, 0)),
    P("MELLOW HORN", o1=(1, BRASS, 31), o2=(0, SINE, 16, 0, 1), vcf=(22, 0, 2, 0, 16),
      fe=(10, 22, 22, 24, 18, 16, 2), ae=(8, 31, 31, 31, 31, 16, 1), dl=(7, 8, 6, 2, 4, 6)),
    P("TROMBONES", o1=(0, BRASS, 31), o2=(0, SAW, 22, 0, 2), vcf=(22, 2, 2, 0, 22),
      fe=(8, 20, 20, 22, 18, 14, 3), ae=(6, 31, 31, 31, 31, 14, 2), at=(0, 2, 0)),
    P("CLARINET", o1=(1, SQUARE, 31), o2=(1, REED, 14, 0, 1), vcf=(30, 2, 3, 0, 10),
      fe=(4, 18, 20, 20, 18, 10, 2), ae=(4, 31, 31, 31, 31, 10, 2), mg=(0, 20, 24, 1, 0), at=(2, 1, 0)),
    # a breathy flute: a sine with a little noise, vibrato from the keys' pressure
    P("CONCERT FLUTE", o1=(1, SINE, 31), o2=(1, SQUARE, 6, 0, 0), noise=8, vcf=(46, 0, 3, 0, 6),
      fe=(4, 18, 20, 20, 18, 10, 2), ae=(6, 31, 31, 31, 31, 10, 2), mg=(0, 20, 22, 2, 0), at=(2, 0, 0)),
    P("TENOR SAX", o1=(1, REED, 31), o2=(0, REED, 14, 0, 1), vcf=(30, 6, 2, 0, 18),
      fe=(4, 18, 20, 20, 18, 10, 4), ae=(4, 31, 31, 31, 31, 10, 3), mg=(0, 20, 22, 2, 0), at=(2, 2, 0)),

    # 51..58: basses
    P("FINGER BASS", o1=(1, BASS, 31), o2=(0, SINE, 18, 0, 0), vcf=(30, 2, 2, 0, 12),
      fe=(0, 14, 6, 16, 2, 8, 3), ae=(0, 20, 20, 22, 14, 7, 3)),
    P("PICK BASS", o1=(1, BASS, 31), o2=(1, CLAV, 12, 0, 0), vcf=(36, 4, 2, 0, 18),
      fe=(0, 10, 4, 14, 0, 8, 4), ae=(0, 18, 14, 22, 6, 6, 4)),
    # the upright: a woody thump that dies away
    P("ACOUSTIC BASS", o1=(1, BASS, 31), o2=(0, SINE, 22, 0, 0), vcf=(26, 2, 2, 0, 10),
      fe=(0, 12, 4, 14, 0, 10, 3), ae=(0, 18, 8, 20, 0, 10, 3)),
    # the classic synth bass: a saw and a square on 16', a quick filter envelope
    P("ANALOG BASS", o1=(0, SAW, 31), o2=(0, SQUARE, 24, 0, 2), vcf=(18, 10, 1, 0, 22),
      fe=(0, 14, 6, 16, 4, 7, 3), ae=(0, 18, 24, 20, 22, 6, 2)),
    P("ROUND SUB", o1=(0, SINE, 31), o2=(1, SINE, 10, 0, 0), vcf=(40, 0, 1, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 22, 28, 24, 26, 6, 2)),
    P("RESO BASS", o1=(0, SAW, 28), o2=(0, SQUARE, 18, 0, 1), vcf=(16, 18, 1, 0, 24),
      fe=(0, 13, 4, 15, 2, 6, 4), ae=(0, 18, 24, 20, 20, 5, 2)),
    # all eight voices on one bass line
    P("UNISON BASS", o1=(0, SAW, 15), o2=(0, SAW, 14, 0, 4), assign=2, vcf=(20, 6, 1, 0, 20),
      fe=(0, 15, 8, 18, 6, 8, 3), ae=(0, 20, 24, 22, 20, 7, 2)),
    P("WARM BASS", o1=(0, SQUARE, 31), o2=(0, SINE, 20, 0, 0), vcf=(22, 2, 1, 0, 14),
      fe=(0, 16, 10, 18, 6, 8, 2), ae=(0, 20, 26, 22, 24, 6, 2)),

    # 61..68: synth leads
    # the classic mono lead: two saws in unison, a touch of glide, delayed vibrato
    P("CLASSIC LEAD", o1=(1, SAW, 15), o2=(1, SAW, 13, 0, 3), assign=2, porta=3, vcf=(38, 8, 2, 0, 14),
      fe=(0, 20, 20, 22, 16, 12, 2), ae=(0, 31, 31, 31, 31, 12, 1), mg=(0, 21, 18, 2, 0),
      dl=(6, 10, 5, 0, 0, 5), at=(2, 1, 0)),
    P("PULSE SOLO", o1=(1, PULSE, 14), o2=(1, SQUARE, 12, 0, 2), assign=2, porta=2, vcf=(36, 6, 2, 0, 14),
      fe=(0, 18, 18, 20, 14, 10, 2), ae=(0, 31, 31, 31, 31, 10, 1), mg=(0, 21, 18, 2, 0), at=(2, 1, 0)),
    P("HARD SYNC LEAD", o1=(1, SYNC, 14), o2=(1, SAW, 11, 0, 2), assign=2, porta=3, vcf=(42, 6, 2, 0, 12),
      fe=(0, 20, 20, 22, 16, 12, 2), ae=(0, 31, 31, 31, 31, 12, 1), mg=(0, 21, 16, 2, 0),
      dl=(6, 10, 5, 0, 0, 5), at=(2, 1, 0)),
    P("SOFT LEAD", o1=(1, SINE, 15), o2=(1, SQUARE, 8, 0, 1), assign=2, porta=6, vcf=(40, 0, 2, 0, 6),
      fe=(2, 18, 20, 20, 18, 12, 1), ae=(2, 31, 31, 31, 31, 12, 1), mg=(0, 21, 18, 2, 0),
      dl=(7, 6, 6, 0, 0, 6), at=(2, 0, 0)),
    P("FIFTH LEAD", o1=(1, SAW, 14), o2=(1, SAW, 12, 4, 2), assign=2, porta=2, vcf=(36, 8, 2, 0, 14),
      fe=(0, 18, 18, 20, 14, 12, 2), ae=(0, 31, 31, 31, 31, 12, 1), mg=(0, 21, 18, 2, 0), at=(2, 1, 0)),
    # a lead for chords and harmonies: eight voices, saws an octave apart
    P("POLY SOLO", o1=(1, SAW, 31), o2=(2, SAW, 20, 0, 3), vcf=(36, 6, 2, 0, 14),
      fe=(0, 18, 18, 20, 14, 12, 2), ae=(0, 31, 31, 31, 31, 12, 2), mg=(0, 21, 20, 2, 0), at=(2, 1, 0)),
    P("SLIDE LEAD", o1=(1, SQUARE, 15), o2=(2, SAW, 10, 0, 2), assign=2, porta=12, vcf=(38, 8, 2, 0, 12),
      fe=(0, 20, 20, 22, 16, 12, 2), ae=(0, 31, 31, 31, 31, 12, 1), mg=(0, 21, 20, 2, 0),
      dl=(7, 4, 6, 0, 0, 6)),
    P("HORN LEAD", o1=(1, BRASS, 14), o2=(1, SAW, 13, 0, 3), assign=2, porta=2, vcf=(32, 8, 2, 0, 18),
      fe=(4, 18, 18, 20, 14, 12, 3), ae=(2, 31, 31, 31, 31, 12, 1), mg=(0, 21, 20, 2, 0), at=(2, 2, 0)),

    # 71..78: synth pads and plucks
    # the everyday pad: a saw and a pulse, slow in and out, the chorus
    P("STUDIO PAD", o1=(1, SAW, 31), o2=(1, PULSE, 26, 0, 3), vcf=(30, 4, 2, 0, 12),
      fe=(16, 24, 22, 26, 18, 20, 0), ae=(14, 31, 31, 31, 31, 20, 1), dl=CHORUS),
    P("SOFT PAD", o1=(1, SQUARE, 31), o2=(1, SINE, 24, 0, 2), vcf=(30, 0, 2, 0, 8),
      fe=(18, 24, 22, 26, 18, 22, 0), ae=(18, 31, 31, 31, 31, 22, 0), dl=CHORUS),
    P("SWEEPING PAD", o1=(1, SAW, 31), o2=(1, SAW, 26, 0, 4), vcf=(18, 12, 2, 0, 24),
      fe=(24, 28, 24, 30, 20, 24, 0), ae=(16, 31, 31, 31, 31, 22, 0), dl=(7, 8, 7, 3, 6, 7)),
    P("VOICE PAD", o1=(1, CHOIR, 31), o2=(1, SAW, 20, 0, 3), vcf=(34, 2, 2, 0, 6),
      fe=(16, 24, 22, 26, 20, 22, 0), ae=(16, 31, 31, 31, 31, 22, 0), dl=CHORUS),
    P("BELL PAD", o1=(1, STRINGS, 31), o2=(2, BELL, 18, 0, 2), vcf=(40, 0, 2, 0, 6),
      fe=(14, 24, 22, 26, 20, 22, 0), ae=(12, 31, 31, 31, 31, 22, 1), dl=(7, 9, 8, 3, 6, 8)),
    # a bright resonant pluck for arpeggios and chord stabs
    P("BRIGHT PLUCK", o1=(1, SAW, 31), o2=(2, SQUARE, 18, 0, 2), vcf=(28, 10, 2, 0, 24),
      fe=(0, 13, 4, 16, 0, 12, 3), ae=(0, 18, 8, 20, 0, 14, 3), dl=(7, 2, 6, 0, 0, 6)),
    P("SOFT PLUCK", o1=(1, PULSE, 31), o2=(1, SINE, 22, 0, 1), vcf=(30, 4, 2, 0, 18),
      fe=(0, 14, 4, 16, 0, 12, 3), ae=(0, 18, 8, 20, 0, 14, 3), dl=(6, 8, 4, 0, 0, 5)),
    P("ARP PLUCK", o1=(1, SAW, 31), o2=(1, SAW, 20, 0, 2), vcf=(26, 12, 2, 0, 24),
      fe=(0, 11, 4, 13, 0, 9, 3), ae=(0, 14, 10, 16, 0, 9, 2), dl=(7, 1, 7, 0, 0, 7)),

    # 81..88: starting points for programming, one idea each, everything else at rest
    # one saw, filter wide open, organ envelope: the plain oscillator
    P("BASIC SAW", o1=(1, SAW, 31), o2=OSC2_OFF, vcf=(63, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 31, 31, 31, 31, 8, 0)),
    P("BASIC SQUARE", o1=(1, SQUARE, 31), o2=OSC2_OFF, vcf=(63, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 31, 31, 31, 31, 8, 0)),
    P("BASIC SINE", o1=(1, SINE, 31), o2=OSC2_OFF, vcf=(63, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 31, 31, 31, 31, 8, 0)),
    # the filter envelope on its own: closed filter, the envelope sweeping it open and down to a sustain
    P("BASIC SWEEP", o1=(1, SAW, 31), o2=(1, SAW, 24, 0, 2), vcf=(20, 10, 2, 0, 24),
      fe=(0, 20, 14, 22, 10, 12, 2), ae=(0, 31, 31, 31, 31, 10, 1)),
    P("BASIC PAD", o1=(1, SAW, 31), o2=(1, SAW, 24, 0, 3), vcf=(32, 2, 2, 0, 8),
      fe=(16, 24, 24, 26, 22, 20, 0), ae=(16, 31, 31, 31, 31, 20, 0)),
    P("BASIC PLUCK", o1=(1, SAW, 31), o2=OSC2_OFF, vcf=(24, 6, 2, 0, 26),
      fe=(0, 14, 0, 16, 0, 12, 2), ae=(0, 18, 0, 20, 0, 12, 2)),
    P("BASIC BASS", o1=(0, SAW, 31), o2=(0, SQUARE, 20, 0, 1), vcf=(22, 6, 1, 0, 18),
      fe=(0, 14, 6, 16, 4, 6, 2), ae=(0, 31, 31, 31, 31, 6, 1)),
    # white noise alone, filter open: for wind, surf and percussion
    P("BASIC NOISE", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(63, 0, 0, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 31, 31, 31, 31, 8, 0)),
]
