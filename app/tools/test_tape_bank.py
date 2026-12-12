# Copyright (c) 2026 Conte Audio Lab
"""Tests for tape_bank: a synthetic tape built with the format the OS writes (no Korg data)."""
from __future__ import annotations

import struct
import tempfile
import unittest
import wave
from pathlib import Path

from tape_bank import HEADER, PROGRAM_BYTES, PROGRAM_COUNT, decode_bank, unpack_program

RATE = 44100
SHORT, LONG = 14, 28  # half-cycle lengths in samples for 1 and 0


def frame(byte: int) -> str:
    return "0" + "".join(str((byte >> i) & 1) for i in range(8)) + "11"


def tape_wav(path: Path, payload: bytes, copies: int = 3) -> None:
    bits = "0" * 400
    for _ in range(copies):
        bits += "".join(frame(0xFF) for _ in range(40)) + "".join(frame(b) for b in payload)
    bits += "".join(frame(0xFF) for _ in range(40))
    samples: list[int] = []
    level = 12000
    for bit in bits:
        samples += [level] * (SHORT if bit == "1" else LONG)
        level = -level
    with wave.open(str(path), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(struct.pack(f"<{len(samples)}h", *samples))


def block(programs: list[bytes], corrupt: int | None = None) -> bytes:
    out = bytearray(HEADER)
    for i, p in enumerate(programs):
        checksum = sum(p) & 0xFF
        out += p + bytes([checksum ^ 1 if i == corrupt else checksum])
    return bytes(out + b"\x00")


class UnpackTest(unittest.TestCase):
    def test_bit_fields(self) -> None:
        p = bytearray(PROGRAM_BYTES)
        p[0] = 0x4F  # osc1 wave 15 (low nibble), osc2 wave 4 (high nibble)
        p[1] = 0xBF  # osc1 level 31, octave 1, VCF EG polarity 1
        p[5] = 0xFF  # cutoff 63, keyboard track 3
        p[18], p[19] = 0x0A, 0x85  # VCA sustain = 1, VCA release = (2 << 2) | 2, autobend time 5
        values = unpack_program(bytes(p))
        self.assertEqual(values[1], 15)
        self.assertEqual(values[8], 4)
        self.assertEqual((values[0], values[2], values[18]), (1, 31, 1))
        self.assertEqual((values[15], values[17]), (63, 3))
        self.assertEqual((values[31], values[32], values[5]), (1, 10, 5))

    def test_wrong_length(self) -> None:
        with self.assertRaises(ValueError):
            unpack_program(bytes(29))


class DecodeTest(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = tempfile.TemporaryDirectory()
        self.path = Path(self.tmp.name) / "tape.wav"
        self.programs = [bytes([i % 16, 0x1F, 0, 0, 0, i << 2, 0, 0] + [0] * 22) for i in range(PROGRAM_COUNT)]

    def tearDown(self) -> None:
        self.tmp.cleanup()

    def test_round_trip(self) -> None:
        tape_wav(self.path, block(self.programs))
        programs = decode_bank(self.path)
        self.assertEqual([p["program"] for p in programs[:9]], [11, 12, 13, 14, 15, 16, 17, 18, 21])
        self.assertEqual(programs[-1]["program"], 88)
        self.assertEqual([p["osc1_wave"] for p in programs], [i % 16 for i in range(PROGRAM_COUNT)])
        self.assertEqual([p["vcf_cutoff"] for p in programs], list(range(PROGRAM_COUNT)))

    def test_checksum_mismatch(self) -> None:
        tape_wav(self.path, block(self.programs, corrupt=5), copies=1)
        with self.assertRaisesRegex(ValueError, "program 16 checksum"):
            decode_bank(self.path)


if __name__ == "__main__":
    unittest.main()
