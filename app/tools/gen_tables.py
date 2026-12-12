#!/usr/bin/env python3
# Copyright (c) 2026 Conte Audio Lab
"""DWGS-8000's own tables (engine/dw_tables.c): the ROM the instrument plays when the player has loaded none.

The engine reads the tables the DW-8000's OS keeps in its ROM, in their formats (engine/dw_engine.h, dw_rom_t). These
are ours: each one is computed from a musical quantity we chose (an envelope's time, an LFO's frequency, a glide's
time, a bend's depth), through the engine's own arithmetic, so a setting does what its name says. None is read from
or fitted to Korg's ROM. The pitch table is equal temperament from A = 440 Hz.

The engine's clocks (engine/dw_synth.c): the DWGS clock is 50 kHz, a control tick 348 of its samples (6.96 ms), a
voice's pitch update every other tick (13.92 ms); 768 pitch units an octave (64 a semitone).

  gen_tables.py OUT.c
"""
from __future__ import annotations

import argparse
from pathlib import Path

CLOCK = 50_000
TICK = 348 / CLOCK                 # s
PITCH_TICK = 2 * TICK              # s
UNITS_PER_OCTAVE = 768
UNITS_PER_SEMITONE = 64
CENTS_PER_UNIT = 1200 / UNITS_PER_OCTAVE


def curve(i: int, lo: float, hi: float, shape: float = 1.0, n: int = 32) -> float:
    """Setting i of n, from lo to hi on a log scale, `shape` > 1 spending more settings on the short end."""
    return lo * (hi / lo) ** ((i / (n - 1)) ** shape)


def clamp(v: float, lo: int, hi: int) -> int:
    return max(lo, min(hi, round(v)))


def rising(values: list[int]) -> list[int]:
    """Every setting a step above the last: at the slow end, integer steps would repeat a value."""
    out = list(values)
    for i in range(1, len(out)):
        out[i] = max(out[i], out[i - 1] + 1)
    return out


def falling(values: list[int]) -> list[int]:
    """Every setting a step below the last, made from the slow end up."""
    out = list(values)
    for i in range(len(out) - 2, -1, -1):
        out[i] = max(out[i], out[i + 1] + 1)
    return out


def pitch_table() -> list[int]:
    """One octave of phase increments (2^18 per cycle at the 50 kHz clock), from F#8, 3.125 cents a step."""
    fsharp8 = 440.0 * 2 ** (45 / 12)
    return [round(fsharp8 * 2 ** (i / 384) * 2 ** 18 / CLOCK) for i in range(384)]


def eg_step() -> list[int]:
    """Attack (and slope) step a tick: the level runs 0..65535, so a time of t takes 65535 / step ticks.
    Attack 0 is one tick; 31 is 12 s."""
    return [clamp(65535 / (curve(i, TICK, 12.0, 1.25) / TICK), 1, 0xFFFF) for i in range(32)]


def eg_prescale(i: int) -> int:
    """The engine's (engine/dw_core.c eg_prescale): the decay and release run every (prescale + 1) ticks."""
    return 0 if i < 15 else 1 if i < 21 else 3


def eg_rate() -> list[int]:
    """Decay and release: each step takes level x rate / 256 off, a time constant of 256 / rate steps; the time to
    fall to 1/256 (48 dB) is 5.5 time constants. Release 0 is 40 ms (the fastest a step a tick allows); 31 is 15 s.
    Within each prescale's settings the rate falls a step at least."""
    out = []
    for i in range(32):
        t = curve(i, 0.040, 15.0, 1.2)
        steps = t / (TICK * (eg_prescale(i) + 1))
        out.append(clamp(256 * 5.5 / steps, 1, 255))
    return falling(out[:15]) + falling(out[15:21]) + falling(out[21:])


def vca_vel() -> list[list[int]]:
    """VCA velocity codes (gain (8 x top bit + low 3 bits) / 15): setting 0 ignores velocity; 7 spans the range."""
    rows = []
    for w in range(8):
        row = []
        for i in range(16):
            k = clamp(8 + (i - 8) * w / 7, 1, 15) if w else 8
            row.append(0x80 | (k - 8) if k >= 8 else k)
        rows.append(row)
    return rows


def vcf_vel() -> list[int]:
    out = []
    for i in range(17):
        k = clamp(i, 1, 15)
        out.append(0x80 | (k - 8) if k >= 8 else k)
    return out


def detune() -> list[int]:
    """OSC 2 detune settings 0..6, in cents."""
    return [clamp(c / CENTS_PER_UNIT, 0, 255) for c in (0, 3, 6, 10, 14, 19, 25)]


