// Copyright (c) 2026 Conte Audio Lab
// The presets' extras: the files (web/calpreset.mjs), and in the simulator the banks and settings saved before there were
// any, SAVE on the panel, the recall, a power cut, GLOBAL's option, what another editor writes, and a bank through a
// .calpreset into another FM-1. node tests/extras.mjs OUT_DIR (after build_host.sh)
import { spawnSync } from "node:child_process";
import { readFileSync, statSync, writeFileSync } from "node:fs";
import * as C from "../web/calpreset.mjs";
import * as P from "../web/params.mjs";

const out = process.argv[2];
let failed = 0;
function check(what, got, want) {
  const g = JSON.stringify(got), w = JSON.stringify(want);
  if (g !== w) { failed++; console.log(`FAIL ${what}: ${g?.slice(0, 400)}, want ${w?.slice(0, 400)}`); }
}
const X = { mode: 0, tempo: 2, latch: 5, track: 6, key: 24 };       // ui/extras.h's numbers
const some = (k) => ({ on: [0, 1, 4, 5][k % 4], values: [k % 5, 1 + (k % 4), 40 + 2 * k, k % 6, 10 + (k % 90), k % 2,
  ...[0, 1, 2, 3].flatMap((t) => [1 + ((k + 7 * t) % 32), (k + t) % (2 + ((k + 7 * t) % 32)), k % (1 + ((k + 7 * t) % 32)), (k + 31 * t) % 128]),
  (k + 1) % 6, 100 - (k % 90), k % 12, k % 10, (k + 3) % 10, k % 6] });
const sound = (k) => P.PARAMS.map((p, i) => (k * (i + 3)) % (p.max + 1));

/* ---------------------------------------------------------------- the files --- */
const three = [0, 1, 2].map((n) => ({ values: sound(n), name: `SOUND ${n}`, extras: n === 1 ? null : some(n) }));
const file = Uint8Array.from(C.calpreset(three));
check("a .calpreset there and back", C.read(file), { synth: "DWGS-8000", newer: false, presets: three });
check("a .syx has the sounds alone", C.read(Uint8Array.from(C.syx(three))),
  { synth: null, newer: false, presets: three.map(({ values }) => ({ values, name: null, extras: null })) });
check("its sounds for what knows nothing of the extras", P.dumpsIn(file), three.map((p) => p.values));
check("another synth's", C.read(Uint8Array.from([0xf0, 0x7d, 0x43, 0x41, 0x4c, 2, 0x44, 0x43, 0x4f, 0xf7])),
  { synth: "DCO", newer: true, presets: [] });

/* ---------------------------------------------------------------- the instrument --- */
const hex = (m) => `sysex ${[...m].slice(1, -1).map((v) => v.toString(16).padStart(2, "0")).join("")}`;
const STORE = { A0: 0, settings: 4, H0: 5 + 2 * 5 };     // ui/dw_app.h STORE_*
function run(name, script) {                             // the messages for the computer
  writeFileSync(`${out}/${name}.txt`, [`log ${name}.syx`, ...script].join("\n") + "\n");
  const r = spawnSync("build/sim", [`${out}/${name}.txt`, out], { encoding: "utf8" });
  if (r.status) { failed++; console.log(`FAIL ${name}:\n${r.stderr}`); }
  const got = [];                                        // (bank selects and program changes between them left out)
  const bytes = readFileSync(`${out}/${name}.syx`);
  for (let i = bytes.indexOf(0xf0); i >= 0; i = bytes.indexOf(0xf0, i + 1)) got.push(bytes.subarray(i, bytes.indexOf(0xf7, i) + 1));
  return got;
}
const select = (bank, prog) => [`midi b0 0 ${bank}`, `midi c0 ${prog.toString(16)}`, "wait 20"];
const bankAsked = (bank) => Array.from({ length: 64 }, (_, n) => [...select(bank, n), hex(P.sx.dumpRequest(0)), hex(P.nameRequest()),
  hex(P.extrasRequest(n))]).flat();
const bankIn = (got) => {
  const values = got.map(P.dumpValues).filter(Boolean), names = got.map(P.nameIn).filter((n) => n !== null), extras = got.map(P.extrasIn).filter(Boolean);
  return values.map((v, i) => ({ values: v, name: names[i], extras: extras[i]?.extras }));
};

