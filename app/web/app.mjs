// Copyright (c) 2026 Conte Audio Lab
// DWGS-8000's page: the editor (the DW-8000's SysEx: data dumps, parameter changes, write requests), the ROM loader
// (romsysex.mjs), the presets (their files: calpreset.mjs) and the Wi-Fi network for Ableton Link (wifi.mjs), over Web
// MIDI to the FM-1.
import * as C from "./calpreset.mjs";
import * as R from "./romsysex.mjs";
import * as W from "./wifi.mjs";
import { PARAMS, NPARAM, SECTIONS, byPanel, valueText, sx, dumpValues, isVoiceMessage, programNumber, paramChangeIn,
  programChangeIn, bankSelectIn, selectProgram, nameFrame, nameRequest, nameIn, IN_USE, extrasRequest, extrasIn, useExtras, writeFrame,
  writtenIn, BANKS } from "./params.mjs";
import { decodeTape, wavSamples } from "./tape.mjs";

const $ = (id) => document.getElementById(id);
const CH = 0;                                     // the MIDI channel the page talks on (the FM-1 answers on any: omni)
const IDX = (group, name) => PARAMS.find((p) => p.group === group && p.name === name).index;
const ASSIGN = IDX("KEY", "ASSIGN");

const state = {
  values: PARAMS.map(() => 0),                    // the edit buffer, as the FM-1 last said or the page set it
  stored: null,                                   // the program as loaded, for COMPARE
  sel: IDX("VCF", "CUTOFF"),
  bank: 0, prog: 0, comparing: false,
  rom: { os: null, chips: [null, null, null, null] },
  extras: false,                                  // the firmware keeps the presets' extras (1.2.0 and later)
};

/* ---------------------------------------------------------------- MIDI --- */
const midi = { access: null, input: null, output: null, waiters: [], bank: 0 };   // bank: the FM-1's last bank select

function send(bytes) {
  if (!midi.output) throw new Error("not connected");
  midi.output.send(bytes instanceof Uint8Array ? bytes : Uint8Array.from(bytes));
}

// resolves with the first incoming message `match` returns a value for, or null after ms
function expect(match, ms = 2000) {
  return new Promise((resolve) => {
    const w = { match, resolve, timer: setTimeout(() => { midi.waiters.splice(midi.waiters.indexOf(w), 1); resolve(null); }, ms) };
    midi.waiters.push(w);
  });
}

function onMessage(e) {
  const b = e.data;
  for (const w of [...midi.waiters]) {
    const v = w.match(b);
    if (v !== null && v !== undefined) {
      clearTimeout(w.timer);
      midi.waiters.splice(midi.waiters.indexOf(w), 1);
      w.resolve(v);
    }
  }
  if (busy) return;
  const dump = dumpValues(b);
  if (dump && !state.comparing) {
    state.values = dump;
    if (!state.stored) state.stored = dump.slice();
    render();
  }
  // the FM-1's panel: a knob turned there shows here, selected; another program there, here (its dump asked for)
  const change = paramChangeIn(b);
  if (change) {
    const [i, v] = change;
    if (state.comparing) {                        // the FM-1 plays the stored program, now edited: leave COMPARE
      showCompare(false);
      sync();
    } else {
      state.values[i] = v;
      pending.delete(i);
    }
    state.sel = i;
    render();
  }
  const bank = bankSelectIn(b);
  if (bank !== null) midi.bank = bank;
  const program = programChangeIn(b);
  if (program !== null) {
    state.bank = Math.min(BANKS.length - 1, midi.bank + (program >> 6));
    state.prog = program & 63;
    state.stored = null;
    showCompare(false);
    render();
    sync();
  }
}

// the FM-1's port names (fm1-base's tools/fm1ports.py): felucca-bsp calls its USB-MIDI port "Felucca"
const PORT = /DWGS|FM-?1|Felucca/i;

function attach(input, output) {
  if (midi.input && midi.input !== input) midi.input.onmidimessage = null;
  midi.input = input;
  midi.output = output;
  if (input) input.onmidimessage = onMessage;
}

// the port DWGS-8000 answers on: its ROM loader answers a status request with or without ROMs (the DW-8000's own
// SysEx waits for them); resolves with that answer, or null
async function findFm1() {
  const inputs = [...midi.access.inputs.values()];
  for (const output of [...midi.access.outputs.values()].filter((p) => PORT.test(p.name))) {
    const input = inputs.find((i) => i.name === output.name) ?? inputs.find((i) => PORT.test(i.name));
    if (!input) continue;
    attach(input, output);
    send(R.statusFrame());
    const st = await expect((b) => R.parseReply(b), 1500);
    if (st) return st;
  }
  attach(null, null);
  return null;
}

/* ---------------------------------------------------------------- a keyboard --- */
// a MIDI keyboard on the computer, played through the page: the FM-1 is a USB device and cannot host one, and the
// computer does not pass one USB device's MIDI to another by itself. The choice is kept ("" for none, by choice).
const KEYBOARD_PREF = "dwgs8000.keyboard";
let keyboard = null;

const keyboards = () => (midi.access ? [...midi.access.inputs.values()] : [])
  .filter((p) => p.state === "connected" && !PORT.test(p.name));

