#!/usr/bin/env python3
# Copyright (c) 2026 Conte Audio Lab
"""DWGS-8000's own bank: 64 programs of our own for bank A when the build has no factory bank, written as C
(engine/dw_presets.c). Their palette is John Carpenter's scores and the synthesizer records of the 1980s: pulsing
bass ostinatos, detuned brass, string machines, bells in long echoes, sync leads. Each program is set here from the
DW-8000's own parameters, by ear and by the usual recipes of those sounds; none is copied from Korg's factory banks.

  gen_presets.py OUT.c

A program is the init program (dw_program_init) with these changes. The shorthands, in the panel's order:
  o1 = (octave, wave, level)                       octave 0 16', 1 8', 2 4'; wave 0..15 as WAVES below
  o2 = (octave, wave, level, interval, detune)     interval 0 1, 1 m3, 2 M3, 3 4th, 4 5th; detune 0..6
  ab = (select, mode, time, intensity)             select 0 off, 1 OSC 1, 2 OSC 2, 3 both; mode 0 up, 1 down
  vcf = (cutoff, resonance, kbd, polarity, eg)     cutoff 0..63 (6 a octave: 36 = 830 Hz at C4); kbd 0..3; polarity 0 +
  fe, ae = (attack, decay, break, slope, sustain, release, velocity)   the VCF and VCA envelopes
  mg = (wave, frequency, delay, osc, vcf)          wave 0 tri, 1 saw up, 2 saw down, 3 square; 21 = 5.5 Hz
  dl = (time, factor, feedback, mod_frequency, mod_intensity, level)   time 7: 256..512 ms by factor 0..15, 6: half
  at = (osc_mg, vcf, vca); noise, assign (0 POLY 1, 1 POLY 2, 2 UNISON 1, 3 UNISON 2), porta, bend = (osc, vcf)
Envelope times, measured on the engine: attack 12 = 60 ms, 16 = 170 ms, 20 = 0.5 s,
24 = 1.5 s, 28 = 4.8 s; decay 16 = 0.3 s, 20 = 0.8 s, 24 = 1.8 s, 28 = 4 s; release 12 = 0.23 s, 16 = 0.5 s,
20 = 1.2 s, 24 = 2.7 s, 28 = 5.9 s.
"""
from __future__ import annotations

import argparse
from pathlib import Path

from tape_bank import PARAMETERS

SAW, SQUARE, PULSE, NARROW, PIANO, EPIANO, CLAV, ORGAN, BRASS, REED, STRINGS, CHOIR, BASS, SYNC, BELL, SINE = range(16)

INIT = dict(zip((name for name, _ in PARAMETERS), (
    1, 0, 31, 0, 0, 0, 0,
    1, 0, 0, 0, 0, 0, 0, 0,
    40, 0, 2, 0, 16,
    0, 16, 20, 10, 12, 10, 0,
    0, 10, 31, 31, 31, 8, 0,
    0, 20, 0, 0, 0, 2, 0,
    3, 8, 0, 0, 0, 0, 0,
    0, 0, 0)))

GROUPS = {
    "o1": ("osc1_octave", "osc1_wave", "osc1_level"),
    "o2": ("osc2_octave", "osc2_wave", "osc2_level", "osc2_interval", "osc2_detune"),
    "ab": ("autobend_select", "autobend_mode", "autobend_time", "autobend_intensity"),
    "vcf": ("vcf_cutoff", "vcf_resonance", "vcf_keyboard_track", "vcf_eg_polarity", "vcf_eg_intensity"),
    "fe": ("vcf_attack", "vcf_decay", "vcf_break_point", "vcf_slope", "vcf_sustain", "vcf_release", "vcf_velocity"),
    "ae": ("vca_attack", "vca_decay", "vca_break_point", "vca_slope", "vca_sustain", "vca_release", "vca_velocity"),
    "mg": ("mg_wave", "mg_frequency", "mg_delay", "mg_osc", "mg_vcf"),
    "dl": ("delay_time", "delay_factor", "delay_feedback", "delay_mod_frequency", "delay_mod_intensity", "delay_level"),
    "at": ("aftertouch_osc_mg", "aftertouch_vcf", "aftertouch_vca"),
    "bend": ("bend_osc", "bend_vcf"),
}
SINGLE = {"noise": "noise_level", "assign": "assign_mode", "porta": "portamento"}

