#!/usr/bin/env python3
# Copyright (c) 2026 Conte Audio Lab
"""Decode a DW-8000 tape dump (WAV) into its 64 programs, as parameters in SysEx order.

Tape format (measured on the factory preload dumps):
- One bit per half-cycle: a short half-cycle (about 1.6 kHz) is 1, a long one (about 0.8 kHz) is 0.
- Bytes are framed like a UART: a 0 start bit, eight data bits LSB first, and stop bits of 1.
- The OS v13 write routine (0xF7F9) sends 656 idle 0xFF bytes, the header 42 03 (Korg, DW-8000), then for each
  of the 64 programs its 30 packed bytes from RAM 0x3000 plus a checksum (their sum mod 256), and a final 00.
  The factory tapes hold this block three times.

The 30-byte unpacking mirrors the OS v13 routine at 0xEA91. It unpacks into the edit buffer at 0x3780, and the
table at 0xFD53 maps the SysEx parameter order onto that buffer.
"""
from __future__ import annotations

import argparse
import json
import re
import struct
import wave
from collections import Counter
from itertools import pairwise
from pathlib import Path

PROGRAM_BYTES = 30
PROGRAM_COUNT = 64
HEADER = b"\x42\x03"
BLOCK_BYTES = len(HEADER) + PROGRAM_COUNT * (PROGRAM_BYTES + 1) + 1
HALF_CYCLE_SPLIT = 21 / 44100  # seconds: shorter is a 1, longer a 0
IDLE_RUN = "01111111111" * 5  # idle 0xFF bytes with two stop bits

# SysEx index -> edit-buffer offset (OS v13, 0xFD53).
SYSEX_TO_EDIT = bytes.fromhex(
    "0001020304050608090a0b0c0d0e0f101112131418191a1b1c1d1e2021222324252628292a2b2c2d2e3031323334353638393a")

PARAMETERS = (
    ("osc1_octave", 2), ("osc1_wave", 15), ("osc1_level", 31), ("autobend_select", 3), ("autobend_mode", 1),
    ("autobend_time", 31), ("autobend_intensity", 31), ("osc2_octave", 2), ("osc2_wave", 15), ("osc2_level", 31),
    ("osc2_interval", 4), ("osc2_detune", 6), ("noise_level", 31), ("assign_mode", 3), ("parameter_memory", 255),
    ("vcf_cutoff", 63), ("vcf_resonance", 31), ("vcf_keyboard_track", 3), ("vcf_eg_polarity", 1),
    ("vcf_eg_intensity", 31), ("vcf_attack", 31), ("vcf_decay", 31), ("vcf_break_point", 31), ("vcf_slope", 31),
    ("vcf_sustain", 31), ("vcf_release", 31), ("vcf_velocity", 7), ("vca_attack", 31), ("vca_decay", 31),
    ("vca_break_point", 31), ("vca_slope", 31), ("vca_sustain", 31), ("vca_release", 31), ("vca_velocity", 7),
    ("mg_wave", 3), ("mg_frequency", 31), ("mg_delay", 31), ("mg_osc", 31), ("mg_vcf", 31), ("bend_osc", 12),
    ("bend_vcf", 1), ("delay_time", 7), ("delay_factor", 15), ("delay_feedback", 15),
    ("delay_mod_frequency", 31), ("delay_mod_intensity", 31), ("delay_level", 15), ("portamento", 31),
    ("aftertouch_osc_mg", 3), ("aftertouch_vcf", 3), ("aftertouch_vca", 3),
)


def tape_bits(path: Path, threshold: int = 3000) -> str:
    """Half-cycles between hysteresis crossings, as a string of '1' (short) and '0' (long)."""
    with wave.open(str(path)) as w:
        if w.getsampwidth() != 2:
            raise ValueError(f"{path}: expected 16-bit PCM")
        rate, channels, frames = w.getframerate(), w.getnchannels(), w.getnframes()
        samples = struct.unpack(f"<{frames * channels}h", w.readframes(frames))[::channels]
    split = HALF_CYCLE_SPLIT * rate
    edges: list[int] = []
    state = 0
    for i, v in enumerate(samples):
        if state <= 0 and v > threshold:
            state = 1
            edges.append(i)
        elif state >= 0 and v < -threshold:
            state = -1
            edges.append(i)
    return "".join("1" if b - a < split else "0" for a, b in pairwise(edges))


def frame_bytes(bits: str) -> list[int]:
    """UART-framed bytes from the first idle run on. Leader bits without a stop bit are skipped."""
    pos = bits.find(IDLE_RUN)
    if pos < 0:
        raise ValueError("no idle (0xFF) run found: not a DW-8000 tape dump, or the level is too low")
    out: list[int] = []
    while (start := bits.find("0", pos)) >= 0 and start + 10 <= len(bits):
        if bits[start + 9] != "1":
            pos = start + 1
            continue
        out.append(int(bits[start + 1:start + 9][::-1], 2))
        pos = start + 10
    return out