function listKeyboards() {
  const sel = $("keyboard");
  const list = keyboards();
  const saved = localStorage.getItem(KEYBOARD_PREF);
  const want = saved ?? list[0]?.name ?? "";
  sel.replaceChildren(new Option("No keyboard", ""), ...list.map((p) => new Option(p.name, p.name)));
  sel.value = list.some((p) => p.name === want) ? want : "";
  useKeyboard(sel.value);
}

function useKeyboard(name) {
  if (keyboard && keyboard.name !== name) keyboard.onmidimessage = null;
  keyboard = keyboards().find((p) => p.name === name) ?? null;
  if (keyboard) keyboard.onmidimessage = (e) => { if (midi.output && isVoiceMessage(e.data)) midi.output.send(e.data); };
}

async function connect() {
  if (!navigator.requestMIDIAccess) {
    link("off", "This browser has no Web MIDI: use Chrome or Edge");
    return;
  }
  try {
    midi.access = await navigator.requestMIDIAccess({ sysex: true });
  } catch {
    link("off", "MIDI access refused");
    return;
  }
  midi.access.onstatechange = (e) => {
    if (e.port === midi.output && e.port.state === "disconnected") { attach(null, null); link("off", "FM-1 unplugged"); }
    if (e.port.type === "input" && !PORT.test(e.port.name)) listKeyboards();
  };
  listKeyboards();
  await hello();
}

async function hello() {
  link("off", "Looking for the FM-1…");
  const st = await findFm1();
  if (!st) {
    link("off", "No DWGS-8000 found: plug the FM-1 in over USB, with DWGS-8000 installed");
    return;
  }
  const known = expect(extrasIn, 1000);
  send(extrasRequest(IN_USE));
  state.extras = (await known) !== null;
  link("on", st.arg === 0 ? "DWGS-8000 connected · own waves (no DW-8000 ROMs loaded)" : "DWGS-8000 connected");
  sync();
}

function link(kind, text) {
  $("lamp").className = `lamp ${kind === "on" ? "on" : kind === "warn" ? "warn" : ""}`;
  $("link-text").textContent = text;
  $("connect").textContent = kind === "off" ? "Connect" : "Reconnect";
}

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
let busy = false;                                 // a load, a backup or a bank send under way

/* ---------------------------------------------------------------- the editor --- */
function sync() {
  if (midi.output) send(sx.dumpRequest(CH));
}

let pending = new Map(), flushing = false;        // parameter changes, sent once a frame
function setValue(index, v) {
  const p = PARAMS[index];
  v = Math.max(0, Math.min(p.max, Math.round(v)));
  if (state.values[index] === v) return;
  state.values[index] = v;
  if (state.comparing) setCompare(false);
  pending.set(index, v);
  if (!flushing) {
    flushing = true;
    requestAnimationFrame(() => {
      flushing = false;
      if (midi.output) for (const [i, val] of pending) send(sx.paramChange(CH, i, val));
      pending = new Map();
    });
  }
  render();
}

function select(index) {
  state.sel = index;
  render();
}

function buildChart() {
  const chart = $("chart");
  for (const s of SECTIONS) {
    const sec = document.createElement("div");
    sec.className = "section";
    sec.innerHTML = `<h3><b>${s.from}&ndash;${s.to}</b>${s.title}</h3><div class="cells"></div>`;
    const cells = sec.querySelector(".cells");
    for (let k = 0; k < 7; k++) {
      const p = byPanel(s.from + k);
      const cell = document.createElement("div");
      if (!p || s.from + k > s.to) {
        cell.className = "cell blank";
      } else {
        cell.className = "cell";
        cell.dataset.index = p.index;
        cell.innerHTML = `<span class="n">${p.panel}</span><span class="name">${title(p.name)}</span><span class="v"></span>`;
        cell.title = `${p.panel} ${p.group} ${p.name}: drag up or down, or scroll`;
        dragToSet(cell, p.index);
      }
      cells.append(cell);
    }
    chart.append(sec);
  }
}

const title = (s) => s.toLowerCase().replace(/\b[a-z]/g, (c) => c.toUpperCase()).replace("Eg ", "EG ").replace("Ab ", "AB ")
  .replace("Mg", "MG").replace("Osc", "OSC").replace("Vcf", "VCF").replace("Vca", "VCA").replace("Kbd", "Kbd");

function dragToSet(el, index) {
  el.addEventListener("pointerdown", (e) => {
    select(index);
    const y0 = e.clientY, v0 = state.values[index], step = Math.max(3, 160 / (PARAMS[index].max + 1));
    el.setPointerCapture(e.pointerId);
    const move = (m) => setValue(index, v0 + (y0 - m.clientY) / step);
    const up = () => { el.removeEventListener("pointermove", move); el.removeEventListener("pointerup", up); };
    el.addEventListener("pointermove", move);
    el.addEventListener("pointerup", up);
  });
  el.addEventListener("wheel", (e) => {
    e.preventDefault();
    select(index);
    setValue(index, state.values[index] + (e.deltaY < 0 ? 1 : -1));
  }, { passive: false });
}

/* seven-segment readouts, two digits each, slanted as the panel's: segments on a 12 x 16 cell, 2 thick */
const hSeg = (x0, x1, y) => [[x0, y], [x0 + 1, y - 1], [x1 - 1, y - 1], [x1, y], [x1 - 1, y + 1], [x0 + 1, y + 1]];
const vSeg = (x, y0, y1) => [[x, y0], [x + 1, y0 + 1], [x + 1, y1 - 1], [x, y1], [x - 1, y1 - 1], [x - 1, y0 + 1]];
const SEGS = { a: hSeg(1.4, 10.6, 1), g: hSeg(1.4, 10.6, 8), d: hSeg(1.4, 10.6, 15),
  f: vSeg(1, 1.4, 7.6), b: vSeg(11, 1.4, 7.6), e: vSeg(1, 8.4, 14.6), c: vSeg(11, 8.4, 14.6) };
