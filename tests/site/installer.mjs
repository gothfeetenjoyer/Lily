// SPDX-License-Identifier: MPL-2.0
// The installer page in a real browser, from the button to « c'est installé », on a fake Web MIDI: an FM-1 running
// another firmware, then felucca-bsp's own update loader writing a flash image (base/bsp/tests/ldr_pipe.c, built here),
// then Lily's identity. The flash is compared with the package at the end.
//   node tests/site/installer.mjs [lily.fwsc [SHOTS_DIR]]     (no package: the loader test's own, in Lily's name)
// Needs playwright (its Chromium), or playwright-core and Chrome.
import { spawn, execFileSync } from "child_process";
import { createServer } from "http";
import { createRequire } from "module";
import fs from "fs";
import os from "os";
import path from "path";
import { fileURLToPath } from "url";
import { pack7, unpack7, HS_FULL } from "../../base/web/fm1ota.js";
import { logicalImage, productOf } from "../../base/web/fm1pkg.js";

const require = createRequire(import.meta.url), ROOT = fileURLToPath(new URL("../..", import.meta.url));
const TMP = fs.mkdtempSync(path.join(os.tmpdir(), "lily-site-")), SHOTS = process.argv[3];
let bad = 0;
const check = (what, ok, more = "") => { console.log(`${ok ? "ok  " : "FAIL"} ${what}${ok ? "" : "  " + more}`); if (!ok) bad++; };

/* the loader, and an FM-1's flash with another firmware in it */
const exe = path.join(TMP, "ldr"), nor = path.join(TMP, "nor");
execFileSync(process.env.CC || "cc", ["-std=c11", "-D_DEFAULT_SOURCE", "-O1", "-w", "-Ibsp/chip", "-DLDR_FAST_CHUNK=4096u",
  "-DOTA_FRAME_MAX=4200u", "bsp/tests/ldr_pipe.c", "-o", exe], { cwd: path.join(ROOT, "base") });
execFileSync(exe, ["init", nor, path.join(TMP, "img")]);

let pkg = process.argv[2];
if (!pkg) {                                  /* a package: the image, the identity one byte after each of the first 20 blocks */
  const img = fs.readFileSync(path.join(TMP, "img")), id = "FM-1_545900", out = [];
  const crc = (d) => { let c = 0; for (const x of d) { c ^= x << 8; for (let k = 0; k < 8; k++) c = (c & 0x8000 ? c << 1 ^ 0x1021 : c << 1) & 0xFFFF; } return c; };
  const jl = (b) => { for (let i = 0, k = 0xFFFF; i < b.length; i++) { b[i] ^= k & 0xFF; k = (k << 1 ^ (k & 0x8000 ? 0x1021 : 0)) & 0xFFFF; } };
  const head = img.subarray(0, 0x40), ota = img.subarray(0x90, 0xE0);      /* (it leaves out the loader's CRC, which the page checks) */
  jl(ota); ota.writeUInt16LE(crc(img.subarray(0x200, 0x400)), 4); jl(ota);
  jl(head); head.writeUInt16LE(crc(img.subarray(0x40, 0xE0)), 2); head.writeUInt16LE(crc(head.subarray(2)), 0); jl(head);
  for (let i = 0; i < 20; i++) out.push(img.subarray(i * 0x2F, (i + 1) * 0x2F), Buffer.from([i < id.length ? (id.charCodeAt(i) + i + 1) & 255 : 0x7D]));
  pkg = path.join(TMP, "lily.fwsc");
  fs.writeFileSync(pkg, Buffer.concat([...out, img.subarray(20 * 0x2F)]));
}
const raw = new Uint8Array(fs.readFileSync(pkg)), image = logicalImage(raw), product = productOf(raw), site = path.join(TMP, "site");
execFileSync("python3", [path.join(ROOT, "tools/make_installer.py"), pkg, site, "essai"], { stdio: "inherit" });

