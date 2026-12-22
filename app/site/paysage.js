/* SPDX-License-Identifier: MPL-2.0 */
/* The landscape at the top of the page: the FM-1's own two scenes (app/ui/scenes.c), as wide as the window. It moves to
 * the extract that plays; without sound it goes through the same notes, silently. */
const H = 120, TAU = Math.PI * 2;
let W = 288, scn = new Uint8Array(W * H);
const clamp = (v, a, b) => v < a ? a : v > b ? b : v, mix = (a, b, k) => a + (b - a) * k;
let sd = 7;
const rnd = () => (sd = (sd * 1103515245 + 12345) & 0x7fffffff) / 0x7fffffff;
const px = (x, y, c) => { x |= 0; y |= 0; if (x >= 0 && y >= 0 && x < W && y < H) scn[y * W + x] = c; };
const box = (x, y, w, h, c) => { for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) px(x + i, y + j, c); };
function line(x0, y0, x1, y1, c) {
  x0 = Math.round(x0); y0 = Math.round(y0); x1 = Math.round(x1); y1 = Math.round(y1);
  const dx = Math.abs(x1 - x0), dy = -Math.abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
  let e = dx + dy;
  for (;;) {
    px(x0, y0, c);
    if (x0 === x1 && y0 === y1) break;
    const q = 2 * e;
    if (q >= dy) { e += dy; x0 += sx; }
    if (q <= dx) { e += dx; y0 += sy; }
  }
}
const NZ = new Float32Array(4096).map(() => rnd());
const nz = (x, y) => {
  const i = Math.floor(x), j = Math.floor(y), f = x - i, g = y - j, a = f * f * (3 - 2 * f), b = g * g * (3 - 2 * g);
  const n = (p, q) => NZ[((q & 63) << 6) | (p & 63)];
  return mix(mix(n(i, j), n(i + 1, j), a), mix(n(i, j + 1), n(i + 1, j + 1), a), b);
};
const BAY = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5].map((v) => (v + .5) / 16);
const dith = (x, y) => BAY[(y & 3) * 4 + (x & 3)];
const COL = {
  v: "f6f5f1 dbe4e6 b3c8c6 64877a 1b2d0a 28440b 3a5912 507a18 668f20 82aa2b a2c63e cfe274 1f2726 ffffff 9db2ba 4a6db0",
  b: "0a1024 142040 213661 35537f 4a72ab 5f93cc 86bdea b7d9f3 e6f4fc b3c9cf 7595a3 3e5b6e 0f2a2c 265048 6aa67c e2443d",
};
const RGBA = {};
for (const k in COL) RGBA[k] = Uint32Array.from(COL[k].split(" "), (h) => { const v = parseInt(h, 16); return 255 << 24 | (v & 255) << 16 | (v >> 8 & 255) << 8 | v >> 16; });

/* the music, as the drawings ask for it: ages in seconds */
const E = { BASS: 0, MOTIF: 2, LEAD: 3, OFF: 4, KICK: 5, SNARE: 6 };
class Notes {
  constructor(j) {
    this.len = j.len; this.beat = 60 / j.bpm; this.by = {};
    for (const [ms, k, m] of j.ev) (this.by[k] = this.by[k] || []).push([ms / 1000, m]);
  }
  age(k, t) { const a = this.by[k] || []; let i = a.length - 1; while (i >= 0 && a[i][0] > t) i--; return i < 0 ? 99 : t - a[i][0]; }
  motif(t, d) {
    const o = [];
    (this.by[E.MOTIF] || []).forEach(([s, m], i) => { if (t >= s && t - s < d) o.push({ age: t - s, m, i }); });
    return o;
  }
  lead(t) { const a = this.age(E.LEAD, t), b = this.age(E.OFF, t); return a < b ? a : -b; }   /* > 0: it sings, since */
}

let TUFT = [], GR = [];
function grow() {                        /* the grass, for this width */
  TUFT = [];
  sd = 11;
  for (let y = 36; y < 128; y += y < 44 ? 1 : y < 60 ? 1.6 : y < 84 ? 2.6 : 4.2) {
    const d = (y - 34) / 86, s = 1.2 + d * d * 17 + d * 3, n = Math.round(150 / (1.3 + s * .62) * W / 120);
    for (let i = 0; i < n; i++) TUFT.push([(i + rnd()) * ((W + 4) / n) - 2, y + rnd() * 2.4 * (d + .2), s * (.6 + .7 * rnd()), d, rnd()]);
  }
  GR = [];
  sd = 5;
  for (let i = 0; i < W * 1.25; i++) GR.push([rnd() * (W + 4) - 2, 109 + rnd() * 13, 3 + rnd() * 9 + (rnd() > .93 ? 12 : 0), rnd()]);
}