const DIGIT = { 0: "abcdef", 1: "bc", 2: "abged", 3: "abgcd", 4: "fgbc", 5: "afgcd", 6: "afgedc", 7: "abc", 8: "abcdefg",
  9: "abcdfg", "-": "g", " ": "" };
function seg(svg, text) {
  svg.setAttribute("viewBox", "-1.5 -1.5 30 19");
  let html = "";
  [...text.padStart(2, " ").slice(-2)].forEach((ch, i) => {
    const on = DIGIT[ch] ?? "";
    for (const [name, pts] of Object.entries(SEGS)) {
      const d = pts.map(([x, y]) => `${(x + 14 * i + (16 - y) * 0.12).toFixed(2)},${y}`).join(" ");
      html += `<polygon points="${d}" fill="${on.includes(name) ? "var(--red)" : "var(--red-off)"}"/>`;
    }
  });
  svg.innerHTML = html;
}

function render() {
  const p = PARAMS[state.sel], v = state.values[state.sel];
  seg($("seg-prog"), String(programNumber(state.prog)));
  seg($("seg-param"), String(p.panel || "--"));
  seg($("seg-value"), p.max > 99 ? "--" : String(v));
  $("param-name").textContent = `${p.group} ${p.name}`;
  $("value-text").textContent = valueText(p, v);
  const data = $("data");
  data.max = p.max;
  data.value = v;
  for (const cell of document.querySelectorAll(".cell[data-index]")) {
    const i = +cell.dataset.index;
    cell.classList.toggle("sel", i === state.sel);
    cell.querySelector(".v").textContent = valueText(PARAMS[i], state.values[i]);
  }
  for (const b of document.querySelectorAll("#banks-ab .key")) b.setAttribute("aria-pressed", String(+b.dataset.bank === state.bank));
  for (const b of document.querySelectorAll("#tens .key")) b.setAttribute("aria-pressed", String(+b.dataset.d === Math.floor(state.prog / 8)));
  for (const b of document.querySelectorAll("#ones .key")) b.setAttribute("aria-pressed", String(+b.dataset.d === state.prog % 8));
  $("assign").value = state.values[ASSIGN];
  drawEg($("eg-vcf"), "VCF EG", "#2fa3ee");
  drawEg($("eg-vca"), "VCA EG", "#ff9a2e");
  drawWave();
}

/* the envelope: attack, decay to the break point, slope to the sustain, release (ADBSSR) */
function drawEg(cv, group, color) {
  const g = cv.getContext("2d"), W = cv.width, H = cv.height, v = (n) => state.values[IDX(group, n)];
  const u = W / 260, m = 8 * u;                    // the drawing unit (the canvas is drawn at twice its size) and margin
  const t = (x) => (4 + (x / 31) ** 1.6 * 48) * u; // a rate as a length on the drawing
  const lvl = (x) => H - m - (x / 31) * (H - 2.2 * m);
  const pts = [[m, H - m]];
  let x = m + t(v("ATTACK"));
  pts.push([x, lvl(31)]);
  x += t(v("DECAY"));
  pts.push([x, lvl(v("BREAK PT"))]);
  x += t(v("SLOPE"));
  pts.push([x, lvl(v("SUSTAIN"))]);
  x = Math.max(x + 20 * u, W - m - t(v("RELEASE")));
  pts.push([x, lvl(v("SUSTAIN"))], [Math.min(W - m, x + t(v("RELEASE"))), H - m]);
  g.clearRect(0, 0, W, H);
  g.strokeStyle = `${color}33`;
  g.lineWidth = u;
  for (let i = 1; i < 6; i++) { g.beginPath(); g.moveTo((i * W) / 6, 0); g.lineTo((i * W) / 6, H); g.stroke(); }
  g.strokeStyle = color;
  g.lineWidth = 2 * u;
  g.lineJoin = "round";
  g.beginPath();
  pts.forEach(([px, py], i) => (i ? g.lineTo(px, py) : g.moveTo(px, py)));
  g.stroke();
  g.fillStyle = color;
  for (const [px, py] of pts) { g.beginPath(); g.arc(px, py, 3 * u, 0, 7); g.fill(); }
}

/* the selected oscillator's wave, from the player's own ROMs when the ROMs page has them */
function drawWave() {
  const cv = $("wave"), g = cv.getContext("2d"), W = cv.width, H = cv.height;
  const osc = PARAMS[state.sel].group === "OSC 2" ? "OSC 2" : "OSC 1";
  const w = state.values[IDX(osc, "WAVEFORM")];
  g.clearRect(0, 0, W, H);
  g.strokeStyle = "#0f3a52";
  g.lineWidth = 1;
  for (let i = 1; i < 8; i++) { g.beginPath(); g.moveTo((i * W) / 8, 0); g.lineTo((i * W) / 8, H); g.stroke(); }
  for (let i = 1; i < 4; i++) { g.beginPath(); g.moveTo(0, (i * H) / 4); g.lineTo(W, (i * H) / 4); g.stroke(); }
  const chip = state.rom.chips[w >> 2];
  $("wave-note").textContent = chip ? `${osc}: wave ${w + 1}` : `${osc}: wave ${w + 1} · load your ROMs to see it`;
  if (!chip) return;
  const base = (w & 3) * 8192;                    // the wave's first octave table: 2048 samples
  g.strokeStyle = "#39d0ff";
  g.lineWidth = 2;
  g.beginPath();
  for (let x = 0; x < W; x++) {
    const s = chip[base + Math.floor((x / W) * 2048)];
    const y = H - 8 - (s / 255) * (H - 16);
    x ? g.lineTo(x, y) : g.moveTo(x, y);
  }
  g.stroke();
}