const TYPES = { ".html": "text/html; charset=utf-8", ".mp3": "audio/mpeg", ".png": "image/png" };
const server = createServer((q, r) => {
  const f = path.join(site, q.url === "/" ? "index.html" : path.basename(q.url));
  if (!fs.existsSync(f)) { r.writeHead(404).end(); return; }
  r.writeHead(200, { "content-type": TYPES[path.extname(f)] || "application/octet-stream" }).end(fs.readFileSync(f));
}).listen(0);
await new Promise((r) => server.on("listening", r));

/* the FM-1, as the page sees it: one port, whose name and answers change */
const frame = (cmd, body) => { const h = [0, 0x59, cmd, body.length, 0, 0, ...body]; return [0xF0, ...pack7([...h, ~body.reduce((a, v) => a + v, 0) & 0xFF]), 0xF7]; };
const ident = (t) => frame(0x11, [...t].map((c) => c.charCodeAt(0)).concat(Array(27 - t.length).fill(0)));
const ask = (addr, len) => frame(0x30, [0, addr & 255, addr >>> 8 & 255, addr >>> 16 & 255, addr >>> 24 & 255, len & 255, len >>> 8 & 255, 0]);
let page, stage = "old", proc = null, wants = [], loaderExit = null;
const deliver = (b) => page.evaluate((x) => window.fakeIn(x), b).catch(() => {});
const port = (name) => page.evaluate((n) => window.fakePort(n), name).catch(() => {});
const same = (a, b) => a.length === b.length && a.every((x, i) => x === b[i]);

function startLoader() {
  stage = "loader";
  proc = spawn(exe, ["run", nor], { stdio: ["pipe", "pipe", "ignore"], env: { ...process.env, LDR_PIPE_TRY_MS: "3000" } });
  proc.stdin.on("error", () => {});
  let buf = [];
  proc.stdout.on("data", (d) => { for (const x of d) { if (x === 0xF0) buf = []; buf.push(x); if (x === 0xF7 && buf[0] === 0xF0) { deliver(buf); buf = []; } } });
  proc.on("exit", async (c) => { loaderExit = c; stage = "lily"; await port(null); setTimeout(() => port("LILY FM-1"), 600); });
  port("Felucca Update");
}
async function fromPage(b) {
  if (stage === "loader") { proc.stdin.write(Buffer.from(b)); return; }
  const upgrade = b[1] === 0x22, u = upgrade ? [] : unpack7(b.slice(1, -1));
  const id = stage === "old" ? "FM-1_829200" : product;
  if (u[2] === 0x11) { deliver(ident(same(b, [...HS_FULL]) ? id : id.slice(0, 8))); return; }
  if (stage === "old" && (upgrade || u[2] === 0x30)) {     /* the update asked for: it reads the package's head, then hands over to the loader */
    if (upgrade) wants = [ask(0, 512), ask(0x200, 512), ask(0xE0000000, 16)];
    const next = wants.shift();
    if (next) deliver(next);
    else { stage = "gone"; setTimeout(async () => { await port(null); startLoader(); }, 700); }
  }
}

let pw, opt = {};
try { pw = require("playwright"); } catch (_) { pw = require("playwright-core"); opt = { channel: "chrome" }; }
const browser = await pw.chromium.launch(opt);
page = await browser.newPage({ viewport: { width: 1280, height: 860 }, deviceScaleFactor: SHOTS ? 2 : 1 });
const errors = [];
page.on("pageerror", (e) => errors.push(e.message));
page.on("request", (q) => { if (!/^(http:\/\/localhost|data:|blob:)/.test(q.url())) errors.push(`asks ${q.url()}`); });
await page.exposeFunction("fakeOut", (b) => fromPage(b));
await page.addInitScript(() => {
  const acc = { inputs: new Map(), outputs: new Map(), onstatechange: null };
  let inp = null;
  window.fakePort = (name) => {
    if (inp) { inp.state = acc.outputs.get("p").state = "disconnected"; acc.inputs.clear(); acc.outputs.clear(); inp = null; }
    if (!name) return;
    inp = { name, state: "connected", open: async () => {}, onmidimessage: null };
    acc.inputs.set("p", inp);
    acc.outputs.set("p", { name, state: "connected", open: async () => {}, send(b) { if (this.state !== "connected") throw new Error("gone"); window.fakeOut(Array.from(b)); } });
  };
  window.fakeIn = (b) => { if (inp && inp.onmidimessage) inp.onmidimessage({ data: Uint8Array.from(b), target: inp }); };
  window.fakePort("TAWA FM-1");
  navigator.requestMIDIAccess = async () => acc;
});
const url = `http://localhost:${server.address().port}/`;
const shot = async (n) => { if (SHOTS) { fs.mkdirSync(SHOTS, { recursive: true }); await page.screenshot({ path: path.join(SHOTS, n + ".png") }); } };
await page.goto(url);
const text = (s) => page.textContent(s);

