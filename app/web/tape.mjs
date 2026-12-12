// Copyright (c) 2026 Conte Audio Lab
// A DW-8000 tape dump (WAV) -> its 64 programs, as 51 values each in SysEx order. Port of tools/tape_bank.py;
// the format is described there: one bit per half-cycle (short 1, long 0), UART-framed bytes, the header 42 03,
// 64 x (30 packed bytes + checksum) and a final 00, usually written three times.

const PROGRAM_BYTES = 30, PROGRAM_COUNT = 64;
const BLOCK_BYTES = 2 + PROGRAM_COUNT * (PROGRAM_BYTES + 1) + 1;
const HALF_CYCLE_SPLIT = 21 / 44100;              // seconds: shorter is a 1, longer a 0
const IDLE_RUN = "01111111111".repeat(5);         // idle 0xFF bytes with two stop bits
const SYSEX_TO_EDIT = [0, 1, 2, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 24, 25, 26, 27, 28, 29, 30,
  32, 33, 34, 35, 36, 37, 38, 40, 41, 42, 43, 44, 45, 46, 48, 49, 50, 51, 52, 53, 54, 56, 57, 58];

// the first channel of a RIFF WAV (PCM 8/16/24/32-bit or float 32), as floats in -1..1
export function wavSamples(bytes) {
  const v = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
  const tag = (o) => String.fromCharCode(...bytes.subarray(o, o + 4));
  if (bytes.length < 12 || tag(0) !== "RIFF" || tag(8) !== "WAVE") throw new Error("not a WAV file");
  let fmt = null;
  for (let o = 12; o + 8 <= bytes.length; o += 8 + v.getUint32(o + 4, true) + (v.getUint32(o + 4, true) & 1)) {
    const size = v.getUint32(o + 4, true);
    if (tag(o) === "fmt ") {
      fmt = { format: v.getUint16(o + 8, true), channels: v.getUint16(o + 10, true), rate: v.getUint32(o + 12, true),
        bits: v.getUint16(o + 22, true) };
      if (fmt.format === 0xfffe && size >= 40) fmt.format = v.getUint16(o + 32, true);   // WAVE_FORMAT_EXTENSIBLE
    } else if (tag(o) === "data") {
      if (!fmt) throw new Error("WAV data before its format");
      const step = (fmt.bits / 8) * fmt.channels, n = Math.floor(Math.min(size, bytes.length - o - 8) / step);
      const out = new Float32Array(n), at = o + 8;
      const read = fmt.format === 3 && fmt.bits === 32 ? (p) => v.getFloat32(p, true)
        : fmt.format !== 1 ? null
          : fmt.bits === 8 ? (p) => (v.getUint8(p) - 128) / 128
            : fmt.bits === 16 ? (p) => v.getInt16(p, true) / 32768
              : fmt.bits === 24 ? (p) => ((v.getUint8(p) | (v.getUint8(p + 1) << 8) | (v.getInt8(p + 2) << 16)) / 8388608)
                : fmt.bits === 32 ? (p) => v.getInt32(p, true) / 2147483648 : null;
      if (!read) throw new Error(`WAV encoding ${fmt.format}/${fmt.bits}-bit not supported: save it as PCM`);
      for (let i = 0; i < n; i++) out[i] = read(at + i * step);
      return { samples: out, rate: fmt.rate };
    }
  }
  throw new Error("WAV without audio data");
}

// half-cycles between hysteresis crossings, as '1' (short) and '0' (long); the threshold follows the level
function tapeBits(samples, rate) {
  let sum = 0;
  for (const s of samples) sum += s * s;
  const threshold = 0.3 * Math.sqrt(sum / Math.max(1, samples.length)), split = HALF_CYCLE_SPLIT * rate;
  let state = 0, last = -1, bits = "";
  const parts = [];
  for (let i = 0; i < samples.length; i++) {
    const s = samples[i];
    if ((state <= 0 && s > threshold) || (state >= 0 && s < -threshold)) {
      state = s > 0 ? 1 : -1;
      if (last >= 0) bits += i - last < split ? "1" : "0";
      last = i;
      if (bits.length > 65536) { parts.push(bits); bits = ""; }
    }
  }
  parts.push(bits);
  return parts.join("");
}

// UART-framed bytes from the first idle run on; leader bits without a stop bit are skipped
function frameBytes(bits) {
  let pos = bits.indexOf(IDLE_RUN);
  if (pos < 0) throw new Error("no DW-8000 tape signal found: is the level too low, or is it another recording?");
  const out = [];
  for (let start; (start = bits.indexOf("0", pos)) >= 0 && start + 10 <= bits.length;) {
    if (bits[start + 9] !== "1") { pos = start + 1; continue; }
    let b = 0;
    for (let k = 0; k < 8; k++) if (bits[start + 1 + k] === "1") b |= 1 << k;
    out.push(b);
    pos = start + 10;
  }
  return out;
}

