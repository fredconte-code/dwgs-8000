# Copyright (c) 2026 Conte Audio Lab
"""Bank F: DARKWAVE. Darkwave, EBM, cold wave and industrial: hard sequenced basses, cold detuned pads, gothic
choirs and organs, harsh resonant leads, clangorous metal and the noise of machines."""
from __future__ import annotations

from preset_kit import (
    BASS,
    BELL,
    CHOIR,
    CHORUS,
    EPIANO,
    NARROW,
    ORGAN,
    ORGAN_EG,
    OSC2_OFF,
    PULSE,
    REED,
    SAW,
    SINE,
    SQUARE,
    STRINGS,
    SYNC,
    P,
)

TITLE = "DARKWAVE"

BANK = [

    # 11..18: the darkwave signature sounds
    # 11 the opener: a choir over a detuned saw an octave down, a slow swell opened by the keys' pressure, a vast echo
    P("BLACK CATHEDRAL", o1=(1, CHOIR, 31), o2=(0, SAW, 26, 0, 4), vcf=(26, 8, 2, 0, 22),
      fe=(18, 26, 22, 28, 18, 24, 2), ae=(14, 31, 31, 31, 31, 24, 1), mg=(0, 4, 0, 0, 4),
      dl=(7, 12, 10, 3, 8, 10), at=(0, 2, 0)),
    # the body-music bass: a saw and a pulse on 16', a hard resonant snap for sequenced eighths
    P("EBM BASS", o1=(0, SAW, 31), o2=(0, PULSE, 24, 0, 1), vcf=(18, 14, 1, 0, 26),
      fe=(0, 12, 4, 14, 0, 6, 4), ae=(0, 14, 10, 16, 6, 5, 3)),
    # struck iron: a bell and a sync wave a minor third apart, out of tune, ringing into the echo
    P("IRON BELL", o1=(1, BELL, 31), o2=(1, SYNC, 20, 1, 5), vcf=(44, 6, 2, 0, 10),
      fe=(0, 20, 8, 22, 0, 18, 3), ae=(0, 24, 12, 26, 0, 22, 4), dl=(7, 9, 9, 2, 6, 9)),
    # the cold-wave pad: strings and a saw detuned wide, a slow filter drift, chorused
    P("FROST PAD", o1=(1, STRINGS, 31), o2=(1, SAW, 26, 0, 6), vcf=(32, 6, 2, 0, 10),
      fe=(20, 26, 24, 28, 20, 24, 0), ae=(18, 31, 31, 31, 31, 24, 0), mg=(0, 3, 0, 0, 5), dl=CHORUS),
    # a harsh sync lead in unison, resonant, gliding, the pressure bringing vibrato and bite
    P("RAZOR SYNC", o1=(1, SYNC, 14), o2=(1, SAW, 12, 0, 4), assign=2, porta=3, vcf=(38, 16, 2, 0, 16),
      fe=(0, 18, 16, 20, 14, 10, 3), ae=(0, 31, 31, 31, 31, 10, 1), mg=(0, 21, 16, 2, 0),
      dl=(6, 10, 6, 0, 0, 6), at=(2, 2, 0)),
    # the gothic organ: drawbars with a fifth from below, a long echo for the nave
    P("GOTHIC ORGAN", o1=(1, ORGAN, 31), o2=(0, ORGAN, 22, 4, 1), vcf=(48, 0, 3, 0, 4),
      fe=(0, 8, 20, 10, 16, 6, 0), ae=ORGAN_EG, mg=(0, 20, 0, 0, 0), dl=(7, 12, 8, 0, 0, 8), at=(2, 0, 0)),
    # a cold resonant arpeggio, plucked, echoed a dotted eighth later
    P("ICE ARPEGGIO", o1=(1, NARROW, 31), o2=(2, SAW, 20, 0, 3), vcf=(30, 13, 2, 0, 24),
      fe=(0, 12, 4, 14, 0, 9, 3), ae=(0, 15, 10, 17, 0, 10, 3), dl=(7, 1, 8, 0, 0, 8)),
    # the abyss: a low saw and a bell a minor third up, hiss, a resonant filter breathing for minutes
    P("ABYSS DRONE", o1=(0, SAW, 28), o2=(0, BELL, 18, 1, 6), noise=6, vcf=(16, 18, 1, 0, 14),
      fe=(22, 28, 24, 30, 20, 26, 0), ae=(20, 31, 31, 31, 31, 28, 0), mg=(0, 3, 0, 0, 12),
      dl=(7, 15, 11, 2, 8, 9)),

    # 21..28: sequenced basses
    # a square and a saw, short and hard, for marching eighths
    P("MARCH BASS", o1=(0, SQUARE, 31), o2=(0, SAW, 24, 0, 2), vcf=(20, 10, 1, 0, 24),
      fe=(0, 11, 4, 13, 0, 5, 4), ae=(0, 13, 10, 15, 4, 4, 3)),
    # the gated staccato: saws an octave apart, resonant, gone almost before it sounds
    P("GATE BASS", o1=(0, SAW, 28), o2=(1, SAW, 20, 0, 1), vcf=(22, 16, 1, 0, 22),
      fe=(0, 10, 2, 12, 0, 4, 4), ae=(0, 11, 6, 12, 0, 3, 3)),
    P("PISTON BASS", o1=(0, PULSE, 31), o2=(0, NARROW, 22, 0, 3), vcf=(18, 12, 1, 0, 26),
      fe=(0, 13, 6, 15, 2, 6, 3), ae=(0, 16, 20, 18, 14, 5, 2)),
    P("SYNC BASS", o1=(0, SYNC, 31), o2=(0, SAW, 22, 0, 2), vcf=(24, 8, 2, 0, 20),
      fe=(0, 12, 6, 14, 2, 6, 3), ae=(0, 15, 16, 17, 10, 5, 2)),
    # a squelching resonant line that the velocity opens
    P("SQUELCH BASS", o1=(0, SAW, 26), o2=(0, SQUARE, 18, 0, 0), porta=3, vcf=(14, 22, 1, 0, 28),
      fe=(0, 13, 4, 15, 0, 6, 5), ae=(0, 18, 24, 20, 18, 5, 2)),
    # rolling sixteenths: a saw and a pulse an octave up, tight
    P("SIXTEENTHS", o1=(0, SAW, 31), o2=(1, PULSE, 20, 0, 2), vcf=(24, 10, 2, 0, 18),
      fe=(0, 11, 3, 13, 0, 5, 3), ae=(0, 13, 8, 15, 2, 4, 2)),
    P("FIFTH BASS", o1=(0, SAW, 31), o2=(0, SAW, 20, 4, 1), vcf=(20, 10, 1, 0, 22),
      fe=(0, 12, 4, 14, 0, 6, 4), ae=(0, 14, 12, 16, 6, 5, 3)),
    # all eight voices on one bass note, a wall for slow sequences
    P("MONOLITH BASS", o1=(0, SAW, 15), o2=(0, SQUARE, 13, 0, 3), assign=2, vcf=(18, 12, 1, 0, 24),
      fe=(0, 12, 4, 14, 2, 6, 3), ae=(0, 16, 20, 18, 14, 5, 2)),

    # 31..38: more basses and drones
    P("SUB PRESSURE", o1=(0, SINE, 31), o2=(0, SAW, 12, 0, 1), vcf=(28, 2, 1, 0, 10),
      fe=(0, 16, 12, 18, 8, 8, 2), ae=(0, 22, 28, 24, 24, 6, 2)),
    # the digital bass wave against a detuned sync: a snarling edge
    P("SNARL BASS", o1=(0, BASS, 31), o2=(0, SYNC, 20, 0, 4), vcf=(22, 12, 1, 0, 20),
      fe=(0, 14, 8, 16, 4, 7, 3), ae=(0, 18, 22, 20, 18, 6, 2)),
    # thick and slow to speak, two dark saws for half notes
    P("TAR BASS", o1=(0, SAW, 31), o2=(0, SAW, 28, 0, 4), vcf=(14, 8, 1, 0, 16),
      fe=(4, 18, 14, 20, 10, 10, 2), ae=(2, 22, 26, 24, 22, 8, 2)),
    # a saw with a bell's clang on top of each note
    P("CLANG BASS", o1=(0, SAW, 31), o2=(1, BELL, 18, 0, 2), vcf=(26, 6, 2, 0, 18),
      fe=(0, 13, 6, 16, 2, 7, 3), ae=(0, 18, 20, 20, 14, 6, 3)),
    # the filter's envelope turned upside down: it closes on the attack and opens as the note holds
    P("INVERSE BASS", o1=(0, SAW, 31), o2=(0, PULSE, 22, 0, 2), vcf=(34, 10, 1, 1, 18),
      fe=(0, 14, 6, 16, 4, 8, 3), ae=(0, 18, 22, 20, 18, 6, 2)),
    # a funeral drone: a low choir and a saw a fifth up, very slow
    P("DIRGE DRONE", o1=(0, CHOIR, 31), o2=(0, SAW, 22, 4, 4), vcf=(24, 8, 1, 0, 12),
      fe=(22, 28, 24, 30, 20, 26, 0), ae=(20, 31, 31, 31, 31, 26, 0), mg=(0, 3, 0, 0, 6),
      dl=(7, 13, 10, 2, 6, 8)),
    # a turbine spinning up: detuned saws, noise and a resonant filter swept by a slow ramp
    P("TURBINE", o1=(0, SAW, 26), o2=(0, SAW, 24, 0, 6), noise=10, vcf=(18, 18, 1, 0, 8),
      fe=(16, 26, 24, 28, 20, 24, 0), ae=(14, 31, 31, 31, 31, 24, 0), mg=(1, 6, 0, 0, 12),
      dl=(7, 10, 8, 0, 0, 7)),
    # under the church: an organ and a square a minor third apart, beating slowly
    P("CATACOMB DRONE", o1=(0, ORGAN, 31), o2=(0, SQUARE, 20, 1, 5), vcf=(22, 10, 1, 0, 10),
      fe=(20, 28, 24, 30, 20, 26, 0), ae=(18, 31, 31, 31, 31, 26, 0), mg=(0, 2, 0, 0, 8),
      dl=(7, 14, 10, 2, 8, 9)),

    # 41..48: cold pads
    # saws detuned as far as they go, the filter drifting, chorused
    P("GLACIER PAD", o1=(1, SAW, 31), o2=(1, SAW, 26, 0, 6), vcf=(30, 6, 2, 0, 12),
      fe=(18, 26, 22, 28, 18, 24, 0), ae=(16, 31, 31, 31, 31, 24, 1), mg=(0, 4, 0, 0, 6), dl=CHORUS),
    # strings and a bell a fifth up, slow, in a long dark echo
    P("POLAR NIGHT", o1=(1, STRINGS, 31), o2=(1, BELL, 18, 4, 3), vcf=(34, 4, 2, 0, 8),
      fe=(20, 26, 24, 28, 20, 24, 0), ae=(18, 31, 31, 31, 31, 26, 0), dl=(7, 12, 10, 3, 8, 9)),
    P("GREY SKIES", o1=(1, PULSE, 31), o2=(1, PULSE, 24, 0, 5), vcf=(26, 6, 2, 0, 10),
      fe=(16, 24, 22, 26, 18, 22, 0), ae=(14, 31, 31, 31, 31, 22, 1), dl=CHORUS),
    # a sweep that falls: the inverted envelope closes the resonant filter over four seconds
    P("WINTER SWEEP", o1=(1, SAW, 28), o2=(1, SAW, 24, 0, 5), vcf=(40, 15, 2, 1, 22),
      fe=(24, 28, 26, 30, 10, 26, 0), ae=(16, 31, 31, 31, 31, 24, 0), dl=(7, 8, 9, 3, 8, 8)),
    # every key a minor third: one finger plays the sad chord
    P("MINOR VEIL", o1=(1, SAW, 31), o2=(1, STRINGS, 22, 1, 3), vcf=(30, 4, 2, 0, 10),
      fe=(16, 24, 22, 26, 18, 22, 0), ae=(14, 31, 31, 31, 31, 22, 1), dl=CHORUS),
    # strings with a hiss in them, the filter wavering
    P("STATIC PAD", o1=(1, STRINGS, 31), o2=(1, PULSE, 22, 0, 4), noise=8, vcf=(30, 8, 2, 0, 12),
      fe=(18, 26, 24, 28, 20, 24, 0), ae=(16, 31, 31, 31, 31, 24, 0), mg=(3, 2, 0, 0, 4),
      dl=(7, 10, 8, 3, 6, 8)),
    P("CONCRETE PAD", o1=(1, NARROW, 31), o2=(0, SAW, 22, 0, 3), vcf=(22, 10, 2, 0, 16),
      fe=(16, 26, 22, 28, 16, 22, 0), ae=(14, 31, 31, 31, 31, 22, 0), dl=CHORUS),
    # a slow lament: a choir and strings, vibrato that comes in late
    P("LAMENT PAD", o1=(1, CHOIR, 31), o2=(1, STRINGS, 24, 0, 4), vcf=(34, 2, 2, 0, 8),
      fe=(20, 26, 24, 28, 20, 24, 0), ae=(19, 31, 31, 31, 31, 25, 0), mg=(0, 19, 22, 2, 0),
      dl=(7, 11, 9, 3, 6, 9)),

    # 51..58: choirs and organs
    # a choir doubled an octave up, slow, in the echo's long hall
    P("REQUIEM CHOIR", o1=(1, CHOIR, 31), o2=(2, CHOIR, 20, 0, 3), vcf=(38, 2, 2, 0, 6),
      fe=(18, 24, 24, 28, 20, 22, 0), ae=(18, 31, 31, 31, 31, 24, 0), mg=(0, 19, 18, 2, 0),
      dl=(7, 13, 10, 3, 8, 10)),
    # low male voices: a choir on 16' with a sine under it
    P("MONK VOICES", o1=(0, CHOIR, 31), o2=(1, SINE, 20, 0, 2), vcf=(30, 4, 1, 0, 6),
      fe=(16, 24, 24, 28, 20, 22, 0), ae=(16, 31, 31, 31, 31, 22, 0), mg=(0, 18, 20, 2, 0),
      dl=(7, 12, 9, 3, 6, 9)),
    # a ghostly choir with a bell inside it and a breath of noise, wavering
    P("SPECTRAL VOX", o1=(1, CHOIR, 31), o2=(2, BELL, 14, 0, 4), noise=4, vcf=(36, 6, 2, 0, 8),
      fe=(18, 26, 24, 28, 20, 24, 0), ae=(16, 31, 31, 31, 31, 24, 0), mg=(0, 6, 0, 3, 4),
      dl=(7, 14, 11, 4, 10, 10)),
    # the full organ: drawbars on 8', 4' and the fifth, a little click
    P("ABBEY ORGAN", o1=(1, ORGAN, 31), o2=(2, ORGAN, 22, 4, 1), vcf=(52, 0, 3, 0, 6),
      fe=(0, 6, 18, 10, 14, 6, 0), ae=ORGAN_EG, dl=(7, 13, 9, 0, 0, 9)),
    # a slow funeral organ: an organ and a reed, swelling in, a slow vibrato
    P("FUNERAL ORGAN", o1=(1, ORGAN, 31), o2=(0, REED, 20, 0, 2), vcf=(40, 2, 2, 0, 4),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(10, 31, 31, 31, 31, 18, 0), mg=(0, 16, 0, 2, 0),
      dl=(7, 12, 9, 0, 0, 9)),
    # a small dark organ, square-toned, for the crypt
    P("CRYPT ORGAN", o1=(1, SQUARE, 31), o2=(0, ORGAN, 22, 0, 1), vcf=(36, 2, 3, 0, 4),
      fe=(0, 8, 20, 10, 16, 6, 0), ae=ORGAN_EG, mg=(0, 21, 0, 0, 0), at=(2, 0, 0)),
    # the choir swelling under the keys' pressure, the filter wandering
    P("PHANTOM CHOIR", o1=(1, CHOIR, 31), o2=(1, CHOIR, 24, 0, 5), vcf=(28, 8, 2, 0, 16),
      fe=(20, 26, 24, 28, 18, 24, 0), ae=(18, 31, 31, 31, 31, 24, 0), mg=(0, 5, 0, 0, 6),
      dl=(7, 10, 9, 3, 8, 9), at=(0, 2, 1)),
    # a reed organ wheezing in a cold chapel
    P("DARK HARMONIUM", o1=(1, REED, 31), o2=(0, ORGAN, 20, 0, 2), noise=3, vcf=(34, 2, 2, 0, 6),
      fe=(4, 20, 20, 22, 18, 10, 0), ae=(6, 31, 31, 31, 31, 12, 0), mg=(0, 18, 0, 2, 0)),

    # 61..68: leads
    # saws in unison through a resonant filter, harsh and wide
    P("HARSH SAW", o1=(1, SAW, 13), o2=(1, SAW, 12, 0, 5), assign=2, porta=3, vcf=(36, 18, 2, 0, 16),
      fe=(0, 18, 16, 20, 14, 10, 3), ae=(0, 31, 31, 31, 31, 10, 1), mg=(0, 21, 16, 2, 0),
      dl=(6, 10, 6, 0, 0, 6), at=(2, 2, 0)),
    # a wailing lead that bends up into each note
    P("WAIL LEAD", o1=(1, PULSE, 15), o2=(1, SAW, 13, 0, 3), assign=2, porta=5, ab=(3, 0, 12, 10),
      vcf=(38, 10, 2, 0, 12), fe=(0, 20, 20, 22, 16, 12, 2), ae=(0, 31, 31, 31, 31, 12, 1),
      mg=(0, 21, 14, 2, 0), dl=(7, 6, 7, 0, 0, 7), at=(2, 1, 0)),
    # a sync and a narrow pulse with a square wave chopping the filter: a corroded, buzzing edge
    P("CORRODED LEAD", o1=(1, SYNC, 14), o2=(1, NARROW, 12, 0, 4), assign=2, porta=2, vcf=(36, 12, 2, 0, 14),
      fe=(0, 18, 18, 20, 14, 10, 2), ae=(0, 31, 31, 31, 31, 10, 1), mg=(3, 24, 0, 0, 6), at=(2, 1, 0)),
    # a cold sine with a bell an octave up, gliding, in a long echo
    P("ICE LEAD", o1=(1, SINE, 16), o2=(2, BELL, 10, 0, 2), assign=2, porta=6, vcf=(46, 0, 2, 0, 4),
      fe=(0, 31, 31, 31, 31, 10, 0), ae=(0, 31, 31, 31, 31, 14, 1), mg=(0, 20, 20, 2, 0),
      dl=(7, 10, 9, 3, 6, 9)),
    # a minor third under every note, a haunted melody
    P("HAUNT LEAD", o1=(1, SAW, 15), o2=(1, SQUARE, 12, 1, 2), assign=2, porta=4, vcf=(34, 8, 2, 0, 14),
      fe=(0, 20, 20, 22, 16, 12, 2), ae=(0, 31, 31, 31, 31, 14, 1), mg=(0, 20, 18, 2, 0),
      dl=(7, 8, 8, 3, 6, 8)),
    P("BUZZ LEAD", o1=(1, NARROW, 15), o2=(1, NARROW, 14, 0, 4), assign=2, porta=2, vcf=(40, 6, 2, 0, 12),
      fe=(0, 16, 16, 18, 12, 10, 2), ae=(0, 31, 31, 31, 31, 10, 1), mg=(0, 21, 16, 2, 0), at=(2, 1, 0)),
    # a sync lead that slides a long way between notes and dives on the attack
    P("SLIDE SYNC", o1=(1, SYNC, 15), o2=(2, SAW, 10, 0, 3), assign=2, porta=14, ab=(1, 1, 10, 16),
      vcf=(42, 8, 2, 0, 12), fe=(0, 20, 20, 22, 16, 12, 2), ae=(0, 31, 31, 31, 31, 12, 1),
      mg=(0, 21, 18, 2, 0), dl=(6, 10, 6, 0, 0, 6)),
    # the filter on the edge of feedback over two syncs: a shriek
    P("SHRIEK LEAD", o1=(1, SYNC, 13), o2=(2, SYNC, 10, 0, 4), assign=2, porta=4, vcf=(40, 24, 2, 0, 16),
      fe=(0, 22, 18, 24, 14, 12, 3), ae=(0, 31, 31, 31, 31, 12, 1), mg=(0, 22, 12, 3, 0), at=(2, 2, 0)),

    # 71..78: metallic hits and plucks
    # an anvil: a bell and a sync a fourth apart, a pitch drop and a burst of noise, fast decay
    P("ANVIL", o1=(1, BELL, 31), o2=(1, SYNC, 22, 3, 6), noise=8, ab=(3, 1, 4, 12), vcf=(46, 6, 2, 0, 12),
      fe=(0, 14, 4, 18, 0, 12, 4), ae=(0, 18, 8, 22, 0, 16, 5), dl=(6, 12, 5, 0, 0, 6)),
    # a factory stab: sync and saw a fifth apart, short and hard, echoed
    P("FACTORY HIT", o1=(1, SYNC, 31), o2=(1, SAW, 24, 4, 3), vcf=(34, 10, 2, 0, 22),
      fe=(0, 12, 4, 14, 0, 10, 4), ae=(0, 16, 8, 18, 0, 12, 4), dl=(7, 4, 7, 0, 0, 8)),
    P("TIN PLUCK", o1=(2, NARROW, 31), o2=(2, BELL, 20, 0, 2), vcf=(40, 8, 3, 0, 16),
      fe=(0, 12, 4, 14, 0, 10, 3), ae=(0, 15, 6, 17, 0, 12, 4), dl=(7, 2, 7, 0, 0, 7)),
    # two bells a minor third apart and far out of tune: clangorous
    P("CLANGER", o1=(1, BELL, 31), o2=(1, BELL, 22, 1, 6), vcf=(48, 0, 2, 0, 6),
      fe=(0, 22, 10, 24, 2, 20, 2), ae=(0, 25, 14, 27, 0, 24, 4), dl=(7, 10, 10, 2, 6, 10)),
    # a low gong that rings for seconds and swims in the echo
    P("DARK GONG", o1=(0, BELL, 31), o2=(1, SYNC, 16, 2, 6), ab=(3, 1, 8, 6), vcf=(34, 8, 2, 0, 10),
      fe=(0, 26, 14, 28, 4, 26, 2), ae=(0, 28, 18, 29, 0, 27, 3), mg=(0, 8, 0, 2, 0), dl=(7, 13, 11, 2, 8, 10)),
    # a taut wire: a resonant saw pluck
    P("WIRE PLUCK", o1=(1, SAW, 28), o2=(2, PULSE, 20, 0, 2), vcf=(26, 16, 3, 0, 26),
      fe=(0, 12, 3, 14, 0, 10, 4), ae=(0, 16, 6, 18, 0, 12, 4), dl=(6, 10, 5, 0, 0, 6)),
    # an electric piano made cold with a bell, in a slow chorus
    P("COLD KEYS", o1=(1, EPIANO, 31), o2=(2, BELL, 14, 0, 3), vcf=(42, 0, 2, 0, 8),
      fe=(0, 20, 10, 22, 2, 16, 3), ae=(0, 24, 14, 26, 0, 18, 5), dl=CHORUS),
    # splinters of glass: a high bell and a sync, very short, scattered by the echo
    P("GLASS SHARD", o1=(2, BELL, 31), o2=(2, SYNC, 18, 0, 5), vcf=(50, 4, 2, 0, 8),
      fe=(0, 10, 2, 12, 0, 10, 3), ae=(0, 13, 4, 15, 0, 12, 5), dl=(7, 14, 11, 0, 0, 10)),

    # 81..88: noise, percussion and effects
    # a machine kick: a sine falling fast from above, a click from the filter
    P("MACHINE KICK", o1=(0, SINE, 31), o2=OSC2_OFF, ab=(1, 1, 8, 26), vcf=(30, 0, 0, 0, 12),
      fe=(0, 8, 0, 10, 0, 8, 2), ae=(0, 14, 0, 15, 0, 12, 3)),
    # a snare: noise through a mid filter with a low tone falling under it
    P("NOISE SNARE", o1=(1, SINE, 14), o2=OSC2_OFF, noise=31, ab=(1, 1, 6, 14), vcf=(44, 4, 0, 0, 14),
      fe=(0, 10, 2, 12, 0, 10, 3), ae=(0, 12, 4, 14, 0, 11, 4)),
    # a metal hi-hat: noise high up, clipped
    P("STEEL HAT", o1=(2, SYNC, 6), o2=OSC2_OFF, noise=31, vcf=(58, 6, 0, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 8, 0, 9, 0, 6, 4)),
    # a struck pipe: a square and a bell a minor third apart, bending up into the hit
    P("PIPE HIT", o1=(1, SQUARE, 31), o2=(2, BELL, 22, 1, 4), ab=(3, 0, 4, 10), vcf=(40, 10, 2, 0, 16),
      fe=(0, 10, 2, 12, 0, 10, 4), ae=(0, 14, 4, 16, 0, 12, 4), dl=(6, 6, 4, 0, 0, 5)),
    # radio static: noise chopped by a square wave on the resonant filter
    P("RADIO STATIC", o1=(2, SINE, 8), o2=OSC2_OFF, noise=31, vcf=(40, 16, 0, 0, 0),
      fe=(0, 31, 31, 31, 31, 10, 0), ae=(4, 31, 31, 31, 31, 12, 0), mg=(3, 20, 0, 6, 14),
      dl=(6, 8, 6, 0, 0, 6)),
    # steam escaping: noise rising through a resonant filter, slowly
    P("STEAM VENT", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(20, 18, 0, 0, 24),
      fe=(20, 28, 26, 30, 24, 22, 0), ae=(14, 31, 31, 31, 31, 22, 0), mg=(0, 3, 0, 0, 6),
      dl=(7, 12, 8, 2, 8, 8)),
    # a shortwave dial: a sine warbling fast, hiss, an echo far away
    P("SHORTWAVE", o1=(2, SINE, 31), o2=(1, SYNC, 12, 4, 6), noise=10, vcf=(42, 10, 2, 0, 6),
      fe=(0, 31, 31, 31, 31, 16, 0), ae=(6, 31, 31, 31, 31, 18, 0), mg=(0, 28, 0, 20, 6),
      dl=(7, 11, 10, 3, 10, 9)),
    # the closer: a low drone of saws and bells after everything has burned, ash in the air
    P("AFTERMATH", o1=(0, SAW, 28), o2=(1, BELL, 20, 4, 6), noise=5, vcf=(20, 16, 1, 0, 16),
      fe=(24, 30, 26, 30, 22, 28, 0), ae=(22, 31, 31, 31, 31, 30, 0), mg=(0, 2, 0, 3, 10),
      dl=(7, 15, 12, 2, 8, 10)),
]
