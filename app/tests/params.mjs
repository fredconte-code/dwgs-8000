// Copyright (c) 2026 Conte Audio Lab
// The page's parameter table (web/params.mjs) against the engine's (engine/dw_params.c): the same parameters, in
// the same order, with the same ranges and panel numbers. node tests/params.mjs
import { readFileSync } from "node:fs";
import { PARAMS, bankSelectIn, dumpsIn, isVoiceMessage, nameFrame, paramChangeIn, programChangeIn, selectProgram, sx, valueText }
  from "../web/params.mjs";

const src = readFileSync(new URL("../engine/dw_params.c", import.meta.url), "utf8");
const c = [...src.matchAll(/\{"([^"]+)", "([^"]+)", (\d+), (\d+)\}/g)].map((m) => [m[1], m[2], +m[3], +m[4]]);
let fails = 0, checks = 0;
const check = (ok, what) => { checks++; if (!ok) { fails++; console.log(`FAIL ${what}`); } };
check(c.length === PARAMS.length, `${c.length} parameters in dw_params.c, ${PARAMS.length} in params.mjs`);
c.forEach(([name, group, max, panel], i) => {
  const p = PARAMS[i];
  check(p && p.name === name && p.group === group && p.max === max && p.panel === panel, `parameter ${i} (${name})`);
});
check(valueText(PARAMS[0], 1) === "8'" && valueText(PARAMS[1], 0) === "1", "values as the screen shows them");
const dump = [...sx.dataLoad(0, PARAMS.map(() => 0))];
dump[4] = 0x40;
check(dumpsIn(Uint8Array.from([...dump, ...dump])).length === 2, "dumps found in a .syx");
check([[0x90, 60, 100], [0x80, 60, 0], [0xb3, 1, 64], [0xe0, 0, 64], [0xd0, 9], [0xc0, 5]].every(isVoiceMessage),
  "a keyboard's notes, controllers, bend, pressure and program changes pass to the FM-1");
check(![[0xf0, 0x7e, 0xf7], [0xf8], [0xfe], [0xfa], []].some(isVoiceMessage),
  "its SysEx, clock, active sensing and transport stay on the computer");
check(JSON.stringify(paramChangeIn(Uint8Array.from(sx.paramChange(3, 15, 40)))) === "[15,40]",
  "a parameter change from the FM-1 read (any channel)");
check(paramChangeIn(Uint8Array.from(sx.paramChange(0, 16, 32))) === null && paramChangeIn(Uint8Array.from(dump)) === null,
  "a value past its range, or another frame, is not one");
const [bs, pc] = selectProgram(0, 7, 11).map((m) => Uint8Array.from(m));
check(bankSelectIn(bs) === 7 && programChangeIn(pc) === 11, "bank H's twelfth program: a bank select, a program change");
check(bankSelectIn(Uint8Array.from([0xb0, 0, 8])) === null && bankSelectIn(Uint8Array.from([0xb0, 7, 3])) === null &&
  programChangeIn([0x90, 1]) === null, "a bank past H, another controller, a note: none of them");
check(JSON.stringify(nameFrame("MY PAD")) === "[240,125,68,71,6,77,89,32,80,65,68,247]", "a NAME frame");
const refused = (name) => { try { nameFrame(name); return false; } catch { return true; } };
check(refused("") && refused("lower") && refused("SIXTEEN CHARS OK") && !refused("FIFTEEN CHARS 1"),
  "a name the panel cannot show is refused");
// the banks the page offers: 64 named programs each, every value in its parameter's range
const index = JSON.parse(readFileSync(new URL("../web/banks/index.json", import.meta.url), "utf8"));
check(index.length === 8, "eight banks on the page");
for (const { file } of index) {
  const b = JSON.parse(readFileSync(new URL(`../web/banks/${file}`, import.meta.url), "utf8"));
  check(b.programs.length === 64 && b.programs.every((p) => !refused(p.name) && p.values.length === PARAMS.length &&
    p.values.every((v, i) => Number.isInteger(v) && v >= 0 && v <= PARAMS[i].max)), `bank ${b.letter}: 64 programs in range`);
}
console.log(`params: ${checks} checks, ${fails} failed`);
process.exit(fails ? 1 : 0);