def data_blocks(stream: list[int]) -> list[bytes]:
    """Runs between idle stretches (8 or more 0xFF) that start with the header and have the block's length."""
    return [b for b in re.split(rb"\xff{8,}", bytes(stream)) if b.startswith(HEADER) and len(b) == BLOCK_BYTES]


def bank_from_blocks(blocks: list[bytes]) -> bytes:
    """Byte-wise majority over the tape's copies; fail if any byte has no majority."""
    if not blocks:
        raise ValueError(f"no {BLOCK_BYTES}-byte block starting with {HEADER.hex()} found")
    out = bytearray()
    for i in range(BLOCK_BYTES):
        value, votes = Counter(b[i] for b in blocks).most_common(1)[0]
        if votes * 2 <= len(blocks):
            raise ValueError(f"byte {i}: no majority across {len(blocks)} copies")
        out.append(value)
    return bytes(out)


def unpack_program(p: bytes) -> list[int]:
    """30 packed bytes -> 51 parameters in SysEx order (OS v13, 0xEA91)."""
    if len(p) != PROGRAM_BYTES:
        raise ValueError(f"program is {len(p)} bytes, expected {PROGRAM_BYTES}")
    e = [0] * 0x3B
    e[0x01], e[0x09] = p[0] & 0x0F, p[0] >> 4
    e[0x02], e[0x13], e[0x00] = p[1] & 0x1F, p[1] >> 7, (p[1] >> 5) & 3
    e[0x0A], e[0x2E], e[0x08] = p[2] & 0x1F, p[2] >> 7, (p[2] >> 5) & 3
    e[0x06], e[0x04], e[0x03] = p[3] & 0x1F, p[3] >> 7, (p[3] >> 5) & 3
    e[0x0B], e[0x0D] = p[4] & 7, p[4] >> 3
    e[0x12], e[0x10] = p[5] & 3, p[5] >> 2
    e[0x0C], e[0x11] = p[6] & 7, p[6] >> 3
    e[0x1E], e[0x14] = p[7] & 7, p[7] >> 3
    for offset, index in zip((0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x20, 0x21, 0x22, 0x23), range(8, 18)):
        e[offset] = p[index]
    e[0x05] = p[19] & 0x1F
    e[0x24], e[0x25] = p[18] >> 3, ((p[18] & 7) << 2) | (p[19] >> 6)
    e[0x26], e[0x29] = p[20] & 7, p[20] >> 3
    e[0x30], e[0x34] = p[21] & 7, p[21] >> 3
    e[0x2D], e[0x31] = p[22] & 0x0F, p[22] >> 4
    e[0x38], e[0x2A] = p[23] & 3, p[23] >> 3
    e[0x39], e[0x2B] = p[24] & 3, p[24] >> 3
    e[0x3A], e[0x2C] = p[25] & 3, p[25] >> 3
    e[0x0E], e[0x36] = p[26] & 3, p[26] >> 3
    e[0x28], e[0x33] = p[27] & 3, p[27] >> 3
    e[0x35], e[0x32] = p[28] & 0x0F, p[28] >> 4
    e[0x0F] = p[29]
    return [e[o] for o in SYSEX_TO_EDIT]


def program_number(index: int) -> int:
    """0..63 -> the panel's 11..88."""
    return (index // 8 + 1) * 10 + index % 8 + 1


def decode_bank(path: Path) -> list[dict[str, int]]:
    block = bank_from_blocks(data_blocks(frame_bytes(tape_bits(path))))
    programs = []
    for i in range(PROGRAM_COUNT):
        start = len(HEADER) + i * (PROGRAM_BYTES + 1)
        packed, checksum = block[start:start + PROGRAM_BYTES], block[start + PROGRAM_BYTES]
        if sum(packed) & 0xFF != checksum:
            raise ValueError(f"{path}: program {program_number(i)} checksum mismatch")
        values = unpack_program(packed)
        for (name, maximum), v in zip(PARAMETERS, values):
            if v > maximum:
                raise ValueError(f"{path}: program {program_number(i)} {name}={v} exceeds {maximum}")
        programs.append({"program": program_number(i), **dict(zip((n for n, _ in PARAMETERS), values))})
    return programs


def main() -> None:
    ap = argparse.ArgumentParser(description="Decode a DW-8000 tape dump (WAV) into its 64 programs.")
    ap.add_argument("tape", type=Path, help="tape dump WAV (16-bit PCM)")
    ap.add_argument("out", type=Path, help="output JSON")
    args = ap.parse_args()
    programs = decode_bank(args.tape)
    args.out.write_text(json.dumps(programs, indent=1) + "\n")
    print(f"{args.tape.name}: {len(programs)} programs -> {args.out}")


if __name__ == "__main__":
    main()