/* programs: the banks A..H and the two digits, as the panel's BANK and PROGRAM keys */
function buildPrograms() {
  [...BANKS].forEach((n, i) => {
    const b = key(n, () => choose(i, state.prog));
    b.dataset.bank = i;
    $("banks-ab").append(b);
  });
  for (let d = 0; d < 8; d++) {
    const t = key(String(d + 1), () => choose(state.bank, d * 8 + (state.prog % 8)));
    t.dataset.d = d;
    $("tens").append(t);
    const o = key(String(d + 1), () => choose(state.bank, Math.floor(state.prog / 8) * 8 + d));
    o.dataset.d = d;
    $("ones").append(o);
  }
  for (const [i, name] of ["POLY 1", "POLY 2", "UNISON 1", "UNISON 2"].entries()) $("assign").add(new Option(name, i));
}

function key(label, onClick) {
  const b = document.createElement("button");
  b.className = "key";
  b.textContent = label;
  b.addEventListener("click", onClick);
  return b;
}

async function choose(bank, prog) {
  state.bank = bank;
  state.prog = prog;
  state.stored = null;
  setCompare(false);
  render();
  if (!midi.output) return;
  for (const m of selectProgram(CH, bank, prog)) send(m);
  await sleep(120);
  sync();
}

function showCompare(on) {
  state.comparing = on;
  $("compare").setAttribute("aria-pressed", String(on));
}

function setCompare(on) {
  showCompare(on);
  if (midi.output && state.stored) send(sx.dataLoad(CH, on ? state.stored : state.values));
}

// the edit buffer into a program of the bank playing: with the extras in use (none given), with none (null) or with these;
// soundAlone: by the DW-8000's own request, all that a firmware before 1.2.0 knows. Resolves with whether it was written
async function store(prog, extras, soundAlone = !state.extras) {
  if (soundAlone) {
    const answer = expect((b) => (b.length === 6 && b[1] === 0x42 && (b[4] === 0x21 || b[4] === 0x22) ? b[4] : null));
    send(sx.writeRequest(CH, prog));
    return (await answer) === 0x21;
  }
  const answer = expect(writtenIn);
  send(writeFrame(prog, extras));
  return (await answer)?.ok === true;
}

async function write() {
  if (!midi.output) return;
  setCompare(false);
  const ok = await store(state.prog);
  $("write").setAttribute("aria-pressed", "true");
  setTimeout(() => $("write").setAttribute("aria-pressed", "false"), 600);
  if (ok) state.stored = state.values.slice();
  link(ok ? "on" : "warn", ok ? `Written to ${BANKS[state.bank]}${programNumber(state.prog)}${state.extras ? ": the sound and the extras" : ""}` : "Write failed");
}

/* ---------------------------------------------------------------- the ROMs --- */
const romFiles = [];                              // {name, bytes, id, slot}

async function addRomFiles(files) {
  const add = (name, bytes) => {
    const id = R.identify(bytes);
    const same = (f) => (id.kind === "os" ? f.id.kind === "os" : id.kind === "chip" && id.slot >= 0 && f.slot === id.slot);
    const i = romFiles.findIndex(same);
    if (i >= 0) romFiles.splice(i, 1);                                // a newer copy of the same ROM replaces it
    romFiles.push({ name, bytes, id, slot: id.kind === "chip" ? id.slot : -1 });
  };
  for (const f of files) {
    const bytes = new Uint8Array(await f.arrayBuffer());
    try {
      // a saved load (.syx) or the five ROMs joined in one file: split back into the OS and the four wave ROMs
      const whole = /\.syx$/i.test(f.name) ? R.payloadFromSyx(bytes) : bytes.length === R.PAYLOAD ? bytes : null;
      if (!whole) { add(f.name, bytes); continue; }
      add(`${f.name}: OS`, whole.slice(0, R.OS_LEN));
      for (let c = 0; c < 4; c++) add(`${f.name}: waves ${c * 4 + 1}-${c * 4 + 4}`, whole.slice(R.OS_LEN + c * R.CHIP_LEN, R.OS_LEN + (c + 1) * R.CHIP_LEN));
    } catch (e) {
      romFiles.push({ name: f.name, bytes, id: { kind: "unknown", name: e.message }, slot: -1 });
    }
  }
  showRoms();
}

function romSet() {
  const os = romFiles.find((f) => f.id.kind === "os")?.bytes ?? null;
  const chips = [0, 1, 2, 3].map((s) => romFiles.find((f) => f.id.kind === "chip" && f.slot === s)?.bytes ?? null);
  return { os, chips, whole: !!os && chips.every(Boolean) };
}