function bird(x, y, s, flap, bank, c, cs, ct) {
  for (const d of [-1, 1]) for (let i = 0; i <= 20 * s; i++) {
    const u = i / (20 * s), lift = flap * u * (1.15 - .45 * u) * 11 * s + Math.sin(u * Math.PI) * 3.2 * s * (flap > -.2 ? 1 : .4);
    const bx = x + d * (2 * s + i * (1 - .18 * Math.abs(flap))), by = y - lift + d * bank * u * 6 * s, th = Math.max(1, Math.round((1 - u) * 3.6 * s + .6));
    for (let k = 0; k < th; k++) px(bx, by + k, u > .74 ? ct : k === th - 1 && th > 1 ? cs : c);
  }
  for (let j = -3 * s; j <= 4 * s; j++) {
    const w = Math.max(1, Math.round((1 - Math.abs(j) / (5 * s)) * 2.4 * s));
    for (let i = -w; i <= w; i++) px(x + i, y + 1 + j * .7, i > 0 ? cs : c);
  }
  px(x, y - 2.6 * s, ct); px(x, y - 3.4 * s, ct);
}
const pose = (z) => {
  const q = (z.t / z.S.beat) % 4;
  return { flap: q < 2 ? Math.cos(q * TAU) : .32 + .12 * Math.sin(z.T * 1.7), up: clamp(.7 * (.35 + .65 * (.5 + .32 * Math.sin(z.T * .12))), 0, 1) };
};
function contrail(z, y0, c, c2, head, sl) {
  const ld = z.S.lead(z.t), on = ld >= 0, a = Math.abs(ld), f = on ? 1 : clamp(1 - a / 3, 0, 1), far = W * .5;
  if (!f) return;
  const L = on ? clamp(a * 26, 0, far) : far, x0 = W * .42;
  for (let i = 0; i < L; i++) {
    const x = x0 + i, y = y0 + i * sl;
    if (dith(x | 0, y | 0) < f * (on ? 1 : .9)) { px(x, y, c); if (i < L - 12) px(x, y + 1, c2); }
  }
  if (on && L < far) { px(x0 + L, y0 + L * sl, head); px(x0 + L + 1, y0 + L * sl, head); }
}