OSC2_OFF = (1, SAW, 0, 0, 0)
ORGAN_EG = (0, 31, 31, 31, 31, 6, 0)
NO_DELAY = (3, 8, 0, 0, 0, 0)
CHORUS = (0, 10, 0, 9, 14, 11)          # a few milliseconds swept: the string machines' and the poly synths' chorus


def P(name: str, **kw) -> tuple[str, dict[str, int]]:
    prog = dict(INIT)
    for key, value in kw.items():
        if key in GROUPS:
            prog.update(zip(GROUPS[key], value, strict=True))
        else:
            prog[SINGLE[key]] = value
    return name, prog


# The bank as the panel shows it: 11..18, 21..28, ... 81..88.
BANK = [
    # 11..18: the Carpenter palette
    # 11 the opener: two saws an octave apart, detuned, a slow filter swell under a modulated echo; huge in low chords
    P("NIGHT STALKER", o1=(0, SAW, 31), o2=(1, SAW, 31, 0, 3), vcf=(21, 9, 2, 0, 30),
      fe=(15, 23, 18, 26, 12, 21, 4), ae=(3, 31, 31, 31, 31, 22, 2), mg=(0, 3, 0, 0, 2),
      dl=(7, 6, 9, 5, 10, 10), at=(0, 2, 0)),
    # the 5/4 piano motif's voice: a bright struck piano doubled an octave up, a short room echo
    P("SHAPE PIANO", o1=(1, PIANO, 31), o2=(2, PIANO, 12, 0, 1), vcf=(42, 0, 3, 0, 14),
      fe=(0, 22, 10, 24, 0, 16, 3), ae=(0, 25, 18, 27, 0, 15, 4), dl=(6, 4, 4, 0, 0, 5)),
    # the night-city ostinato: a saw and a square on 16', a fast filter blip, for eighth notes from the sequencer
    P("ESCAPE BASS", o1=(0, SAW, 31), o2=(0, SQUARE, 24, 0, 2), vcf=(19, 12, 1, 0, 22),
      fe=(0, 15, 6, 18, 4, 10, 3), ae=(0, 18, 24, 22, 20, 7, 2)),
    # the besieged-station pulse: hollow pulse waves, octave apart, a clipped filter
    P("PRECINCT PULSE", o1=(1, PULSE, 31), o2=(0, NARROW, 20, 0, 1), vcf=(34, 9, 2, 0, 18),
      fe=(0, 13, 8, 16, 6, 10, 2), ae=(0, 16, 20, 20, 12, 8, 2), dl=(6, 10, 5, 0, 0, 5)),
    # bells across the harbour: bell partials an octave apart, ringing into a long echo
    P("FOG BELLS", o1=(1, BELL, 31), o2=(2, BELL, 16, 0, 2), vcf=(50, 0, 2, 0, 6),
      fe=(0, 24, 10, 26, 4, 22, 2), ae=(0, 27, 16, 28, 0, 25, 3), dl=(7, 10, 10, 3, 6, 10)),
    # a slow dark choir with the echo for a church's space
    P("DARK CHOIR", o1=(1, CHOIR, 31), o2=(0, CHOIR, 22, 0, 3), vcf=(36, 2, 2, 0, 6),
      fe=(18, 24, 24, 28, 20, 22, 0), ae=(18, 31, 31, 31, 31, 24, 0), mg=(0, 20, 18, 2, 0),
      dl=(7, 12, 9, 4, 8, 9)),
    # the bar-room organ under a blues line: drawbars and a little key click
    P("SUNGLASS ORGAN", o1=(1, ORGAN, 31), o2=(2, ORGAN, 14, 0, 1), vcf=(52, 0, 3, 0, 4),
      fe=(0, 6, 20, 10, 16, 6, 0), ae=ORGAN_EG, mg=(0, 22, 0, 0, 0), at=(2, 0, 0)),
    # the arctic dread: two low saws far apart, a resonant filter breathing slowly, a hiss of wind
    P("ANTARCTIC DREAD", o1=(0, SAW, 31), o2=(0, SAW, 31, 0, 6), noise=5, vcf=(14, 20, 1, 0, 14),
      fe=(22, 28, 24, 30, 20, 26, 0), ae=(20, 31, 31, 31, 31, 28, 0), mg=(0, 4, 0, 0, 10),
      dl=(7, 14, 10, 2, 6, 8)),

    # 21..28: more of the dark
    # the arpeggio pluck: resonant, short, echoed a dotted eighth later at 120 BPM
    P("STALKER ARP", o1=(1, SAW, 31), o2=(1, SQUARE, 22, 0, 2), vcf=(30, 11, 2, 0, 24),
      fe=(0, 12, 4, 14, 0, 10, 3), ae=(0, 16, 12, 18, 0, 10, 3), dl=(7, 1, 8, 0, 0, 8)),
    # the stinger's floor: a sine and a saw falling an octave into the key
    P("SUB BOOM", o1=(0, SINE, 31), o2=(0, SAW, 12, 0, 0), ab=(3, 1, 14, 24), vcf=(30, 4, 1, 0, 16),
      fe=(0, 20, 8, 24, 0, 22, 2), ae=(0, 26, 22, 28, 0, 24, 3), dl=(7, 12, 6, 0, 0, 6)),
    # the evil car's lead: a sync wave and a saw in unison, gliding, vibrato from the keys' pressure
    P("CRIMSON SYNC", o1=(1, SYNC, 15), o2=(1, SAW, 12, 0, 3), assign=2, porta=6, vcf=(44, 6, 2, 0, 8),
      fe=(0, 18, 20, 20, 16, 12, 2), ae=(0, 31, 31, 31, 31, 10, 1), mg=(0, 21, 14, 2, 0),
      dl=(6, 8, 5, 0, 0, 5), at=(2, 1, 0)),
    # the small-town string machine: strings and a saw, slow, through the chorus
    P("HADDON STRINGS", o1=(1, STRINGS, 31), o2=(1, SAW, 20, 0, 4), vcf=(40, 0, 2, 0, 6),
      fe=(14, 24, 24, 28, 22, 20, 0), ae=(14, 31, 31, 31, 31, 20, 1), dl=CHORUS),
    # a fourth stacked on a fourth's pull: a tense pad whose filter wanders
    P("TENSION PAD", o1=(1, SAW, 31), o2=(1, PULSE, 24, 3, 4), vcf=(26, 12, 2, 0, 10),
      fe=(20, 26, 24, 28, 20, 22, 0), ae=(16, 31, 31, 31, 31, 22, 0), mg=(0, 6, 0, 0, 8),
      dl=(7, 8, 8, 3, 6, 7)),
    # low brass that swells, the sound of something coming
    P("DREAD BRASS", o1=(0, BRASS, 31), o2=(1, SAW, 24, 0, 3), vcf=(24, 6, 2, 0, 22),
      fe=(16, 22, 20, 24, 16, 18, 3), ae=(8, 31, 31, 31, 31, 18, 2), dl=(7, 6, 6, 3, 6, 7), at=(0, 2, 0)),
    # a glass pluck repeating itself into the distance (the season of the witch)
    P("GLASS ECHO", o1=(1, SINE, 31), o2=(2, BELL, 10, 0, 1), vcf=(48, 0, 2, 0, 4),
      fe=(0, 20, 10, 22, 0, 18, 2), ae=(0, 22, 14, 24, 0, 20, 3), dl=(7, 15, 12, 0, 0, 12)),
    # the warning: a saw rising and falling, a siren
    P("SIREN SWEEP", o1=(1, SAW, 31), o2=(1, SQUARE, 18, 4, 2), vcf=(38, 10, 2, 0, 4),
      fe=(0, 31, 31, 31, 31, 12, 0), ae=(4, 31, 31, 31, 31, 14, 0), mg=(0, 10, 0, 30, 6), dl=(6, 12, 8, 0, 0, 6)),

    # 31..38: basses
    P("FAT BASS", o1=(0, SAW, 31), o2=(0, SQUARE, 26, 0, 1), vcf=(20, 6, 1, 0, 22),
      fe=(0, 17, 10, 20, 6, 8, 3), ae=(0, 20, 26, 24, 22, 6, 2)),
    # the disco octave bass for sixteenths
    P("OCTAVE BASS", o1=(0, SAW, 31), o2=(1, SAW, 22, 0, 2), vcf=(26, 10, 2, 0, 18),
      fe=(0, 12, 4, 14, 2, 6, 3), ae=(0, 16, 14, 18, 4, 5, 2)),
    P("POP BASS", o1=(0, SQUARE, 31), o2=(0, PULSE, 20, 0, 2), vcf=(26, 4, 2, 0, 14),
      fe=(0, 13, 8, 16, 4, 7, 2), ae=(0, 18, 24, 20, 18, 6, 2)),
    P("SUB SINE BASS", o1=(0, SINE, 31), o2=(0, SQUARE, 6, 0, 0), vcf=(40, 0, 1, 0, 0),
      fe=(0, 16, 20, 10, 16, 8, 0), ae=(0, 22, 28, 24, 24, 6, 2)),
    P("RUBBER BASS", o1=(0, SAW, 31), o2=(0, SAW, 22, 0, 1), vcf=(22, 13, 1, 0, 28),
      fe=(0, 14, 6, 16, 2, 6, 4), ae=(0, 18, 24, 20, 20, 5, 2)),
    P("SLAP BASS", o1=(1, BASS, 31), o2=(1, CLAV, 14, 0, 1), vcf=(34, 4, 2, 0, 18),
      fe=(0, 10, 6, 14, 2, 8, 4), ae=(0, 20, 16, 24, 0, 8, 4)),
    P("DIGITAL BASS", o1=(0, BASS, 31), o2=(1, SYNC, 12, 0, 1), vcf=(30, 8, 2, 0, 16),
      fe=(0, 14, 8, 18, 4, 8, 3), ae=(0, 20, 22, 22, 16, 6, 3)),
    P("PEDAL DRONE", o1=(0, SAW, 31), o2=(0, SAW, 31, 0, 5), vcf=(18, 8, 1, 0, 10),
      fe=(16, 26, 24, 28, 22, 24, 0), ae=(10, 31, 31, 31, 31, 24, 0), mg=(0, 5, 0, 0, 4)),

    # 41..48: pads and strings
    P("WARM POLY PAD", o1=(1, SAW, 31), o2=(1, SAW, 28, 0, 3), vcf=(32, 4, 2, 0, 12),
      fe=(20, 24, 22, 26, 18, 22, 0), ae=(16, 31, 31, 31, 31, 22, 1), dl=CHORUS),
    P("STRING MACHINE", o1=(1, STRINGS, 31), o2=(2, STRINGS, 22, 0, 4), vcf=(46, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(15, 31, 31, 31, 31, 19, 1), dl=CHORUS),
    P("VOX HUMANA", o1=(1, CHOIR, 31), o2=(1, SINE, 16, 0, 2), vcf=(40, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(17, 31, 31, 31, 31, 21, 0), mg=(0, 19, 16, 2, 0), dl=CHORUS),
    P("GLASS PAD", o1=(1, STRINGS, 31), o2=(2, BELL, 18, 0, 3), vcf=(40, 2, 2, 0, 8),
      fe=(18, 26, 24, 28, 20, 24, 0), ae=(16, 31, 31, 31, 31, 25, 0), dl=(7, 9, 9, 3, 8, 9)),
    P("SLOW SWEEP", o1=(1, SAW, 31), o2=(1, PULSE, 26, 0, 3), vcf=(16, 14, 2, 0, 26),
      fe=(27, 28, 26, 30, 22, 26, 0), ae=(18, 31, 31, 31, 31, 24, 0), dl=(7, 6, 8, 3, 8, 8)),
    P("CHORUS PAD", o1=(1, PULSE, 31), o2=(1, PULSE, 28, 0, 2), vcf=(34, 4, 2, 0, 10),
      fe=(14, 24, 22, 26, 18, 20, 0), ae=(12, 31, 31, 31, 31, 20, 1), dl=CHORUS),
    P("DARK STRINGS", o1=(0, STRINGS, 31), o2=(1, SAW, 22, 0, 4), vcf=(30, 4, 2, 0, 10),
      fe=(18, 26, 24, 28, 20, 22, 0), ae=(17, 31, 31, 31, 31, 22, 0), dl=CHORUS),
    # the night drive: wide saws under an eighth-note echo
    P("NIGHT DRIVE PAD", o1=(1, SAW, 31), o2=(1, SAW, 30, 0, 4), vcf=(30, 8, 2, 0, 14),
      fe=(12, 24, 20, 26, 16, 20, 0), ae=(8, 31, 31, 31, 31, 20, 1), dl=(7, 1, 9, 4, 6, 9)),

    # 51..58: brass
    P("POLY BRASS", o1=(1, SAW, 31), o2=(1, SAW, 28, 0, 3), vcf=(26, 4, 2, 0, 24),
      fe=(10, 20, 22, 22, 18, 12, 3), ae=(4, 31, 31, 31, 31, 12, 2), at=(0, 2, 0)),
    P("BRASS STAB", o1=(1, SAW, 31), o2=(1, SAW, 28, 0, 3), vcf=(26, 6, 2, 0, 26),
      fe=(6, 16, 12, 18, 6, 12, 4), ae=(2, 20, 20, 22, 0, 12, 3), dl=(6, 12, 5, 0, 0, 6)),
    # the epic brass: slow, with pressure opening it and a long echo for its hall
    P("EPIC BRASS", o1=(1, BRASS, 31), o2=(1, SAW, 26, 0, 4), vcf=(24, 6, 2, 0, 22),
      fe=(14, 22, 22, 26, 18, 22, 2), ae=(12, 31, 31, 31, 31, 24, 1), mg=(0, 20, 20, 2, 0),
      dl=(7, 12, 9, 3, 6, 9), at=(1, 3, 0)),
    P("HORN SECTION", o1=(1, BRASS, 31), o2=(1, REED, 22, 0, 2), vcf=(30, 2, 2, 0, 18),
      fe=(8, 18, 20, 20, 18, 12, 3), ae=(6, 31, 31, 31, 31, 13, 2), at=(0, 2, 0)),
    P("SYNC BRASS", o1=(1, SYNC, 31), o2=(1, SAW, 26, 0, 3), vcf=(28, 6, 2, 0, 22),
      fe=(8, 20, 20, 22, 16, 12, 3), ae=(4, 31, 31, 31, 31, 12, 2), at=(0, 2, 0)),
    P("FANFARE", o1=(0, SAW, 31), o2=(1, BRASS, 28, 0, 3), vcf=(28, 4, 2, 0, 22),
      fe=(10, 20, 22, 22, 20, 14, 3), ae=(6, 31, 31, 31, 31, 14, 2), dl=(7, 10, 6, 0, 0, 6)),
    P("SOFT HORNS", o1=(1, BRASS, 31), o2=(1, SINE, 18, 0, 2), vcf=(26, 0, 2, 0, 12),
      fe=(14, 22, 22, 24, 18, 16, 1), ae=(12, 31, 31, 31, 31, 16, 1), dl=CHORUS),
    # the arena stab: bright and wide, for big major chords
    P("ARENA STAB", o1=(1, SAW, 31), o2=(1, SAW, 30, 0, 4), vcf=(34, 4, 2, 0, 20),
      fe=(2, 18, 16, 20, 10, 14, 2), ae=(0, 22, 22, 24, 8, 14, 2), dl=CHORUS),

    # 61..68: leads
    P("SYNC LEAD", o1=(1, SYNC, 15), o2=(1, SAW, 11, 0, 2), assign=2, porta=4, vcf=(46, 6, 2, 0, 10),
      fe=(0, 20, 20, 22, 18, 12, 2), ae=(0, 31, 31, 31, 31, 10, 1), mg=(0, 21, 16, 2, 0), at=(2, 1, 0)),
    P("SQUARE LEAD", o1=(1, SQUARE, 12), o2=(1, SQUARE, 10, 0, 2), assign=2, porta=2, vcf=(38, 4, 2, 0, 14),
      fe=(0, 16, 16, 18, 12, 10, 2), ae=(0, 31, 31, 31, 31, 9, 1), mg=(0, 21, 18, 2, 0), at=(2, 0, 0)),
    # the TV-cop lead: a saw and a square bending, fat in unison
    P("MIAMI LEAD", o1=(1, SAW, 14), o2=(1, SQUARE, 12, 0, 4), assign=2, porta=5, vcf=(36, 10, 2, 0, 16),
      fe=(0, 18, 18, 20, 14, 12, 2), ae=(0, 31, 31, 31, 31, 12, 1), mg=(0, 21, 14, 2, 0),
      dl=(6, 10, 6, 0, 0, 6), bend=(5, 0), at=(2, 1, 0)),
    P("FLUTE", o1=(1, SINE, 31), o2=(2, SINE, 6, 0, 0), noise=6, vcf=(44, 0, 3, 0, 6),
      fe=(4, 18, 20, 20, 18, 10, 2), ae=(6, 31, 31, 31, 31, 10, 2), mg=(0, 20, 20, 2, 0), at=(2, 0, 0)),
    P("FAT SAW LEAD", o1=(1, SAW, 13), o2=(1, SAW, 13, 0, 5), assign=2, porta=3, vcf=(40, 8, 2, 0, 12),
      fe=(0, 20, 20, 22, 16, 12, 2), ae=(0, 31, 31, 31, 31, 12, 1), mg=(0, 21, 16, 2, 0), at=(2, 1, 0)),
    P("GLIDE LEAD", o1=(1, PULSE, 16), o2=(2, SAW, 10, 0, 2), assign=2, porta=14, vcf=(40, 10, 2, 0, 12),
      fe=(0, 20, 20, 22, 16, 12, 2), ae=(0, 31, 31, 31, 31, 12, 1), mg=(0, 21, 20, 2, 0),
      dl=(7, 4, 7, 0, 0, 7)),
    P("WHISTLE", o1=(2, SINE, 31), o2=OSC2_OFF, vcf=(48, 0, 3, 0, 0),
      fe=(0, 31, 31, 31, 31, 10, 0), ae=(8, 31, 31, 31, 31, 12, 1), mg=(0, 21, 16, 3, 0), dl=(7, 8, 6, 0, 0, 6)),
    P("SCREAM LEAD", o1=(1, SYNC, 31), o2=(2, SYNC, 20, 0, 3), assign=2, porta=4, vcf=(36, 20, 2, 0, 18),
      fe=(0, 22, 18, 24, 14, 12, 3), ae=(0, 31, 31, 31, 31, 12, 1), mg=(0, 22, 12, 3, 0), at=(2, 2, 0)),

    # 71..78: keys, bells and plucks
    # the eighties' FM tine piano
    P("TINE PIANO", o1=(1, EPIANO, 31), o2=(1, BELL, 8, 0, 2), vcf=(50, 0, 2, 0, 6),
      fe=(0, 20, 10, 22, 4, 16, 3), ae=(0, 24, 16, 26, 0, 16, 5), dl=CHORUS),
    P("SYNTH PIANO", o1=(1, PIANO, 31), o2=(1, SAW, 12, 0, 2), vcf=(36, 2, 3, 0, 18),
      fe=(0, 20, 10, 22, 0, 14, 4), ae=(0, 24, 16, 26, 0, 14, 5)),
    P("FUNK CLAV", o1=(1, CLAV, 31), o2=(2, CLAV, 12, 0, 1), vcf=(38, 10, 3, 0, 20),
      fe=(0, 12, 6, 16, 2, 8, 4), ae=(0, 18, 14, 22, 0, 8, 4)),
    P("KALIMBA", o1=(1, SINE, 31), o2=(2, BELL, 14, 0, 0), vcf=(48, 0, 2, 0, 6),
      fe=(0, 14, 6, 18, 0, 12, 3), ae=(0, 18, 8, 20, 0, 14, 4), dl=(6, 8, 4, 0, 0, 5)),
    P("GLOCKENSPIEL", o1=(2, BELL, 31), o2=(2, SINE, 14, 0, 0), vcf=(54, 0, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(0, 24, 12, 26, 0, 22, 4), dl=(7, 6, 6, 0, 0, 6)),
    P("HARPSICHORD", o1=(2, NARROW, 31), o2=(1, PULSE, 20, 0, 2), vcf=(44, 2, 3, 0, 12),
      fe=(0, 18, 8, 20, 0, 12, 2), ae=(0, 20, 10, 22, 0, 12, 2)),
    P("SYNTH PLUCK", o1=(1, SAW, 31), o2=(1, PULSE, 24, 0, 3), vcf=(27, 12, 2, 0, 26),
      fe=(0, 13, 4, 16, 0, 12, 3), ae=(0, 18, 8, 20, 0, 14, 3), dl=(7, 2, 7, 3, 4, 7)),
    P("VIBES", o1=(1, SINE, 31), o2=(2, BELL, 10, 0, 1), vcf=(46, 0, 2, 0, 4),
      fe=(0, 22, 12, 24, 0, 18, 3), ae=(0, 24, 14, 26, 0, 20, 4), mg=(0, 17, 0, 0, 3), dl=CHORUS),

    # 81..88: sequences, drones and effects
    P("SEQUENCER", o1=(1, SAW, 31), o2=(1, SAW, 20, 4, 2), vcf=(30, 11, 2, 0, 24),
      fe=(0, 13, 4, 15, 0, 8, 3), ae=(0, 16, 12, 18, 0, 8, 2), dl=(7, 1, 7, 0, 0, 7)),
    P("HEARTBEAT", o1=(0, SINE, 31), o2=(0, SQUARE, 8, 0, 0), ab=(3, 1, 8, 14), vcf=(24, 6, 0, 0, 10),
      fe=(0, 12, 4, 14, 0, 10, 2), ae=(0, 14, 8, 16, 0, 10, 3)),
    P("NIGHT WIND", o1=(1, SINE, 0), o2=OSC2_OFF, noise=31, vcf=(46, 12, 0, 0, 10),
      fe=(20, 28, 24, 30, 20, 26, 0), ae=(18, 31, 31, 31, 31, 26, 0), mg=(0, 3, 0, 0, 14),
      dl=(7, 10, 8, 2, 10, 8)),
    P("SAUCER", o1=(1, SINE, 31), o2=(2, SAW, 14, 4, 6), vcf=(42, 16, 2, 0, 6),
      fe=(0, 31, 31, 31, 31, 18, 0), ae=(10, 31, 31, 31, 31, 20, 0), mg=(0, 26, 0, 24, 8),
      dl=(7, 6, 10, 0, 0, 9)),
    P("THUNDER", o1=(0, SAW, 20), o2=(0, SQUARE, 20, 0, 6), noise=31, vcf=(20, 10, 0, 0, 24),
      fe=(0, 26, 12, 28, 0, 26, 2), ae=(0, 27, 20, 28, 0, 27, 2), mg=(3, 12, 0, 0, 4), dl=(7, 15, 8, 0, 0, 8)),
    P("ALARM", o1=(1, SQUARE, 31), o2=(2, SQUARE, 16, 0, 1), vcf=(44, 6, 2, 0, 0),
      fe=(0, 31, 31, 31, 31, 8, 0), ae=(0, 31, 31, 31, 31, 8, 0), mg=(3, 14, 0, 14, 0)),
    P("SPACE DRONE", o1=(0, CHOIR, 31), o2=(1, SAW, 24, 4, 5), vcf=(40, 6, 2, 0, 12),
      fe=(22, 30, 26, 30, 22, 28, 0), ae=(20, 31, 31, 31, 31, 28, 0), mg=(0, 2, 0, 0, 12),
      dl=(7, 14, 11, 2, 8, 9)),
    # the last transmission: bells a fifth apart, out of tune, in an endless echo
    P("LAST SIGNAL", o1=(1, BELL, 31), o2=(1, SYNC, 16, 4, 6), vcf=(40, 12, 2, 0, 10),
      fe=(0, 24, 12, 26, 4, 24, 2), ae=(0, 26, 16, 28, 0, 26, 3), mg=(0, 9, 0, 3, 0), dl=(7, 13, 13, 2, 6, 11)),
]


def c_program(name: str, prog: dict[str, int]) -> str:
    values = []
    for key, maximum in PARAMETERS:
        v = prog[key]
        if not 0 <= v <= maximum:
            raise SystemExit(f"{name}: {key}={v} out of 0..{maximum}")
        values.append(v)
    if len(name) > 15 or name != name.upper():
        raise SystemExit(f"{name!r}: at most 15 upper-case characters")
    return f'    {{"{name}", {{{", ".join(map(str, values))}}}}},\n'


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    a = ap.parse_args()
    if len(BANK) != 64:
        raise SystemExit(f"{len(BANK)} programs: the bank has 64")
    names = [n for n, _ in BANK]
    if len(set(names)) != 64:
        raise SystemExit("two programs share a name")
    a.out.write_text(
        "/* Copyright (c) 2026 Conte Audio Lab */\n"
        "/* DWGS-8000's own bank (tools/gen_presets.py writes this file; edit that, not this) */\n"
        '#include "dw_presets.h"\n\n'
        "const dw_program_t DW_OWN_BANK[64] = {\n" + "".join(c_program(n, p) for n, p in BANK) + "};\n")
    print(f"{a.out}: 64 programs")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
