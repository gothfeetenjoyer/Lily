#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The pictures of the screen (app/site/img, docs/img) again from the simulator's: sh tests/scenarios.sh first."""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
for f in [*(ROOT / "app/site/img").glob("*.png"), *(ROOT / "docs/img").glob("*.png")]:
    im = next(p for p in (ROOT / "app/build/scenarios" / d / f.name for d in ("ecrans", "paysages", "garder", "retours", "graines")) if p.exists())
    im = Image.open(im).convert("RGB")
    n = len(im.getcolors(65536))
    (im.quantize(n, dither=Image.Dither.NONE) if n <= 256 else im).save(f)
    print(f.relative_to(ROOT), im.size, n, "colours", f.stat().st_size, "B")