/* ---- the rice field ---- */
const HZ = (x) => 35 + (x - W / 2) * .055 * 120 / W;
const noteX = (m) => W / 2 + (clamp(m, 61, 81) - 71) * W * .042;
function flag(x, y, s, T, c2, i) {
  const h = 24 * s + 6, top = y - h, fl = Math.exp(-c2 * 5), L = Math.round(13 * s + 3), Hh = 9 * s + 2;
  line(x, top - 2, x + 1, y, 12);
  for (let u = 0; u < L; u++) {
    const h2 = (1 - u / L) * Hh, wv = Math.sin(u * .45 - T * (2.4 + i % 3) - fl * 4) * (.4 + fl * 1.8) * u / L;
    for (let q = 0; q <= h2; q++) px(x + 1 + u, top + q + (Hh - h2) * .35 + wv, 12);
  }
}
function cdp(x, y, z) {
  for (let j = -6; j <= 6; j++) for (let i = -11; i <= 11; i++) { const r = (i / 11) ** 2 + (j / 6) ** 2; if (r <= 1) px(x + i, y + j + (j > 3 ? 1 : 0), r > .86 ? 4 : 15); }
  for (let j = -4; j <= 4; j++) for (let i = -8; i <= 8; i++) {
    const r = (i / 8) ** 2 + (j / 4) ** 2;
    if (r <= 1 && r > .05) {
      const w = (Math.atan2(j * 2, i) - z.t * 5) % Math.PI, a = w < 0 ? w + Math.PI : w;
      px(x + i, y + j - 1, a < .42 ? 13 : a < .7 ? 1 : r > .78 ? 14 : a > 2.5 ? 2 : 1);
    }
  }
  px(x, y - 1, 4);
  for (let i = 0; i < 14; i++) px(x - 11 - i, y + Math.round(Math.sin(i * .55) * 1.8) + (i >> 2), 4);
  for (const [i, j] of [[-27, 3], [-24, 7]]) { box(x + i, y + j, 3, 3, 4); px(x + i + 1, y + j, 14); }
}
function rice(z) {
  const { T, S, t } = z, b = S.age(E.BASS, t), k = S.age(E.KICK, t), c2 = S.age(E.SNARE, t), notes = S.motif(t, 3.6);
  for (let y = 0; y < 48; y++) for (let x = 0; x < W; x++) {
    const v = nz(x * .035 + T * .05, y * .11 + 3) * .65 + nz(x * .09 + T * .09, y * .2) * .35 + y / 90;
    scn[y * W + x] = v + dith(x, y) * .16 > .74 ? 1 : 0;
  }
  contrail(z, 10, 13, 1, 12, .08);
  for (let x = 0; x < W; x++) {
    const h = HZ(x), a = 2 + nz(x * .16, 1) * 5 + (nz(x * .5, 9) > .6 ? 1 : 0), f = 1 + nz(x * .24 + 20, 4) * 3.4;
    for (let y = 0; y < a; y++) px(x, h - y, 2);
    for (let y = 0; y < f; y++) px(x, h - y + 1, 3);
  }
  for (let x = 14; x < W; x += 31) { const h = HZ(x); line(x, h - 11, x, h, 3); line(x - 2, h - 9, x + 2, h - 9, 3); }
  for (let x = 1; x < W; x += 2) { const u = ((x - 14) % 31 + 31) % 31 / 31; px(x, HZ(x) - 9 + Math.sin(u * Math.PI) * 2.4, 2); }
  for (let x = 0; x < W; x++) for (let y = Math.round(HZ(x)) + 1; y < H; y++) { const d = (y - 34) / 86; px(x, y, d < .06 ? 10 : d < .18 ? 9 : d < .42 ? 7 : 6); }
  const g = b / 2.6, amp = Math.exp(-b * .35), bp = pose(z), by = mix(54, 16, bp.up);
  const bx = W * .56 + W * .2 * Math.sin(T * .23) + 6 * Math.sin(T * .61), sy = clamp(74 + bp.up * 6, 60, 96);
  const flags = [];
  if (W < 140) flags.push([W * .73, 56, .62], [W * .9, 45, .34]);       /* (none under the title) */
  else flags.push([W * .49, 57, .66], [W * .66, 50, .5], [W * .78, 45, .34], [W * .93, 54, .6]);
  flags.sort((p, q) => q[1] - p[1]);
  let fi = flags.length - 1;
  for (const [x, y, s, d, r] of TUFT) {
    while (fi >= 0 && flags[fi][1] < y) { flag(...flags[fi], T, c2, fi); fi--; }
    const Z = 1 / (d + .09), u = x / W * .55 + (1 - d) * .45;
    const w = .62 * Math.sin(Z * 1.5 + x * .045 - T * 1.5) + .42 * Math.sin(x * .1 - y * .06 + T * .85) + 1.9 * amp * Math.exp(-(((u - g) / .17) ** 2));
    const n = d > .45 && notes.find((o) => Math.abs(noteX(o.m) - x) < 7), e = n ? Math.exp(-n.age * 2) * 2.2 : 0;
    const h = s * (1 - .05 * Math.abs(w)), ln = (w * .55 + .55) * h * .36 + e * Math.sin(n ? n.age * 9 : 0) * h * .12;
    let c = (d < .12 ? 9.4 : 9.1 - d * 1.1) + w * 1.2 + (r - .5) * 2.4 + e * .7;
    if (((x - bx - 8) / 15) ** 2 + ((y - sy) / 3.4) ** 2 < 1) c -= 2.2;
    if (h < 2.2) { px(x, y, clamp(Math.round(c), 6, 11)); if (h > 1.6) px(x + Math.sign(ln), y - 1, clamp(Math.round(c + .8), 6, 11)); continue; }
    const m = Math.round(h);
    for (let i = 0; i < m; i++) {
      const v = i / m, q = clamp(Math.round(c - 3 + v * 3.4), 4, 11), xx = x + ln * v * v;
      px(xx, y - i, q);
      if (h > 8 && v < .55) px(xx + 1, y - i, clamp(q - 1, 4, 11));
    }
  }
  for (const o of notes) for (let i = 0; i < 4; i++) {       /* each note of the motif lifts a few seeds */
    const a = o.age - i * .09;
    if (a < 0 || a >= 3.2 - i * .2) continue;
    const x = noteX(o.m) + a * (5 + i * 2.6) + Math.sin(a * 3 + i * 2) * 2, y = 98 - i * 4 - a * (15 - i * 1.6);
    px(x, y, a < .5 ? 13 : i & 1 ? 11 : 13);
    if (a < .7) { px(x + 1, y, 13); px(x, y - 1, 13); px(x - 1, y, 11); }
  }
  cdp(W - 26, 107, z);
  bird(bx, by + (k < .18 ? 1 : 0), mix(1.25, .95, bp.up), bp.flap, .55 * Math.cos(T * .23), 13, 14, 12);
}

