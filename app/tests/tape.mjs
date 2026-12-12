// Copyright (c) 2026 Conte Audio Lab
// The page's tape reader (web/tape.mjs): a synthetic tape written in the format the OS writes (no Korg data), in the
// WAV encodings a player may save it as; with DATA_DIR (the material folder), the factory tapes against the banks
// tools/tape_bank.py decoded from them. node tests/tape.mjs [DATA_DIR]
import { existsSync, readFileSync } from "node:fs";
import { PARAMS } from "../web/params.mjs";
import { decodeTape, unpackProgram, wavSamples } from "../web/tape.mjs";

let fails = 0, checks = 0;
const check = (ok, what) => { checks++; if (!ok) { fails++; console.log(`FAIL ${what}`); } };
const throws = (f, text, what) => { try { f(); check(false, what); } catch (e) { check(e.message.includes(text), `${what}: ${e.message}`); } };
const maxima = PARAMS.map((p) => p.max);
const RATE = 44100, SHORT = 14, LONG = 28;      // half-cycle lengths in samples for 1 and 0

const frame = (b) => `0${[...Array(8)].map((_, i) => (b >> i) & 1).join("")}11`;
function tapeLevels(payload, copies = 3) {
  let bits = "0".repeat(400);
  for (let c = 0; c < copies; c++) bits += frame(0xff).repeat(40) + payload.map(frame).join("");
  bits += frame(0xff).repeat(40);
  const out = [];
  let level = 0.4;
  for (const bit of bits) {
    for (let k = 0; k < (bit === "1" ? SHORT : LONG); k++) out.push(level);
    level = -level;
  }
  return out;
}

function wav(levels, { bits = 16, channels = 1, format = 1, extra = false } = {}) {
  const step = (bits / 8) * channels, n = levels.length, size = 44 + (extra ? 12 : 0) + n * step;
  const v = new DataView(new ArrayBuffer(size)), tag = (o, s) => [...s].forEach((c, i) => v.setUint8(o + i, c.charCodeAt(0)));
  tag(0, "RIFF"); v.setUint32(4, size - 8, true); tag(8, "WAVE");
  tag(12, "fmt "); v.setUint32(16, 16, true); v.setUint16(20, format, true); v.setUint16(22, channels, true);
  v.setUint32(24, RATE, true); v.setUint32(28, RATE * step, true); v.setUint16(32, step, true); v.setUint16(34, bits, true);
  let o = 36;
  if (extra) { tag(o, "LIST"); v.setUint32(o + 4, 4, true); tag(o + 8, "INFO"); o += 12; }
  tag(o, "data"); v.setUint32(o + 4, n * step, true); o += 8;
  for (const x of levels) {
    for (let c = 0; c < channels; c++, o += bits / 8) {
      if (format === 3) v.setFloat32(o, x, true);
      else if (bits === 8) v.setUint8(o, Math.round(x * 127) + 128);
      else if (bits === 16) v.setInt16(o, Math.round(x * 32767), true);
      else if (bits === 24) { const s = Math.round(x * 8388607); v.setUint8(o, s & 255); v.setUint8(o + 1, (s >> 8) & 255); v.setInt8(o + 2, s >> 16); }
      else v.setInt32(o, Math.round(x * 2147483647), true);
    }
  }
  return new Uint8Array(v.buffer);
}

function block(programs, corrupt = -1) {
  const out = [0x42, 0x03];
  programs.forEach((p, i) => {
    const sum = p.reduce((a, b) => a + b, 0) & 0xff;
    out.push(...p, i === corrupt ? sum ^ 1 : sum);
  });
  return [...out, 0];
}

const programs = [...Array(64)].map((_, i) => [i % 16, 0x1f, 0, 0, 0, i << 2, 0, 0, ...Array(22).fill(0)]);
const decode = (bytes) => { const { samples, rate } = wavSamples(bytes); return decodeTape(samples, rate, maxima); };
for (const enc of [{}, { bits: 8 }, { bits: 24, channels: 2 }, { bits: 32 }, { format: 3, bits: 32, extra: true }]) {
  const got = decode(wav(tapeLevels(block(programs)), enc));
  const name = JSON.stringify(enc);
  check(got.length === 64, `${name}: 64 programs`);
  check(got.every((v, i) => v[1] === i % 16 && v[15] === i && v.length === 51), `${name}: the values`);
}

// one copy of three damaged: the majority wins; two copies of three damaged: no bank
const damaged = block(programs);
damaged[100] ^= 0x10;
check(decode(wav([...tapeLevels(block(programs), 2), ...tapeLevels(damaged, 1)])).length === 64, "majority over copies");
throws(() => decode(wav(tapeLevels(block(programs, 5)))), "checksum", "a bad checksum");
throws(() => decode(wav(new Array(5000).fill(0))), "no DW-8000 tape signal", "silence");
throws(() => decode(new Uint8Array(64)), "not a WAV", "not a WAV");
throws(() => decode(wav(tapeLevels(block(programs)), { format: 2 })), "not supported", "ADPCM");

const p = new Array(30).fill(0);
[p[0], p[1], p[5], p[18], p[19]] = [0x4f, 0xbf, 0xff, 0x0a, 0x85];
const u = unpackProgram(p);
check(u[1] === 15 && u[8] === 4 && u[0] === 1 && u[2] === 31 && u[18] === 1, "bit fields: OSC and VCF EG polarity");
check(u[15] === 63 && u[17] === 3 && u[31] === 1 && u[32] === 10 && u[5] === 5, "bit fields: cutoff, VCA, autobend");

const dir = process.argv[2];
if (dir) {
  for (const bank of ["A", "B"]) {
    const tape = `${dir}/factory-bank/tape/Preload${bank}_TapeDump.wav`;
    if (!existsSync(tape)) { check(false, `${tape} missing`); continue; }
    const want = JSON.parse(readFileSync(`${dir}/factory-bank/bank-${bank}.json`, "utf8")).map((o) => Object.values(o).slice(1));
    const got = decode(readFileSync(tape));
    check(JSON.stringify(got) === JSON.stringify(want), `factory tape ${bank} = bank-${bank}.json`);
  }
}
console.log(`tape: ${checks} checks, ${fails} failed`);
process.exit(fails ? 1 : 0);
