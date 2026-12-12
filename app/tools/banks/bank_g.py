# Copyright (c) 2026 Conte Audio Lab
"""Bank G: HOUSE. House music from the Chicago warehouses and New York garages to deep, French and piano house:
organ basses and stabs, minor-seventh chord stabs, piano chords, acid lines, disco strings, diva choirs and sweeps."""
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

TITLE = "HOUSE"

BANK = [

    # 11..18: the house signatures
    # 11 the opener: the classic house organ, drawbars an octave apart with a bright percussive filter blip; for
    # stabbed minor chords and bass riffs, harder with velocity, in a short room echo
    P("WAREHOUSE ORGAN", o1=(1, ORGAN, 31), o2=(2, ORGAN, 22, 0, 1), vcf=(38, 4, 3, 0, 18),
      fe=(0, 15, 6, 17, 2, 9, 5), ae=(0, 20, 12, 22, 0, 10, 4), dl=(6, 6, 4, 0, 0, 5)),
    # the deep house chord: saw and pulse, filtered low, short, echoed a dotted eighth later at 120 BPM
    P("DEEP CHORD STAB", o1=(1, SAW, 31), o2=(1, PULSE, 24, 0, 3), vcf=(24, 8, 2, 0, 20),
      fe=(0, 15, 6, 17, 0, 11, 4), ae=(0, 18, 10, 20, 0, 12, 4), dl=(7, 7, 7, 3, 4, 8)),
    # the piano house anthem: a bright struck piano doubled an octave up, fully on velocity
    P("HOUSE PIANO", o1=(1, PIANO, 31), o2=(2, PIANO, 20, 0, 1), vcf=(44, 0, 3, 0, 14),
      fe=(0, 20, 10, 22, 2, 14, 4), ae=(0, 24, 14, 26, 0, 14, 5), dl=(6, 4, 3, 0, 0, 4)),
    # the organ bass under the warehouse records: drawbars on 16' with a sine below, a short pluck
    P("ORGAN BASS", o1=(0, ORGAN, 31), o2=(0, SINE, 24, 0, 0), vcf=(30, 2, 1, 0, 14),
      fe=(0, 14, 6, 16, 2, 8, 3), ae=(0, 18, 14, 20, 6, 6, 3)),
    # the acid line: one saw, all voices stacked, the resonance squelching on the accents (velocity), gliding
    P("ACID SQUELCH", o1=(0, SAW, 15), o2=OSC2_OFF, assign=2, porta=3, vcf=(16, 24, 1, 0, 26),
      fe=(0, 13, 4, 15, 0, 8, 6), ae=(0, 31, 31, 31, 31, 6, 2)),
    # the disco strings lifted for a filter-house loop: strings and a saw, quick bow, chorus
    P("DISCO STRINGS", o1=(1, STRINGS, 31), o2=(1, SAW, 24, 0, 4), vcf=(34, 4, 2, 0, 14),
      fe=(8, 22, 20, 24, 16, 16, 2), ae=(6, 31, 31, 31, 31, 16, 2), dl=CHORUS),
    # the diva's "aah" behind the chorus: two choirs, a delayed vibrato
    P("DIVA AAH", o1=(1, CHOIR, 31), o2=(1, CHOIR, 24, 0, 3), vcf=(38, 2, 2, 0, 6),
      fe=(12, 22, 22, 24, 18, 18, 1), ae=(12, 31, 31, 31, 31, 20, 1), mg=(0, 20, 18, 2, 0), dl=CHORUS),
    # the brass hit for the breakdown: brass and saw, bright on the attack, gone in a moment
    P("HOUSE BRASS HIT", o1=(1, BRASS, 31), o2=(1, SAW, 26, 0, 3), vcf=(28, 6, 2, 0, 24),
      fe=(2, 14, 8, 16, 0, 10, 4), ae=(0, 18, 12, 20, 0, 10, 4), dl=(6, 10, 4, 0, 0, 5)),

    # 21..28: basses
    P("WARM HOUSE BASS", o1=(0, SAW, 31), o2=(0, SINE, 24, 0, 1), vcf=(22, 4, 1, 0, 16),
      fe=(0, 15, 8, 18, 4, 8, 3), ae=(0, 20, 24, 22, 20, 6, 2)),
    # a round sine with a touch of square for the deep end
    P("ROUND BASS", o1=(0, SINE, 31), o2=(0, SQUARE, 14, 0, 0), vcf=(30, 0, 1, 0, 8),
      fe=(0, 16, 10, 18, 6, 8, 2), ae=(0, 20, 26, 22, 22, 6, 2)),
    P("PLUCK BASS", o1=(0, SAW, 31), o2=(0, PULSE, 22, 0, 2), vcf=(18, 10, 1, 0, 24),
      fe=(0, 11, 2, 13, 0, 7, 4), ae=(0, 15, 8, 18, 0, 7, 3)),
    P("DEEP HOUSE BASS", o1=(0, SINE, 31), o2=(0, SAW, 20, 0, 1), vcf=(20, 6, 1, 0, 12),
      fe=(0, 18, 10, 20, 4, 10, 2), ae=(0, 22, 26, 24, 22, 8, 2)),
    # short and hollow, for the offbeat eighths
    P("OFFBEAT BASS", o1=(0, SQUARE, 31), o2=(1, SAW, 20, 0, 2), vcf=(24, 8, 1, 0, 18),
      fe=(0, 12, 4, 14, 0, 6, 3), ae=(0, 16, 10, 18, 0, 6, 3)),
    # the New York garage bass: the bass wave and a saw, a rounded pluck
    P("GARAGE BASS", o1=(0, BASS, 31), o2=(0, SAW, 22, 0, 2), vcf=(26, 6, 1, 0, 16),
      fe=(0, 14, 6, 16, 2, 8, 3), ae=(0, 20, 20, 22, 14, 6, 3)),
    # the disco octave bass for sixteenths
    P("DISCO BASS", o1=(0, SAW, 31), o2=(1, SQUARE, 20, 0, 1), vcf=(28, 10, 2, 0, 18),
      fe=(0, 12, 4, 14, 2, 6, 3), ae=(0, 16, 14, 18, 4, 5, 3)),
    P("FAT UNISON BASS", o1=(0, SAW, 15), o2=(0, SAW, 14, 0, 3), assign=2, porta=2, vcf=(20, 8, 1, 0, 20),
      fe=(0, 14, 6, 16, 4, 8, 3), ae=(0, 31, 31, 31, 31, 6, 2)),

    # 31..38: chord stabs
    # the warm minor-seventh stab: two saws, a closing filter, a short echo
    P("MINOR SEVENTH", o1=(1, SAW, 31), o2=(1, SAW, 26, 0, 3), vcf=(22, 6, 2, 0, 18),
      fe=(0, 14, 4, 16, 0, 10, 4), ae=(0, 17, 8, 19, 0, 10, 4), dl=(7, 7, 6, 0, 0, 7)),
    # one key, two notes: the second saw a minor third up, for one-finger riffs
    P("DYAD STAB", o1=(1, SAW, 31), o2=(1, SAW, 24, 1, 2), vcf=(26, 8, 2, 0, 18),
      fe=(0, 13, 4, 15, 0, 9, 4), ae=(0, 16, 8, 18, 0, 9, 4), dl=(6, 15, 5, 0, 0, 6)),
    P("ORGAN STAB", o1=(1, ORGAN, 31), o2=(1, SQUARE, 20, 0, 1), vcf=(36, 6, 3, 0, 18),
      fe=(0, 12, 4, 14, 0, 8, 4), ae=(0, 15, 6, 17, 0, 8, 4)),
    P("PIANO STAB", o1=(1, PIANO, 31), o2=(1, SAW, 20, 0, 2), vcf=(38, 2, 3, 0, 16),
      fe=(0, 14, 6, 16, 0, 10, 4), ae=(0, 16, 6, 18, 0, 10, 5)),
    # dark and resonant, the filter just opening on each hit
    P("FILTERED STAB", o1=(1, PULSE, 30), o2=(1, SAW, 22, 0, 3), vcf=(18, 15, 2, 0, 22),
      fe=(0, 13, 4, 15, 0, 10, 4), ae=(0, 16, 8, 18, 0, 10, 4), dl=(7, 7, 6, 3, 4, 7)),
    # the dub-house chord trailing away in a long modulated echo
    P("DUB CHORD", o1=(1, SQUARE, 31), o2=(1, SAW, 20, 0, 2), vcf=(26, 10, 2, 0, 16),
      fe=(0, 12, 4, 14, 0, 10, 3), ae=(0, 15, 6, 17, 0, 12, 3), dl=(7, 7, 10, 3, 6, 10)),
    P("STRING STAB", o1=(1, STRINGS, 31), o2=(1, SAW, 24, 0, 4), vcf=(30, 4, 2, 0, 20),
      fe=(0, 14, 6, 16, 0, 10, 4), ae=(0, 18, 10, 20, 0, 10, 4), dl=CHORUS),
    P("VOX STAB", o1=(1, CHOIR, 31), o2=(1, SAW, 20, 0, 3), vcf=(34, 6, 2, 0, 16),
      fe=(0, 14, 6, 16, 0, 12, 4), ae=(0, 18, 8, 20, 0, 12, 4), dl=(6, 8, 4, 0, 0, 5)),

    # 41..48: keys
    # the deep house electric piano: tines and a sine, soft and round, chorus
    P("DEEP TINES", o1=(1, EPIANO, 31), o2=(1, SINE, 20, 0, 2), vcf=(40, 0, 2, 0, 10),
      fe=(0, 22, 12, 24, 2, 16, 4), ae=(0, 25, 16, 27, 0, 16, 5), dl=CHORUS),
    # the bright piano of the early-nineties rave anthems
    P("RAVE PIANO", o1=(1, PIANO, 31), o2=(2, PIANO, 22, 0, 2), vcf=(48, 0, 3, 0, 10),
      fe=(0, 18, 10, 20, 2, 14, 4), ae=(0, 22, 14, 24, 0, 14, 5), dl=(6, 15, 4, 0, 0, 5)),
    P("SOUL EPIANO", o1=(1, EPIANO, 31), o2=(2, BELL, 14, 0, 2), vcf=(46, 0, 2, 0, 6),
      fe=(0, 20, 10, 22, 4, 16, 3), ae=(0, 24, 16, 26, 0, 18, 5), dl=CHORUS),
    # the church organ of garage house: drawbars and a sine above, a rotary-like vibrato
    P("GOSPEL ORGAN", o1=(1, ORGAN, 31), o2=(2, SINE, 22, 0, 0), vcf=(48, 0, 3, 0, 8),
      fe=(0, 8, 10, 10, 20, 6, 0), ae=ORGAN_EG, mg=(0, 22, 0, 2, 0), at=(2, 0, 0)),
    P("FULL DRAWBARS", o1=(0, ORGAN, 31), o2=(1, ORGAN, 24, 0, 1), vcf=(46, 0, 3, 0, 4),
      fe=(0, 6, 20, 10, 16, 6, 0), ae=ORGAN_EG, mg=(0, 21, 0, 1, 0)),
    # an electric piano with a reedy bark when played hard
    P("BARK KEYS", o1=(1, EPIANO, 31), o2=(1, REED, 20, 0, 1), vcf=(34, 4, 2, 0, 16),
      fe=(0, 18, 8, 20, 2, 14, 6), ae=(0, 22, 14, 24, 0, 14, 5), dl=CHORUS),
    P("DISCO CLAV", o1=(1, CLAV, 31), o2=(1, PULSE, 20, 0, 1), vcf=(36, 10, 3, 0, 20),
      fe=(0, 11, 4, 14, 0, 7, 5), ae=(0, 16, 12, 20, 0, 7, 4)),
    P("DEEP VIBES", o1=(1, SINE, 31), o2=(2, BELL, 14, 0, 1), vcf=(44, 0, 2, 0, 4),
      fe=(0, 22, 12, 24, 0, 18, 3), ae=(0, 24, 14, 26, 0, 20, 4), mg=(0, 17, 0, 0, 3), dl=(7, 7, 7, 0, 0, 7)),

    # 51..58: pads, strings and choirs
    # the Philadelphia disco strings: two string waves an octave apart, chorus
    P("PHILLY STRINGS", o1=(1, STRINGS, 31), o2=(2, STRINGS, 22, 0, 4), vcf=(42, 0, 2, 0, 6),
      fe=(10, 22, 22, 24, 18, 18, 1), ae=(10, 31, 31, 31, 31, 18, 2), dl=CHORUS),
    P("GOSPEL AAH", o1=(1, CHOIR, 31), o2=(2, CHOIR, 20, 0, 3), vcf=(36, 2, 2, 0, 6),
      fe=(18, 24, 24, 26, 20, 22, 0), ae=(16, 31, 31, 31, 31, 22, 1), mg=(0, 19, 20, 2, 0), dl=CHORUS),
    P("LATE NIGHT PAD", o1=(1, SAW, 31), o2=(1, PULSE, 26, 0, 3), vcf=(24, 6, 2, 0, 12),
      fe=(18, 26, 24, 28, 18, 22, 0), ae=(16, 31, 31, 31, 31, 22, 1), dl=CHORUS),
    # the French house filter: strings whose filter breathes slowly open and shut
    P("FILTER STRINGS", o1=(1, STRINGS, 31), o2=(1, SAW, 24, 0, 4), vcf=(26, 10, 2, 0, 6),
      fe=(14, 24, 24, 26, 20, 20, 0), ae=(12, 31, 31, 31, 31, 20, 1), mg=(0, 4, 0, 0, 16), dl=CHORUS),
    P("HUMMING VOICES", o1=(1, CHOIR, 31), o2=(1, SINE, 22, 0, 2), vcf=(32, 0, 2, 0, 4),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(18, 31, 31, 31, 31, 22, 0), mg=(0, 19, 18, 2, 0), dl=CHORUS),
    # strings and a choir a fifth up, slow, in a long echo
    P("SUNSET FIFTHS", o1=(1, STRINGS, 31), o2=(1, CHOIR, 22, 4, 3), vcf=(34, 2, 2, 0, 8),
      fe=(18, 26, 24, 28, 20, 24, 0), ae=(18, 31, 31, 31, 31, 24, 0), dl=(7, 10, 9, 3, 8, 9)),
    # two saws swelling open over four seconds, for the breakdown
    P("DAWN SWELL", o1=(1, SAW, 31), o2=(1, SAW, 28, 0, 4), vcf=(18, 8, 2, 0, 24),
      fe=(26, 28, 26, 30, 22, 24, 0), ae=(18, 31, 31, 31, 31, 24, 0), dl=CHORUS),
    P("BREATHY AAH", o1=(1, CHOIR, 31), o2=(2, SINE, 14, 0, 2), noise=4, vcf=(34, 2, 2, 0, 6),
      fe=(20, 26, 24, 28, 20, 24, 0), ae=(20, 31, 31, 31, 31, 24, 0), mg=(0, 18, 22, 2, 0),
      dl=(7, 12, 9, 3, 8, 9)),

    # 61..68: leads and acid
    # the acid bassline: one saw, resonance high, accents from velocity, slides
    P("ACID BASSLINE", o1=(0, SAW, 14), o2=OSC2_OFF, assign=2, porta=4, vcf=(14, 24, 1, 0, 24),
      fe=(0, 12, 4, 14, 0, 8, 5), ae=(0, 31, 31, 31, 31, 5, 2)),
    P("SQUARE ACID", o1=(0, SQUARE, 13), o2=OSC2_OFF, assign=2, porta=3, vcf=(16, 22, 1, 0, 22),
      fe=(0, 10, 2, 12, 0, 6, 5), ae=(0, 31, 31, 31, 31, 5, 2)),
    # the acid line an octave up, screaming, the keys' pressure opening it further
    P("ACID SCREAM", o1=(1, SAW, 13), o2=OSC2_OFF, assign=2, porta=5, vcf=(20, 28, 2, 0, 28),
      fe=(0, 18, 10, 20, 8, 10, 4), ae=(0, 31, 31, 31, 31, 8, 1), dl=(7, 7, 7, 0, 0, 7), at=(0, 2, 0)),
    P("ACID WOBBLE", o1=(0, SAW, 14), o2=(0, SQUARE, 10, 0, 1), assign=2, porta=2, vcf=(16, 22, 1, 0, 14),
      fe=(0, 14, 6, 16, 4, 8, 4), ae=(0, 31, 31, 31, 31, 6, 2), mg=(0, 14, 0, 0, 14)),
    P("PEAK TIME LEAD", o1=(1, SAW, 15), o2=(1, PULSE, 13, 0, 3), assign=2, porta=4, vcf=(38, 8, 2, 0, 14),
      fe=(0, 18, 18, 20, 14, 12, 2), ae=(0, 31, 31, 31, 31, 12, 1), mg=(0, 21, 16, 2, 0),
      dl=(6, 15, 6, 0, 0, 6), at=(2, 1, 0)),
    P("ORGAN LEAD", o1=(1, ORGAN, 15), o2=(2, SINE, 12, 0, 1), assign=2, porta=2, vcf=(44, 2, 3, 0, 8),
      fe=(0, 16, 16, 18, 14, 10, 2), ae=(0, 31, 31, 31, 31, 10, 1), mg=(0, 21, 14, 2, 0), at=(2, 0, 0)),
    P("SYNC HOOK", o1=(1, SYNC, 15), o2=(1, SAW, 12, 0, 2), assign=2, porta=3, vcf=(40, 8, 2, 0, 14),
      fe=(0, 16, 14, 18, 10, 10, 3), ae=(0, 31, 31, 31, 31, 10, 1), mg=(0, 21, 18, 2, 0),
      dl=(7, 7, 7, 0, 0, 7)),
    # a vocal-like lead, the filter talking like a voice box, vibrato from the keys' pressure
    P("TALKING LEAD", o1=(1, CHOIR, 15), o2=(1, SAW, 12, 0, 2), assign=2, porta=4, vcf=(28, 14, 2, 0, 16),
      fe=(4, 18, 16, 20, 12, 10, 3), ae=(0, 31, 31, 31, 31, 10, 1), mg=(0, 20, 20, 2, 0), at=(2, 2, 0)),

    # 71..78: plucks and percussion
    # the eighth-note house pluck, resonant, echoed a dotted eighth later
    P("HOUSE PLUCK", o1=(1, SAW, 31), o2=(1, SQUARE, 20, 0, 2), vcf=(24, 12, 2, 0, 24),
      fe=(0, 10, 2, 12, 0, 8, 4), ae=(0, 13, 4, 15, 0, 9, 4), dl=(7, 7, 7, 0, 0, 7)),
    P("DEEP PLUCK", o1=(1, PULSE, 31), o2=(1, SINE, 22, 0, 1), vcf=(20, 8, 2, 0, 20),
      fe=(0, 11, 4, 13, 0, 9, 4), ae=(0, 14, 6, 16, 0, 10, 4), dl=(6, 15, 6, 3, 4, 7)),
    P("STEEL PLUCK", o1=(2, NARROW, 31), o2=(1, SAW, 20, 0, 2), vcf=(40, 6, 3, 0, 14),
      fe=(0, 10, 4, 12, 0, 8, 3), ae=(0, 13, 6, 15, 0, 9, 4)),
    # the claps of a drum machine: noise through a band of the filter, a short echo for the flam
    P("NOISE CLAP", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(44, 6, 0, 0, 10),
      fe=(0, 10, 0, 12, 0, 8, 2), ae=(0, 10, 2, 13, 0, 10, 4), dl=(0, 10, 4, 0, 0, 8)),
    P("TIGHT HAT", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(60, 0, 0, 0, 0),
      fe=(0, 31, 31, 31, 31, 4, 0), ae=(0, 6, 0, 8, 0, 4, 4)),
    P("OPEN HAT", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(58, 4, 0, 0, 0),
      fe=(0, 31, 31, 31, 31, 12, 0), ae=(0, 15, 4, 17, 0, 12, 3)),
    P("NOISE SHAKER", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(54, 2, 0, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(4, 10, 0, 12, 0, 6, 3)),
    # a sine dropping into its pitch, a conga under the groove
    P("SYNTH CONGA", o1=(1, SINE, 31), o2=OSC2_OFF, ab=(1, 1, 6, 10), vcf=(40, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 10, 0), ae=(0, 14, 4, 16, 0, 10, 4)),

    # 81..88: effects and sweeps
    # white noise rising through a resonant filter for eight bars
    P("NOISE RISER", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(10, 18, 0, 0, 31),
      fe=(28, 31, 31, 31, 31, 20, 0), ae=(20, 31, 31, 31, 31, 20, 0), dl=(7, 6, 8, 0, 0, 8)),
    P("DOWNLIFTER", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(12, 16, 0, 0, 31),
      fe=(0, 28, 0, 30, 0, 24, 0), ae=(0, 28, 20, 30, 0, 24, 0), dl=(7, 10, 9, 0, 0, 9)),
    # the French house loop: a saw chord under a slowly sweeping resonant filter
    P("FILTER HOUSE", o1=(1, SAW, 29), o2=(1, SQUARE, 18, 0, 3), vcf=(20, 16, 2, 0, 6),
      fe=(0, 31, 31, 31, 31, 12, 0), ae=(0, 31, 31, 31, 31, 12, 2), mg=(0, 3, 0, 0, 20), dl=CHORUS),
    P("PITCH DIVE", o1=(1, SAW, 31), o2=(1, SAW, 24, 0, 3), ab=(3, 1, 18, 31), vcf=(30, 8, 2, 0, 16),
      fe=(0, 18, 8, 20, 0, 12, 3), ae=(0, 22, 12, 24, 0, 14, 3), dl=(7, 7, 8, 0, 0, 8)),
    P("DUB SIREN", o1=(1, SINE, 31), o2=(2, SQUARE, 14, 0, 0), vcf=(44, 6, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 12, 0), ae=(0, 31, 31, 31, 31, 12, 0), mg=(1, 8, 0, 24, 0),
      dl=(7, 8, 10, 0, 0, 10)),
    P("AIR HORN", o1=(1, BRASS, 31), o2=(1, SAW, 26, 1, 3), ab=(3, 0, 8, 8), vcf=(34, 6, 2, 0, 18),
      fe=(2, 18, 20, 20, 18, 10, 3), ae=(0, 31, 31, 31, 31, 10, 2), mg=(0, 24, 0, 3, 0), dl=(7, 7, 8, 0, 0, 8)),
    # a square and a sine a fifth up, struck once and repeating far into the distance
    P("DUB ECHO", o1=(1, SQUARE, 31), o2=(1, SINE, 20, 4, 2), vcf=(28, 10, 2, 0, 14),
      fe=(0, 12, 4, 14, 0, 10, 3), ae=(0, 15, 6, 17, 0, 12, 3), dl=(7, 12, 13, 2, 6, 11)),
    # the closer: wide saws and a breath of noise swept by the shortest modulated delay, a jet flanger
    P("JET FLANGER", o1=(1, SAW, 31), o2=(1, SAW, 26, 0, 5), noise=6, vcf=(28, 12, 2, 0, 8),
      fe=(12, 24, 22, 26, 18, 20, 0), ae=(10, 31, 31, 31, 31, 20, 0), mg=(0, 2, 0, 0, 14),
      dl=(0, 15, 12, 2, 24, 11)),
]