// a bank's first half and the settings as 1.1.1 stored them: "DWB1" and 32 programs; "DWS3" .. the Wi-Fi's record
const old = Array.from({ length: 32 }, (_, k) => ({ values: sound(k + 5), name: `OLD ${k}` }));
const half = Buffer.alloc(4 + 32 * 67);
half.writeUInt32LE(0x44574231, 0);
old.forEach(({ values, name }, k) => { half.write(name, 4 + 67 * k, "latin1"); Buffer.from(values).copy(half, 4 + 67 * k + 16); });
writeFileSync(`${out}/old-half.bin`, half);
const settings = Buffer.alloc(44 + 336);
settings.writeUInt32LE(0x44575333, 0);
Buffer.from([0, 0, 0, 1, 3, 1, 2, 3, 4, 95, 1, 133, 8, 3, 1, 40, 16, 3, 2, 48, 12, 5, 0, 55, 16, 0, 0, 60, 2, 60, 0, 5, 1, 2, 3, 0]).copy(settings, 4);
settings.writeUInt32LE(1, 40);                           // (the build the simulator starts as: no install)
settings.fill(0x5a, 44);
writeFileSync(`${out}/old-settings.bin`, settings);
const loadOld = ["objload 0 old-half.bin", "objload 2 old-half.bin", `objload ${STORE.settings} old-settings.bin`];

const updated = run("extras-old", [...loadOld, "reboot", "expect bank 1", "expect program 14", "expect bpm 133", "expect latch 1", "expect chord_key 5",
  "expect seq_pulses 3", "expect arp_on 0", "expect extras 0", ...bankAsked(0), "press GLO", "press SAVE", `objsave ${STORE.settings} settings-saved.bin`,
  // a program written without extras leaves the objects as 1.1.1 reads them, one with them does not touch the others
  ...select(0, 3), hex(P.writeFrame(3, null)), "objsave 0 half-sound.bin", ...select(0, 4), "turn K1 1", "press ARP", "press SAVE", "press SAVE",
  "objsave 0 half-extras.bin", "reboot", ...bankAsked(0)]);
const banks = bankIn(updated);
check("the programs of before", banks.slice(0, 32), old.map((p) => ({ ...p, extras: null })));
const after = banks.slice(64, 96);
check("and after one was saved with extras", [after.filter((p, i) => JSON.stringify(p.values) === JSON.stringify(old[i].values)).length,
  after.map((p) => p.name).join() === old.map((p) => p.name).join(), after.map((p, i) => (p.extras ? i : -1)).filter((i) => i >= 0)], [31, true, [4]]);
check("the settings stored as before", readFileSync(`${out}/settings-saved.bin`).subarray(10, 40).equals(settings.subarray(10, 40))
  && readFileSync(`${out}/settings-saved.bin`).subarray(44).equals(settings.subarray(44)), true);
check("the objects' sizes", ["half-sound.bin", "half-extras.bin"].map((f) => statSync(`${out}/${f}`).size), [2148, 2148 + 32 * 27]);

const saved = run("extras-panel", ["wait 50", "expect bpm 120", ...select(0, 5), "expect extras 0",
  // an arpeggio set up on A16, saved on its page (twice, as anywhere); the settings are not the preset's
  "press ARP", "turn ALGO 3", "turn SELECT 2", "turn ALGO 51", "turn SELECT 3", "turn ALGO 1", "wait 20", "press SAVE", "wait 100", "expect extras 0",
  "shot extras-arp.png 2", "press SAVE", "wait 20", "expect extras 2", "expect program 16", hex(P.extrasRequest(5)),
  // left for one without: the player's own are there again, what was set up for the preset stays in it
  "press HOME", "turn PRESET 1", "wait 20", "expect extras 0", "expect arp_on 0", "expect bpm 120", "expect latch 0",
  // chords and a sequence on A17, PLAY the player's: it goes on through the presets, with each one's pattern
  "press REC", "turn K1 9", "press SEQ", "turn K2 2", "turn SELECT 4", "turn K1 60", "press PLAY", "wait 50", "expect seq_on 1", "press SAVE", "press SAVE", "wait 20",
  "expect extras 2", "expect chord_on 1", "expect seq_on 1", "press HOME",
  "turn PRESET -1", "wait 20", "expect arp_on 1", "expect chord_on 0", "expect bpm 171", "expect latch 1", "expect seq_on 1", "expect seq_pulses 4",
  "press PLAY", "wait 20", "expect seq_on 0",
  "turn PRESET 1", "wait 20", "expect seq_on 0", "expect chord_on 1", "expect chord_key 9", "expect arp_on 0", "expect bpm 180", "expect seq_pulses 6",
  // changed and not saved, then chosen again: the preset's
  "turn PRESET -1", "press ARP", "turn SELECT -9", "turn SELECT 2", "turn ALGO 5", "wait 20", "expect extras 1", "expect bpm 176", "press HOME", ...select(0, 5), "expect bpm 171",
  "expect extras 2",
  // GLOBAL stores the player's own, not the preset's in use
  "press GLO", "press SAVE", "press HOME", hex(P.extrasRequest(5)), hex(P.extrasRequest(6)), hex(P.extrasRequest(7)),
  "reboot", "wait 20", "expect program 16", "expect extras 2", "expect arp_on 1", "expect bpm 171", "expect latch 1", "expect seq_on 0",
  ...select(0, 6), "expect chord_on 1", "expect arp_on 0", "expect bpm 180", "expect seq_on 0", ...select(2, 6), "expect chord_on 0", "expect bpm 120", "expect seq_pulses 4",
  // a key plays the arpeggio and nothing hangs when the preset is left (A33's notes end quickly)
  ...select(0, 5), "key 7 100", "key 11 100", "wait 100", "key 7 0", "key 11 0", "wait 300", "expect arp_on 1", ...select(0, 18), "wait 3000", "expect voices 0",
  // the option off: the player's own, whatever the preset; a preset saved so keeps the extras it had
  ...select(0, 5), "press GLO", "turn SELECT 9", "shot extras-global.png 2", "turn ALGO -1", "wait 20", "shot extras-global-off.png 2", "expect arp_on 0", "expect bpm 120",
  "press HOME", ...select(0, 6), "expect chord_on 0", "turn K1 3", "press SAVE", "press SAVE", hex(P.extrasRequest(6)), "press GLO", "press SAVE", "reboot", "wait 20",
  "expect program 17", "expect chord_on 0", "expect bpm 120", "press GLO", "turn SELECT 9", "turn ALGO 1", "wait 20", "expect chord_on 1", "expect bpm 180", "press SAVE",
  "objsave 0 panel-half.bin"]);
