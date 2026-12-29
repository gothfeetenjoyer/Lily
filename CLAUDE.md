# Lily: notes for Claude sessions

A firmware of its own for the M-VAVE FM-1 (JieLi AC791N): slow generative ambient, breathy flutes and a drone, after Lily
Chou-Chou's "Arabesque"; the screens are pixel-art landscapes that move with the notes. On fm1-base (`base/`, pinned at
317cb86). The person writes French: every text on the screen, the page and the manual is in French, lower case where the
"forum" speaks. Their photos were references only: never put them in this public repository.

## Layout

- `app/dsp/lily.c`, `lily.h`, `gen.h`, `lmath.h`: the engine and the generator, platform-free (plain `cc`, no `plat_*`,
  no libc beyond `<stdint.h>`), at -O2. `li_render` runs in the audio interrupt; the main loop talks to it by `li_cmd`
  (`LC_*`), `li_fx` (`X_*`), `li_mute`, `li_fade` and the landscape's settings (`P_*`). `li.log`, `li.last`, `li.cnt`:
  the events (`E_*`) the drawings move to. `LI_DEFAULT`: the eight landscapes. Rizière and Pylône open with a written
  piece (`LEAD_V`, `LEAD_B`), approved by the person: leave it as it is.
- The seeds (the person asked for a true generator): `li_seed`, 1..65535, everything in `gen_reset` grows from it; the
  same seed on the same settings is the same music. 0 is the old way (the written piece, the site's extracts, the first
  tests): its output must not change. `app.c`'s `seed_new()` draws from the noise of the keys at rest (`sn_key`), since
  the FM-1 has no clock when off: at each start (after 400 ms), landscape and PLAY held (`sow()` in `input.c`: the
  settings too). `pat.used`: 1 kept, 2 the written piece (HOME held).
- `app/ui/paint.c` (at -O2: `draw.c`, `scenes.c`, `pages.c`): a scene of 120x120 in 16 colours, doubled, DotGothic16
  letters over it, sent by bands of 24 rows, only those that changed. `PG[]` is the table of the pages and knobs.
- `app/ui/input.c`: buttons, knobs, keys, lights, the change of landscape, what is kept.
  `sounding()`: the keys light with what LILY plays by itself (the person asked for it, after Nachtfahrt); the effect held
  is named top left on every page (`effects()` in `pages.c`). `app/app.c`: settings, MIDI.
- `app/art_data.h` from `tools/make_art.py DotGothic16-Regular.ttf`.
- `app/site/`: the installer page. `tools/make_installer.py PKG OUTDIR VERSION` puts fm1-base's installer script in it
  (`base/web/installer.html`, unchanged, `fr.js` added; the ids are its). `paysage.js` is the scenes in JavaScript, as
  wide as the window. `extraits.js` and the two mp3 come from the engine (`tools/make_extracts.sh`: again after any
  change to the sound of Rizière or Pylône); the pictures from the simulator (`tools/make_shots.py`).
- `MANUEL.md`: the manual. A control changed is changed there and on the page.

## Hard rules

- No double precision (`f` on every literal, no `math.h` in dsp), no 64-bit division, no allocation, no flash write while
  it plays (`keep()` fades first and waits without blocking). A block is 5.8 ms: keep the render's cost near 420k x86
  instructions (callgrind).
- Identity `FM-1_5459`, `SET_MAGIC` "LIL1", settings at 0xB2000 (`app/app.h`): never the offsets of ALL NIGHTER (0xB4000)
  or of TAWA's objects (0xB6000 on). TAWA's voices, added later, go from 0x97000 up to 0xB3FFF: a bank nearly full reaches
  Lily's settings, and each then spoils the other (seen in the code, not fixed).
  `NP`'s order is what is saved: add at the end, or change the magic.
- fm1-base is MPL-2.0. Nachtfahrt (GPL-3.0) was an example of how to work: no code from it.

## Checks

`./build.sh test`; `./build.sh --host && sh tests/scenarios.sh`; `node tests/site/installer.mjs` (the page in Chromium,
installing on a fake FM-1 through the real update loader); the same under ASan/UBSan with `tools/soak.py` (CI; with
`-fno-sanitize=shift`: fm1-base's key simulator shifts negatives). The device build needs JieLi's toolchain, which CI
fetches (`.github/workflows/lily.yml`); `main` deploys the page (Pages, source "GitHub Actions").
