#!/usr/bin/env python3
# Copyright (c) 2026 Conte Audio Lab
"""DWGS-8000's own sixteen waves, in the DWGS format, written as C (engine/dw_waves.c).

Each wave is a recipe of our own: harmonic amplitudes from simple acoustic ideas (a plucked string's comb, an organ's
drawbars, formant humps, a hard-synced saw) or a waveform's Fourier series. Nothing is measured from or derived from
Korg's wave ROMs. Like the DWGS chips' data, every wave has eight one-cycle tables, one per octave, of 2048, 2048,
1024, 1024, 512, 512, 512 and 512 8-bit unsigned samples; table t holds harmonics up to 256 >> t, so the highest
note of its octave stays under the 50 kHz clock's Nyquist frequency (table t plays phase increments below 2^(t+9)).
A Lanczos taper keeps the band edge from ringing. One gain per wave (the loudest of its tables at full scale) keeps
the octaves at one level.

  gen_waves.py OUT.c [--svg OUT.svg]
"""
from __future__ import annotations

import argparse
import cmath
import math
from collections.abc import Callable
from pathlib import Path

TABLE_SIZES = (2048, 2048, 1024, 1024, 512, 512, 512, 512)
MAX_H = 256


def gauss(h: float, centre: float, width: float) -> float:
    return math.exp(-(((h - centre) / width) ** 2))


def series(fn: Callable[[float], float], n: int = 4096) -> list[complex]:
    """Fourier coefficients 1..MAX_H of one cycle of fn(phase 0..1), as sine/cosine pairs in one complex number."""
    xs = [fn(i / n) for i in range(n)]
    out = []
    for h in range(1, MAX_H + 1):
        w = -2j * math.pi * h / n
        out.append(2 / n * sum(x * cmath.exp(w * i) for i, x in enumerate(xs)))
    return out


def amplitudes(fn: Callable[[int], float]) -> list[complex]:
    """Sine-phase harmonics with these amplitudes."""
    return [complex(0, -fn(h)) for h in range(1, MAX_H + 1)]


def sync_saw(ratio: float) -> Callable[[float], float]:
    """A saw at `ratio` times the pitch, restarted every cycle (hard sync)."""
    return lambda x: 2 * ((x * ratio) % 1.0) - 1


# (name as the screen shows it, harmonics). Amplitudes are relative: each wave is scaled to full scale afterwards.
WAVES: list[tuple[str, list[complex]]] = [
    ("SAW", amplitudes(lambda h: 1 / h)),
    ("SQUARE", amplitudes(lambda h: 1 / h if h % 2 else 0)),
    ("PULSE", amplitudes(lambda h: abs(math.sin(math.pi * h / 4)) / h)),                    # 25 %
    ("NARROW", amplitudes(lambda h: abs(math.sin(math.pi * h / 8)) / h)),                   # 12.5 %
    ("PIANO", amplitudes(lambda h: abs(math.sin(math.pi * h / 7)) / h ** 1.1 * math.exp(-h / 40))),  # struck at 1/7
    ("E.PIANO", amplitudes(lambda h: {1: 1.0, 2: 0.28, 3: 0.08, 4: 0.035}.get(h, 0)
                           + 0.09 * gauss(h, 16, 1.2))),                                     # the tine's bright ring
    ("CLAV", amplitudes(lambda h: abs(math.sin(math.pi * h * 0.08)) / h * math.exp(-h / 70))),  # plucked near the end
    ("ORGAN", amplitudes(lambda h: {1: 1.0, 3: 1.0, 4: 0.5, 8: 0.25, 6: 0.18}.get(h, 0))),  # drawbars 8' 2 2/3' 2' 1'
    ("BRASS", amplitudes(lambda h: (1 + 2 * gauss(h, 5, 3)) / h * math.exp(-h / 50))),
    ("REED", amplitudes(lambda h: (1 if h % 2 else 0.35) * (1 + 1.2 * gauss(h, 9, 4)) / h * math.exp(-h / 60))),
    ("STRINGS", amplitudes(lambda h: (1 + 0.8 * gauss(h, 4, 2) + 0.6 * gauss(h, 12, 4)) / h * math.exp(-h / 45))),
    ("CHOIR", amplitudes(lambda h: (0.5 if h == 1 else 0) + gauss(h, 2.5, 1.2) + 0.6 * gauss(h, 5.5, 1.5)
                         + 0.25 * gauss(h, 11, 2) + 0.04 / h)),                              # an "ah"'s formants
    ("BASS", amplitudes(lambda h: (0.8 if h == 2 else 1 / h ** 1.6) if h <= 16 else 0)),
    ("SYNC", series(sync_saw(3.4))),
    ("BELL", amplitudes(lambda h: {1: 0.45, 4: 0.6, 7: 0.35, 11: 0.5, 13: 0.3, 17: 0.25, 22: 0.15}.get(h, 0))),
    ("SINE", amplitudes(lambda h: 1.0 if h == 1 else 0)),
]


