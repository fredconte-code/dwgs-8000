// Copyright (c) 2026 Conte Audio Lab
// The page's Link tab (web/app.mjs, whole) against a stand-in FM-1 that, as the real one, ignores a scan or a join
// until its radio has started: the buttons with the Wi-Fi off, asked twice at once, a radio that never starts, the
// cable pulled.
let failed = 0;
function check(what, got, want) {
  const g = JSON.stringify(got), w = JSON.stringify(want);
  if (g !== w) {
    failed++;
    console.log(`FAIL ${what}: ${g}, want ${w}`);
  }
}

// the page's waits (seconds of them) at a twentieth
const realTimeout = globalThis.setTimeout;
globalThis.setTimeout = (f, ms = 0, ...args) => realTimeout(f, ms / 20, ...args);
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

/* ---- a document: every element is there, keeps what is set on it, and does nothing */
function element() {
  const kept = {};
  return new Proxy(() => {}, {
    get(_, k) {
      if (k === Symbol.toPrimitive) return () => 0;
      if (k === Symbol.iterator) return () => [][Symbol.iterator]();
      if (k === "then") return undefined;
      if (k === "replaceChildren") return (...nodes) => { kept.nodes = nodes; };
      return (kept[k] ??= element());
    },
    set(_, k, v) { kept[k] = v; return true; },
    apply: () => element(),
  });
}
const byId = new Map();
const $ = (id) => byId.get(id) ?? byId.set(id, element()).get(id);
const define = (name, value) => Object.defineProperty(globalThis, name, { value, configurable: true, writable: true });
define("document", { getElementById: $, createElement: element, querySelectorAll: () => [], querySelector: () => null,
  addEventListener() {}, documentElement: { clientWidth: 1400 } });
define("Option", class { constructor(text, value) { Object.assign(this, { text, value }); } });
define("Image", function () { return element(); });
define("localStorage", { getItem: () => null, setItem() {} });
define("location", { hash: "" });
define("CSS", { escape: (s) => s });
define("addEventListener", () => {});
define("requestAnimationFrame", (f) => setTimeout(f, 16));
define("fetch", async () => ({ ok: true, json: async () => [] }));

/* ---- the FM-1 */
const RADIO_MS = 1500;
const fm1 = { state: "off", starts: true, nets: [], answering: 0, overlapped: false, ops: [] };
const input = { name: "FM-1", type: "input", state: "connected", onmidimessage: null };
const output = { name: "FM-1", type: "output", state: "connected", send: receive };
const access = { inputs: new Map([["i", input]]), outputs: new Map([["o", output]]), onstatechange: null };
define("navigator", { requestMIDIAccess: async () => access });

const WIFI = [0xf0, 0x7d, 0x4c, 0x57];
const say = (bytes) => input.onmidimessage?.({ data: Uint8Array.from(bytes) });

function receive(b) {
  if (b[1] === 0x7d && b[2] === 0x44 && b[4] === 4) {       // the ROM loader's status: how the page finds the FM-1
    const head = [...b.slice(0, 4)];
    setTimeout(() => say([...head, 0x7f, 0, 0, 0, 0, 0, 0xf7]), 1);
    return;
  }
  if (!WIFI.every((v, i) => b[i] === v)) return;
  if (fm1.answering++) fm1.overlapped = true;
  const lines = wifi(b[4]);
  setTimeout(() => {
    for (const l of lines) say([...WIFI, 0x10, ...new TextEncoder().encode(l), 0xf7]);
    fm1.answering--;
    say([...WIFI, 0x11, 0xf7]);
  }, 20);
}

function wifi(op) {
  fm1.ops.push(op);
  const up = !["off", "starting"].includes(fm1.state);
  switch (op) {
    case 1:
      fm1.state = "starting";
      if (fm1.starts) setTimeout(() => { fm1.state = "on"; }, RADIO_MS);
      return [];
    case 2: fm1.state = "off"; fm1.nets = []; return [];
    case 3: if (up) fm1.nets = ["-48 1 ch6 Home", "-70 1 ch11 Home", "-71 0 ch1 guest"]; return [];
    case 4: return [`${fm1.state} ${fm1.state === "connected" ? "Home 10.0.0.2 -50" : "- 0.0.0.0 0"} rx 0/s 0 `, "q 0 dBm"];
    case 5: return ["Home", "Studio"];
    case 7: if (up) fm1.state = "connected"; return [];
    case 8: return fm1.nets;
    default: return [];
  }
}

const told = () => $("wifi-status").textContent;
const kept = () => $("wifi-kept").nodes?.length;
const click = async (id) => { try { await $(id).onclick(); } catch (e) { check(`${id} throws`, e.message, null); } };

await import("../web/app.mjs");

await click("wifi-refresh");
check("refresh connects, and says the state", $("wifi-state").textContent, "Wi-Fi off (GLOBAL: ABLETON LINK turns it on)");
check("refresh leaves no message", told(), "");
check("refresh lists the networks kept", kept(), 2);

await click("wifi-scan");
check("a scan with the Wi-Fi off finds the networks", told(), "2 found");
check("and offers each once", $("wifi-found").nodes?.map((o) => o.value), ["", "Home", "guest"]);
check("the Wi-Fi is off again", [fm1.state, $("wifi-state").textContent], ["off", "Wi-Fi off (GLOBAL: ABLETON LINK turns it on)"]);

$("wifi-ssid").value = "Home";
$("wifi-pass").value = "secret";
await click("wifi-join");
check("a join with the Wi-Fi off joins", told(), "Joined and kept: Home. GLOBAL: ABLETON LINK on to play with Link.");
check("the password does not stay on the page", $("wifi-pass").value, "");

fm1.state = "starting";                                     // LINK just turned on, on the FM-1
setTimeout(() => { fm1.state = "on"; }, RADIO_MS);
fm1.ops = [];
await click("wifi-scan");
check("a scan while the radio starts waits for it", told(), "2 found");
check("and leaves the Wi-Fi on", [fm1.state, fm1.ops.includes(2)], ["on", false]);

fm1.overlapped = false;
await Promise.all([click("wifi-refresh"), click("wifi-refresh")]);
check("one request at a time", fm1.overlapped, false);
check("so no answer is taken for another's", kept(), 2);

Object.assign(fm1, { state: "off", starts: false });
await click("wifi-scan");
check("a radio that does not start is said", told(), "No scan: the FM-1's Wi-Fi did not start");
check("the button is back", $("wifi-scan").disabled, false);

Object.assign(fm1, { state: "off", starts: true });
const scan = click("wifi-scan");
await sleep(1000);
output.state = "disconnected";
access.onstatechange({ port: output });
await scan;
check("the cable pulled is said", told(), "No scan: not connected");

if (failed) {
  console.log(`${failed} failed`);
  process.exit(1);
}
console.log("linktab.mjs: all passed");
process.exit(0);
