/* SPDX-License-Identifier: MPL-2.0 */
/* The page around the installer: its words, the landscape that moves with the extract, the grass that grows as it writes. */
const WORDS = {
  fr: {
    say: "une flûte lente qui se joue toute seule. le vent fait le reste.",
    listen: "écouter", pause: "pause", which: "Quel paysage", rice: "rizière", tower: "pylône",
    insth: "Pour l'installer",
    step1: "Allume la FM-1 et branche-la à l'ordinateur en USB.",
    step2: "Appuie sur Installer, puis accepte l'accès au MIDI.",
    step3: "Laisse-la branchée jusqu'à « c'est installé. écoute. »",
    where: "Il faut Chrome ou Edge sur un ordinateur, et un câble USB qui transmet les données. Le firmware d'origine se remet quand tu veux, plus bas.",
    handsh: "Premiers gestes",
    hands0: "Allumée, elle joue sans toi, et compose à mesure : chaque allumage et chaque paysage partent d'une graine tirée au hasard. Tu peux juste écouter, ou poser les mains dessus.",
    hand1: "Tourne pour changer de paysage. Le son s'en va, puis revient ailleurs.",
    hand2h: "Touches blanches", hand2: "Tu joues la flûte par-dessus. Aucune fausse note possible, et les touches s'allument avec ce qu'elle joue.",
    hand3h: "Touches noires", hand3: "Onze effets, tant que tu appuies : geler, octave, souffle… Leur nom s'écrit en haut de l'écran.",
    hand4: "La batterie. Tourne ALGORITHM jusqu'à « sans batterie » pour la faire taire.",
    hand5: "Tenir. Tout se suspend et l'écho tourne sur lui-même. Appuie encore pour repartir.",
    hand7h: "PLAY, appuyé longtemps", hand7: "Tire une autre graine : d'autres notes, une autre gamme, d'autres flûtes. Son numéro s'affiche.",
    hand8h: "HOME, deux secondes", hand8: "Le paysage redevient comme au premier jour. Rizière et Pylône rejouent alors le morceau que tu entends ici.",
    hand6h: "GLO, appuyé longtemps", hand6: "Garde ce que tu entends. Elle le retrouvera au prochain allumage.",
    landsh: "Huit paysages", lands0: "Quatre dans l'herbe, quatre sous le pylône, plus bleus et plus tristes. Chacun a sa gamme, sa lenteur et ses flûtes.",
    manuel: "Lire le manuel", file: "le fichier du firmware",
    indep: "Firmware indépendant, inspiré par Lily Chou-Chou, sans lien avec les auteurs du film et de la musique, ni avec M-VAVE. M-VAVE et FM-1 sont des marques de leurs propriétaires.",
    built: "Construit sur", logt: "détails",
  },
  en: {
    say: "a slow flute that plays by itself. the wind does the rest.",
    listen: "listen", pause: "pause", which: "Which landscape", rice: "rice field", tower: "tower",
    insth: "To install it",
    step1: "Switch the FM-1 on and connect it to the computer by USB.",
    step2: "Press Install, then allow MIDI.",
    step3: "Leave it connected until “it's installed. listen.”",
    where: "It takes Chrome or Edge on a computer, and a USB cable that carries data. The stock firmware can be put back whenever you like, below.",
    handsh: "First moves",
    hands0: "Once on, it plays without you and composes as it goes: each start and each landscape grow from a seed drawn at random. Just listen, or put your hands on it.",
    hand1: "Turn it to change landscape. The sound leaves, then comes back somewhere else.",
    hand2h: "White keys", hand2: "You play the flute on top. No wrong notes, and the keys light with what it plays.",
    hand3h: "Black keys", hand3: "Eleven effects, as long as you press: freeze, octave, breath… Their name shows at the top of the screen.",
    hand4: "The drums. Turn ALGORITHM to “sans batterie” to silence them.",
    hand5: "Hold. Everything hangs and the echo turns on itself. Press again to go on.",
    hand7h: "PLAY, held down", hand7: "Draws another seed: other notes, another scale, other flutes. Its number shows.",
    hand8h: "HOME, two seconds", hand8: "The landscape as it first came. Rizière and Pylône then play the piece you hear on this page.",
    hand6h: "GLO, held down", hand6: "Keeps what you hear. It comes back the next time you switch on.",
    landsh: "Eight landscapes", lands0: "Four in the grass, four under the tower, bluer and sadder. Each has its scale, its slowness and its flutes.",
    manuel: "Read the manual (in French)", file: "the firmware's file",
    indep: "An independent firmware, inspired by Lily Chou-Chou, not connected with the authors of the film or the music, nor with M-VAVE. M-VAVE and FM-1 are trademarks of their owners.",
    built: "Built on", logt: "details",
    install: "Install Lily", other: "Français", write: "the grass is growing", done: "it's installed. listen.",
    license: "MPL-2.0, no warranty. The code:",
    confirmbak: "Installing replaces the firmware that is there. What it had saved may be lost.",
    bakok: "I have what I need, or nothing to keep.",
  },
};

