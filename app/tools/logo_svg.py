#!/usr/bin/env python3
# Copyright (c) 2026 Conte Audio Lab
"""Write the DWGS-8000 logotype as SVG for the web page, from the splash's own table (ui/splash.c POLY_N, POLY_V):
each polygon slanted as the splash slants it and stroked with mitred corners, "DWGS" in one colour, "-8000" in
another.

Usage: logo_svg.py OUT.svg
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

SPLASH = Path(__file__).resolve().parents[1] / "ui" / "splash.c"
DWGS_POLYS = 5          # D, its slot, W, G, S: the first colour; the rest the second
LIGHT, BLUE = "#d6dbe2", "#2fa3ee"


def grab(pattern: str, src: str, flags: int = 0) -> str:
    m = re.search(pattern, src, flags)
    if m is None:
        raise SystemExit(f"splash.c: no match for {pattern!r}")
    return m.group(1)


def table(src: str) -> tuple[list[int], list[tuple[float, float]], float, float, float]:
    counts = [int(v) for v in grab(r"POLY_N\[NPOLY\] = \{([^}]*)\}", src).split(",")]
    body = re.sub(r"/\*.*?\*/", "", grab(r"POLY_V\[NVERT\]\[2\] = \{(.*?)\n\};", src, re.DOTALL), flags=re.DOTALL)
    pts = [(float(x.rstrip("f")), float(y.rstrip("f"))) for x, y in re.findall(r"\{([-\d.f]+), ([-\d.f]+)\}", body)]
    shear, base, line = (float(grab(rf"#define {name} ([\d.]+)f", src)) for name in ("SHEAR", "BASE", "LINE"))
    return counts, pts, shear, base, line


def main() -> int:
    out = Path(sys.argv[1])
    counts, pts, shear, base, line = table(SPLASH.read_text())
    if sum(counts) != len(pts):
        raise SystemExit(f"splash.c: {sum(counts)} vertices counted, {len(pts)} found")
    slanted = [(x - shear * (y - base), y) for x, y in pts]
    pad = line * 2
    x0 = min(x for x, _ in slanted) - pad
    x1 = max(x for x, _ in slanted) + pad
    y0 = min(y for _, y in slanted) - pad
    y1 = max(y for _, y in slanted) + pad
    paths, v = [], 0
    for i, n in enumerate(counts):
        d = "M" + " L".join(f"{x - x0:.1f} {y - y0:.1f}" for x, y in slanted[v:v + n]) + " Z"
        paths.append(f'  <path d="{d}" stroke="{LIGHT if i < DWGS_POLYS else BLUE}"/>')
        v += n
    svg = (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {x1 - x0:.0f} {y1 - y0:.0f}" role="img" '
           f'aria-label="DWGS-8000">\n <g fill="none" stroke-width="{line}" stroke-linejoin="miter" '
           f'stroke-miterlimit="10">\n' + "\n".join(paths) + "\n </g>\n</svg>\n")
    out.write_text(svg)
    return 0


if __name__ == "__main__":
    sys.exit(main())