function showRoms() {
  const body = $("rom-table").tBodies[0];
  body.innerHTML = "";
  for (const f of romFiles) {
    const tr = body.insertRow();
    tr.insertCell().textContent = f.name;
    const what = tr.insertCell();
    what.className = f.id.kind === "unknown" ? "bad" : "ok";
    if (f.id.kind === "chip" && f.id.slot < 0) {
      const s = document.createElement("select");
      ["Pick its waves…", "Waves 1-4", "Waves 5-8", "Waves 9-12", "Waves 13-16"].forEach((t, i) => s.add(new Option(t, i - 1)));
      s.value = f.slot;
      s.onchange = () => { f.slot = +s.value; showRoms(); };
      what.append("wave ROM (not one this page knows) ", s);
    } else {
      what.textContent = f.id.name;
    }
  }
  const set = romSet();
  state.rom = set;
  $("rom-load").disabled = !set.whole || busy;
  $("rom-status").textContent = set.whole ? "Ready to load" : romFiles.length ? "Still missing: " +
    [!set.os && "the OS ROM", ...set.chips.map((c, i) => !c && `waves ${i * 4 + 1}-${i * 4 + 4}`)].filter(Boolean).join(", ") : "";
  $("rom-status").className = "status";
  render();
}

async function loadRoms() {
  const set = romSet();
  if (!set.whole) return;
  if (!midi.output) {
    status("rom-status", "Connecting to the FM-1…");
    if (midi.access) await hello(); else await connect();
    if (!midi.output) { status("rom-status", `Not connected: ${$("link-text").textContent}`, "bad"); return; }
  }
  busy = true;
  $("rom-load").disabled = true;
  try {
    const p = R.payload(set.os, set.chips);
    const ask = async (frame, ms = 4000) => { send(frame); return expect((b) => R.parseReply(b), ms); };
    let r = await ask(R.beginFrame());
    if (!r || r.code !== 0) throw new Error(r ? r.text : "no answer: is DWGS-8000 running?");
    let off = 0;
    while (off < p.length) {
      r = await ask(R.dataFrame(p, off));
      if (!r) throw new Error("no answer: check the cable");
      if (r.code === 0 || r.code === 2) off = r.arg;             // in order, or where the FM-1 wants to go on
      else throw new Error(r.text);
      $("rom-bar").style.width = `${(100 * off) / p.length}%`;
      status("rom-status", `Loading… ${Math.round((100 * off) / p.length)} %`);
    }
    r = await ask(R.endFrame(p), 8000);
    if (!r || r.code !== 0) throw new Error(r ? r.text : "no answer at the end");
    status("rom-status", "Loaded: the FM-1 plays your ROMs", "ok");
    link("on", "DWGS-8000 connected");
    setTimeout(sync, 500);
  } catch (e) {
    status("rom-status", `Not loaded: ${e.message}`, "bad");
  } finally {
    busy = false;
    $("rom-load").disabled = !romSet().whole;
  }
}

async function removeRoms() {
  if (!confirm("Remove the DW-8000 ROMs from the FM-1? It goes back to its own waves; your programs stay.")) return;
  if (!midi.output) {
    if (midi.access) await hello(); else await connect();
    if (!midi.output) { status("rom-remove-status", `Not connected: ${$("link-text").textContent}`, "bad"); return; }
  }
  busy = true;
  $("rom-remove").disabled = true;
  try {
    send(R.removeFrame());
    const r = await expect((b) => R.parseReply(b), 4000);
    if (!r || r.code !== 0) throw new Error(r ? r.text : "no answer: is DWGS-8000 0.2 or newer running?");
    status("rom-remove-status", "Removed: the FM-1 plays its own waves", "ok");
    link("on", "DWGS-8000 connected · own waves (no DW-8000 ROMs loaded)");
    setTimeout(sync, 500);
  } catch (e) {
    status("rom-remove-status", `Not removed: ${e.message}`, "bad");
  } finally {
    busy = false;
    $("rom-remove").disabled = false;
  }
}

function status(id, text, kind = "") {
  $(id).textContent = text;
  $(id).className = `status ${kind}`;
}

/* ---------------------------------------------------------------- presets --- */
let picked = { synth: null, presets: [] };       // the file to send (calpreset.mjs): {values, name, extras} each

// a .calpreset, a .syx of data dumps, or a tape dump (.wav) of a whole bank
async function readPresets(f) {
  picked = { synth: null, presets: [] };
  status("syx-status", "");
  if (f) {
    try {
      const bytes = new Uint8Array(await f.arrayBuffer());
      if (/\.wav$/i.test(f.name)) {
        status("syx-status", "Reading the tape…");
        const { samples, rate } = wavSamples(bytes);
        picked.presets = decodeTape(samples, rate, PARAMS.map((p) => p.max)).map((values) => ({ values, name: null, extras: null }));
        status("syx-status", "Tape read: 64 programs", "ok");
      } else {
        const file = C.read(bytes);
        if (file.synth !== null && file.synth !== C.SYNTH) throw new Error(`a file for the ${file.synth}, not for DWGS-8000`);
        if (file.newer) throw new Error("made by a newer version of this page: reload it");
        if (!file.presets.length) throw new Error("no DW-8000 programs in this file");
        picked = file;
      }
    } catch (e) {
      status("syx-status", e.message, "bad");
    }
  }
  const n = picked.presets.length, extras = picked.presets.filter((p) => p.extras).length;
  $("syx-name").textContent = f ? `${f.name}: ${n} program${n === 1 ? "" : "s"}${extras ? `, ${n === 1 ? "" : `${extras} `}with extras` : ""}` : "Pick a .calpreset, a .syx or a tape .wav";
  $("syx-send").disabled = n === 0;
}