def table(coef: list[complex], size: int, top: int) -> list[float]:
    """One cycle of `size` samples with harmonics 1..top, Lanczos-tapered."""
    sigma = [1.0] + [math.sin(math.pi * h / (top + 1)) / (math.pi * h / (top + 1)) for h in range(1, top + 1)]
    parts = [(h, abs(coef[h - 1]) * sigma[h], cmath.phase(coef[h - 1])) for h in range(1, top + 1) if coef[h - 1] != 0]
    return [sum(a * math.cos(2 * math.pi * h * i / size + ph) for h, a, ph in parts) for i in range(size)]


def wave_bytes(coef: list[complex]) -> list[int]:
    tables = [table(coef, size, MAX_H >> t) for t, size in enumerate(TABLE_SIZES)]
    peak = max(abs(v) for t in tables for v in t) or 1.0
    return [min(255, max(0, round(127.5 + 127.0 * v / peak))) for t in tables for v in t]


def write_c(path: Path, waves: list[list[int]]) -> None:
    lines = ["/* Copyright (c) 2026 Conte Audio Lab */",
             "/* DWGS-8000's own waves, written by tools/gen_waves.py (its recipes: none is Korg's): 16 waves x 8 octave",
             " * tables (2048, 2048, 1024, 1024, 512 x 4), 8-bit unsigned. Do not edit; run the tool. */",
             '#include "dw_engine.h"', "",
             "const char *const DW_OWN_WAVE_NAMES[16] = {" + ", ".join(f'"{n}"' for n, _ in WAVES) + "};", "",
             "const uint8_t DW_OWN_WAVES[16 * 8192] = {"]
    for w, data in enumerate(waves):
        lines.append(f"    /* {w + 1} {WAVES[w][0]} */")
        for i in range(0, len(data), 32):
            lines.append("    " + ",".join(str(b) for b in data[i:i + 32]) + ",")
    lines.append("};")
    path.write_text("\n".join(lines) + "\n")


def write_svg(path: Path, waves: list[list[int]]) -> None:
    w, h, cols = 220, 110, 4
    parts = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {cols * w} {4 * h}" style="background:#0b0d10">']
    for i, data in enumerate(waves):
        x0, y0 = (i % cols) * w, (i // cols) * h
        pts = " ".join(f"{x0 + 10 + k * (w - 20) / 256:.1f},{y0 + 20 + (255 - data[k * 8]) * (h - 34) / 255:.1f}"
                       for k in range(256))
        parts.append(f'<rect x="{x0 + 4}" y="{y0 + 4}" width="{w - 8}" height="{h - 8}" rx="6" fill="#11161c" '
                     'stroke="#1d3a52"/>')
        parts.append(f'<text x="{x0 + 12}" y="{y0 + 17}" fill="#8fb8d8" font-family="sans-serif" font-size="11">'
                     f"{i + 1} {WAVES[i][0]}</text>")
        parts.append(f'<polyline points="{pts}" fill="none" stroke="#39d0ff" stroke-width="1.5"/>')
    path.write_text("\n".join(parts) + "</svg>\n")


def main() -> None:
    ap = argparse.ArgumentParser(description="Write DWGS-8000's own sixteen waves as C.")
    ap.add_argument("out", type=Path, help="the C file (engine/dw_waves.c)")
    ap.add_argument("--svg", type=Path, help="also draw the lowest octave's tables")
    args = ap.parse_args()
    waves = [wave_bytes(coef) for _, coef in WAVES]
    write_c(args.out, waves)
    if args.svg:
        write_svg(args.svg, waves)
    print(f"{args.out}: 16 waves, {16 * 8192} bytes")


if __name__ == "__main__":
    main()