def interval() -> list[int]:
    """OSC 2 interval: unison, minor third, major third, fourth, fifth."""
    return [s * UNITS_PER_SEMITONE for s in (0, 3, 4, 5, 7)]


def mg_rate() -> list[int]:
    """The MG's phase step: a triangle (or ramp) of rate r runs at r x 0.140 Hz (engine mg_rate and mg_tick);
    MG frequency 0 is 0.15 Hz, 31 is 30 Hz. (The delay's modulation reads the same table at a quarter of it.)"""
    return rising([clamp(curve(i, 0.15, 30.0) / MG_HZ_PER_RATE, 1, 255) for i in range(32)])


MG_HZ_PER_RATE = 128 / (2 * 65536 * TICK)


def mg_square() -> list[int]:
    """The square MG toggles every r ticks; 0 means 512. The frequencies mg_rate gives."""
    out = []
    for rate in mg_rate():
        r = 1 / (2 * rate * MG_HZ_PER_RATE * TICK)
        out.append(0 if r > 383 else clamp(r, 1, 255))
    return out


def mg_delay() -> list[int]:
    """The MG's delay after the first key, in units of 4 ticks: 0 to 5 s."""
    return [clamp(5.0 * (i / 31) ** 2 / (4 * TICK), 0, 255) for i in range(32)]


def ab_int() -> list[int]:
    """Autobend depth: the start offset is 8 x this in pitch units (1/8 semitone); 31 is an octave."""
    return [clamp(12 * (i / 31) ** 1.5 * 8, 0, 255) for i in range(32)]


def ab_time() -> list[int]:
    """Autobend time: the offset counts down by intensity x this / 2 + 1 each pitch update, which takes
    512 / this updates whatever the depth. Time 0 is 30 ms, 31 is 2.5 s."""
    return falling([clamp(512 * PITCH_TICK / curve(i, 0.03, 2.5), 1, 255) for i in range(32)])


def porta() -> list[int]:
    """Portamento step, pitch units an update: setting 1 glides an octave in 30 ms, the slowest about 10 s (0 is
    off)."""
    steps = [clamp(UNITS_PER_OCTAVE * PITCH_TICK / curve(i - 1, 0.03, 8.0, n=31), 1, 0xFFFF) for i in range(1, 32)]
    return [4000, *falling(steps)]


def dl_atten() -> list[int]:
    """Delay feedback and level words for the TC9154AP (engine dw_tc9154_db): 15 is 0 dB, 4 dB a step down."""
    out = []
    for i in range(16):
        db = (15 - i) * 4
        out.append((0x8000 >> (db // 10)) | (0x100 >> ((db % 10) // 2)))
    return out


def c_list(values: list[int], per_line: int = 16, indent: str = "        ") -> str:
    rows = [", ".join(str(v) for v in values[i:i + per_line]) for i in range(0, len(values), per_line)]
    return "{\n" + ",\n".join(indent + r for r in rows) + "}"


def main() -> None:
    ap = argparse.ArgumentParser(description="Write DWGS-8000's own tables as C.")
    ap.add_argument("out", type=Path, help="the C file (engine/dw_tables.c)")
    out = ap.parse_args().out
    fields = [
        ("pitch", c_list(pitch_table(), 12)), ("eg_step", c_list(eg_step())), ("eg_rate", c_list(eg_rate())),
        ("vca_vel", "{\n" + ",\n".join("        " + c_list(r, 16, "").replace("\n", " ") for r in vca_vel()) + "}"),
        ("vcf_vel", c_list(vcf_vel(), 17)), ("detune", c_list(detune())), ("interval", c_list(interval())),
        ("mg_rate", c_list(mg_rate())), ("mg_square", c_list(mg_square())), ("mg_delay", c_list(mg_delay())),
        ("ab_int", c_list(ab_int())), ("ab_time", c_list(ab_time())), ("porta", c_list(porta())),
        ("dl_atten", c_list(dl_atten())),
    ]
    text = ["/* Copyright (c) 2026 Conte Audio Lab */",
            "/* DWGS-8000's own ROM: its waves (dw_waves.c) and tables, written by tools/gen_tables.py from musical",
            " * quantities of our own (none is Korg's). Do not edit; run the tool. */",
            '#include "dw_engine.h"', "",
            "const dw_rom_t DW_OWN_ROM = {",
            "    .waves = DW_OWN_WAVES,"]
    text += [f"    .{name} = {body}," for name, body in fields]
    text += ["    .korg = 0,", "};"]
    out.write_text("\n".join(text) + "\n")
    print(f"{out}: the own ROM's tables")


if __name__ == "__main__":
    main()