const extrasLeft = () => (!state.extras && picked.presets.some((p) => p.extras) ? "; the extras need DWGS-8000 1.2.0 or later on the FM-1" : "");

async function sendPresets() {
  if (!midi.output) { status("syx-status", "Connect the FM-1 first", "bad"); return; }
  const load = ({ values, name }) => { send(sx.dataLoad(CH, values)); if (name) send(nameFrame(name)); };
  if (picked.presets.length === 1) {
    const [one] = picked.presets;
    load(one);
    if (one.extras && state.extras) send(useExtras(one.extras));
    status("syx-status", `Sent to the edit buffer${extrasLeft()}`, "ok");
    sync();
    return;
  }
  const bank = +$("syx-bank").value, presets = picked.presets.slice(0, 64);
  busy = true;
  try {
    for (const [i, p] of presets.entries()) {
      for (const m of selectProgram(CH, bank, i)) send(m);
      await sleep(60);
      load(p);                                    // (a .syx says nothing of the extras: the sounds alone)
      if (!(await store(i, p.extras, !state.extras || picked.synth === null))) throw new Error(`program ${programNumber(i)} not written`);
      status("syx-status", `Writing ${BANKS[bank]}${programNumber(i)}…`);
    }
    status("syx-status", `${presets.length} programs written to bank ${BANKS[bank]}${extrasLeft()}`, "ok");
  } catch (e) {
    status("syx-status", e.message, "bad");
  } finally {
    busy = false;
    choose(bank, 0);
  }
}

// what the FM-1 answers `request` with, asked twice before giving up
async function ask(request, match) {
  for (let tries = 0; tries < 2; tries++) {
    const answer = expect(match, 1500);
    send(request);
    const got = await answer;
    if (got !== null) return got;
  }
  throw new Error("no answer from the FM-1");
}

// the edit buffer as a preset, with the extras in use or a program's
async function presetNow(withExtras, prog = IN_USE) {
  const values = await ask(sx.dumpRequest(CH), dumpValues);
  if (!withExtras) return { values, name: null, extras: null };
  return { values, name: await ask(nameRequest(), nameIn), extras: (await ask(extrasRequest(prog), (b) => (extrasIn(b)?.prog === prog ? extrasIn(b) : null))).extras };
}

function download(bytes, name) {
  const a = document.createElement("a");
  a.href = URL.createObjectURL(new Blob([Uint8Array.from(bytes)], { type: "application/octet-stream" }));
  a.download = name;
  a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 1000);
}

// the program playing, as it is now, or a bank, program by program; kind: the file's extension
async function saveFile(kind) {
  if (!midi.output) { status("bak-status", "Connect the FM-1 first", "bad"); return; }
  const withExtras = kind === "calpreset", what = $("bak-what").value;
  if (withExtras && !state.extras) { status("bak-status", "The extras need DWGS-8000 1.2.0 or later on the FM-1: save the sound alone", "bad"); return; }
  const presets = [], bank = +what;
  busy = true;
  try {
    if (what === "now") {
      presets.push(await presetNow(withExtras));
    } else {
      for (let i = 0; i < 64; i++) {
        for (const m of selectProgram(CH, bank, i)) send(m);
        await sleep(80);
        presets.push(await presetNow(withExtras, i));
        status("bak-status", `Reading ${BANKS[bank]}${programNumber(i)}…`);
      }
    }
    const label = what === "now" ? `${BANKS[state.bank]}${programNumber(state.prog)}` : `bank-${BANKS[bank]}`;
    download(C[kind](presets), `dwgs-8000-${label.toLowerCase()}.${kind}`);
    status("bak-status", what === "now" ? `${label} saved` : `Bank ${BANKS[bank]} saved`, "ok");
  } catch (e) {
    status("bak-status", e.message, "bad");
  } finally {
    busy = false;
    if (what !== "now") choose(bank, state.prog);
  }
}

/* ---------------------------------------------------------------- banks --- */
// DWGS-8000's own banks (banks/, written by tools/gen_presets.py): pick one, install it into any bank, names and all
const kit = { banks: [], chosen: null };

async function loadKit() {
  try {
    const r = await fetch("banks/index.json");
    if (!r.ok) throw new Error(`banks/index.json: ${r.status}`);
    kit.banks = await r.json();
  } catch (e) {
    status("kit-status", `The banks did not load: ${e.message}`, "bad");
    return;
  }
  const list = $("banklist");
  list.replaceChildren(...kit.banks.map((b, i) => {
    const el = document.createElement("button");
    el.className = "bankcard";
    el.setAttribute("aria-pressed", "false");
    el.innerHTML = `<b></b><span class="title"></span><span class="theme"></span>`;
    el.querySelector("b").textContent = b.letter;
    el.querySelector(".title").textContent = b.title;
    el.querySelector(".theme").textContent = b.theme;
    el.onclick = () => chooseKit(i);
    return el;
  }));
}

