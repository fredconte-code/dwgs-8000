#!/usr/bin/env python3
# Copyright (c) 2026 Conte Audio Lab
"""DWGS-8000's own banks, A..H (banks/bank_*.py, each 64 programs of our own): A and B written as C for the firmware
(engine/dw_presets.c: banks A and B when the build has no factory bank), and all eight as JSON for the page, which
installs any of them into any bank (web/banks/). Each program is set from the DW-8000's own parameters, by ear and
by the usual recipes of its sound; none is copied from Korg's factory banks.

  gen_presets.py ENGINE_C WEB_BANKS_DIR
"""
from __future__ import annotations

import argparse
import importlib
import json
from pathlib import Path

from preset_kit import values

LETTERS = "ABCDEFGH"
BUILT_IN = "AB"                 # the banks the firmware holds; the others only on the page


def load(letter: str) -> tuple[str, str, list[tuple[str, list[int]]]]:
    """bank letter's title, theme and programs, checked: 64, names unique in the bank"""
    m = importlib.import_module(f"banks.bank_{letter.lower()}")
    progs = [(name, values(name, prog)) for name, prog in m.BANK]
    if len(progs) != 64:
        raise SystemExit(f"bank {letter}: {len(progs)} programs, a bank has 64")
    names = [n for n, _ in progs]
    twice = sorted({n for n in names if names.count(n) > 1})
    if twice:
        raise SystemExit(f"bank {letter}: names used twice: {', '.join(twice)}")
    theme = " ".join((m.__doc__ or "").split(". ", 1)[-1].split())
    return m.TITLE, theme, progs


def c_bank(progs: list[tuple[str, list[int]]]) -> str:
    return "".join(f'    {{"{n}", {{{", ".join(map(str, v))}}}}},\n' for n, v in progs)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("engine_c", type=Path)
    ap.add_argument("web_banks", type=Path)
    a = ap.parse_args()
    banks = {letter: load(letter) for letter in LETTERS}
    a.engine_c.write_text(
        "/* Copyright (c) 2026 Conte Audio Lab */\n"
        "/* DWGS-8000's own banks A and B (tools/gen_presets.py writes this file from tools/banks/; edit those) */\n"
        '#include "dw_presets.h"\n\n'
        "const dw_program_t DW_OWN_BANKS[2][64] = {{\n" + "}, {\n".join(c_bank(banks[b][2]) for b in BUILT_IN) + "}};\n")
    a.web_banks.mkdir(parents=True, exist_ok=True)
    index = []
    for letter, (title, theme, progs) in banks.items():
        file = f"bank-{letter.lower()}.json"
        doc = {"letter": letter, "title": title, "theme": theme, "built_in": letter in BUILT_IN,
               "programs": [{"name": n, "values": v} for n, v in progs]}
        (a.web_banks / file).write_text(json.dumps(doc, separators=(",", ":")) + "\n")
        index.append({"letter": letter, "title": title, "theme": theme, "built_in": letter in BUILT_IN, "file": file})
    (a.web_banks / "index.json").write_text(json.dumps(index, indent=1) + "\n")
    print(f"{a.engine_c}: banks {', '.join(BUILT_IN)}; {a.web_banks}: {len(banks)} banks")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
