// Copyright (c) 2026 Conte Audio Lab
// The ROM loader's frames for the simulator (tests/romload.txt), made by the page's own module (web/romsysex.mjs):
//   node tests/rom_frames.mjs OUT_DIR                      a stand-in OS ROM (valid tables, no Korg data) and waves
//   node tests/rom_frames.mjs OUT_DIR OS CHIP CHIP CHIP CHIP   the player's own ROMs: OUT_DIR/rom-real.syx
import { readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import * as R from "../web/romsysex.mjs";

const [out, osPath, ...chipPaths] = process.argv.slice(2);
const save = (name, frames) => writeFileSync(join(out, name), Buffer.concat(frames.map((f) => Buffer.from(f))));

// an OS ROM holding plain tables of the right shape where the DW-8000's OS keeps its own
function standInOs() {
  const os = new Uint8Array(R.OS_LEN);
  const at = (addr) => addr - 0xc000;
  const word = (addr, w) => { os[at(addr)] = w >> 8; os[at(addr) + 1] = w & 0xff; };
  const words = (addr, ws) => ws.forEach((w, i) => word(addr + 2 * i, w));
  const bytes = (addr, bs) => bs.forEach((b, i) => { os[at(addr) + i] = b; });
  const n = (k, f) => Array.from({ length: k }, (_, i) => f(i));
  const code = (k) => (k >= 8 ? 0x80 | (k - 8) : k);
  const clamp = (k) => Math.min(15, Math.max(1, k));
  words(0xf950, n(384, (i) => Math.round(31037 * 2 ** (i / 384))));
  words(0xfd86, n(32, (i) => Math.min(0xffff, 65536 >> Math.min(i, 15))));
  bytes(0xfdc6, n(32, (i) => Math.min(255, 256 >> (i >> 2))));
  bytes(0xfefc, n(32, (i) => (i === 31 ? 0 : 1 + Math.trunc(0.3 * i * i * 0.6))));
  bytes(0xff1c, n(32, (i) => (i === 0 ? 0 : Math.min(255, Math.trunc(512 / (1 + 2 * i))))));
  bytes(0xff3c, n(32, (i) => Math.min(255, i * 8)));
  bytes(0xfde6, n(32, (i) => Math.round(190 * (i / 31) ** 1.7)));
  bytes(0xfe06, n(32, (i) => Math.round(1 + 250 * 2 ** (-i / 4))));
  words(0xff5c, n(32, (i) => (i === 0 ? 4000 : Math.round(4000 / (1 + 1.2 * i * i)) + 2)));
  words(0xffad, n(16, (i) => { const db = (15 - i) * 4; return (0x8000 >> Math.trunc(db / 10)) | (0x100 >> ((db % 10) >> 1)); }));
  for (let w = 0; w < 8; w++) bytes(0xfe73 + 16 * w, n(16, (i) => code(clamp(w ? 8 + Math.trunc(((i - 8) * w) / 7) : 8))));
  bytes(0xfee3, n(17, (i) => code(clamp(i))));
  bytes(0xffa6, n(7, (i) => 2 * i));
  words(0xff9c, [0, 192, 256, 320, 448]);
  return os;
}

if (osPath) {
  const os = new Uint8Array(readFileSync(osPath));
  const files = chipPaths.map((p) => new Uint8Array(readFileSync(p)));
  const chips = [];
  for (const f of files) {
    const id = R.identify(f);
    if (id.kind !== "chip" || id.slot < 0) throw new Error(`not a known wave ROM: ${id.name}`);
    chips[id.slot] = f;
  }
  if (R.identify(os).kind !== "os") throw new Error("not a DW-8000 OS ROM");
  save("rom-real.syx", [...R.frames(R.payload(os, chips))]);
} else {
  const os = standInOs();
  const chips = [0, 1, 2, 3].map((c) => Uint8Array.from({ length: R.CHIP_LEN }, (_, i) => (i * (c + 3) + c) & 0xff));
  const p = R.payload(os, chips);
  const all = [...R.frames(p)];
  save("rom-ok.syx", all);
  const bad = R.endFrame(p);
  bad[5] ^= 0x01;                                   // a CRC the payload does not have
  save("rom-badcrc.syx", [...all.slice(0, -1), bad]);
  save("rom-cut.syx", all.slice(0, 200));            // the cable out halfway
  save("rom-skip.syx", [all[0], all[1], all[3]]);    // a chunk lost
  const notDw = p.slice();
  notDw.fill(0, 0, R.OS_LEN);                        // no tables: sent anyway (the page would refuse it)
  save("rom-notdw.syx", [...R.frames(notDw)]);
  save("rom-status.syx", [R.statusFrame()]);
  save("rom-remove.syx", [R.removeFrame()]);

  // the page reads a saved load back: whole, damaged and cut
  const join = (fs) => Uint8Array.from(fs.flatMap((f) => [...f]));
  const back = R.payloadFromSyx(join(all));
  if (back.length !== p.length || back.some((b, i) => b !== p[i])) throw new Error("payloadFromSyx: not the payload sent");
  for (const [frames, text] of [[[...all.slice(0, -1), bad], "damaged"], [all.slice(0, 200), "only part"], [[R.statusFrame()], "no DWGS-8000"]]) {
    let message = "";
    try { R.payloadFromSyx(join(frames)); } catch (e) { message = e.message; }
    if (!message.includes(text)) throw new Error(`payloadFromSyx: expected "${text}", got "${message}"`);
  }
}