// runs between idle stretches (8 or more 0xFF) that start with the header and have the block's length
function dataBlocks(stream) {
  const blocks = [];
  let run = [], ff = 0;
  const flush = () => {
    if (run.length === BLOCK_BYTES && run[0] === 0x42 && run[1] === 0x03) blocks.push(run);
    run = [];
  };
  for (const b of stream) {
    if (b === 0xff) {
      ff++;
      if (ff === 8) { run.length -= 7; flush(); }
      if (ff >= 8) continue;
    } else {
      ff = 0;
    }
    run.push(b);
  }
  flush();
  return blocks;
}

// byte-wise majority over the tape's copies
function majority(blocks) {
  if (!blocks.length) throw new Error("no complete bank found on the tape");
  return Array.from({ length: BLOCK_BYTES }, (_, i) => {
    const votes = new Map();
    for (const b of blocks) votes.set(b[i], (votes.get(b[i]) ?? 0) + 1);
    const [value, n] = [...votes].sort((a, b) => b[1] - a[1])[0];
    if (n * 2 <= blocks.length) throw new Error(`the tape's copies disagree at byte ${i}`);
    return value;
  });
}

// 30 packed bytes -> 51 values in SysEx order (OS v13, 0xEA91)
export function unpackProgram(p) {
  const e = new Array(0x3b).fill(0);
  [e[0x01], e[0x09]] = [p[0] & 0x0f, p[0] >> 4];
  [e[0x02], e[0x13], e[0x00]] = [p[1] & 0x1f, p[1] >> 7, (p[1] >> 5) & 3];
  [e[0x0a], e[0x2e], e[0x08]] = [p[2] & 0x1f, p[2] >> 7, (p[2] >> 5) & 3];
  [e[0x06], e[0x04], e[0x03]] = [p[3] & 0x1f, p[3] >> 7, (p[3] >> 5) & 3];
  [e[0x0b], e[0x0d]] = [p[4] & 7, p[4] >> 3];
  [e[0x12], e[0x10]] = [p[5] & 3, p[5] >> 2];
  [e[0x0c], e[0x11]] = [p[6] & 7, p[6] >> 3];
  [e[0x1e], e[0x14]] = [p[7] & 7, p[7] >> 3];
  [0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x20, 0x21, 0x22, 0x23].forEach((o, k) => { e[o] = p[8 + k]; });
  e[0x05] = p[19] & 0x1f;
  [e[0x24], e[0x25]] = [p[18] >> 3, ((p[18] & 7) << 2) | (p[19] >> 6)];
  [e[0x26], e[0x29]] = [p[20] & 7, p[20] >> 3];
  [e[0x30], e[0x34]] = [p[21] & 7, p[21] >> 3];
  [e[0x2d], e[0x31]] = [p[22] & 0x0f, p[22] >> 4];
  [e[0x38], e[0x2a]] = [p[23] & 3, p[23] >> 3];
  [e[0x39], e[0x2b]] = [p[24] & 3, p[24] >> 3];
  [e[0x3a], e[0x2c]] = [p[25] & 3, p[25] >> 3];
  [e[0x0e], e[0x36]] = [p[26] & 3, p[26] >> 3];
  [e[0x28], e[0x33]] = [p[27] & 3, p[27] >> 3];
  [e[0x35], e[0x32]] = [p[28] & 0x0f, p[28] >> 4];
  e[0x0f] = p[29];
  return SYSEX_TO_EDIT.map((o) => e[o]);
}

// a tape dump's samples -> 64 programs of 51 values; `maxima` (51 numbers) checks each value's range
export function decodeTape(samples, rate, maxima) {
  const block = majority(dataBlocks(frameBytes(tapeBits(samples, rate))));
  return Array.from({ length: PROGRAM_COUNT }, (_, i) => {
    const at = 2 + i * (PROGRAM_BYTES + 1), packed = block.slice(at, at + PROGRAM_BYTES);
    const number = (Math.floor(i / 8) + 1) * 10 + (i % 8) + 1;
    if ((packed.reduce((a, b) => a + b, 0) & 0xff) !== block[at + PROGRAM_BYTES]) {
      throw new Error(`program ${number}: checksum mismatch`);
    }
    const values = unpackProgram(packed);
    values.forEach((v, k) => { if (v > maxima[k]) throw new Error(`program ${number}: value ${v} out of range`); });
    return values;
  });
}