(() => {
  const $ = (id) => document.getElementById(id), root = document.documentElement;
  const cv = $("land"), g = cv.getContext("2d"), hero = cv.parentElement, still = matchMedia("(prefers-reduced-motion: reduce)");
  const N = { v: new Notes(EXTRAITS.v), b: new Notes(EXTRAITS.b) };
  const snd = { v: new Audio(), b: new Audio() };
  let w = "v", img = null, buf = null, seen = true, last = 0;
  for (const k in snd) { snd[k].preload = "none"; snd[k].src = k === "v" ? "riziere.mp3" : "pylone.mp3"; snd[k].loop = true; }

  function size() {
    const vw = hero.clientWidth, s = Math.max(3, Math.min(Math.round(Math.min(innerHeight * .78, 860) / H), Math.floor(vw / 78)));
    const nw = Math.ceil(vw / s);
    cv.style.height = `${nw === vw / s ? H * s : H * vw / nw}px`;
    if (nw === W && img) return;
    W = nw; scn = new Uint8Array(W * H);
    cv.width = W; cv.height = H;
    img = g.createImageData(W, H); buf = new Uint32Array(img.data.buffer);
    grow();
    draw();
  }
  function draw() {
    const a = snd[w], n = N[w], T = performance.now() / 1000, on = !a.paused;
    const z = { T: still.matches && !on ? 21 : T, t: on ? a.currentTime : still.matches ? 21 : T % n.len, S: n };
    (w === "v" ? rice : tower)(z);
    const p = RGBA[w], deep = w === "v" ? 4 : 0;           /* the last rows go down into the page's own colour */
    for (let y = H - 9; y < H; y++) for (let x = 0; x < W; x++) if (dith(x, y) < (y - H + 10) / 9) scn[y * W + x] = deep;
    for (let i = 0; i < buf.length; i++) buf[i] = p[scn[i]];
    g.putImageData(img, 0, 0);
  }
  function tick(now) {
    if (seen && !document.hidden && now - last > 48 && (!still.matches || !snd[w].paused)) { last = now; draw(); }
    requestAnimationFrame(tick);
  }
  const word = (k) => (WORDS[root.lang] || WORDS.fr)[k];
  function says() { const b = $("play"); b.dataset.t = snd[w].paused ? "listen" : "pause"; b.textContent = word(b.dataset.t); }
  function land(k) {
    if (k === w) return;
    const on = !snd[w].paused;
    snd[w].pause();
    w = root.dataset.w = k;
    document.querySelectorAll("[data-land]").forEach((b) => b.setAttribute("aria-pressed", b.dataset.land === k));
    document.querySelector("meta[name=theme-color]").content = k === "v" ? "#1b2d0a" : "#0a1024";
    if (on) snd[w].play().catch(() => {});
    draw(); grass();
  }
  document.querySelectorAll("[data-land]").forEach((b) => b.addEventListener("click", () => land(b.dataset.land)));
  $("play").addEventListener("click", () => { const a = snd[w]; if (a.paused) a.play().catch(() => {}); else a.pause(); });
  for (const k in snd) for (const e of ["play", "pause"]) snd[k].addEventListener(e, says);

  /* the bar: grass that grows from the left as the FM-1 is written */
  const gc = $("grass"), gg = gc.getContext("2d");
  sd = 3;
  const BL = Array.from({ length: 260 }, (_, i) => [i / 260 * 120, 7 + rnd() * 15, rnd(), rnd() * 2.6 - .8]);
  function grass() {
    const v = $("bar").value / 100, c = COL[w].split(" ").map((h) => "#" + h), tone = w === "v" ? [5, 7, 9, 10] : [13, 14, 4, 6];
    gg.clearRect(0, 0, 120, 24);
    gg.fillStyle = c[tone[0]];
    gg.fillRect(0, 23, 120, 1);
    for (const [x, h, r, l] of BL) {
      const k = clamp((v * 1.12 - x / 120) * 9, 0, 1) * h || (r > .8 ? 1 : 0);
      for (let i = 0; i < k; i++) { gg.fillStyle = c[tone[Math.min(3, Math.floor(i / h * 3 + r * 1.2))]]; gg.fillRect(Math.round(x + l * (i / h) ** 2 * 2), 22 - i, 1, 1); }
    }
  }
  new MutationObserver(grass).observe($("bar"), { attributes: true });

  new IntersectionObserver((e) => { seen = e[0].isIntersecting; }).observe(hero);
  new MutationObserver(says).observe(root, { attributes: true, attributeFilter: ["lang"] });
  addEventListener("resize", size);
  size(); grass();
  requestAnimationFrame(tick);
})();
