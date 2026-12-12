// Copyright (c) 2026 Conte Audio Lab
// The ROM loader's frames (firmware/ui/romload.h): the player's own DW-8000 ROMs, checked here, sent to the FM-1 as
// SysEx. Shared by the loader page (index.html) and the tests (tests/rom_frames.mjs).

export const OS_LEN = 0x4000;
export const CHIP_LEN = 0x8000;
export const PAYLOAD = OS_LEN + 4 * CHIP_LEN;
export const CHUNK = 256;
const HEAD = [0x7d, 0x44, 0x47];
export const CODES = ["ok", "bad frame", "out of order", "flash error", "CRC mismatch", "not a DW-8000 OS ROM",
  "wrong size", "not loading"];

// the wave ROMs, known by their CRC-32: slot 0..3 = waves 1-4, 5-8, 9-12, 13-16
export const KNOWN_CHIPS = {
  0xf24d5e8b: { slot: 0, name: "HN613256P-T70 (waves 1-4)" },
  0xa8c5a80c: { slot: 1, name: "HN613256P-T71 (waves 5-8)" },
  0x2610d6f6: { slot: 2, name: "HN613256P-CB4 (waves 9-12)" },
  0x0958145d: { slot: 3, name: "HN613256P-CB5 (waves 13-16)" },
  0x14a5d504: { slot: 0, name: "EXP-1, expansion (waves 1-4)", set: "expansion" },
  0xe4a445ca: { slot: 1, name: "EXP-3, expansion (waves 5-8)", set: "expansion" },
  0x1d2fd4a0: { slot: 2, name: "EXP-2, expansion (waves 9-12)", set: "expansion" },
  0xbfd0701f: { slot: 3, name: "EXP-4, expansion (waves 13-16)", set: "expansion" },
};

const CRC_TABLE = (() => {
  const t = new Uint32Array(256);
  for (let i = 0; i < 256; i++) {
    let c = i;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
    t[i] = c >>> 0;
  }
  return t;
})();

export function crc32(bytes, crc = 0) {
  crc = ~crc >>> 0;
  for (let i = 0; i < bytes.length; i++) crc = CRC_TABLE[(crc ^ bytes[i]) & 0xff] ^ (crc >>> 8);
  return ~crc >>> 0;
}

// the same check as the firmware's rl_os_ok: the pitch table and OSC 2's intervals where the engine reads them
export function osOk(os) {
  if (os.length !== OS_LEN) return false;
  const word = (addr) => (os[addr - 0xc000] << 8) | os[addr - 0xc000 + 1];
  const first = word(0xf950), last = word(0xf950 + 2 * 383);
  if (first < 0x4000 || last >= 2 * first) return false;
  for (let i = 1; i < 384; i++) if (word(0xf950 + 2 * i) <= word(0xf950 + 2 * (i - 1))) return false;
  if (word(0xff9c) !== 0) return false;
  for (let i = 1; i < 5; i++) if (word(0xff9c + 2 * i) <= word(0xff9c + 2 * (i - 1))) return false;
  return true;
}

// what a file is: {kind: "os"} for an OS ROM, {kind: "chip", slot, name} for a known wave ROM, else {kind: "unknown"}
export function identify(bytes) {
  if (bytes.length === OS_LEN && osOk(bytes)) return { kind: "os", name: "OS ROM" };
  if (bytes.length === CHIP_LEN) {
    const known = KNOWN_CHIPS[crc32(bytes)];
    return known ? { kind: "chip", ...known } : { kind: "chip", slot: -1, name: "wave ROM (unknown: pick its waves)" };
  }
  return { kind: "unknown", name: `not a DW-8000 ROM (${bytes.length} bytes)` };
}

function num7(v, n) {
  const out = [];
  for (let i = 0; i < n; i++) out.push((v >>> (7 * i)) & 0x7f);
  return out;
}

// 7 bytes in 8: the first holds their top bits (bit i: byte i's), then their low 7 bits
export function pack(bytes) {
  const out = [];
  for (let i = 0; i < bytes.length; i += 7) {
    const group = bytes.subarray(i, i + 7);
    let top = 0;
    group.forEach((b, k) => { top |= (b >> 7) << k; });
    out.push(top, ...Array.from(group, (b) => b & 0x7f));
  }
  return out;
}

