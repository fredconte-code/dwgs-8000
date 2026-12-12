# Copyright (c) 2026 Conte Audio Lab
"""Bank E: TRANCE. The trance of the late 1990s and 2000s: huge detuned unison leads in rhythmic echoes, plucked
arpeggios and gated chords, rolling offbeat basses, lush breakdown pads and strings, acid lines and build-up risers."""
from __future__ import annotations

from preset_kit import (
    BELL,
    BRASS,
    CHOIR,
    CHORUS,
    NARROW,
    ORGAN,
    OSC2_OFF,
    PIANO,
    PULSE,
    SAW,
    SINE,
    SQUARE,
    STRINGS,
    SYNC,
    P,
)

TITLE = "TRANCE"

BANK = [

    # 11..18: the trance signature sounds
    # 11 the opener: eight voices of detuned saws in unison, a gentle glide and late vibrato, a dotted-eighth echo
    P("ANTHEM LEAD", o1=(1, SAW, 15), o2=(1, SAW, 14, 0, 5), assign=2, porta=2, vcf=(44, 6, 2, 0, 10),
      fe=(0, 20, 22, 22, 20, 14, 2), ae=(0, 31, 31, 31, 31, 16, 1), mg=(0, 21, 20, 2, 0),
      dl=(7, 4, 7, 3, 4, 10), at=(2, 1, 0)),
    # the breakdown's arpeggio: a bright detuned pluck repeating a dotted eighth later
    P("UPLIFT PLUCK", o1=(1, SAW, 31), o2=(1, SAW, 24, 0, 4), vcf=(30, 10, 2, 0, 24),
      fe=(0, 13, 4, 15, 0, 11, 3), ae=(0, 17, 8, 19, 0, 13, 3), dl=(7, 4, 8, 0, 0, 9)),
    # the offbeat bass: a short saw and square on 16', a quick filter blip between the kicks
    P("ROLLING BASS", o1=(0, SAW, 31), o2=(0, SQUARE, 22, 0, 1), vcf=(20, 8, 1, 0, 20),
      fe=(0, 12, 4, 14, 2, 6, 3), ae=(0, 15, 12, 17, 6, 5, 2)),
    # the breakdown: wide saws and strings swelling in slowly, through a long echo
    P("BREAKDOWN PAD", o1=(1, SAW, 31), o2=(1, STRINGS, 26, 0, 5), vcf=(30, 4, 2, 0, 14),
      fe=(20, 26, 24, 28, 22, 24, 0), ae=(18, 31, 31, 31, 31, 24, 0), mg=(0, 4, 0, 0, 3),
      dl=(7, 10, 9, 3, 8, 9)),
    # the uplifting chord stab: detuned saws in unison, a sharp filter snap and an eighth-note echo
    P("EUPHORIA STAB", o1=(1, SAW, 15), o2=(1, SAW, 15, 0, 6), assign=2, vcf=(32, 6, 2, 0, 24),
      fe=(0, 16, 10, 18, 4, 12, 3), ae=(0, 20, 18, 22, 4, 13, 3), dl=(6, 11, 6, 0, 0, 8)),
    # the hoover: a saw and a pulse an octave apart, wildly detuned, bending up into every note
    P("HOOVER", o1=(0, SAW, 15), o2=(1, PULSE, 14, 0, 6), assign=2, porta=8, ab=(3, 0, 10, 12),
      vcf=(38, 6, 2, 0, 12), fe=(0, 20, 20, 22, 18, 14, 2), ae=(0, 31, 31, 31, 31, 14, 1),
      mg=(0, 18, 10, 4, 0), dl=(6, 11, 5, 0, 0, 6)),
    # the acid line: one saw, a screaming resonance and a fast filter envelope, velocity for the accents
    P("RESONANT ACID", o1=(0, SAW, 27), o2=(0, SQUARE, 12, 0, 0), vcf=(14, 24, 1, 0, 26),
      fe=(0, 14, 4, 16, 0, 8, 5), ae=(0, 31, 31, 31, 31, 6, 2), dl=(6, 11, 5, 0, 0, 6)),
    # the build-up: white noise through a resonant filter that opens over several seconds, with saws rising beneath
    P("BUILD UP RISER", o1=(1, SAW, 16), o2=(1, SAW, 14, 0, 6), noise=22, ab=(3, 0, 31, 20),
      vcf=(8, 16, 0, 0, 31), fe=(28, 31, 31, 31, 31, 22, 0), ae=(20, 31, 31, 31, 31, 22, 0),
      mg=(1, 6, 0, 0, 4), dl=(7, 4, 8, 0, 0, 8)),

    # 21..28: leads
    # a saw doubled an octave up, unison, soaring with a long glide
    P("SOARING LEAD", o1=(1, SAW, 15), o2=(2, SAW, 12, 0, 4), assign=2, porta=6, vcf=(46, 6, 2, 0, 8),
      fe=(0, 20, 22, 22, 20, 14, 2), ae=(0, 31, 31, 31, 31, 16, 1), mg=(0, 21, 22, 2, 0),
      dl=(7, 4, 7, 3, 4, 9), at=(2, 1, 0)),
    # two saws a fifth apart, eight voices: one finger plays the hook in fifths
    P("FIFTH SAW LEAD", o1=(1, SAW, 15), o2=(1, SAW, 13, 4, 4), assign=2, porta=3, vcf=(40, 8, 2, 0, 12),
      fe=(0, 18, 20, 20, 18, 12, 2), ae=(0, 31, 31, 31, 31, 14, 1), mg=(0, 21, 20, 2, 0),
      dl=(6, 11, 6, 0, 0, 8), at=(2, 1, 0)),
    P("OCTAVE SAW LEAD", o1=(0, SAW, 14), o2=(1, SAW, 15, 0, 5), assign=2, porta=2, vcf=(38, 8, 2, 0, 14),
      fe=(0, 18, 20, 20, 18, 12, 2), ae=(0, 31, 31, 31, 31, 14, 1), mg=(0, 21, 20, 2, 0),
      dl=(7, 4, 6, 0, 0, 8), at=(2, 1, 0)),
    # square and pulse in unison, hollow and woody, for the melodic hook
    P("HOLLOW LEAD", o1=(1, SQUARE, 15), o2=(1, PULSE, 13, 0, 4), assign=2, porta=3, vcf=(38, 6, 2, 0, 12),
      fe=(0, 18, 18, 20, 16, 12, 2), ae=(0, 31, 31, 31, 31, 13, 1), mg=(0, 21, 18, 2, 0),
      dl=(7, 4, 7, 0, 0, 8), at=(2, 1, 0)),
    # hard sync in unison, cutting through the full mix at the drop
    P("SYNC SCREAMER", o1=(1, SYNC, 15), o2=(1, SAW, 13, 0, 5), assign=2, porta=4, vcf=(42, 12, 2, 0, 14),
      fe=(0, 20, 18, 22, 16, 12, 3), ae=(0, 31, 31, 31, 31, 13, 1), mg=(0, 22, 16, 3, 0),
      dl=(6, 11, 6, 0, 0, 7), at=(2, 2, 0)),
    # a vocal lead: the choir wave and a saw, slow vibrato, the echo for its space
    P("CHOIR LEAD", o1=(1, CHOIR, 16), o2=(1, SAW, 12, 0, 3), assign=2, porta=4, vcf=(40, 4, 2, 0, 8),
      fe=(4, 20, 22, 22, 20, 16, 1), ae=(4, 31, 31, 31, 31, 18, 1), mg=(0, 20, 18, 3, 0),
      dl=(7, 6, 8, 3, 6, 9), at=(2, 1, 0)),
    # the long portamento lead: notes slide into each other across the octave
    P("GLIDE SAW LEAD", o1=(1, SAW, 15), o2=(1, SAW, 14, 0, 4), assign=2, porta=14, vcf=(42, 8, 2, 0, 10),
      fe=(0, 20, 22, 22, 20, 14, 2), ae=(0, 31, 31, 31, 31, 15, 1), mg=(0, 21, 24, 3, 0),
      dl=(7, 4, 7, 3, 4, 9), at=(2, 1, 0)),
    # soft sine and saw in a long modulated echo, for the quiet intro melody
    P("ETHEREAL LEAD", o1=(1, SINE, 16), o2=(2, SAW, 8, 0, 3), assign=2, porta=5, vcf=(40, 2, 2, 0, 6),
      fe=(6, 22, 22, 24, 20, 18, 1), ae=(6, 31, 31, 31, 31, 20, 1), mg=(0, 20, 20, 3, 0),
      dl=(7, 8, 10, 3, 8, 10)),

    # 31..38: plucks and arpeggios
    # the classic gated pluck: two detuned saws, a short filter and an eighth-note echo
    P("TRANCE PLUCK", o1=(1, SAW, 31), o2=(1, SAW, 26, 0, 3), vcf=(28, 8, 2, 0, 26),
      fe=(0, 12, 2, 14, 0, 10, 4), ae=(0, 16, 6, 18, 0, 12, 3), dl=(6, 11, 7, 0, 0, 8)),
    # a soft pluck with the echo bouncing several times
    P("ECHO PLUCK", o1=(1, SAW, 31), o2=(1, PULSE, 22, 0, 2), vcf=(26, 6, 2, 0, 22),
      fe=(0, 13, 4, 15, 0, 12, 3), ae=(0, 17, 8, 19, 0, 14, 3), dl=(7, 4, 11, 3, 4, 10)),
    P("BELL ARPEGGIO", o1=(1, BELL, 31), o2=(2, SAW, 14, 0, 2), vcf=(42, 4, 2, 0, 14),
      fe=(0, 16, 6, 18, 0, 14, 3), ae=(0, 20, 10, 22, 0, 16, 4), dl=(7, 4, 8, 0, 0, 9)),
    # resonant and snappy, for sixteenth-note arpeggios
    P("RESO PLUCK", o1=(1, SAW, 28), o2=(1, SQUARE, 20, 0, 2), vcf=(22, 17, 2, 0, 26),
      fe=(0, 11, 2, 13, 0, 9, 4), ae=(0, 15, 6, 17, 0, 10, 3), dl=(6, 11, 6, 0, 0, 7)),
    P("SQUARE ARP", o1=(1, SQUARE, 31), o2=(2, SQUARE, 18, 0, 2), vcf=(32, 6, 2, 0, 18),
      fe=(0, 12, 4, 14, 0, 10, 3), ae=(0, 16, 8, 18, 0, 11, 3), dl=(7, 4, 7, 0, 0, 8)),
    # two saws an octave apart: each note an octave jump, the arpeggio's sparkle
    P("OCTAVE PLUCK", o1=(1, SAW, 31), o2=(2, SAW, 22, 0, 3), vcf=(30, 8, 2, 0, 24),
      fe=(0, 12, 4, 14, 0, 10, 3), ae=(0, 16, 8, 18, 0, 12, 3), dl=(6, 11, 7, 0, 0, 8)),
    # a glassy digital pluck: the sync wave with a narrow pulse, fast and bright
    P("DIGI PLUCK", o1=(1, SYNC, 31), o2=(2, NARROW, 18, 0, 2), vcf=(36, 6, 2, 0, 18),
      fe=(0, 11, 2, 13, 0, 9, 3), ae=(0, 15, 6, 17, 0, 11, 4), dl=(7, 4, 8, 0, 0, 8)),
    # detuned saws with a longer tail, for slow arpeggiated chords
    P("SAW ARPEGGIO", o1=(1, SAW, 31), o2=(1, SAW, 26, 0, 5), vcf=(30, 6, 2, 0, 20),
      fe=(0, 16, 8, 18, 2, 14, 3), ae=(0, 20, 12, 22, 0, 16, 3), dl=(7, 4, 9, 3, 4, 9)),

    # 41..48: basses
    # short and round, on every offbeat
    P("OFFBEAT BASS", o1=(0, SAW, 31), o2=(0, SAW, 22, 0, 2), vcf=(18, 6, 1, 0, 18),
      fe=(0, 11, 4, 13, 2, 5, 3), ae=(0, 14, 10, 16, 4, 4, 2)),
    # a sine sub under the kick, a hint of square for small speakers
    P("TRANCE SUB", o1=(0, SINE, 31), o2=(0, SQUARE, 8, 0, 0), vcf=(36, 0, 1, 0, 4),
      fe=(0, 16, 20, 12, 16, 8, 0), ae=(0, 22, 28, 24, 24, 6, 2)),
    # the sixteenth-note roller: tight filter blip, no tail
    P("ROLLER BASS", o1=(0, SAW, 31), o2=(0, PULSE, 20, 0, 1), vcf=(22, 10, 1, 0, 20),
      fe=(0, 10, 2, 12, 0, 5, 4), ae=(0, 12, 6, 14, 0, 4, 3)),
    # the driving psychedelic bass: a resonant blip for one note repeated in triplets
    P("PSY ROLL BASS", o1=(0, SAW, 28), o2=(0, SQUARE, 18, 0, 1), vcf=(16, 16, 1, 0, 24),
      fe=(0, 9, 2, 11, 0, 5, 4), ae=(0, 11, 4, 13, 0, 4, 3)),
    P("PLUCKED BASS", o1=(0, SAW, 31), o2=(1, SQUARE, 20, 0, 1), vcf=(20, 8, 1, 0, 22),
      fe=(0, 13, 4, 15, 0, 8, 3), ae=(0, 17, 10, 19, 0, 8, 3)),
    # the octave-bouncing bass, its upper octave adding bite
    P("OCTAVE BOUNCE", o1=(0, SAW, 31), o2=(1, SAW, 24, 0, 2), vcf=(22, 8, 2, 0, 18),
      fe=(0, 12, 4, 14, 2, 6, 3), ae=(0, 15, 12, 17, 6, 5, 2)),
    # a full saw sub, the filter mostly closed, for long held notes in the breakdown
    P("SAW SUB BASS", o1=(0, SAW, 31), o2=(0, SINE, 24, 0, 0), vcf=(16, 4, 1, 0, 10),
      fe=(0, 18, 20, 20, 16, 10, 2), ae=(0, 31, 31, 31, 31, 8, 2)),
    # gritty unison bass: eight voices of detuned saws on 16'
    P("GRIT BASS", o1=(0, SAW, 15), o2=(0, PULSE, 14, 0, 4), assign=2, porta=1, vcf=(20, 10, 1, 0, 20),
      fe=(0, 14, 6, 16, 4, 6, 3), ae=(0, 18, 20, 20, 16, 5, 2)),

    # 51..58: pads and strings
    # the breakdown's strings: two string waves, slow bow, the chorus
    P("EPIC STRINGS", o1=(1, STRINGS, 31), o2=(1, SAW, 24, 0, 5), vcf=(38, 2, 2, 0, 8),
      fe=(14, 24, 24, 28, 22, 22, 0), ae=(16, 31, 31, 31, 31, 22, 1), dl=CHORUS),
    # as wide as a poly gets: two saws far apart, slow, in a long modulated echo
    P("WIDE SAW PAD", o1=(1, SAW, 31), o2=(1, SAW, 28, 0, 6), vcf=(32, 4, 2, 0, 12),
      fe=(18, 24, 22, 26, 18, 22, 0), ae=(16, 31, 31, 31, 31, 22, 0), dl=(7, 10, 9, 4, 10, 9)),
    # the trance gate: a square MG chopping the filter in sixteenths
    P("TRANCE GATE", o1=(1, SAW, 31), o2=(1, SAW, 26, 0, 4), vcf=(14, 8, 2, 0, 4),
      fe=(0, 31, 31, 31, 31, 14, 0), ae=(4, 31, 31, 31, 31, 16, 0), mg=(3, 22, 0, 0, 28),
      dl=(6, 11, 5, 0, 0, 6)),
    # an airy choir with a breath of noise
    P("ANGEL PAD", o1=(1, CHOIR, 31), o2=(2, SINE, 18, 0, 3), noise=4, vcf=(40, 2, 2, 0, 6),
      fe=(18, 26, 24, 28, 22, 24, 0), ae=(18, 31, 31, 31, 31, 24, 0), mg=(0, 18, 18, 2, 0),
      dl=(7, 12, 10, 3, 8, 9)),
    # a resonant filter sweeping slowly up and down by itself
    P("FILTER DRIFT", o1=(1, SAW, 28), o2=(1, PULSE, 22, 0, 4), vcf=(22, 16, 2, 0, 10),
      fe=(18, 26, 24, 28, 22, 22, 0), ae=(16, 31, 31, 31, 31, 22, 0), mg=(0, 3, 0, 0, 18),
      dl=(7, 8, 9, 3, 8, 8)),
    P("HEAVEN CHOIR", o1=(1, CHOIR, 31), o2=(1, CHOIR, 22, 0, 4), vcf=(42, 0, 2, 0, 4),
      fe=(0, 31, 31, 31, 31, 20, 0), ae=(20, 31, 31, 31, 31, 24, 0), dl=CHORUS),
    # strings an octave apart, lush and slow, for the long chords before the drop
    P("LUSH STRINGS", o1=(1, STRINGS, 31), o2=(2, STRINGS, 22, 0, 4), vcf=(44, 0, 2, 0, 4),
      fe=(0, 31, 31, 31, 31, 20, 0), ae=(17, 31, 31, 31, 31, 22, 1), mg=(0, 19, 20, 2, 0), dl=CHORUS),
    # the euphoric pad: saws and strings, a filter swell and an eighth echo
    P("EUPHORIC PAD", o1=(1, SAW, 31), o2=(1, STRINGS, 26, 0, 4), vcf=(26, 6, 2, 0, 20),
      fe=(16, 24, 22, 26, 18, 22, 0), ae=(12, 31, 31, 31, 31, 22, 1), dl=(6, 11, 7, 3, 6, 8)),

    # 61..68: stabs and chords
    # a bright poly chord stab, the echo carrying it to the next beat
    P("UPLIFT STAB", o1=(1, SAW, 31), o2=(1, SAW, 28, 0, 5), vcf=(34, 6, 2, 0, 20),
      fe=(0, 15, 8, 17, 2, 12, 3), ae=(0, 18, 14, 20, 0, 12, 3), dl=(7, 4, 6, 0, 0, 8)),
    P("CLUB CHORD", o1=(1, SAW, 31), o2=(1, SQUARE, 22, 0, 3), vcf=(30, 8, 2, 0, 22),
      fe=(0, 13, 6, 15, 0, 10, 3), ae=(0, 16, 10, 18, 0, 10, 3), dl=(6, 11, 6, 0, 0, 7)),
    # the breakdown piano: a struck piano and a soft sine an octave up, a short echo
    P("TRANCE PIANO", o1=(1, PIANO, 31), o2=(2, SINE, 12, 0, 1), vcf=(44, 0, 3, 0, 12),
      fe=(0, 22, 10, 24, 0, 16, 3), ae=(0, 25, 18, 27, 0, 16, 5), dl=(7, 4, 6, 0, 0, 7)),
    # a fifth stacked on every note, one finger for the power chord
    P("POWER STAB", o1=(1, SAW, 31), o2=(1, SAW, 24, 4, 3), vcf=(30, 6, 2, 0, 22),
      fe=(0, 14, 6, 16, 0, 10, 3), ae=(0, 17, 12, 19, 0, 10, 3), dl=(6, 11, 5, 0, 0, 7)),
    P("DETUNE STAB", o1=(1, SAW, 15), o2=(1, SAW, 15, 0, 6), assign=2, vcf=(30, 8, 2, 0, 22),
      fe=(0, 13, 6, 15, 0, 10, 3), ae=(0, 16, 10, 18, 0, 10, 3), dl=(7, 4, 7, 0, 0, 8)),
    # a stab that stutters: the square MG gating the filter while it decays
    P("STUTTER STAB", o1=(1, SAW, 31), o2=(1, PULSE, 24, 0, 4), vcf=(20, 8, 2, 0, 24),
      fe=(0, 18, 10, 20, 0, 12, 3), ae=(0, 20, 14, 22, 0, 12, 3), mg=(3, 23, 0, 0, 24),
      dl=(6, 11, 5, 0, 0, 6)),
    # the hoover as a stab: brass and a pulse bending up, wide in unison
    P("HOOVER STAB", o1=(0, BRASS, 15), o2=(1, PULSE, 14, 0, 6), assign=2, ab=(3, 0, 8, 10),
      vcf=(34, 6, 2, 0, 18), fe=(0, 16, 10, 18, 4, 12, 3), ae=(0, 20, 18, 22, 4, 12, 2),
      mg=(0, 18, 0, 3, 0), dl=(6, 11, 5, 0, 0, 6)),
    # a minor-third organ stab for the darker tracks
    P("DARK STAB", o1=(1, ORGAN, 31), o2=(1, SAW, 22, 1, 3), vcf=(26, 8, 2, 0, 20),
      fe=(0, 14, 6, 16, 0, 10, 3), ae=(0, 17, 10, 19, 0, 11, 3), dl=(7, 4, 6, 0, 0, 7)),

    # 71..78: acid and sequences
    # the squelch: the resonance almost singing, the envelope wide open on accents
    P("ACID SQUELCH", o1=(0, SAW, 26), o2=OSC2_OFF, vcf=(12, 26, 1, 0, 28),
      fe=(0, 13, 2, 15, 0, 6, 6), ae=(0, 31, 31, 31, 31, 5, 2), dl=(6, 11, 5, 0, 0, 6)),
    # the acid at its loudest: square wave, resonance up to the edge, a long filter decay
    P("ACID SCREAM", o1=(1, SQUARE, 24), o2=(1, SAW, 12, 0, 1), vcf=(18, 28, 1, 0, 26),
      fe=(0, 16, 6, 18, 2, 8, 5), ae=(0, 31, 31, 31, 31, 6, 2), dl=(7, 4, 6, 0, 0, 7), at=(0, 2, 0)),
    # the sliding acid line: mono in unison, notes glide when played legato
    P("ACID GLIDE", o1=(0, SAW, 16), o2=(0, SAW, 10, 0, 1), assign=2, porta=6, vcf=(14, 22, 1, 0, 26),
      fe=(0, 14, 4, 16, 0, 6, 5), ae=(0, 31, 31, 31, 31, 6, 2), dl=(6, 11, 5, 0, 0, 6)),
    P("RUBBER ACID", o1=(0, PULSE, 26), o2=(0, SAW, 14, 0, 1), vcf=(16, 20, 1, 0, 24),
      fe=(0, 11, 2, 13, 0, 6, 5), ae=(0, 16, 14, 18, 8, 5, 2)),
    # a rolling sequence: saw and square a fifth apart, tight, for the sequencer
    P("ROLLING SEQ", o1=(1, SAW, 31), o2=(1, SQUARE, 20, 4, 2), vcf=(28, 10, 2, 0, 22),
      fe=(0, 11, 2, 13, 0, 7, 3), ae=(0, 14, 8, 16, 0, 7, 2), dl=(6, 11, 6, 0, 0, 7)),
    # the psychedelic sequence: a resonant zap on every sixteenth
    P("PSY SEQUENCE", o1=(1, SAW, 31), o2=(1, SYNC, 20, 0, 2), vcf=(27, 16, 2, 0, 26),
      fe=(0, 10, 2, 12, 0, 6, 4), ae=(0, 15, 10, 16, 0, 6, 3), mg=(0, 6, 0, 0, 6), dl=(7, 4, 7, 0, 0, 7)),
    P("TRANCE SEQ", o1=(1, PULSE, 31), o2=(1, SAW, 22, 0, 3), vcf=(26, 12, 2, 0, 22),
      fe=(0, 12, 4, 14, 0, 8, 3), ae=(0, 15, 8, 17, 0, 8, 3), dl=(7, 4, 8, 3, 4, 8)),
    # a sixteenth-note saw line whose filter breathes slowly over the bars
    P("SIXTEENTH SAW", o1=(1, SAW, 31), o2=(1, SAW, 22, 0, 2), vcf=(24, 12, 2, 0, 20),
      fe=(0, 11, 2, 13, 0, 7, 3), ae=(0, 14, 6, 16, 0, 7, 2), mg=(0, 4, 0, 0, 14), dl=(6, 11, 6, 0, 0, 7)),

    # 81..88: effects, sweeps and risers
    # white noise whose filter opens over eight bars
    P("NOISE RISER", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(6, 14, 0, 0, 31),
      fe=(30, 31, 31, 31, 31, 24, 0), ae=(22, 31, 31, 31, 31, 24, 0), mg=(1, 8, 0, 0, 3),
      dl=(7, 4, 8, 0, 0, 8)),
    # pitch climbing from far below into the note, the filter opening with it
    P("SWEEP UP", o1=(1, SAW, 15), o2=(1, SAW, 14, 0, 5), assign=2, ab=(3, 0, 31, 31),
      vcf=(16, 12, 2, 0, 24), fe=(28, 31, 31, 31, 31, 18, 0), ae=(8, 31, 31, 31, 31, 18, 0),
      dl=(7, 4, 7, 0, 0, 8)),
    # the opposite: pitch falling into the note while the filter closes, for after the peak
    P("DOWNLIFTER", o1=(1, SAW, 15), o2=(1, SAW, 14, 0, 5), assign=2, ab=(3, 1, 30, 31), noise=8,
      vcf=(40, 10, 2, 1, 22), fe=(0, 28, 0, 30, 0, 22, 0), ae=(0, 28, 10, 30, 0, 22, 0),
      dl=(7, 6, 9, 0, 0, 9)),
    # a resonant noise wash, swept slowly by the MG, for the backgrounds of a breakdown
    P("NOISE WASH", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(30, 18, 0, 0, 10),
      fe=(18, 28, 24, 30, 22, 26, 0), ae=(18, 31, 31, 31, 31, 26, 0), mg=(0, 4, 0, 0, 20),
      dl=(7, 10, 10, 3, 10, 9)),
    # a laser climbing fast and repeating itself through the echo
    P("LASER RISE", o1=(2, SYNC, 31), o2=(2, SQUARE, 16, 4, 3), ab=(3, 0, 22, 31), vcf=(42, 14, 2, 0, 12),
      fe=(0, 24, 20, 26, 16, 18, 0), ae=(0, 26, 20, 28, 0, 20, 0), mg=(1, 14, 0, 6, 0),
      dl=(7, 4, 11, 0, 0, 10)),
    # the drop's impact: a sine falling fast, noise and a long echo tail
    P("IMPACT BOOM", o1=(0, SINE, 31), o2=(0, SAW, 14, 0, 2), noise=18, ab=(3, 1, 18, 28),
      vcf=(32, 6, 0, 0, 18), fe=(0, 22, 8, 26, 0, 24, 2), ae=(0, 26, 18, 28, 0, 26, 2),
      dl=(7, 12, 8, 0, 0, 8)),
    # a saw whose pitch dives an octave and more, the MG pulling it down over and over
    P("PITCH DIVE", o1=(1, SAW, 31), o2=(1, SQUARE, 20, 4, 4), vcf=(36, 10, 2, 0, 12),
      fe=(0, 31, 31, 31, 31, 14, 0), ae=(0, 31, 31, 31, 31, 14, 0), mg=(2, 8, 0, 31, 8),
      dl=(7, 4, 8, 0, 0, 8)),
    # the outro: bells a fifth apart dissolving into a long modulated echo
    P("OUTRO ECHOES", o1=(1, BELL, 31), o2=(1, SINE, 18, 4, 3), vcf=(46, 2, 2, 0, 6),
      fe=(0, 24, 12, 26, 2, 24, 2), ae=(0, 27, 16, 28, 0, 26, 3), mg=(0, 8, 0, 2, 0),
      dl=(7, 13, 13, 3, 8, 11)),
]
