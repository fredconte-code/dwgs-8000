// Copyright (c) 2026 Conte Audio Lab
// The program's 51 parameters, in the order of the DW-8000's data dump (engine/dw_params.c DW_PARAM; tests/params.mjs
// checks the two agree): name, group, largest value, the panel's number (0: none on the panel).

export const PARAMS = [
  ["OCTAVE", "OSC 1", 2, 11], ["WAVEFORM", "OSC 1", 15, 12], ["LEVEL", "OSC 1", 31, 13],
  ["AB SELECT", "OSC 1", 3, 14], ["AB MODE", "OSC 1", 1, 15], ["AB TIME", "OSC 1", 31, 16],
  ["AB INTENS", "OSC 1", 31, 17], ["OCTAVE", "OSC 2", 2, 21], ["WAVEFORM", "OSC 2", 15, 22],
  ["LEVEL", "OSC 2", 31, 23], ["INTERVAL", "OSC 2", 4, 24], ["DETUNE", "OSC 2", 6, 25],
  ["NOISE", "OSC 2", 31, 26], ["ASSIGN", "KEY", 3, 0], ["PARAM MEM", "KEY", 255, 0],
  ["CUTOFF", "VCF", 63, 31], ["RESONANCE", "VCF", 31, 32], ["KBD TRACK", "VCF", 3, 33],
  ["EG POLAR", "VCF", 1, 34], ["EG INTENS", "VCF", 31, 35], ["ATTACK", "VCF EG", 31, 41],
  ["DECAY", "VCF EG", 31, 42], ["BREAK PT", "VCF EG", 31, 43], ["SLOPE", "VCF EG", 31, 44],
  ["SUSTAIN", "VCF EG", 31, 45], ["RELEASE", "VCF EG", 31, 46], ["VELOCITY", "VCF EG", 7, 47],
  ["ATTACK", "VCA EG", 31, 51], ["DECAY", "VCA EG", 31, 52], ["BREAK PT", "VCA EG", 31, 53],
  ["SLOPE", "VCA EG", 31, 54], ["SUSTAIN", "VCA EG", 31, 55], ["RELEASE", "VCA EG", 31, 56],
  ["VELOCITY", "VCA EG", 7, 57], ["WAVEFORM", "MG", 3, 61], ["FREQUENCY", "MG", 31, 62],
  ["DELAY", "MG", 31, 63], ["TO OSC", "MG", 31, 64], ["TO VCF", "MG", 31, 65],
  ["BEND OSC", "BEND", 12, 66], ["BEND VCF", "BEND", 1, 67], ["TIME", "DELAY", 7, 71],
  ["FACTOR", "DELAY", 15, 72], ["FEEDBACK", "DELAY", 15, 73], ["MOD FREQ", "DELAY", 31, 74],
  ["MOD INTENS", "DELAY", 31, 75], ["EFX LEVEL", "DELAY", 15, 76], ["PORTAMENTO", "PORTA", 31, 77],
  ["OSC MG", "AFTER T", 3, 81], ["VCF", "AFTER T", 3, 82], ["VCA", "AFTER T", 3, 83],
].map(([name, group, max, panel], index) => ({ index, name, group, max, panel }));

export const NPARAM = PARAMS.length;
export const byPanel = (panel) => PARAMS.find((p) => p.panel === panel);
export const P = Object.fromEntries(PARAMS.map((p) => [`${p.group}/${p.name}`, p.index]));

// the panel's sections, as the editor lays them out
export const SECTIONS = [
  { title: "OSC 1", from: 11, to: 17 }, { title: "OSC 2", from: 21, to: 26 },
  { title: "VCF", from: 31, to: 35 }, { title: "AFTER TOUCH", from: 81, to: 83 },
  { title: "VCF EG", from: 41, to: 47 }, { title: "VCA EG", from: 51, to: 57 },
  { title: "MG / BEND", from: 61, to: 67 }, { title: "DELAY / PORTAMENTO", from: 71, to: 77 },
];

const OCT = ["16'", "8'", "4'"];
const TEXT = {
  OCTAVE: OCT, "AB SELECT": ["OFF", "OSC 1", "OSC 2", "BOTH"], "AB MODE": ["UP", "DOWN"],
  INTERVAL: ["1", "MIN 3", "MAJ 3", "4TH", "5TH"], "KBD TRACK": ["0", "1/4", "1/2", "1"],
  "EG POLAR": ["POS", "NEG"], "BEND VCF": ["OFF", "ON"], ASSIGN: ["POLY 1", "POLY 2", "UNISON 1", "UNISON 2"],
};

// a value as the FM-1's screen shows it (dw_param_text)
export function valueText(p, v) {
  if (p.name === "WAVEFORM" && p.group !== "MG") return String(v + 1);
  if (p.name === "WAVEFORM" && p.group === "MG") return ["TRI", "SAW UP", "SAW DN", "SQUARE"][v & 3];
  const t = TEXT[p.name];
  return t ? t[v] ?? String(v) : String(v);
}

// the DW-8000's SysEx (its MIDI implementation), on channel ch (0..15)
export const sx = {
  deviceId: (ch) => [0xf0, 0x42, 0x40 | ch, 0xf7],
  dumpRequest: (ch) => [0xf0, 0x42, 0x30 | ch, 0x03, 0x10, 0xf7],
  paramChange: (ch, index, value) => [0xf0, 0x42, 0x30 | ch, 0x03, 0x41, index, value, 0xf7],
  dataLoad: (ch, values) => [0xf0, 0x42, 0x30 | ch, 0x03, 0x40, ...values, 0xf7],
  writeRequest: (ch, program) => [0xf0, 0x42, 0x30 | ch, 0x03, 0x11, program, 0xf7],
};

