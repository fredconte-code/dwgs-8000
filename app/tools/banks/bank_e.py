# Copyright (c) 2026 Conte Audio Lab
"""Bank E: FUNK. The 1980s' funk, boogie and R&B: rubbery mono basses, squelching envelope filters, clav,
tines and organ, punchy horn stabs, talking and whistling leads, and plucks for the rhythm guitar's part."""
from __future__ import annotations

from preset_kit import (
    BASS,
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

TITLE = "FUNK"

BANK = [

    # 11..18: the funk palette
    # 11 the opener: eight voices of saw and pulse on 16', a deep resonant squelch that opens with the touch
    P("SQUELCH BOSS", o1=(0, SAW, 14), o2=(0, PULSE, 12, 0, 3), assign=2, porta=2, vcf=(16, 20, 1, 0, 28),
      fe=(0, 13, 6, 16, 4, 8, 6), ae=(0, 20, 26, 22, 22, 6, 4), at=(0, 2, 0)),
    # the talking lead: rising into each note, the filter saying "wow", pressure opening the mouth
    P("TALK BOX LEAD", o1=(1, SAW, 14), o2=(1, SQUARE, 12, 0, 2), assign=2, porta=5, ab=(1, 0, 8, 8),
      vcf=(22, 18, 2, 0, 22), fe=(6, 18, 14, 20, 8, 12, 5), ae=(0, 31, 31, 31, 31, 12, 2),
      mg=(0, 21, 18, 2, 0), bend=(5, 0), at=(2, 3, 0)),
    # a clav through an envelope filter: every note quacks harder the harder it is struck
    P("WAH CLAV", o1=(1, CLAV, 28), o2=(1, PULSE, 18, 0, 2), vcf=(22, 18, 3, 0, 26),
      fe=(0, 12, 6, 14, 2, 8, 6), ae=(0, 18, 14, 22, 0, 8, 5)),
    # the horn section's hit: brass and saw, a fast bright attack falling back, a short slap of room
    P("STAB HORNS", o1=(1, SAW, 31), o2=(1, BRASS, 26, 0, 3), vcf=(26, 4, 2, 0, 24),
      fe=(4, 15, 12, 18, 8, 10, 5), ae=(0, 20, 22, 22, 10, 10, 4), dl=(6, 10, 4, 0, 0, 5)),
    # the whistled melody: high sines gliding between notes, a slow vibrato coming in
    P("WHISTLE LEAD", o1=(2, SINE, 15), o2=(2, SINE, 10, 0, 1), assign=2, porta=12, vcf=(52, 0, 3, 0, 0),
      fe=(0, 31, 31, 31, 31, 10, 0), ae=(4, 31, 31, 31, 31, 12, 1), mg=(0, 21, 20, 3, 0),
      dl=(7, 6, 6, 0, 0, 6), bend=(4, 0), at=(2, 0, 0)),
    # the smooth tine piano of the slow jam, bell on the hard notes, through the chorus
    P("SMOOTH TINES", o1=(1, EPIANO, 31), o2=(1, SINE, 18, 0, 2), vcf=(40, 0, 2, 0, 16),
      fe=(0, 20, 10, 22, 4, 16, 6), ae=(0, 24, 16, 26, 0, 18, 6), dl=CHORUS),
    # the slapped and popped bass: a bass wave with a clav's bite on top, all in the touch
    P("THUMB SLAP", o1=(0, BASS, 31), o2=(1, CLAV, 18, 0, 1), vcf=(30, 6, 2, 0, 22),
      fe=(0, 9, 4, 12, 2, 8, 6), ae=(0, 18, 16, 22, 8, 8, 5)),
    # the late-night ballad pad: pulse and saw, slow, warm, chorused
    P("SLOW JAM PAD", o1=(1, PULSE, 31), o2=(1, SAW, 24, 0, 3), vcf=(30, 4, 2, 0, 12),
      fe=(14, 24, 22, 26, 18, 20, 2), ae=(12, 31, 31, 31, 31, 20, 2), dl=CHORUS, at=(0, 2, 0)),

    # 21..28: basses
    # the rubbery synth bass: square and saw, a round filter blip
    P("RUBBERBAND", o1=(0, SQUARE, 31), o2=(0, SAW, 22, 0, 1), vcf=(18, 12, 1, 0, 24),
      fe=(0, 14, 6, 16, 4, 7, 5), ae=(0, 18, 24, 22, 20, 6, 4)),
    P("FAT MONO", o1=(0, SAW, 15), o2=(0, SQUARE, 14, 0, 4), assign=2, porta=1, vcf=(18, 8, 1, 0, 22),
      fe=(0, 15, 8, 18, 6, 8, 4), ae=(0, 20, 24, 22, 20, 7, 3)),
    P("FINGER BASS", o1=(0, BASS, 31), o2=(0, SINE, 20, 0, 0), vcf=(28, 2, 2, 0, 12),
      fe=(0, 14, 8, 16, 4, 8, 4), ae=(0, 20, 20, 22, 14, 8, 4)),
    # the boogie octave line, for sixteenths that jump
    P("BOOGIE OCTAVES", o1=(0, SAW, 31), o2=(1, SQUARE, 20, 0, 2), vcf=(22, 10, 2, 0, 20),
      fe=(0, 11, 4, 13, 2, 6, 5), ae=(0, 15, 12, 17, 4, 5, 4)),
    # scooping up into every note
    P("SCOOP BASS", o1=(0, SAW, 31), o2=(0, PULSE, 22, 0, 2), ab=(3, 0, 6, 6), vcf=(20, 10, 1, 0, 22),
      fe=(0, 13, 6, 15, 4, 7, 5), ae=(0, 18, 22, 20, 18, 6, 4)),
    P("SUB PULSE", o1=(0, PULSE, 31), o2=(0, SINE, 24, 0, 0), vcf=(24, 4, 1, 0, 14),
      fe=(0, 14, 8, 16, 6, 8, 3), ae=(0, 20, 26, 22, 22, 6, 3)),
    # gliding from note to note in unison, for slides between octaves
    P("SLIDE BASS", o1=(0, SAW, 14), o2=(0, SAW, 13, 0, 3), assign=2, porta=7, vcf=(18, 14, 1, 0, 22),
      fe=(0, 15, 8, 18, 6, 8, 4), ae=(0, 31, 31, 31, 31, 6, 3)),
    P("PLECTRUM BASS", o1=(0, BASS, 31), o2=(0, PULSE, 20, 0, 1), vcf=(32, 6, 2, 0, 18),
      fe=(0, 10, 4, 12, 2, 7, 5), ae=(0, 16, 12, 18, 6, 6, 5)),

    # 31..38: more basses and squelch
    P("SQUELCH BASS", o1=(0, SAW, 28), o2=(0, SAW, 20, 0, 2), vcf=(14, 22, 1, 0, 30),
      fe=(0, 11, 4, 14, 2, 6, 7), ae=(0, 16, 22, 20, 18, 5, 3)),
    # an envelope-filter keyboard: chords that quack open
    P("ENVELOPE WAH", o1=(1, SAW, 27), o2=(1, PULSE, 20, 0, 2), vcf=(20, 20, 2, 0, 28),
      fe=(2, 14, 8, 16, 4, 10, 6), ae=(0, 18, 18, 20, 10, 9, 4)),
    P("BLIP BASS", o1=(0, SQUARE, 31), o2=(1, SINE, 16, 0, 0), vcf=(24, 10, 1, 0, 18),
      fe=(0, 9, 2, 10, 0, 6, 4), ae=(0, 12, 8, 14, 0, 5, 4)),
    # the deepest quack: the filter almost closed, swung wide open by the envelope
    P("QUACK BASS", o1=(0, SAW, 26), o2=(0, SQUARE, 20, 0, 3), vcf=(12, 24, 1, 0, 31),
      fe=(0, 13, 8, 16, 6, 8, 7), ae=(0, 18, 26, 22, 22, 6, 3)),
    P("WOBBLE BASS", o1=(0, SAW, 28), o2=(0, SQUARE, 20, 0, 2), vcf=(18, 16, 1, 0, 14),
      fe=(0, 14, 8, 16, 6, 8, 4), ae=(0, 20, 26, 22, 22, 6, 3), mg=(0, 16, 0, 0, 12)),
    P("BUBBLE BASS", o1=(0, SINE, 28), o2=(0, PULSE, 14, 0, 1), vcf=(20, 18, 1, 0, 24),
      fe=(0, 10, 4, 12, 0, 6, 5), ae=(0, 14, 10, 16, 0, 6, 4)),
    P("STRUT BASS", o1=(0, PULSE, 14), o2=(0, SAW, 13, 0, 3), assign=2, porta=2, vcf=(20, 12, 1, 0, 22),
      fe=(0, 12, 6, 14, 4, 7, 5), ae=(0, 18, 22, 20, 18, 6, 4)),
    # the electro-funk zap: each note falls fast from above through a ringing filter
    P("ZAP BASS", o1=(0, SAW, 28), o2=(0, SQUARE, 20, 0, 2), ab=(3, 1, 4, 16), vcf=(18, 18, 1, 0, 24),
      fe=(0, 10, 4, 12, 2, 6, 5), ae=(0, 16, 20, 18, 16, 6, 4)),

    # 41..48: keys
    P("PERC CLAV", o1=(1, CLAV, 31), o2=(2, PULSE, 14, 0, 1), vcf=(40, 8, 3, 0, 18),
      fe=(0, 10, 4, 14, 0, 8, 5), ae=(0, 16, 10, 20, 0, 7, 5)),
    # the palm-muted clav for the tight sixteenth parts
    P("MUTED CLAV", o1=(1, CLAV, 31), o2=(1, NARROW, 16, 0, 1), vcf=(30, 6, 3, 0, 16),
      fe=(0, 8, 2, 10, 0, 6, 5), ae=(0, 11, 4, 13, 0, 6, 5)),
    # a clav through a slow phaser-like filter sweep and the chorus
    P("PHASE CLAV", o1=(1, CLAV, 31), o2=(1, PULSE, 20, 0, 3), vcf=(34, 12, 3, 0, 14),
      fe=(0, 12, 6, 14, 2, 8, 4), ae=(0, 18, 12, 22, 0, 8, 5), mg=(0, 6, 0, 0, 8), dl=CHORUS),
    P("SUITCASE EP", o1=(1, EPIANO, 31), o2=(1, SINE, 16, 0, 2), vcf=(40, 0, 2, 0, 14),
      fe=(0, 22, 12, 24, 4, 18, 5), ae=(0, 25, 18, 27, 0, 18, 6), mg=(0, 18, 0, 0, 3), dl=CHORUS),
    # the tine piano played hard: it barks
    P("BARK PIANO", o1=(1, EPIANO, 31), o2=(2, PULSE, 12, 0, 1), vcf=(32, 4, 2, 0, 22),
      fe=(0, 16, 8, 20, 2, 14, 7), ae=(0, 24, 16, 26, 0, 16, 6)),
    P("GOSPEL ORGAN", o1=(1, ORGAN, 31), o2=(2, ORGAN, 18, 0, 1), vcf=(52, 0, 3, 0, 4),
      fe=(0, 6, 20, 10, 16, 6, 0), ae=ORGAN_EG, mg=(0, 22, 0, 0, 0), dl=CHORUS, at=(2, 0, 0)),
    # drawbars with the fifth and a percussive click
    P("PERC ORGAN", o1=(1, ORGAN, 31), o2=(2, SINE, 20, 4, 0), vcf=(44, 2, 3, 0, 14),
      fe=(0, 8, 12, 10, 12, 6, 2), ae=ORGAN_EG, dl=CHORUS),
    P("SMOKY ORGAN", o1=(1, ORGAN, 31), o2=(1, SQUARE, 16, 0, 1), vcf=(40, 2, 3, 0, 6),
      fe=(0, 6, 20, 10, 16, 6, 0), ae=ORGAN_EG, mg=(0, 21, 10, 2, 0), dl=CHORUS, at=(2, 1, 0)),

    # 51..58: brass and horns
    P("FUNK HORNS", o1=(1, BRASS, 31), o2=(1, REED, 24, 0, 3), vcf=(28, 2, 2, 0, 22),
      fe=(2, 14, 14, 16, 12, 10, 5), ae=(0, 22, 24, 24, 18, 10, 4), at=(0, 2, 0)),
    P("SAX SECTION", o1=(1, REED, 31), o2=(1, SAW, 20, 0, 3), vcf=(32, 4, 2, 0, 16),
      fe=(4, 18, 18, 20, 16, 10, 4), ae=(2, 31, 31, 31, 31, 10, 3), mg=(0, 20, 20, 2, 0), at=(2, 2, 0)),
    # the staccato hit: no sustain at all, for the off-beats
    P("BRASS HIT", o1=(1, SAW, 31), o2=(1, SAW, 26, 0, 3), vcf=(28, 6, 2, 0, 24),
      fe=(0, 12, 8, 14, 0, 8, 5), ae=(0, 14, 10, 16, 0, 8, 4)),
    # horns that scoop up into the note
    P("SCOOP HORNS", o1=(1, BRASS, 31), o2=(1, SAW, 24, 0, 3), ab=(3, 0, 6, 5), vcf=(26, 4, 2, 0, 22),
      fe=(4, 16, 16, 18, 14, 10, 4), ae=(0, 31, 31, 31, 31, 10, 3), at=(0, 2, 0)),
    P("SOUL TRUMPET", o1=(1, BRASS, 31), o2=(2, SAW, 12, 0, 2), vcf=(30, 2, 2, 0, 20),
      fe=(4, 16, 18, 18, 16, 10, 4), ae=(2, 31, 31, 31, 31, 10, 3), mg=(0, 21, 22, 2, 0),
      bend=(3, 0), at=(2, 2, 0)),
    P("BOOGIE BRASS", o1=(1, SAW, 31), o2=(1, PULSE, 26, 0, 4), vcf=(26, 4, 2, 0, 24),
      fe=(6, 16, 16, 18, 14, 12, 4), ae=(2, 31, 31, 31, 31, 12, 3), dl=CHORUS, at=(0, 2, 0)),
    # sforzando: a bright hit that drops and swells back up
    P("SFZ BRASS", o1=(1, SAW, 31), o2=(1, BRASS, 26, 0, 3), vcf=(24, 4, 2, 0, 24),
      fe=(0, 12, 6, 22, 22, 12, 5), ae=(0, 14, 22, 20, 31, 12, 3), at=(0, 2, 0)),
    # eight voices of brass on one line, for unison riffs
    P("HORN LINE", o1=(1, BRASS, 15), o2=(1, SAW, 13, 0, 4), assign=2, porta=1, vcf=(26, 4, 2, 0, 22),
      fe=(2, 14, 14, 16, 12, 10, 5), ae=(0, 31, 31, 31, 31, 10, 3), mg=(0, 21, 22, 2, 0), at=(2, 2, 0)),

    # 61..68: leads
    P("BOOGIE LEAD", o1=(1, SAW, 14), o2=(1, SQUARE, 12, 0, 3), assign=2, porta=4, vcf=(34, 10, 2, 0, 16),
      fe=(0, 18, 18, 20, 14, 12, 4), ae=(0, 31, 31, 31, 31, 12, 2), mg=(0, 21, 16, 2, 0),
      dl=(6, 10, 5, 0, 0, 5), bend=(5, 0), at=(2, 1, 0)),
    P("BENDY SQUARE", o1=(1, SQUARE, 14), o2=(1, SQUARE, 12, 0, 2), assign=2, porta=3, vcf=(36, 6, 2, 0, 14),
      fe=(0, 16, 16, 18, 12, 10, 3), ae=(0, 31, 31, 31, 31, 10, 2), mg=(0, 21, 18, 2, 0), bend=(7, 0),
      at=(2, 0, 0)),
    # the pressure works the wah pedal
    P("WAH LEAD", o1=(1, SAW, 14), o2=(1, PULSE, 12, 0, 3), assign=2, porta=3, vcf=(24, 16, 2, 0, 18),
      fe=(0, 18, 16, 20, 10, 12, 5), ae=(0, 31, 31, 31, 31, 12, 2), mg=(0, 21, 18, 2, 0), at=(1, 3, 0)),
    P("SYNC SLIDE", o1=(1, SYNC, 14), o2=(1, SAW, 12, 0, 3), assign=2, porta=8, vcf=(40, 8, 2, 0, 12),
      fe=(0, 20, 20, 22, 16, 12, 3), ae=(0, 31, 31, 31, 31, 12, 1), mg=(0, 21, 16, 2, 0), at=(2, 1, 0)),
    # a high resonant squeal, sliding a long way between notes
    P("PORTA SQUEAL", o1=(2, SAW, 13), o2=(2, PULSE, 11, 0, 2), assign=2, porta=12, vcf=(36, 18, 2, 0, 14),
      fe=(0, 20, 18, 22, 14, 12, 3), ae=(0, 31, 31, 31, 31, 12, 1), mg=(0, 22, 16, 3, 0),
      dl=(7, 6, 6, 0, 0, 6), at=(2, 2, 0)),
    # the vowel talker: the filter opens slowly like a mouth, each note rising into place
    P("TALKER", o1=(1, SAW, 14), o2=(1, SQUARE, 12, 0, 2), assign=2, porta=4, ab=(1, 0, 10, 6),
      vcf=(22, 18, 2, 0, 24), fe=(10, 18, 14, 20, 6, 12, 4), ae=(0, 31, 31, 31, 31, 12, 2),
      mg=(0, 21, 20, 2, 0), at=(2, 3, 0)),
    P("SOUL FLUTE", o1=(1, SINE, 15), o2=(2, SINE, 4, 0, 0), noise=4, assign=2, porta=3, vcf=(44, 0, 3, 0, 6),
      fe=(4, 18, 20, 20, 18, 10, 2), ae=(6, 31, 31, 31, 31, 10, 2), mg=(0, 20, 18, 2, 0),
      dl=(7, 8, 6, 0, 0, 6), at=(2, 0, 0)),
    # a bass and a lead at once: saws an octave apart, eight voices, gliding
    P("OCTAVE SOLO", o1=(0, SAW, 14), o2=(1, SAW, 13, 0, 5), assign=3, porta=6, vcf=(30, 10, 2, 0, 16),
      fe=(0, 18, 16, 20, 12, 12, 4), ae=(0, 31, 31, 31, 31, 12, 2), mg=(0, 21, 18, 2, 0), at=(2, 1, 0)),

    # 71..78: rhythm plucks and comping
    # the rhythm guitar's scratch: a short pulse pluck with a breath of noise
    P("CHICKEN SCRATCH", o1=(1, PULSE, 31), o2=(2, NARROW, 18, 0, 1), noise=3, vcf=(34, 10, 3, 0, 20),
      fe=(0, 8, 2, 10, 0, 6, 5), ae=(0, 11, 4, 13, 0, 6, 5)),
    P("MUTED PICK", o1=(1, SAW, 31), o2=(1, NARROW, 20, 0, 1), vcf=(28, 6, 3, 0, 16),
      fe=(0, 7, 2, 9, 0, 5, 5), ae=(0, 10, 4, 12, 0, 5, 5)),
    P("WAH PLUCK", o1=(1, SAW, 27), o2=(1, PULSE, 20, 0, 2), vcf=(22, 18, 2, 0, 26),
      fe=(0, 12, 4, 14, 0, 10, 6), ae=(0, 16, 8, 18, 0, 10, 5)),
    P("STAB CHORDS", o1=(1, SAW, 31), o2=(1, SQUARE, 24, 0, 3), vcf=(30, 6, 2, 0, 20),
      fe=(0, 12, 6, 14, 2, 8, 5), ae=(0, 14, 10, 16, 0, 8, 4), dl=(6, 10, 4, 0, 0, 4)),
    # a fifth on every key: one-finger power stabs
    P("FIFTH STAB", o1=(1, SAW, 31), o2=(1, SAW, 22, 4, 2), vcf=(30, 8, 2, 0, 20),
      fe=(0, 12, 6, 14, 2, 8, 5), ae=(0, 14, 10, 16, 0, 8, 4)),
    P("CHORUS PICK", o1=(1, PULSE, 31), o2=(1, SAW, 22, 0, 2), vcf=(32, 8, 3, 0, 18),
      fe=(0, 12, 4, 14, 0, 10, 5), ae=(0, 16, 8, 18, 0, 10, 5), dl=CHORUS),
    # a pluck answered a dotted eighth later
    P("ECHO PICK", o1=(1, SQUARE, 31), o2=(2, PULSE, 16, 0, 1), vcf=(32, 10, 2, 0, 20),
      fe=(0, 10, 4, 12, 0, 8, 5), ae=(0, 14, 6, 16, 0, 8, 5), dl=(7, 1, 7, 0, 0, 8)),
    P("RHYTHM GUITAR", o1=(1, CLAV, 31), o2=(1, SAW, 22, 0, 2), vcf=(36, 6, 3, 0, 16),
      fe=(0, 10, 4, 12, 0, 8, 5), ae=(0, 14, 8, 18, 0, 8, 5), dl=CHORUS),

    # 81..88: pads and effects
    P("LATE NIGHT PAD", o1=(1, SAW, 31), o2=(1, SAW, 26, 0, 3), vcf=(28, 4, 2, 0, 12),
      fe=(18, 24, 22, 26, 18, 22, 1), ae=(16, 31, 31, 31, 31, 22, 1), dl=CHORUS),
    # the boogie string line, bright and chorused
    P("DISCO STRINGS", o1=(1, STRINGS, 31), o2=(2, SAW, 20, 0, 4), vcf=(42, 2, 2, 0, 8),
      fe=(6, 22, 20, 24, 18, 16, 2), ae=(6, 31, 31, 31, 31, 16, 2), dl=CHORUS),
    P("SOUL CHOIR", o1=(1, CHOIR, 31), o2=(1, SINE, 18, 0, 2), vcf=(38, 0, 2, 0, 4),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(16, 31, 31, 31, 31, 20, 1), mg=(0, 19, 18, 2, 0), dl=CHORUS),
    P("FILTER SWEEP", o1=(1, SAW, 28), o2=(1, PULSE, 24, 0, 3), vcf=(16, 16, 2, 0, 26),
      fe=(24, 28, 26, 30, 20, 26, 0), ae=(18, 31, 31, 31, 31, 24, 0), dl=(7, 8, 8, 3, 8, 8)),
    # the space-funk zap: a whole octave and more falling through a ringing filter
    P("LASER ZAP", o1=(1, SAW, 26), o2=(1, SQUARE, 20, 0, 3), ab=(3, 1, 12, 31), vcf=(30, 20, 2, 0, 20),
      fe=(0, 16, 6, 18, 0, 14, 3), ae=(0, 18, 10, 20, 0, 16, 3), dl=(7, 6, 9, 0, 0, 9)),
    # a square wave on the filter makes the voice chop and talk like a machine
    P("ROBO WAH", o1=(1, SAW, 26), o2=(1, PULSE, 20, 0, 2), vcf=(24, 18, 2, 0, 8),
      fe=(0, 31, 31, 31, 31, 10, 0), ae=(0, 31, 31, 31, 31, 10, 2), mg=(3, 17, 0, 0, 16)),
    # a burst of noise ringing out in the echo, a handclap for the backbeat
    P("CLAP ECHO", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(46, 8, 0, 0, 10),
      fe=(0, 8, 2, 10, 0, 8, 3), ae=(0, 9, 2, 10, 0, 8, 4), dl=(7, 4, 6, 0, 0, 8)),
    # the closer: tines over strings, slow, in a long warm echo
    P("AFTER HOURS", o1=(1, EPIANO, 31), o2=(1, STRINGS, 22, 0, 4), vcf=(36, 2, 2, 0, 10),
      fe=(4, 24, 20, 26, 16, 22, 3), ae=(2, 28, 26, 28, 22, 24, 4), dl=(7, 10, 9, 3, 6, 9)),
]