const answers = saved.map(P.extrasIn).filter(Boolean);
const [first, five, six, seven, ignored] = answers;
check("A16's extras", [first.prog, first.extras.on, first.extras.values[X.mode], first.extras.values[X.tempo], first.extras.values[X.latch]], [5, 1, 3, 171, 1]);
check("A16's unchanged by what came after", five, first);
check("A17's", [six.extras.on, six.extras.values[X.key], six.extras.values[X.track + 1], six.extras.values[X.tempo]], [4, 9, 6, 180]);
check("A18 has none", seven, { prog: 7, extras: null });
check("A17's after a SAVE with the presets' extras off", ignored, six);

/* ---------------------------------------------------------------- a computer --- */
const computer = run("extras-computer", ["objload 0 panel-half.bin", "reboot", ...select(0, 5), "expect extras 2",
  // the DW-8000's own WRITE REQUEST: the same sound keeps its extras, another loses them
  hex(P.sx.writeRequest(0, 5)), hex(P.extrasRequest(5)), hex(P.sx.dataLoad(0, sound(40))), hex(P.sx.writeRequest(0, 5)), hex(P.extrasRequest(5)),
  // extras put in use, then written with the sound into another program, which plays
  hex(P.useExtras(some(21))), "wait 20", "expect bpm 82", "expect arp_on 1", hex(P.writeFrame(9)), "expect program 22", "expect extras 2", hex(P.extrasRequest(9)),
  hex(P.extrasRequest(P.IN_USE)), ...select(0, 10), "expect arp_on 0", "expect bpm 120",
  // a value out of its range, a program past the bank: nothing changes
  hex(P.useExtras({ on: 1, values: some(1).values.with(X.tempo, 250) })), hex(P.writeFrame(64)), "expect arp_on 0", "expect bpm 120",
  // a file's messages sent raw, by a program that knows nothing of them: the sound alone
  ...C.messages(C.calpreset([{ values: sound(50), name: "RAW", extras: some(5) }])).map(hex), hex(P.sx.writeRequest(0, 11)), "expect extras 0", "expectname RAW"]);
const told = computer.map(P.extrasIn).filter(Boolean);
check("a WRITE REQUEST of the same sound, then of another", [told[0], told[1]], [{ prog: 5, extras: first.extras }, { prog: 5, extras: null }]);
check("extras put in use and written", told.slice(2), [{ prog: 127, extras: some(21) }, { prog: 9, extras: some(21) }, { prog: 127, extras: some(21) }]);
check("the write's answer", computer.map(P.writtenIn).filter(Boolean), [{ prog: 9, ok: true }]);

// a bank out to a .calpreset, as the page does it, and into bank H of another FM-1
const put = (bank, presets) => presets.flatMap(({ values, name, extras }, n) => [...select(bank, n), hex(P.sx.dataLoad(0, values)), hex(P.nameFrame(name)),
  hex(P.writeFrame(n, extras)), "wait 20"]);
const whole = Array.from({ length: 64 }, (_, n) => ({ values: sound(n), name: `BANK ${n}`, extras: n % 5 === 4 ? null : some(n) }));
const made = bankIn(run("extras-bank", [...put(0, whole), ...bankAsked(0)]));
writeFileSync(`${out}/bank.calpreset`, Uint8Array.from(C.calpreset(made)));
const back = bankIn(run("extras-loaded", ["objload 0 panel-half.bin", ...put(7, C.read(new Uint8Array(readFileSync(`${out}/bank.calpreset`))).presets), "reboot", ...bankAsked(7),
  ...select(7, 61), "expect arp_on 1", "expect bpm 162", `objsave ${STORE.H0} h0.bin`]));
check("the bank loaded", back, whole);
if (failed) { console.log(`${failed} failed`); process.exit(1); }
console.log("extras.mjs: all passed");