/* ---- the tower ---- */
const TWX = () => Math.round(W * .7) - 60;
function tower(z) {
  const { T, S, t } = z, OX = TWX(), notes = S.motif(t, 3.4), puls = Math.exp(-S.age(E.BASS, t) * .55), k = S.age(E.KICK, t), bp = pose(z), ld = S.lead(t);
  const tx = (y) => OX + 37 + (113 - y) * .31, tw = (y) => mix(2.4, 7.2, clamp((y - 6) / 106, 0, 1)), sx = OX + 84, glow = .3 + .16 * puls;
  for (let y = 0; y < H - 8; y++) for (let x = 0; x < W; x++) {
    const n = nz(x * .030 + T * .035 + y * .012, y * .055 + T * .006) * .6 + nz(x * .075 + T * .06, y * .13 + 7) * .28 + nz(x * .2 + T * .08, y * .26) * .12;
    const v = (n - .5) * 1.75 + glow * 1.5 * Math.max(0, 1 - Math.hypot(x - sx, (y - 45) * 1.15) / 76) + .27 + y / H * .26;
    scn[y * W + x] = clamp(Math.floor(2 + v * 5.4 + dith(x, y) * .95), 2, 8);
  }
  contrail(z, 16, 8, 7, 8, .1);
  for (const [i, x, y] of [[0, 99, 30], [1, 108, 58], [2, 18, 24], [3, -46, 40], [4, -92, 22]]) {
    const up = ld >= 0 ? Math.min(1, ld * .6) * 5 : 0, q = OX + x + Math.sin(T * .8 + i * 2) * 3, w = y + Math.cos(T * 1.1 + i) * 2 - up;
    for (let u = 0; u < 7; u++) for (let v = 0; v < 3.4 - Math.abs(u - 3) * .8; v++) px(q + u - 3, w + v + (u * .45 | 0), 15);
    for (let u = 0; u < 9; u++) px(q - 1 + Math.sin(u * .7 + T * 3) * 1.2, w + 5 + u, u & 1 ? 15 : 3);
  }
  const wire = (x0, y0, x1, y1, sag, id, c) => {
    let a = 0;
    for (const o of notes) if (o.i % 3 === id) a += Math.exp(-o.age * 1.5) * Math.sin(o.age * 21) * 2.3;
    for (let x = x0; x <= x1; x++) { const u = (x - x0) / (x1 - x0); px(OX + x, mix(y0, y1, u) + Math.sin(u * Math.PI) * (sag + a), c); }
  };
  const fly = () => { const a = T * .31; bird(OX + 20 + 90 * Math.cos(a), mix(76, 34, bp.up) + Math.sin(a) * 7 + (k < .18 ? 1 : 0), 1 - Math.sin(a) * .16, bp.flap, -.5 * Math.sin(a), 0, 1, 0); };
  if (Math.sin(T * .31) > 0) fly();
  for (let i = 0; i * 100 < OX + 120; i++) {              /* the poles, one after the other to the left */
    const x = 15 - i * 100, y = i * 4;
    wire(x - 98, 79 + y, x, 75 + y, 6, 0, 1); wire(x - 98, 82 + y, x, 78 + y, 5, 1, 1); wire(x - 98, 85 + y, x, 81 + y, 5, 2, 1);
    line(OX + x + 3, 73 + y, OX + x - 7, 112, 1); line(OX + x + 4, 73 + y, OX + x - 6, 112, 1);
    line(OX + x - 2, 75 + y, OX + x + 7, 77 + y, 1); line(OX + x - 3, 79 + y, OX + x + 6, 81 + y, 1);
  }
  wire(17, 75, 121, 104, 7, 0, 2); wire(17, 78, 121, 109, 6, 1, 2); wire(17, 81, 121, 113, 5, 2, 2);
  for (let y = 8; y < 118; y++) {
    const c = tx(y), w = tw(y);
    for (let i = -Math.round(w); i <= Math.round(w); i++) { const q = i / w + (dith((c + i) | 0, y) - .5) * .35; px(c + i, y, q < -.62 ? 10 : q < -.05 ? 9 : q < .5 ? 10 : 11); }
  }
  for (const y of [21, 52, 84]) { const c = tx(y), w = tw(y) + 1.4; for (let i = -Math.round(w); i <= Math.round(w); i++) { px(c + i, y + i * .14, 11); px(c + i, y + 1 + i * .14, i < 0 ? 9 : 0); } }
  for (let y = 14; y < 104; y++) {
    const c = tx(y) - tw(y);
    px(c - 1.4, y, 2); px(c - 6.6 - (y > 60 ? 1 : 0), y, 3);
    if (y % 5 === 0) for (let i = 0; i <= 6; i++) px(c - 7 + i, y + Math.round(Math.sin(i / 6 * Math.PI) * 1.6), i < 2 ? 2 : 3);
  }
  {
    const c = tx(12);
    box(c - 7, 12, 13, 1, 0); box(c - 6, 13, 11, 2, 1);
    for (let i = -7; i < 7; i += 3) line(c + i, 8, c + i, 12, 1);
    line(c - 7, 8, c + 6, 8, 1); line(c + 1, 0, c - 1, 12, 0); line(c + 2, 0, c, 12, 10);
    for (const [a, b] of [[-5, 1], [4, 0], [-2, 3]]) { box(c + a, b, 3, 6, 9); box(c + a + 2, b, 1, 6, 11); }
  }
  const ax = tx(2) + 1;
  for (const o of notes) for (let r2 = 0; r2 < 2; r2++) {    /* each note leaves the aerial as waves */
    const r = (o.age - r2 * .16) * 24;
    if (r < 5 || r > 72) continue;
    for (let a = 0; a < TAU; a += 1.1 / r) { const x = ax + Math.cos(a) * r, y = 3 + Math.sin(a) * r; if (dith(x | 0, y | 0) < (1 - r / 72) * .8) px(x, y, r2 ? 7 : 8); }
  }
  if ((t / S.beat) % 2 < .55) { box(ax - 1, 0, 3, 3, 15); px(ax - 2, 1, 15); px(ax + 2, 1, 15); }
  if (Math.sin(T * .31) <= 0) fly();
  for (let x = 0; x < W; x++) {
    const X = x - OX, h = 7 + nz(x * .13, 30) * 11 + nz(x * .4, 40) * 4 - (X > 40 && X < 92 ? 5 : 0);
    for (let y = 0; y < h; y++) px(x, 112 - y, y > h - 2 && nz(x * .6, y) > .45 ? 1 : 0);
  }
  for (let y = 110; y < H; y++) for (let x = 0; x < W; x++) px(x, y, dith(x, y) > .6 ? 12 : 0);
  for (const [x, y, h, r] of GR) {
    const w = Math.sin(T * .8 + x * .07) * .5 + .5 + puls * .5 * Math.sin(T * 3 + x * .2), m = Math.round(h);
    for (let i = 0; i < m; i++) { const u = i / m; px(x + w * h * .35 * u * u, y - i, h > 11 ? (u > .7 ? 8 : 14) : u > .66 ? (r > .55 ? 14 : 13) : u > .3 ? 13 : 12); }
  }
  ["....00..", "...0....", ".333233.", "33883333", "38833333", "33333332", ".333332.", "..3.32.."].forEach((r, j) =>
    [...r].forEach((q, i) => { if (q !== ".") px(OX + 86 + i, 107 + j, q === "0" ? 0 : q === "8" ? 8 : q === "2" ? 13 : 14); }));
}