async function chooseKit(i) {
  const b = kit.banks[i];
  for (const [j, el] of [...$("banklist").children].entries()) el.setAttribute("aria-pressed", String(j === i));
  $("kit-target").value = String(BANKS.indexOf(b.letter));
  $("kit-go").disabled = true;
  status("kit-status", "");
  try {
    const r = await fetch(`banks/${b.file}`);
    if (!r.ok) throw new Error(`${b.file}: ${r.status}`);
    kit.chosen = await r.json();
  } catch (e) {
    kit.chosen = null;
    status("kit-status", e.message, "bad");
    return;
  }
  $("kit-names").replaceChildren(...kit.chosen.programs.map((p, k) => {
    const li = document.createElement("li");
    li.textContent = `${programNumber(k)} ${p.name}`;
    return li;
  }));
  $("kit-go").disabled = false;
}

async function installKit() {
  if (!midi.output) { status("kit-status", "Connect the FM-1 first", "bad"); return; }
  const bank = +$("kit-target").value, { title, programs } = kit.chosen;
  busy = true;
  $("kit-go").disabled = true;
  try {
    for (const [i, p] of programs.entries()) {
      for (const m of selectProgram(CH, bank, i)) send(m);
      await sleep(60);
      send(sx.dataLoad(CH, p.values));          // a data load keeps the edit buffer's name: the NAME frame sets it
      send(nameFrame(p.name));
      if (!(await store(i, null))) throw new Error(`${BANKS[bank]}${programNumber(i)} not written`);
      status("kit-status", `Writing ${BANKS[bank]}${programNumber(i)}…`);
    }
    status("kit-status", `${title} installed in bank ${BANKS[bank]}`, "ok");
  } catch (e) {
    status("kit-status", e.message, "bad");
  } finally {
    busy = false;
    $("kit-go").disabled = false;
    choose(bank, 0);
  }
}

/* ---------------------------------------------------------------- Wi-Fi, for Ableton Link --- */
async function ensureLink(statusId) {
  if (midi.output) return true;
  status(statusId, "Connecting to the FM-1…");
  if (midi.access) await hello(); else await connect();
  if (!midi.output) { status(statusId, `Not connected: ${$("link-text").textContent}`, "bad"); return false; }
  status(statusId, "");
  return true;
}

let wifiAsking = Promise.resolve();
// one request at a time (an answer does not say whose it is): the answer's lines, or null if it never ended
function wifiAsk(bytes, ms = 3000) {
  const ask = () => {
    const lines = [];
    send(bytes);
    return expect((b) => {
      const a = W.answerIn(b);
      if (!a) return null;
      if (a.end) return lines;
      lines.push(a.line);
      return null;
    }, ms);
  };
  wifiAsking = wifiAsking.then(ask, ask);
  return wifiAsking;
}

async function wifiStatus() {
  const lines = await wifiAsk(W.frame(W.OP.status));
  const s = lines ? W.statusIn(lines[0] ?? "") : null;
  status("wifi-state", W.describe(s), s?.state === "connected" ? "ok" : s?.state === "failed" ? "bad" : "");
  return s;
}

async function wifiKept() {
  const lines = (await wifiAsk(W.frame(W.OP.saved))) ?? [];
  const list = $("wifi-kept");
  if (!lines.length) {
    list.replaceChildren(Object.assign(document.createElement("li"), { className: "fine", textContent: "None yet" }));
    return;
  }
  list.replaceChildren(...lines.map((ssid, i) => {
    const li = document.createElement("li");
    const name = Object.assign(document.createElement("span"), { textContent: ssid });
    const forget = Object.assign(document.createElement("button"), { className: "key wide", textContent: "Forget" });
    forget.onclick = async () => {
      if (!confirm(`Forget ${ssid}? The FM-1 no longer joins it until you join it here again.`)) return;
      try {
        await wifiAsk(W.forgetFrame(i));
        await wifiKept();
      } catch (e) {
        status("wifi-status", `Not forgotten: ${e.message}`, "bad");
      }
    };
    li.append(name, forget);
    return li;
  }));
}

async function wifiRefresh() {
  if (!(await ensureLink("wifi-status"))) return;
  try {
    await wifiStatus();
    await wifiKept();
  } catch (e) {
    status("wifi-status", `Not read: ${e.message}`, "bad");
  }
}

// the Wi-Fi left as GLOBAL's ABLETON LINK had it: off again after a scan or a join the page turned it on for
async function withWifiOn(work) {
  let now = await wifiStatus();
  const wasOff = now?.state === "off";
  if (wasOff) await wifiAsk(W.frame(W.OP.on));
  try {
    for (let tries = 0; tries < 40 && (now?.state === "off" || now?.state === "starting"); tries++) {
      await sleep(250);                           // the FM-1 ignores a scan or a join until its radio has started
      now = await wifiStatus();
    }
    if (!now) throw new Error("no answer from the FM-1");
    if (now.state === "off" || now.state === "starting") throw new Error("the FM-1's Wi-Fi did not start");
    return await work(wasOff);
  } finally {
    if (wasOff) {
      await wifiAsk(W.frame(W.OP.off));
      await wifiStatus();
    }
  }
}

async function wifiScan() {
  if (!(await ensureLink("wifi-status"))) return;
  $("wifi-scan").disabled = true;
  status("wifi-status", "Looking for networks…");
  try {
    const found = await withWifiOn(async () => {
      await wifiAsk(W.frame(W.OP.scan));
      for (let tries = 0; tries < 4; tries++) {
        await sleep(2500);
        const nets = ((await wifiAsk(W.frame(W.OP.found))) ?? []).map(W.foundIn).filter(Boolean);
        if (nets.length) return nets;
      }
      return [];
    });
    const seen = new Set();
    const nets = found.filter((n) => !seen.has(n.ssid) && seen.add(n.ssid));
    $("wifi-found").replaceChildren(new Option(nets.length ? "Pick a network" : "None found", ""),
      ...nets.map((n) => new Option(`${n.ssid} · ${n.rssi} dBm${n.secured ? "" : " · open: not joined"}`, n.ssid)));
    status("wifi-status", nets.length ? `${nets.length} found` : "None found: is the router's 2.4 GHz band on?", nets.length ? "" : "bad");
  } catch (e) {
    status("wifi-status", `No scan: ${e.message}`, "bad");
  } finally {
    $("wifi-scan").disabled = false;
  }
}

