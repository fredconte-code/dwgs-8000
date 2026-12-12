# Copyright (c) 2026 Conte Audio Lab
"""Bank G: CHIPTUNE. The sound chips of the early video games: square and pulse leads with a late vibrato,
triangle-like basses, fast plucks for arpeggios, noise drums and the effects of jumps, coins, lasers and power-ups."""
from __future__ import annotations

from preset_kit import (
    BELL,
    CHORUS,
    NARROW,
    ORGAN_EG,
    OSC2_OFF,
    PULSE,
    SINE,
    SQUARE,
    P,
)

TITLE = "CHIPTUNE"

BANK = [

    # 11..18: the chip's signature sounds
    # 11 the opener: a square and a pulse an octave apart, all voices stacked, a vibrato that comes in late, a slap echo
    P("PIXEL HERO", o1=(1, SQUARE, 15), o2=(2, PULSE, 13, 0, 2), assign=2, porta=2, vcf=(54, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 31, 31, 31, 31, 6, 1), mg=(0, 21, 16, 3, 0),
      dl=(6, 8, 4, 0, 0, 6)),
    # the triangle channel's bass: a pure sine two octaves down, gated
    P("TRIANGLE BASS", o1=(0, SINE, 31), o2=OSC2_OFF, vcf=(46, 0, 1, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 20, 28, 24, 26, 4, 1)),
    # a thin pulse plucked short, for the fast broken chords the chips played in place of polyphony
    P("PULSE ARP", o1=(1, NARROW, 31), o2=(2, PULSE, 20, 0, 0), vcf=(52, 0, 2, 0, 6),
      fe=(0, 12, 4, 14, 0, 6, 2), ae=(0, 13, 6, 15, 0, 6, 2)),
    # the coin: two high squares leaping up into the note, ringing briefly
    P("COIN GRAB", o1=(2, SQUARE, 31), o2=(2, PULSE, 22, 0, 1), ab=(3, 0, 4, 12), vcf=(58, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 10, 0), ae=(0, 20, 12, 22, 0, 12, 0)),
    # the power-up: a square rising in fast repeated sweeps (a saw-up MG on the pitch) while bending up
    P("POWER UP", o1=(1, SQUARE, 31), o2=(2, SQUARE, 20, 0, 1), ab=(3, 0, 20, 20), vcf=(56, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 10, 0), ae=(0, 23, 20, 24, 0, 10, 0), mg=(1, 26, 0, 20, 0)),
    # a bright square-and-pulse pad, a touch of chorus for width
    P("CHIP PAD", o1=(1, SQUARE, 31), o2=(1, PULSE, 24, 0, 3), vcf=(50, 0, 2, 0, 4),
      fe=(6, 24, 24, 26, 24, 14, 0), ae=(6, 31, 31, 31, 31, 14, 1), dl=CHORUS),
    # the chip trill: a square MG flipping the pitch fast, the arpeggio effect on one key
    P("TRILL LEAD", o1=(1, PULSE, 31), o2=(1, SQUARE, 20, 0, 1), vcf=(54, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 31, 31, 31, 31, 6, 1), mg=(3, 25, 0, 12, 0)),
    # the laser: a pulse falling from far above, fast
    P("LASER SHOT", o1=(2, PULSE, 31), o2=(2, NARROW, 22, 0, 3), ab=(3, 1, 10, 28), vcf=(56, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 18, 10, 20, 0, 8, 0)),

    # 21..28: square and pulse leads
    # the plain square, gated, vibrato after a moment
    P("PURE SQUARE", o1=(1, SQUARE, 31), o2=OSC2_OFF, vcf=(54, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 31, 31, 31, 31, 6, 1), mg=(0, 21, 18, 2, 0)),
    P("HALF PULSE", o1=(1, PULSE, 31), o2=OSC2_OFF, vcf=(54, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 31, 31, 31, 31, 6, 1), mg=(0, 21, 18, 2, 0)),
    # the narrowest pulse: nasal and buzzy
    P("THIN PULSE", o1=(1, NARROW, 31), o2=OSC2_OFF, vcf=(52, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 31, 31, 31, 31, 6, 1), mg=(0, 21, 18, 2, 0)),
    # two pulse widths slightly apart, their beating like a moving pulse width
    P("PWM LEAD", o1=(1, PULSE, 31), o2=(1, NARROW, 24, 0, 2), vcf=(52, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 31, 31, 31, 31, 8, 1), mg=(0, 20, 18, 2, 0)),
    P("OCTAVE SQUARE", o1=(1, SQUARE, 31), o2=(2, SQUARE, 22, 0, 1), vcf=(54, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 31, 31, 31, 31, 6, 1), mg=(0, 21, 16, 2, 0)),
    # one voice gliding, all eight stacked
    P("GLIDE SQUARE", o1=(1, SQUARE, 15), o2=(1, PULSE, 13, 0, 1), assign=2, porta=8, vcf=(52, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 31, 31, 31, 31, 8, 1), mg=(0, 21, 18, 2, 0), at=(2, 0, 0)),
    P("ECHO SQUARE", o1=(1, SQUARE, 31), o2=(2, NARROW, 20, 0, 2), vcf=(52, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 31, 31, 31, 31, 8, 1), mg=(0, 21, 18, 2, 0),
      dl=(7, 2, 5, 0, 0, 8)),
    # every note scooped up a little into pitch
    P("SCOOP PULSE", o1=(1, PULSE, 31), o2=(1, SQUARE, 22, 0, 1), ab=(3, 0, 6, 5), vcf=(52, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 31, 31, 31, 31, 8, 1), mg=(0, 21, 18, 2, 0)),

    # 31..38: basses
    P("TRI OCTAVE BASS", o1=(0, SINE, 31), o2=(1, SINE, 20, 0, 0), vcf=(46, 0, 1, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 20, 28, 24, 26, 4, 1)),
    P("SQUARE BASS", o1=(0, SQUARE, 31), o2=(1, SINE, 20, 0, 0), vcf=(40, 0, 1, 0, 6),
      fe=(0, 16, 20, 18, 16, 6, 1), ae=(0, 20, 28, 24, 26, 4, 1)),
    P("PULSE BASS", o1=(0, PULSE, 31), o2=(0, NARROW, 22, 0, 1), vcf=(40, 0, 1, 0, 6),
      fe=(0, 16, 20, 18, 16, 6, 1), ae=(0, 20, 28, 24, 26, 4, 1)),
    # short and round, for bouncing eighths
    P("BLIP BASS", o1=(0, SINE, 31), o2=(0, SQUARE, 20, 0, 0), vcf=(38, 0, 1, 0, 10),
      fe=(0, 12, 4, 14, 0, 6, 2), ae=(0, 15, 8, 17, 0, 6, 2)),
    # every note dropping a little into pitch
    P("SLIDE BASS", o1=(0, SQUARE, 31), o2=(0, SINE, 24, 0, 0), ab=(3, 1, 6, 8), vcf=(40, 0, 1, 0, 4),
      fe=(0, 16, 20, 18, 16, 6, 1), ae=(0, 20, 26, 24, 24, 4, 1)),
    P("OCTAVE BOUNCE", o1=(0, SQUARE, 31), o2=(1, SQUARE, 20, 0, 1), vcf=(42, 0, 1, 0, 6),
      fe=(0, 13, 6, 15, 2, 6, 2), ae=(0, 16, 14, 18, 6, 5, 2)),
    # a sine with a kick's pitch drop and a click of noise on each note
    P("PUNCH BASS", o1=(0, SINE, 31), o2=(0, SQUARE, 20, 0, 0), noise=4, ab=(3, 1, 4, 14),
      vcf=(40, 0, 1, 0, 8), fe=(0, 10, 4, 12, 0, 6, 2), ae=(0, 18, 20, 22, 14, 5, 2)),
    # the octave trill on a bass note, the chips' way of filling the low end
    P("TRILL BASS", o1=(0, SINE, 31), o2=(0, PULSE, 20, 0, 0), vcf=(42, 0, 1, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 20, 28, 24, 26, 4, 1), mg=(3, 22, 0, 16, 0)),

    # 41..48: arpeggios and plucks
    P("CHIP ARP", o1=(1, SQUARE, 31), o2=(1, PULSE, 22, 0, 1), vcf=(52, 0, 2, 0, 6),
      fe=(0, 11, 4, 13, 0, 5, 2), ae=(0, 12, 4, 14, 0, 5, 2)),
    # a tiny high blip
    P("BLIP", o1=(2, SINE, 31), o2=(2, SQUARE, 20, 0, 0), vcf=(56, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 4, 0), ae=(0, 10, 2, 12, 0, 4, 2)),
    P("PLINK", o1=(2, NARROW, 31), o2=(1, PULSE, 20, 0, 1), vcf=(54, 0, 2, 0, 4),
      fe=(0, 10, 4, 12, 0, 6, 2), ae=(0, 12, 4, 14, 0, 6, 2)),
    # a longer ring, a harp from a cartridge
    P("CHIP HARP", o1=(1, PULSE, 31), o2=(2, SINE, 22, 0, 0), vcf=(50, 0, 2, 0, 8),
      fe=(0, 18, 8, 20, 0, 14, 2), ae=(0, 20, 10, 22, 0, 16, 3)),
    P("FIFTH ARP", o1=(1, SQUARE, 31), o2=(1, SQUARE, 22, 4, 0), vcf=(52, 0, 2, 0, 6),
      fe=(0, 12, 4, 14, 0, 6, 2), ae=(0, 13, 6, 15, 0, 6, 2)),
    P("STAB SQUARE", o1=(1, SQUARE, 31), o2=(2, PULSE, 22, 0, 1), vcf=(50, 0, 2, 0, 8),
      fe=(0, 8, 2, 10, 0, 4, 3), ae=(0, 9, 2, 11, 0, 4, 3)),
    # a pluck with an echo a dotted eighth later at 120 BPM
    P("ECHO PLUCK", o1=(1, PULSE, 31), o2=(2, SQUARE, 20, 0, 1), vcf=(50, 0, 2, 0, 6),
      fe=(0, 12, 4, 14, 0, 8, 2), ae=(0, 14, 6, 16, 0, 8, 2), dl=(7, 1, 6, 0, 0, 8)),
    P("CHIME BLIP", o1=(2, SINE, 31), o2=(2, BELL, 20, 0, 0), vcf=(56, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 10, 0), ae=(0, 16, 6, 18, 0, 12, 3)),

    # 51..58: bright chords and pads
    P("SQUARE PAD", o1=(1, SQUARE, 31), o2=(1, SQUARE, 26, 0, 3), vcf=(50, 0, 2, 0, 4),
      fe=(10, 24, 24, 26, 24, 16, 0), ae=(10, 31, 31, 31, 31, 16, 1), dl=CHORUS),
    P("PULSE PAD", o1=(1, PULSE, 31), o2=(1, NARROW, 24, 0, 3), vcf=(48, 0, 2, 0, 4),
      fe=(10, 24, 24, 26, 24, 16, 0), ae=(10, 31, 31, 31, 31, 16, 1), dl=CHORUS),
    # squares in octaves, gated like an organ
    P("CHIP ORGAN", o1=(1, SQUARE, 31), o2=(2, SQUARE, 22, 0, 0), vcf=(52, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=ORGAN_EG),
    # a major third on each key: one finger, a major chord's top
    P("THIRD STAB", o1=(1, SQUARE, 31), o2=(1, PULSE, 24, 2, 0), vcf=(50, 0, 2, 0, 6),
      fe=(0, 14, 8, 16, 0, 8, 2), ae=(0, 16, 12, 18, 0, 8, 2)),
    P("FIFTH PAD", o1=(1, PULSE, 31), o2=(1, SQUARE, 22, 4, 2), vcf=(48, 0, 2, 0, 4),
      fe=(8, 24, 24, 26, 24, 16, 0), ae=(8, 31, 31, 31, 31, 16, 1)),
    # a high sine sparkling over a pulse, a slight shimmer
    P("TWINKLE PAD", o1=(1, PULSE, 31), o2=(2, SINE, 22, 0, 1), vcf=(50, 0, 2, 0, 4),
      fe=(8, 24, 24, 26, 24, 16, 0), ae=(8, 31, 31, 31, 31, 18, 1), mg=(0, 24, 10, 2, 0), dl=CHORUS),
    # the start screen's chords: square and pulse octaves with a short echo
    P("TITLE SCREEN", o1=(1, SQUARE, 31), o2=(2, PULSE, 22, 0, 2), vcf=(52, 0, 2, 0, 4),
      fe=(4, 22, 22, 24, 22, 14, 0), ae=(4, 31, 31, 31, 31, 14, 1), dl=(6, 10, 5, 0, 0, 6)),
    P("SOFT SINES", o1=(1, SINE, 31), o2=(2, SINE, 20, 0, 1), vcf=(48, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 14, 0), ae=(10, 31, 31, 31, 31, 16, 1), dl=CHORUS),

    # 61..68: more leads and duets (an interval between the oscillators)
    P("FIFTH DUET", o1=(1, SQUARE, 31), o2=(1, PULSE, 24, 4, 0), vcf=(54, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 31, 31, 31, 31, 6, 1), mg=(0, 21, 18, 2, 0)),
    P("FOURTH DUET", o1=(1, PULSE, 31), o2=(1, SQUARE, 24, 3, 0), vcf=(54, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 31, 31, 31, 31, 6, 1), mg=(0, 21, 18, 2, 0)),
    P("THIRD DUET", o1=(1, SQUARE, 31), o2=(1, NARROW, 22, 2, 0), vcf=(54, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 31, 31, 31, 31, 6, 1), mg=(0, 21, 18, 2, 0)),
    P("MINOR DUET", o1=(1, PULSE, 31), o2=(1, NARROW, 22, 1, 0), vcf=(54, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 31, 31, 31, 31, 6, 1), mg=(0, 21, 18, 2, 0)),
    P("OCTAVE DUET", o1=(1, SQUARE, 31), o2=(2, NARROW, 22, 0, 0), vcf=(54, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 31, 31, 31, 31, 6, 1), mg=(0, 21, 18, 2, 0)),
    # a sine lead chirping up into every note
    P("SINE CHIRP", o1=(2, SINE, 31), o2=(1, SINE, 20, 0, 0), ab=(3, 0, 5, 8), vcf=(54, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 31, 31, 31, 31, 8, 1), mg=(0, 22, 14, 3, 0)),
    P("WIDE SQUARES", o1=(1, SQUARE, 31), o2=(1, SQUARE, 26, 0, 6), vcf=(52, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 31, 31, 31, 31, 8, 1), mg=(0, 21, 20, 2, 0)),
    # the last level's lead: a pulse and a square a fifth apart, all voices stacked, a fast vibrato
    P("FINAL BOSS", o1=(1, PULSE, 15), o2=(1, SQUARE, 13, 4, 2), assign=2, porta=3, vcf=(50, 4, 2, 0, 4),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 31, 31, 31, 31, 8, 1), mg=(0, 24, 12, 3, 0),
      dl=(6, 6, 4, 0, 0, 5), at=(2, 0, 0)),

    # 71..78: percussion
    # a sine dropping from far above in a few milliseconds
    P("CHIP KICK", o1=(0, SINE, 31), o2=OSC2_OFF, noise=6, ab=(1, 1, 8, 24), vcf=(40, 0, 1, 0, 10),
      fe=(0, 10, 2, 12, 0, 6, 2), ae=(0, 14, 4, 15, 0, 8, 3)),
    P("NOISE SNARE", o1=(1, SQUARE, 16), o2=OSC2_OFF, noise=31, ab=(1, 1, 6, 16), vcf=(48, 0, 0, 0, 8),
      fe=(0, 12, 4, 14, 0, 8, 2), ae=(0, 14, 6, 16, 0, 9, 3)),
    P("CLOSED HAT", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(63, 0, 0, 0, 0),
      fe=(0, 31, 31, 31, 31, 4, 0), ae=(0, 8, 2, 10, 0, 4, 3)),
    P("OPEN HAT", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(62, 0, 0, 0, 0),
      fe=(0, 31, 31, 31, 31, 10, 0), ae=(0, 16, 8, 18, 0, 12, 3)),
    P("CHIP TOM", o1=(0, SQUARE, 31), o2=(0, SINE, 22, 0, 0), noise=4, ab=(3, 1, 12, 18), vcf=(42, 0, 2, 0, 6),
      fe=(0, 12, 4, 14, 0, 8, 2), ae=(0, 16, 6, 18, 0, 10, 3)),
    # noise through a slightly resonant filter, snapped short
    P("CLAP NOISE", o1=(1, SINE, 0), o2=OSC2_OFF, noise=28, vcf=(46, 10, 0, 0, 6),
      fe=(0, 12, 4, 14, 0, 8, 2), ae=(0, 12, 4, 14, 0, 9, 3)),
    P("CRASH NOISE", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(60, 0, 0, 0, 0),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(0, 22, 12, 24, 0, 18, 3)),
    P("CHIP COWBELL", o1=(2, SQUARE, 31), o2=(2, PULSE, 22, 1, 3), vcf=(52, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 11, 4, 13, 0, 6, 3)),

    # 81..88: game effects
    # the jump: a square sweeping up into the note
    P("JUMP SWEEP", o1=(1, SQUARE, 31), o2=(2, PULSE, 20, 0, 1), ab=(3, 0, 14, 22), vcf=(54, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 18, 10, 20, 0, 8, 0)),
    # a fast trill climbing into the note
    P("EXTRA LIFE", o1=(2, SQUARE, 31), o2=(2, SINE, 22, 0, 0), ab=(3, 0, 22, 14), vcf=(58, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 10, 0), ae=(0, 24, 20, 26, 0, 12, 0), mg=(3, 28, 0, 10, 0)),
    # a narrow pulse falling with a fast wobble
    P("ZAP GUN", o1=(2, NARROW, 31), o2=(1, SQUARE, 20, 0, 4), ab=(3, 1, 8, 31), vcf=(56, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 15, 6, 17, 0, 6, 0), mg=(3, 30, 0, 6, 0)),
    # noise and a low square, a long dark rumble
    P("EXPLOSION", o1=(0, SQUARE, 16), o2=OSC2_OFF, noise=31, ab=(1, 1, 20, 20), vcf=(34, 0, 0, 0, 20),
      fe=(0, 24, 12, 26, 0, 22, 2), ae=(0, 26, 16, 27, 0, 24, 2), mg=(3, 18, 0, 0, 4)),
    # a slow fall from above with a downward-sawing MG
    P("FALLING DOWN", o1=(1, SQUARE, 31), o2=(1, PULSE, 20, 0, 2), ab=(3, 1, 28, 30), vcf=(54, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 10, 0), ae=(0, 31, 31, 31, 31, 10, 0), mg=(2, 18, 0, 8, 0)),
    # rapid rising sweeps from deep below
    P("TELEPORT", o1=(1, SINE, 31), o2=(2, SQUARE, 20, 4, 2), ab=(3, 0, 26, 28), vcf=(56, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 12, 0), ae=(0, 26, 20, 27, 0, 14, 0), mg=(1, 29, 0, 18, 0)),
    # the end: a square sagging down with a slow sad vibrato
    P("GAME OVER", o1=(1, SQUARE, 31), o2=(1, NARROW, 20, 0, 3), ab=(3, 1, 24, 10), vcf=(50, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 12, 0), ae=(0, 27, 24, 28, 0, 14, 0), mg=(0, 12, 6, 4, 0)),
    # the hit: noise and a square dropping, flickering
    P("DAMAGE HIT", o1=(1, SQUARE, 24), o2=OSC2_OFF, noise=20, ab=(1, 1, 10, 26), vcf=(50, 0, 1, 0, 6),
      fe=(0, 14, 6, 16, 0, 8, 2), ae=(0, 16, 8, 18, 0, 8, 2), mg=(3, 30, 0, 14, 0)),
]