/* the page itself */
check("the button is ready", await page.waitForFunction(() => !document.getElementById("go").disabled, null, { timeout: 8000 }).then(() => true, () => false), await text("#alert"));
if (bad) process.exit(1);
check("every word is there, in French", await page.evaluate(() => [...document.querySelectorAll("[data-t]")].every((e) => e.textContent !== "undefined" && (e.textContent || /^(mboot|confirmboot)$/.test(e.dataset.t)))));
await page.click("#lang");
check("and in English", await page.evaluate(() => document.documentElement.lang === "en" && [...document.querySelectorAll("[data-t]")].every((e) => e.textContent && e.textContent !== "undefined")) && /install/i.test(await text("#go")));
await page.click("#lang");
await page.click("#play");
check("the extract plays", await page.waitForFunction(() => document.getElementById("play").dataset.t === "pause", null, { timeout: 5000 }).then(() => true, () => false));
await page.click("[data-land=b]");
check("the tower's, in blue", await page.evaluate(() => document.documentElement.dataset.w === "b"));
await page.waitForTimeout(700);
await shot("pylone");
await page.click("#play");
await page.click("[data-land=v]");
for (const w of [360, 820, 1920]) {
  await page.setViewportSize({ width: w, height: 800 });
  check(`nothing wider than a ${w} px window`, await page.evaluate(() => document.documentElement.scrollWidth <= innerWidth));
}
await page.setViewportSize({ width: 1280, height: 860 });
await page.waitForTimeout(900);
await shot("riziere");

/* the install */
await page.click("#go");
await shot("avant");
check("asks before it writes", await page.isDisabled("#confirmgo"));
await page.check("#bakok");
await page.click("#confirmgo");
const said = [];
const t0 = Date.now();
let half = false;
while (Date.now() - t0 < 100000) {
  const [s, a, v] = await page.evaluate(() => [document.getElementById("status").textContent, document.getElementById("alert").textContent, document.getElementById("bar").value]);
  if (s && s.replace(/,.*/, "") !== said.at(-1)) said.push(s.replace(/,.*/, ""));
  if (v > 45 && v < 90 && !half) { half = true; await page.locator("#installer").scrollIntoViewIfNeeded(); await shot("pendant"); }
  if (a) { said.push("! " + a); break; }
  if (s === "c'est installé. écoute.") break;
  await page.waitForTimeout(60);
}
await page.waitForTimeout(300);
await shot("fini");
check(`installed in ${Math.round((Date.now() - t0) / 1000)} s: ${said.join(" / ")}`, said.at(-1) === "c'est installé. écoute.", await text("#log"));
const LO = 0x4000, HI = Math.min(0x93000, image.length - 0x400), flash = fs.readFileSync(nor);
check("the flash holds the package", loaderExit === 0 && Buffer.compare(flash.subarray(LO, HI), Buffer.from(image.subarray(0x400 + LO, 0x400 + HI))) === 0, `loader ${loaderExit}`);
check("no error in the page, nothing asked from another site", !errors.length, errors.join("; "));
await browser.close();
server.close();
if (proc) proc.kill();
console.log(bad ? `${bad} FAILED` : "the installer page: all well");
process.exit(bad ? 1 : 0);