async function wifiJoin() {
  const ssid = $("wifi-ssid").value;
  if (!ssid) { status("wifi-status", "Type or pick the network's name", "bad"); return; }
  if (!(await ensureLink("wifi-status"))) return;
  const password = $("wifi-pass").value;
  $("wifi-join").disabled = true;
  status("wifi-status", `Joining ${ssid}…`);
  try {
    let hint = "";
    const s = await withWifiOn(async (wasOff) => {
      if (wasOff) hint = " GLOBAL: ABLETON LINK on to play with Link.";
      await wifiAsk(W.joinFrame(ssid, password === "" ? null : password));   // none: a kept one's
      $("wifi-pass").value = "";
      for (let t = 0; t < 30; t++) {
        await sleep(1000);
        const now = await wifiStatus();
        if (now?.state === "connected" || now?.state === "failed") return now;
      }
      return null;
    });
    if (s?.state === "connected") status("wifi-status", `Joined and kept: ${ssid}.${hint}`, "ok");
    else status("wifi-status", s ? `Not joined: ${s.why || "no answer from the network"}` : "No answer in 30 s: try again", "bad");
    await wifiStatus();
    await wifiKept();
  } catch (e) {
    status("wifi-status", `Not joined: ${e.message}`, "bad");
  } finally {
    $("wifi-join").disabled = false;
  }
}

/* ---------------------------------------------------------------- wiring --- */
// the tabs; the address's #roms, #presets, #banks, #link or #install opens that one
function tabs() {
  const show = (name) => {
    for (const o of document.querySelectorAll("[data-tab]")) o.setAttribute("aria-selected", String(o.dataset.tab === name));
    for (const s of document.querySelectorAll(".tab")) s.hidden = s.id !== `tab-${name}`;
    if (name === "link" && midi.output) wifiRefresh();
  };
  for (const t of document.querySelectorAll("[data-tab]")) {
    t.addEventListener("click", () => { show(t.dataset.tab); history.replaceState(null, "", `#${t.dataset.tab}`); });
  }
  const want = location.hash.slice(1);
  if (document.querySelector(`[data-tab="${CSS.escape(want)}"]`)) show(want);
}

function dropZone(el, onFiles) {
  el.addEventListener("dragover", (e) => { e.preventDefault(); el.classList.add("over"); });
  el.addEventListener("dragleave", () => el.classList.remove("over"));
  el.addEventListener("drop", (e) => { e.preventDefault(); el.classList.remove("over"); onFiles(e.dataTransfer.files); });
}

function wire() {
  $("connect").onclick = () => (midi.access ? hello() : connect());
  $("keyboard").onchange = (e) => { localStorage.setItem(KEYBOARD_PREF, e.target.value); useKeyboard(e.target.value); };
  $("data").oninput = (e) => setValue(state.sel, +e.target.value);
  $("dec").onclick = () => setValue(state.sel, state.values[state.sel] - 1);
  $("inc").onclick = () => setValue(state.sel, state.values[state.sel] + 1);
  $("write").onclick = write;
  $("compare").onclick = () => state.stored && setCompare(!state.comparing);
  $("sync").onclick = sync;
  $("assign").onchange = (e) => setValue(ASSIGN, +e.target.value);
  $("rom-files").onchange = (e) => addRomFiles(e.target.files);
  dropZone($("drop"), addRomFiles);
  dropZone($("syx-drop"), (files) => readPresets(files[0]));
  $("rom-load").onclick = loadRoms;
  $("rom-remove").onclick = removeRoms;
  $("syx-file").onchange = (e) => readPresets(e.target.files[0]);
  $("syx-send").onclick = sendPresets;
  $("bak-all").onclick = () => saveFile("calpreset");
  $("bak-sound").onclick = () => saveFile("syx");
  $("kit-go").onclick = installKit;
  $("wifi-refresh").onclick = wifiRefresh;
  $("wifi-scan").onclick = wifiScan;
  $("wifi-join").onclick = wifiJoin;
  $("wifi-found").onchange = (e) => { if (e.target.value) $("wifi-ssid").value = e.target.value; $("wifi-pass").focus(); };
  document.addEventListener("keydown", (e) => {
    if (e.target.closest("input, select")) return;
    if (e.key === "ArrowUp") { e.preventDefault(); setValue(state.sel, state.values[state.sel] + 1); }
    if (e.key === "ArrowDown") { e.preventDefault(); setValue(state.sel, state.values[state.sel] - 1); }
  });
}

if (PARAMS.length !== NPARAM) throw new Error("params");
buildChart();
buildPrograms();
loadKit();
tabs();
wire();
render();
if (navigator.requestMIDIAccess && navigator.permissions) {
  navigator.permissions.query({ name: "midi", sysex: true }).then((p) => { if (p.state === "granted") connect(); }).catch(() => {});
}
