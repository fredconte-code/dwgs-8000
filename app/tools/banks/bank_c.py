# Copyright (c) 2026 Conte Audio Lab
"""Bank C: SYNTH POP. The synth-pop and new wave of the 1980s: bright polysynth chords and stabs, sequenced and
octave basses, thin and fat leads, string machines, bell and marimba plucks, choirs and electronic drums."""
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
    PULSE,
    REED,
    SAW,
    SINE,
    SQUARE,
    STRINGS,
    SYNC,
    P,
)

TITLE = "SYNTH POP"

BANK = [

    # 11..18: the synth-pop palette
    # 11 the opener: a saw and a pulse detuned, a bright filter that falls back into the chord, a swirling echo
    P("NEW ROMANTIC", o1=(1, SAW, 31), o2=(1, PULSE, 26, 0, 4), vcf=(30, 7, 2, 0, 22),
      fe=(0, 21, 14, 23, 10, 18, 4), ae=(0, 31, 31, 31, 31, 18, 3), mg=(0, 3, 0, 0, 2),
      dl=(7, 4, 9, 4, 10, 10), at=(0, 2, 0)),
    # the sequenced eighth-note bass: a saw with a square an octave up, a resonant blip on every note
    P("DRIVING BASS", o1=(0, SAW, 31), o2=(1, SQUARE, 20, 0, 2), vcf=(22, 12, 1, 0, 22),
      fe=(0, 13, 4, 15, 2, 7, 4), ae=(0, 16, 16, 18, 6, 6, 3)),
    # the sung "aah" behind the chorus: two choirs detuned, a slow vibrato
    P("AAH CHOIR", o1=(1, CHOIR, 31), o2=(1, CHOIR, 24, 0, 3), vcf=(42, 2, 2, 0, 6),
      fe=(16, 24, 24, 26, 22, 20, 0), ae=(14, 31, 31, 31, 31, 20, 1), mg=(0, 19, 18, 2, 0), dl=CHORUS),
    # a digital marimba: a sine struck with bell partials, short, velocity in the level
    P("DIGI MARIMBA", o1=(1, SINE, 31), o2=(2, BELL, 16, 0, 0), vcf=(46, 2, 3, 0, 8),
      fe=(0, 12, 4, 14, 0, 10, 3), ae=(0, 15, 6, 17, 0, 12, 5), dl=(6, 6, 4, 0, 0, 5)),
    # the bright chord stab: saws an octave apart, a fast filter snap, echoed
    P("SHINY STAB", o1=(1, SAW, 31), o2=(2, SAW, 22, 0, 3), vcf=(32, 6, 2, 0, 24),
      fe=(0, 15, 8, 18, 4, 12, 4), ae=(0, 19, 14, 21, 0, 13, 4), dl=(7, 3, 6, 3, 6, 8)),
    # the thin new-wave lead: a narrow pulse in unison, a little glide and vibrato
    P("NEW WAVE LEAD", o1=(1, NARROW, 15), o2=(2, PULSE, 10, 0, 2), assign=2, porta=3, vcf=(42, 6, 2, 0, 10),
      fe=(0, 18, 18, 20, 14, 10, 2), ae=(0, 31, 31, 31, 31, 10, 1), mg=(0, 21, 16, 2, 0),
      dl=(7, 3, 6, 0, 0, 7), at=(2, 1, 0)),
    # the string machine: strings and a saw, through the chorus
    P("STRING ENSEMBLE", o1=(1, STRINGS, 31), o2=(1, SAW, 22, 0, 5), vcf=(44, 0, 2, 0, 4),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(14, 31, 31, 31, 31, 20, 1), dl=CHORUS),
    # the electronic tom: a sine falling in pitch, a breath of noise, for fills down the keyboard
    P("SYN TOMS", o1=(1, SINE, 31), o2=(1, SQUARE, 10, 0, 1), noise=6, ab=(3, 1, 16, 24),
      vcf=(36, 6, 2, 0, 14), fe=(0, 14, 4, 16, 0, 12, 3), ae=(0, 18, 8, 20, 0, 16, 5), dl=(6, 8, 4, 0, 0, 4)),

    # 21..28: sequences and arpeggios
    # a resonant pluck echoed a dotted eighth later
    P("ECHO ARP", o1=(1, SAW, 31), o2=(1, PULSE, 22, 0, 2), vcf=(28, 12, 2, 0, 24),
      fe=(0, 12, 4, 14, 0, 10, 4), ae=(0, 15, 10, 17, 0, 10, 3), dl=(7, 1, 9, 0, 0, 9)),
    P("OCTAVE ARP", o1=(1, PULSE, 31), o2=(2, SAW, 20, 0, 1), vcf=(32, 10, 2, 0, 20),
      fe=(0, 13, 4, 15, 0, 9, 3), ae=(0, 16, 10, 18, 0, 9, 3), dl=(7, 4, 6, 0, 0, 7)),
    P("BLIP SEQ", o1=(1, SQUARE, 31), o2=(2, SINE, 18, 0, 0), vcf=(36, 8, 3, 0, 18),
      fe=(0, 10, 2, 12, 0, 8, 3), ae=(0, 12, 4, 14, 0, 8, 3), dl=(7, 2, 7, 0, 0, 8)),
    # saws a fifth apart, held full and cut short on release: a gated chord riff
    P("GATED SEQ", o1=(1, SAW, 29), o2=(1, SAW, 22, 4, 2), vcf=(26, 14, 2, 0, 20),
      fe=(0, 14, 6, 16, 4, 6, 3), ae=(0, 31, 31, 31, 31, 4, 2), dl=(7, 1, 5, 0, 0, 6)),
    # a squelchy, high-resonance sequence
    P("BUBBLE SEQ", o1=(1, SAW, 26), o2=(1, SQUARE, 16, 0, 1), vcf=(24, 20, 2, 0, 26),
      fe=(0, 11, 2, 13, 0, 8, 4), ae=(0, 14, 8, 16, 0, 8, 3), dl=(7, 6, 6, 0, 0, 7)),
    P("HOLLOW SEQ", o1=(1, NARROW, 31), o2=(1, PULSE, 22, 0, 3), vcf=(34, 8, 2, 0, 16),
      fe=(0, 14, 6, 16, 2, 10, 3), ae=(0, 17, 12, 19, 0, 10, 3), dl=(7, 1, 7, 3, 4, 8)),
    # every note a minor chord's root and third, for one-finger melancholy
    P("MINOR THIRD SEQ", o1=(1, SAW, 31), o2=(1, SAW, 20, 1, 1), vcf=(28, 10, 2, 0, 22),
      fe=(0, 13, 4, 15, 0, 9, 3), ae=(0, 16, 10, 18, 0, 9, 3), dl=(7, 2, 8, 0, 0, 8)),
    P("PLUCK RIFF", o1=(1, CLAV, 31), o2=(1, SAW, 18, 0, 2), vcf=(36, 8, 3, 0, 20),
      fe=(0, 11, 4, 13, 0, 8, 4), ae=(0, 14, 8, 16, 0, 9, 4), dl=(7, 1, 6, 0, 0, 7)),

    # 31..38: basses
    # the pumping octave bass for sixteenths
    P("PUMP BASS", o1=(0, SAW, 31), o2=(1, SAW, 24, 0, 1), vcf=(24, 9, 2, 0, 20),
      fe=(0, 12, 4, 14, 2, 6, 3), ae=(0, 15, 12, 17, 4, 5, 2)),
    P("SQUELCH BASS", o1=(0, SAW, 28), o2=(0, PULSE, 18, 0, 1), vcf=(18, 18, 1, 0, 28),
      fe=(0, 13, 4, 15, 2, 6, 4), ae=(0, 18, 22, 20, 18, 5, 2)),
    # a sine that drops into each note, a deep round thump
    P("SINE THUMP", o1=(0, SINE, 31), o2=(1, SQUARE, 10, 0, 0), ab=(1, 1, 4, 10), vcf=(34, 2, 1, 0, 12),
      fe=(0, 12, 8, 14, 4, 6, 2), ae=(0, 18, 24, 20, 20, 5, 3)),
    P("BUZZ BASS", o1=(0, NARROW, 31), o2=(0, SAW, 24, 0, 2), vcf=(28, 6, 2, 0, 16),
      fe=(0, 15, 8, 18, 6, 7, 3), ae=(0, 20, 24, 22, 20, 6, 2)),
    # eight voices stacked on one bass line
    P("UNISON BASS", o1=(0, SAW, 15), o2=(0, SQUARE, 13, 0, 3), assign=2, porta=2, vcf=(20, 10, 1, 0, 22),
      fe=(0, 14, 6, 16, 4, 6, 3), ae=(0, 20, 26, 22, 24, 5, 2)),
    P("PICKED BASS", o1=(0, BASS, 31), o2=(1, PULSE, 16, 0, 1), vcf=(30, 4, 2, 0, 18),
      fe=(0, 11, 6, 14, 2, 7, 4), ae=(0, 18, 14, 22, 0, 8, 4)),
    P("HOLLOW BASS", o1=(0, SQUARE, 31), o2=(1, NARROW, 16, 0, 1), vcf=(24, 8, 1, 0, 18),
      fe=(0, 14, 6, 16, 4, 7, 3), ae=(0, 18, 22, 20, 18, 6, 2)),
    P("ELECTRO BASS", o1=(0, SYNC, 31), o2=(0, SAW, 22, 0, 2), vcf=(26, 10, 1, 0, 20),
      fe=(0, 12, 4, 14, 2, 6, 4), ae=(0, 16, 20, 18, 14, 5, 3)),

    # 41..48: pads and strings
    P("WARM STRINGS", o1=(1, STRINGS, 31), o2=(0, STRINGS, 22, 0, 4), vcf=(38, 0, 2, 0, 6),
      fe=(16, 24, 24, 26, 22, 20, 0), ae=(16, 31, 31, 31, 31, 21, 1), dl=CHORUS),
    # a soft "ooh": a choir with a sine under it, in a long echo
    P("OOH VOICES", o1=(1, CHOIR, 31), o2=(1, SINE, 20, 0, 3), vcf=(34, 2, 2, 0, 4),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(18, 31, 31, 31, 31, 22, 0), mg=(0, 20, 20, 2, 0),
      dl=(7, 10, 8, 3, 8, 8)),
    P("SHIMMER PAD", o1=(1, SAW, 31), o2=(2, BELL, 18, 0, 3), vcf=(38, 4, 2, 0, 10),
      fe=(18, 26, 24, 28, 20, 24, 0), ae=(16, 31, 31, 31, 31, 24, 0), dl=CHORUS),
    # the filter opening slowly over a held chord
    P("POLY SWEEP", o1=(1, SAW, 31), o2=(1, SAW, 26, 0, 4), vcf=(18, 13, 2, 0, 24),
      fe=(24, 28, 24, 30, 18, 24, 0), ae=(14, 31, 31, 31, 31, 22, 0), dl=(7, 8, 8, 3, 8, 8)),
    P("PULSE PAD", o1=(1, PULSE, 31), o2=(1, NARROW, 24, 0, 3), vcf=(32, 4, 2, 0, 10),
      fe=(14, 24, 22, 26, 18, 20, 0), ae=(14, 31, 31, 31, 31, 22, 1), mg=(0, 5, 0, 0, 3), dl=CHORUS),
    # a saw and strings a fifth up: open, modern chords from single notes
    P("OPEN FIFTHS", o1=(1, SAW, 31), o2=(1, STRINGS, 22, 4, 3), vcf=(34, 3, 2, 0, 8),
      fe=(18, 26, 24, 28, 20, 22, 0), ae=(18, 31, 31, 31, 31, 24, 0), dl=(7, 12, 9, 3, 8, 9)),
    P("HIGH STRINGS", o1=(2, STRINGS, 31), o2=(1, SAW, 18, 0, 4), vcf=(46, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(16, 31, 31, 31, 31, 20, 1), dl=CHORUS),
    P("VOICE STRINGS", o1=(1, STRINGS, 31), o2=(1, CHOIR, 24, 0, 4), vcf=(40, 0, 2, 0, 4),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(17, 31, 31, 31, 31, 22, 0), mg=(0, 18, 16, 2, 0), dl=CHORUS),

    # 51..58: brass and stabs
    P("SYNTH BRASS", o1=(1, SAW, 31), o2=(1, SAW, 28, 0, 4), vcf=(24, 4, 2, 0, 24),
      fe=(8, 20, 22, 22, 18, 12, 3), ae=(4, 31, 31, 31, 31, 12, 2), at=(0, 2, 0)),
    # the sampled-orchestra hit: brass and strings struck together with a burst of noise
    P("ORCHESTRA HIT", o1=(1, BRASS, 31), o2=(2, STRINGS, 24, 0, 3), noise=6, vcf=(36, 4, 2, 0, 22),
      fe=(0, 16, 10, 20, 0, 16, 4), ae=(0, 20, 14, 24, 0, 16, 4), dl=(6, 12, 4, 0, 0, 6)),
    P("FIFTH STAB", o1=(1, SAW, 31), o2=(1, SAW, 24, 4, 2), vcf=(30, 8, 2, 0, 24),
      fe=(0, 14, 6, 16, 2, 12, 4), ae=(0, 18, 12, 20, 0, 12, 4), dl=(7, 1, 6, 0, 0, 7)),
    P("PUNCH BRASS", o1=(1, BRASS, 31), o2=(1, SAW, 26, 0, 3), vcf=(26, 6, 2, 0, 26),
      fe=(2, 16, 14, 18, 12, 10, 4), ae=(0, 22, 24, 24, 20, 10, 3), at=(0, 2, 0)),
    P("HORN STAB", o1=(1, BRASS, 31), o2=(2, REED, 18, 0, 2), vcf=(32, 2, 2, 0, 20),
      fe=(2, 14, 10, 16, 4, 10, 4), ae=(0, 18, 16, 20, 0, 10, 4), dl=CHORUS),
    P("SOFT BRASS", o1=(1, SAW, 31), o2=(1, SINE, 20, 0, 2), vcf=(22, 2, 2, 0, 18),
      fe=(16, 22, 22, 24, 18, 18, 2), ae=(12, 31, 31, 31, 31, 18, 1), dl=CHORUS),
    # wide detuned chords that ring out a little, through the chorus
    P("CHORUS STAB", o1=(1, SAW, 31), o2=(1, PULSE, 28, 0, 5), vcf=(36, 4, 2, 0, 16),
      fe=(0, 18, 14, 20, 8, 14, 3), ae=(0, 22, 20, 24, 10, 14, 3), dl=CHORUS),
    # short brass for riffs, the velocity deciding how bright
    P("BRASS RIFF", o1=(1, SAW, 31), o2=(1, BRASS, 26, 0, 3), vcf=(28, 6, 2, 0, 22),
      fe=(4, 16, 16, 18, 10, 10, 5), ae=(2, 22, 24, 24, 20, 8, 4), at=(0, 2, 0)),

    # 61..68: leads
    P("THIN LEAD", o1=(1, NARROW, 16), o2=OSC2_OFF, assign=2, porta=2, vcf=(44, 4, 3, 0, 8),
      fe=(0, 18, 18, 20, 14, 10, 2), ae=(0, 31, 31, 31, 31, 10, 1), mg=(0, 21, 18, 2, 0),
      dl=(7, 2, 6, 0, 0, 7), at=(2, 0, 0)),
    # a saw with a square an octave down, fat in unison
    P("FAT LEAD", o1=(1, SAW, 14), o2=(0, SQUARE, 14, 0, 4), assign=2, porta=4, vcf=(34, 8, 2, 0, 16),
      fe=(0, 20, 18, 22, 14, 12, 2), ae=(0, 31, 31, 31, 31, 12, 1), mg=(0, 21, 16, 2, 0),
      dl=(6, 10, 6, 0, 0, 6), at=(2, 1, 0)),
    P("FIFTH LEAD", o1=(1, SQUARE, 14), o2=(1, PULSE, 12, 4, 1), assign=2, porta=8, vcf=(40, 8, 2, 0, 12),
      fe=(0, 20, 20, 22, 16, 12, 2), ae=(0, 31, 31, 31, 31, 12, 1), mg=(0, 21, 20, 2, 0),
      dl=(7, 4, 7, 0, 0, 7)),
    # a sync lead that scoops up into each note
    P("SYNC SOLO", o1=(1, SYNC, 15), o2=(1, PULSE, 11, 0, 2), assign=2, porta=3, ab=(1, 0, 8, 10),
      vcf=(42, 8, 2, 0, 14), fe=(0, 22, 16, 24, 12, 12, 3), ae=(0, 31, 31, 31, 31, 10, 1),
      mg=(0, 21, 18, 2, 0), dl=(7, 4, 6, 0, 0, 7), at=(2, 1, 0)),
    P("OCARINA", o1=(1, SINE, 16), o2=(2, SINE, 6, 0, 0), assign=2, porta=2, noise=4, vcf=(44, 0, 3, 0, 4),
      fe=(4, 18, 20, 20, 18, 10, 2), ae=(4, 31, 31, 31, 31, 10, 2), mg=(0, 20, 20, 2, 0),
      dl=(7, 6, 6, 0, 0, 6), at=(2, 0, 0)),
    P("VOCAL LEAD", o1=(1, CHOIR, 15), o2=(1, SAW, 10, 0, 2), assign=2, porta=4, vcf=(36, 6, 2, 0, 10),
      fe=(2, 20, 20, 22, 16, 12, 2), ae=(2, 31, 31, 31, 31, 12, 1), mg=(0, 20, 18, 2, 0),
      dl=(7, 8, 6, 3, 4, 7), at=(2, 1, 0)),
    # the chorus hook: bright squares an octave apart, echoed in eighths
    P("OCTAVE HOOK", o1=(1, SQUARE, 14), o2=(2, SQUARE, 12, 0, 3), assign=2, porta=1, vcf=(46, 4, 2, 0, 8),
      fe=(0, 16, 16, 18, 12, 10, 2), ae=(0, 31, 31, 31, 31, 10, 1), mg=(0, 21, 18, 2, 0),
      dl=(7, 1, 8, 0, 0, 9), at=(2, 0, 0)),
    P("WAH LEAD", o1=(1, SAW, 13), o2=(1, SAW, 12, 0, 4), assign=2, porta=5, vcf=(28, 18, 2, 0, 20),
      fe=(0, 22, 16, 24, 10, 12, 3), ae=(0, 31, 31, 31, 31, 12, 1), mg=(0, 21, 14, 2, 0),
      dl=(6, 10, 6, 0, 0, 6), at=(2, 2, 0)),

    # 71..78: keys, bells and plucks
    # the digital tine piano of every eighties ballad
    P("DIGITAL TINES", o1=(1, EPIANO, 31), o2=(2, BELL, 12, 0, 1), vcf=(50, 0, 2, 0, 6),
      fe=(0, 20, 10, 22, 4, 16, 3), ae=(0, 24, 14, 26, 0, 18, 5), dl=CHORUS),
    P("BELL PLUCK", o1=(1, BELL, 31), o2=(1, SAW, 14, 0, 2), vcf=(40, 4, 2, 0, 16),
      fe=(0, 14, 4, 16, 0, 12, 3), ae=(0, 20, 10, 22, 0, 16, 4), dl=(7, 2, 7, 0, 0, 8)),
    P("XYLOPHONE", o1=(2, SINE, 31), o2=(2, BELL, 18, 0, 0), vcf=(52, 0, 3, 0, 0),
      fe=(0, 31, 31, 31, 31, 10, 0), ae=(0, 11, 4, 12, 0, 10, 5), dl=(6, 4, 3, 0, 0, 4)),
    P("SOFT MALLETS", o1=(1, SINE, 31), o2=(2, SINE, 14, 0, 0), vcf=(44, 0, 2, 0, 6),
      fe=(0, 14, 6, 16, 0, 12, 3), ae=(0, 18, 8, 20, 0, 16, 4), dl=CHORUS),
    P("SYNTH HARP", o1=(1, PULSE, 31), o2=(2, SINE, 16, 0, 1), vcf=(34, 4, 3, 0, 18),
      fe=(0, 18, 8, 20, 0, 18, 3), ae=(0, 22, 10, 24, 0, 20, 4), dl=(7, 6, 7, 3, 4, 8)),
    P("BRIGHT BELLS", o1=(1, BELL, 31), o2=(2, BELL, 20, 0, 3), vcf=(52, 0, 2, 0, 4),
      fe=(0, 24, 10, 26, 4, 22, 2), ae=(0, 26, 14, 28, 0, 24, 3), dl=(7, 6, 8, 3, 6, 9)),
    # a plucked string from the East, the eighties' favourite exotic colour
    P("DIGITAL KOTO", o1=(1, CLAV, 31), o2=(2, NARROW, 14, 0, 1), ab=(1, 1, 4, 4), vcf=(40, 6, 3, 0, 16),
      fe=(0, 12, 4, 14, 0, 10, 4), ae=(0, 18, 10, 20, 0, 14, 4), dl=(6, 8, 4, 0, 0, 5)),
    # the new-wave combo organ: thin and reedy, vibrato from the keys' pressure
    P("COMBO ORGAN", o1=(1, ORGAN, 31), o2=(2, NARROW, 14, 0, 1), vcf=(48, 2, 3, 0, 4),
      fe=(0, 6, 20, 10, 16, 6, 0), ae=ORGAN_EG, mg=(0, 22, 10, 2, 0), at=(2, 0, 0)),

    # 81..88: drum machine and effects
    # the drum machine's kick: a low sine that drops fast
    P("SYNTH KICK", o1=(0, SINE, 31), o2=(0, SQUARE, 6, 0, 0), ab=(3, 1, 6, 20), vcf=(28, 4, 0, 0, 12),
      fe=(0, 10, 2, 12, 0, 8, 3), ae=(0, 14, 6, 16, 0, 10, 4)),
    P("ELECTRO SNARE", o1=(1, SINE, 16), o2=(1, SQUARE, 8, 0, 0), noise=28, ab=(1, 1, 6, 10),
      vcf=(48, 4, 0, 0, 6), fe=(0, 12, 4, 14, 0, 10, 3), ae=(0, 14, 6, 16, 0, 12, 5), dl=(6, 10, 4, 0, 0, 5)),
    # a burst of noise smeared by a short echo
    P("HAND CLAP", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(44, 8, 0, 0, 8),
      fe=(0, 10, 2, 12, 0, 8, 2), ae=(0, 11, 4, 13, 0, 10, 5), dl=(5, 6, 3, 0, 0, 6)),
    P("SYNTH HAT", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(60, 6, 0, 0, 0),
      fe=(0, 31, 31, 31, 31, 6, 0), ae=(0, 8, 2, 10, 0, 8, 5)),
    # two squares a fifth apart, the drum machine's cowbell
    P("ANALOG COWBELL", o1=(2, SQUARE, 24), o2=(2, SQUARE, 20, 4, 1), vcf=(46, 8, 2, 0, 6),
      fe=(0, 12, 4, 14, 0, 10, 2), ae=(0, 12, 6, 14, 0, 12, 4)),
    P("LASER ZAP", o1=(2, SAW, 31), o2=(2, SQUARE, 16, 4, 3), ab=(3, 1, 10, 31), vcf=(44, 14, 2, 0, 10),
      fe=(0, 14, 4, 16, 0, 12, 3), ae=(0, 16, 6, 18, 0, 14, 3), dl=(7, 4, 8, 0, 0, 8)),
    # white noise through a resonant filter rising slowly: the build before the chorus
    P("WHITE SWEEP", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(10, 20, 0, 0, 31),
      fe=(22, 24, 0, 26, 0, 22, 0), ae=(16, 31, 31, 31, 31, 22, 0), dl=(7, 8, 8, 2, 8, 8)),
    # the machine switched off: everything sliding down an octave as it fades
    P("POWER DOWN", o1=(1, SAW, 31), o2=(1, SQUARE, 20, 0, 3), ab=(3, 1, 28, 31), vcf=(40, 10, 2, 0, 20),
      fe=(0, 26, 10, 28, 0, 24, 0), ae=(0, 27, 14, 28, 0, 24, 2), dl=(7, 10, 9, 0, 0, 9)),
]
