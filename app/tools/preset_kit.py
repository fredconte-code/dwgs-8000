# Copyright (c) 2026 Conte Audio Lab
"""The parts DWGS-8000's own banks are written with (banks/bank_*.py; tools/gen_presets.py writes them out).

A program is the init program (dw_program_init) with these changes. The shorthands, in the panel's order:
  o1 = (octave, wave, level)                       octave 0 16', 1 8', 2 4'; wave 0..15 as below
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



def values(name: str, prog: dict[str, int]) -> list[int]:
    """a program's 51 values, in the DW-8000's order, its name and every value checked"""
    out = []
    for key, maximum in PARAMETERS:
        v = prog[key]
        if not 0 <= v <= maximum:
            raise SystemExit(f"{name}: {key}={v} out of 0..{maximum}")
        out.append(v)
    if not 0 < len(name) <= 15 or name != name.upper() or not all(32 <= ord(c) < 96 for c in name):
        raise SystemExit(f"{name!r}: 1 to 15 upper-case characters (ASCII 32..95)")
    return out