// DWGS-8000's own NAME frame (F0 7D 44 47 06, the characters, F7): names the edit buffer, which a WRITE REQUEST then
// keeps with the program. The names the panel shows: 1..15 characters, upper case, ASCII 32..95.
export function nameFrame(name) {
  if (!/^[ -_]{1,15}$/.test(name)) throw new Error(`not a program name: ${JSON.stringify(name)}`);
  return [0xf0, 0x7d, 0x44, 0x47, 0x06, ...[...name].map((c) => c.charCodeAt(0)), 0xf7];
}

const OWN = [0xf0, 0x7d, 0x44, 0x47], own = (b, cmd) => b[b.length - 1] === 0xf7 && [...OWN, cmd].every((v, i) => b[i] === v);
export const nameRequest = () => [...OWN, 0x0c, 0xf7];     // answered with the edit buffer's NAME
export const nameIn = (b) => (own(b, 6) && b.length <= 21 ? String.fromCharCode(...b.slice(5, -1)) : null);

// a preset's extras: {on: 1 the arpeggiator + 4 the chords, values: ui/extras.h's settings by number}
const EXTRAS_N = 28;
export const IN_USE = 0x7f;                               // in place of a program's number: the extras in use
export const extrasBytes = ({ on, values }) => [on, ...values.flatMap((v) => [v >> 7, v & 0x7f])];
export const extrasFrom = (b) => (b.length === 1 + 2 * EXTRAS_N
  ? { on: b[0], values: Array.from({ length: EXTRAS_N }, (_, i) => (b[1 + 2 * i] << 7) | b[2 + 2 * i]) } : null);
// those of a program of the bank playing asked for, or put in use; answered with them: {prog, extras: null when none}
export const extrasRequest = (prog) => [...OWN, 0x0a, prog, 0xf7];
export const useExtras = (extras) => [...OWN, 0x0a, IN_USE, 1, ...extrasBytes(extras), 0xf7];
export const extrasIn = (b) => (own(b, 0x0a) && b.length === 9 + 2 * EXTRAS_N
  ? { prog: b[5], extras: b[6] ? extrasFrom(b.slice(7, -1)) : null } : null);
// the edit buffer written to a program of the bank playing, with the extras in use (none given), with none (null), or
// with these; answered with {prog, ok}
export const writeFrame = (prog, extras) =>
  [...OWN, 0x0b, prog, ...(extras === undefined ? [] : extras ? [1, ...extrasBytes(extras)] : [0]), 0xf7];
export const writtenIn = (b) => (own(b, 0x0b) && b.length === 8 ? { prog: b[5], ok: b[6] === 0 } : null);

// a DATA DUMP frame (F0 42 3n 03 40, 51 values, F7): its values, or null
export function dumpValues(b) {
  if (b.length !== 6 + NPARAM || b[0] !== 0xf0 || b[1] !== 0x42 || (b[2] & 0xf0) !== 0x30 || b[3] !== 0x03 ||
      b[4] !== 0x40 || b[b.length - 1] !== 0xf7) return null;
  const v = Array.from(b.slice(5, 5 + NPARAM));
  return v.every((x, i) => x <= PARAMS[i].max) ? v : null;
}

// a PARAMETER CHANGE frame (F0 42 3n 03 41 offset value F7), as the FM-1 sends one when a knob turns: [offset, value],
// or null
export function paramChangeIn(b) {
  if (b.length !== 8 || b[0] !== 0xf0 || b[1] !== 0x42 || (b[2] & 0xf0) !== 0x30 || b[3] !== 0x03 || b[4] !== 0x41 ||
      b[7] !== 0xf7 || b[5] >= NPARAM || b[6] > PARAMS[b[5]].max) return null;
  return [b[5], b[6]];
}

// the banks, A..H: a bank select (CC 0) chooses one, the program changes after it count from it (64..127: the next)
export const BANKS = "ABCDEFGH";

// a bank select (Bn 00 bank), as the FM-1 sends one before a program change: the bank, or null
export function bankSelectIn(b) {
  return b.length === 3 && (b[0] & 0xf0) === 0xb0 && b[1] === 0 && b[2] < BANKS.length ? b[2] : null;
}

// a program change (Cn program): its number, or null
export function programChangeIn(b) {
  return b.length === 2 && (b[0] & 0xf0) === 0xc0 && b[1] < 128 ? b[1] : null;
}

// the messages that choose bank b's program p: its bank select, then its program change
export const selectProgram = (ch, bank, prog) => [[0xb0 | ch, 0, bank], [0xc0 | ch, prog]];

// every DATA DUMP in a .syx file's bytes, in order
export function dumpsIn(bytes) {
  const out = [];
  for (let i = 0; i < bytes.length; i++) {
    if (bytes[i] !== 0xf0) continue;
    const end = bytes.indexOf(0xf7, i);
    if (end < 0) break;
    const v = dumpValues(bytes.subarray(i, end + 1));
    if (v) out.push(v);
    i = end;
  }
  return out;
}

// the DW-8000's program numbers: index 0..63 is 11..88
// what a keyboard's message the page passes on to the FM-1: notes, controllers, bend, pressure, program changes
export const isVoiceMessage = (b) => b.length > 0 && b[0] >= 0x80 && b[0] < 0xf0;

export const programNumber = (i) => (Math.floor(i / 8) + 1) * 10 + (i % 8) + 1;