const frame = (body) => Uint8Array.from([0xf0, ...HEAD, ...body, 0xf7]);

export function payload(os, chips) {
  if (!osOk(os)) throw new Error("the OS ROM is not a DW-8000's");
  if (chips.length !== 4 || chips.some((c) => !c || c.length !== CHIP_LEN)) throw new Error("four 32 KiB wave ROMs");
  const p = new Uint8Array(PAYLOAD);
  p.set(os, 0);
  chips.forEach((c, i) => p.set(c, OS_LEN + i * CHIP_LEN));
  return p;
}

export const beginFrame = () => frame([0x01, ...num7(PAYLOAD, 4)]);
export const dataFrame = (p, off) => {
  const part = p.subarray(off, Math.min(off + CHUNK, p.length));
  return frame([0x02, ...num7(off, 4), ...num7(part.length, 2), ...pack(part)]);
};
export const endFrame = (p) => frame([0x03, ...num7(crc32(p), 5)]);
export const statusFrame = () => frame([0x04]);
export const removeFrame = () => frame([0x05]);

// every frame of a load, in order (the page sends them one at a time, each after the last one's answer)
export function* frames(p) {
  yield beginFrame();
  for (let off = 0; off < p.length; off += CHUNK) yield dataFrame(p, off);
  yield endFrame(p);
}

// an answer from the FM-1 (F0 .. F7): {code, text, arg}, or null for another frame
export function parseReply(b) {
  if (b.length !== 11 || b[0] !== 0xf0 || b[1] !== 0x7d || b[2] !== 0x44 || b[3] !== 0x47 || b[4] !== 0x7f) return null;
  const arg = b[6] | (b[7] << 7) | (b[8] << 14) | (b[9] << 21);
  return { code: b[5], text: CODES[b[5]] ?? `code ${b[5]}`, arg };
}

// the inverse of pack: n bytes from their 8-in-7 groups
export function unpack(packed, n) {
  const out = new Uint8Array(n);
  for (let i = 0, o = 0; o < n; i += 8) {
    for (let k = 0; k < 7 && o < n; k++, o++) out[o] = packed[i + 1 + k] | (((packed[i] >> k) & 1) << 7);
  }
  return out;
}

// a .syx of a whole load (as this page or tests/rom_frames.mjs writes it) back into its payload: the OS and the four
// wave ROMs in order, checked against the end frame's CRC
export function payloadFromSyx(bytes) {
  const p = new Uint8Array(PAYLOAD), seen = new Uint8Array(PAYLOAD / CHUNK);
  let crc = null;
  const head = (i) => bytes[i + 1] === HEAD[0] && bytes[i + 2] === HEAD[1] && bytes[i + 3] === HEAD[2];
  for (let i = bytes.indexOf(0xf0); i >= 0; i = bytes.indexOf(0xf0, i + 1)) {
    const end = bytes.indexOf(0xf7, i);
    if (end < 0) break;
    if (head(i)) {
      const b = bytes.subarray(i + 4, end), n7 = (o, n) => [...b.subarray(o, o + n)].reduce((v, x, k) => v + x * 2 ** (7 * k), 0);
      if (b[0] === 0x02) {
        const off = n7(1, 4), len = n7(5, 2);
        if (off % CHUNK || off + len > PAYLOAD) throw new Error("a data frame out of the ROMs' range");
        p.set(unpack(b.subarray(7), len), off);
        seen[off / CHUNK] = 1;
      } else if (b[0] === 0x03) {
        crc = n7(1, 5) >>> 0;
      }
    }
    i = end;
  }
  if (!seen.some(Boolean)) throw new Error("no DWGS-8000 ROM frames in this .syx");
  if (!seen.every(Boolean) || crc === null) throw new Error("this .syx holds only part of a ROM load");
  if (crc32(p) !== crc) throw new Error("this .syx is damaged (CRC mismatch)");
  return p;
}
