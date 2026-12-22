#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Lily's site: its installer page (app/site/index.html) with the package, fm1-base's installer, the fonts and the
pictures of the screen inside; the two extracts, the package and a picture beside it.

  tools/make_installer.py app/build/lily.fwsc OUTDIR [VERSION]

The installer's own script is fm1-base's (base/web/installer.html), taken as it is, French added.
"""
import base64
import json
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "base" / "tools"))
from make_site import BLK, BLOCKS, KEEP, product_of, read_conf, strip_module  # noqa: E402


def once(text, old, new):
    if text.count(old) != 1:
        raise SystemExit(f"make_installer: {old!r} must be there once, not {text.count(old)} times")
    return text.replace(old, new)


def data(path, kind):
    return f"data:{kind};base64," + base64.b64encode(path.read_bytes()).decode()


pkg, out = Path(sys.argv[1]), Path(sys.argv[2])
version = sys.argv[3] if len(sys.argv) > 3 else "dev"
raw = pkg.read_bytes()
if b"FELUCCA-LOADER-1" not in b"".join(raw[i * BLK:i * BLK + KEEP] for i in range(BLOCKS)) + raw[BLOCKS * BLK:]:
    raise SystemExit(f"{pkg}: no update loader in it")
conf = read_conf(ROOT / "app" / "fm1.toml")
site, web, fonts = ROOT / "app" / "site", ROOT / "base" / "web", ROOT / "tools" / "fonts"


def read(name):
    return (site / name).read_text(encoding="utf-8")


# fm1-base's script: the package's data in it, French beside its English (its Japanese left in, never chosen)
script = re.search(r'<script type="module">(.*)</script>', (web / "installer.html").read_text(encoding="utf-8"), re.S).group(1)
script = once(script, "  en: {\n", read("fr.js") + "  en: {\n")
script = once(script, 'let lang = "en";', 'for (const k in WORDS) Object.assign(TEXT[k], WORDS[k]);\nlet lang = "fr";')
script = script.replace('lang === "ja" ? "en" : "ja"', 'lang === "fr" ? "en" : "fr"')
lib = "\n".join(strip_module((web / f).read_text(encoding="utf-8")) for f in ("fm1ports.js", "fm1pkg.js", "fm1ota.js"))
meta = json.dumps({"version": version, "product": product_of(raw), "backup": False, "res": None, "boot": None,
                   "pkg": data(pkg, "application/octet-stream")})
for mark, val in (("/*LIB*/", lib), ("/*META*/", meta), ("/*APP*/", "null")):
    script = once(script, mark, val)

face = "".join(f'@font-face {{ font-family: "{name}"; font-weight: {weight}; font-display: block; '
               f'src: url({data(fonts / (file + ".woff2"), "font/woff2")}) format("woff2"); }}\n'
               for name, weight, file in (("Dot", 400, "DotGothic16"), ("Zen Kaku", 400, "ZenKaku-400"), ("Zen Kaku", 700, "ZenKaku-700")))
html = read("index.html")
for mark, val in (("/*CSS*/", face + read("page.css")), ("/*LAND*/", read("paysage.js")), ("/*NOTES*/", read("extraits.js")),
                  ("/*PAGE*/", read("page.js")), ("/*INSTALLER*/", script)):
    html = once(html, mark, val)
html = re.sub(r'src="(img/[a-z_]+\.png)"', lambda m: f'src="{data(site / m.group(1), "image/png")}"', html)
repo = conf["repo"]
for key, val in (("NAME", conf["title"]), ("REPO", repo), ("REPO_SHORT", repo.split("://")[-1]), ("LICENSE", conf["licence"]),
                 ("SITE", conf["site"]), ("RES", ""), ("RES_JA", ""), ("CREDITS", "")):
    html = html.replace("{{" + key + "}}", val)
if re.search(r"{{[A-Z_]+}}", html):
    raise SystemExit("make_installer: a placeholder left unfilled")
out.mkdir(parents=True, exist_ok=True)
(out / "index.html").write_text(html, encoding="utf-8")
shutil.copy(pkg, out / "lily.fwsc")
shutil.copy(ROOT / "docs" / "img" / "riziere.png", out / "riziere.png")
for f in ("riziere.mp3", "pylone.mp3"):
    shutil.copy(site / f, out / f)
print(f"site {out}: index.html {(out / 'index.html').stat().st_size} B, {product_of(raw)} {version}")
