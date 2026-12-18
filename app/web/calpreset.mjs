// Copyright (c) 2026 Conte Audio Lab
// The preset files. A .calpreset, the same format for all of Conte Audio Lab's synths, is SysEx messages in a row:
//   F0 7D 43 41 4C version name.. F7        the first: "CAL", and the synth it is for
//   the synth's own patch message           a preset's sound (here the DW-8000's data dump, then DWGS-8000's NAME)
//   F0 7D 44 47 10 number on value(2).. F7  its extras, when it has any (ui/extras.h's settings by number)
// So what reads only the sound skips the others, as a DW-8000 does. A .syx has the sound alone.
import { dumpValues, extrasBytes, extrasFrom, nameFrame, nameIn, sx } from "./params.mjs";

export const SYNTH = "DWGS-8000";
const VERSION = 1, HEAD = [0x7d, 0x43, 0x41, 0x4c], EXTRAS = [0x7d, 0x44, 0x47, 0x10];
const starts = (b, with_) => with_.every((v, i) => b[i + 1] === v);

export function messages(bytes) {
  return [...messagesIn(Uint8Array.from(bytes))];
}

function* messagesIn(bytes) {
  for (let i = 0; i < bytes.length; i++) {
    if (bytes[i] !== 0xf0) continue;
    const end = bytes.indexOf(0xf7, i);
    if (end < 0) return;
    yield bytes.subarray(i, end + 1);
    i = end;
  }
}

// presets: [{values, name, extras}], a bank's in order; extras null or {on, values}; a file's bytes
export const syx = (presets) => presets.flatMap(({ values }) => sx.dataLoad(0, values));
export const calpreset = (presets) => [0xf0, ...HEAD, VERSION, ...[...SYNTH].map((c) => c.charCodeAt(0)), 0xf7,
  ...presets.flatMap(({ values, name, extras }, n) => [...sx.dataLoad(0, values), ...(name ? nameFrame(name) : []),
    ...(extras ? [0xf0, ...EXTRAS, n, ...extrasBytes(extras), 0xf7] : [])])];

// either file's presets, and the synth a .calpreset is for (null: a .syx); newer: made by a later version of this format
export function read(bytes) {
  const file = { synth: null, newer: false, presets: [] };
  for (const b of messagesIn(bytes)) {
    const values = dumpValues(b), last = file.presets.at(-1), name = nameIn(b);
    if (values) file.presets.push({ values, name: null, extras: null });
    else if (starts(b, HEAD)) { file.synth = String.fromCharCode(...b.slice(6, -1)); file.newer = b[5] > VERSION; }
    else if (name && last) last.name = name;
    else if (starts(b, EXTRAS) && last) last.extras = extrasFrom(b.slice(6, -1));
  }
  return file;
}
