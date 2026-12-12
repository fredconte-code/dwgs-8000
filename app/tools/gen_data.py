#!/usr/bin/env python3
# Copyright (c) 2026 Conte Audio Lab
"""Write the firmware's ROM and factory-bank data as C, from the user's own files.

The output holds Korg data (wave ROMs, OS tables, factory programs): it goes to the build directory and is never
committed. Without it the firmware builds with engine/dw_data_none.c (synthetic waves, an init program).

Usage:
  gen_data.py OUT.c --os OS_ROM --waves ROM_DIR [--bank BANK.json ...] [--names DIR ...]

--bank takes tape_bank.py's JSON (64 programs each, bank A first). --names takes one directory per bank whose
files are named "NN NAME.ext" (the factory recordings); their names label the programs.
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

from tape_bank import PARAMETERS

OS_BASE = 0xC000
FACTORY_ROMS = ("HN613256P-T70.bin", "HN613256P-T71.bin", "HN613256P-CB4.bin", "HN613256P-CB5.bin")  # in wave order
WAVE_BYTES = 8192             # a wave's eight octave tables: 2048, 2048, 1024, 1024, 512, 512, 512, 512 bytes
PITCH_TABLE_ADDR = 0xF950     # one octave of phase increments, 384 big-endian words (OS v13)
NAME_LEN = 16


def rom_bytes(os_rom: bytes, addr: int, n: int) -> list[int]:
    return list(os_rom[addr - OS_BASE:addr - OS_BASE + n])


def rom_words(os_rom: bytes, addr: int, n: int) -> list[int]:
    b = rom_bytes(os_rom, addr, 2 * n)
    return [(b[2 * i] << 8) | b[2 * i + 1] for i in range(n)]


def c_array(values: list[int], per_line: int = 16) -> str:
    rows = [", ".join(str(v) for v in values[i:i + per_line]) for i in range(0, len(values), per_line)]
    return "{\n    " + ",\n    ".join(rows) + "}"


def wave_data(rom_dir: Path) -> bytes:
    data = b"".join((rom_dir / name).read_bytes() for name in FACTORY_ROMS)
    if len(data) != 16 * WAVE_BYTES:
        raise SystemExit(f"wave ROMs: expected {16 * WAVE_BYTES} bytes in all, got {len(data)}")
    return data


def rom_section(os_rom: bytes, waves: bytes) -> str:
    if len(os_rom) != 0x4000:
        raise SystemExit(f"OS ROM: expected 16 KiB, got {len(os_rom)} bytes")
    vca = rom_bytes(os_rom, 0xFE73, 128)
    fields = [
        ("waves", "DW_WAVES"),
        ("pitch", c_array(rom_words(os_rom, PITCH_TABLE_ADDR, 384))),
        ("eg_step", c_array(rom_words(os_rom, 0xFD86, 32))),
        ("eg_rate", c_array(rom_bytes(os_rom, 0xFDC6, 32))),
        ("vca_vel", "{" + ", ".join(c_array(vca[16 * i:16 * i + 16]) for i in range(8)) + "}"),
        ("vcf_vel", c_array(rom_bytes(os_rom, 0xFEE3, 17))),
        ("detune", c_array(rom_bytes(os_rom, 0xFFA6, 7))),
        ("interval", c_array(rom_words(os_rom, 0xFF9C, 5))),
        ("mg_rate", c_array(rom_bytes(os_rom, 0xFEFC, 32))),
        ("mg_square", c_array(rom_bytes(os_rom, 0xFF1C, 32))),
        ("mg_delay", c_array(rom_bytes(os_rom, 0xFF3C, 32))),
        ("ab_int", c_array(rom_bytes(os_rom, 0xFDE6, 32))),
        ("ab_time", c_array(rom_bytes(os_rom, 0xFE06, 32))),
        ("porta", c_array(rom_words(os_rom, 0xFF5C, 32))),
        ("dl_atten", c_array(rom_words(os_rom, 0xFFAD, 16))),
        ("korg", "1"),
    ]
    body = ",\n".join(f"    .{k} = {v}" for k, v in fields)
    return (f"static const uint8_t DW_WAVES[{len(waves)}] = {c_array(list(waves), 32)};\n\n"
            f"static const dw_rom_t ROM = {{\n{body}\n}};\n\n"
            "const dw_rom_t *dw_rom_builtin(void) { return &ROM; }\n")


def program_names(names_dir: Path | None) -> dict[int, str]:
    if names_dir is None:
        return {}
    out = {}
    for f in names_dir.iterdir():
        m = re.fullmatch(r"(\d\d) (.+)\.\w+", f.name)
        if m:
            out[int(m.group(1))] = m.group(2).upper()[:NAME_LEN - 1]
    return out


def c_string(s: str) -> str:
    return '"' + "".join(c if c.isalnum() or c in " -.'&/+!()" else "?" for c in s) + '"'


def bank_section(banks: list[Path], names: list[Path | None]) -> str:
    rows = []
    for b, path in enumerate(banks):
        programs = json.loads(path.read_text())
        if len(programs) != 64:
            raise SystemExit(f"{path}: expected 64 programs, got {len(programs)}")
        labels = program_names(names[b] if b < len(names) else None)
        for prog in programs:
            values = [prog[name] for name, _ in PARAMETERS]
            for (name, maximum), v in zip(PARAMETERS, values):
                if not 0 <= v <= maximum:
                    raise SystemExit(f"{path}: program {prog['program']} {name}={v} out of range")
            label = labels.get(prog["program"], f"{'AB'[b]}{prog['program']}")
            rows.append(f"    {{{c_string(label)}, {{{', '.join(map(str, values))}}}}}")
    n = len(banks)
    return (f"static const dw_program_t BANK[{max(1, n) * 64}] = {{\n" + ",\n".join(rows) + "\n};\n\n"
            f"int dw_factory_banks(void) {{ return {n}; }}\n"
            "const dw_program_t *dw_factory(int bank, int index)\n{\n"
            f"    return bank >= 0 && bank < {n} && index >= 0 && index < 64 ? &BANK[bank * 64 + index] : 0;\n}}\n")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=Path)
    ap.add_argument("--os", type=Path, required=True, help="OS ROM (16 KiB, v13)")
    ap.add_argument("--waves", type=Path, required=True, help="directory with the four factory wave ROMs")
    ap.add_argument("--bank", type=Path, action="append", default=[], help="tape_bank.py JSON, bank A first")
    ap.add_argument("--names", type=Path, action="append", default=[], help="per bank: files named 'NN NAME.ext'")
    a = ap.parse_args()
    text = ("/* generated by tools/gen_data.py from the user's own ROMs and tapes: Korg data, "
            "never commit */\n#include \"dw_data.h\"\n\n" + rom_section(a.os.read_bytes(), wave_data(a.waves)) + "\n"
            + bank_section(a.bank, a.names))
    a.out.parent.mkdir(parents=True, exist_ok=True)
    a.out.write_text(text)
    print(f"{a.out}: ROM data, {len(a.bank)} bank(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
