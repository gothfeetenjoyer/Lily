#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""LILY's drawing data -> app/art_data.h: the soft noise, the grass, the eight palettes, the letters.

  tools/make_art.py DotGothic16-Regular.ttf      (SIL OFL 1.1, Fontworks: github.com/fontworks-fonts/DotGothic16)

The landscapes themselves are code (app/ui/scenes.c, app/ui/pages.c): they are drawn, not stored."""
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parent.parent / "app" / "art_data.h"
sd = 7


def rnd():
    """The dice of the mock-up the screens were drawn with (a page's: doubles), so the grass grows the same."""
    global sd
    sd = int(float(sd) * 1103515245.0 + 12345.0) & 0x7FFFFFFF
    return sd / 0x7FFFFFFF


def arr(name, typ, vals, per=16):
    s = f"static const {typ} {name}[{len(vals)}] = {{\n"
    for i in range(0, len(vals), per):
        s += "    " + ", ".join(vals[i:i + per]) + ",\n"
    return s + "};\n"


PAL = ["""f6f5f1 dbe4e6 b3c8c6 64877a 1b2d0a 28440b 3a5912 507a18 668f20 82aa2b a2c63e cfe274 1f2726 ffffff 9db2ba 4a6db0
fbeee6 f3d3cc d8b3bd 7d7690 1a2a24 26402f 37583a 4d7446 699153 8bae62 b1c979 e3dda0 2a2336 ffffff b9a2b8 c65b78
c9d2d2 a9b8bb 8499a0 4f6a70 12211c 1c3329 2a4a38 3b6247 507b55 6b9465 8aae7c b4cba0 16201f eef5f3 7f959c 3f6c94
fdf3da f4dba6 dcb97c 8d7b55 33220a 4f360f 6f4e14 94701c b78f2a d3ae3c e8c95b f8e694 2b2013 ffffff bfa786 b4472b
0a1024 142040 213661 35537f 4a72ab 5f93cc 86bdea b7d9f3 e6f4fc b3c9cf 7595a3 3e5b6e 0f2a2c 265048 6aa67c e2443d
0d1a16 1b352d 2c5348 3f7266 589086 79aca3 9ac5bd c3e1da f0faf8 bccac6 7f9791 45605a 12302a 2c5a48 62a07c e2603d
04060f 080d20 0e1734 172550 22386f 2f4e8d 4269a8 6d90c4 bcd3ee 6b7c96 46566f 26324a 071a1c 123634 2f6a58 ff3b45
3a4152 566178 7f8ca2 a4b1c2 c0cbd6 d6dee6 e8edf1 f6f4ee ffffff a2abb5 7f8993 565f6b 33483b 5b7862 8cab86 e0534a"""]
PAL = [[tuple(int(h[i:i + 2], 16) for i in (0, 2, 4)) for h in line.split()] for line in PAL[0].split("\n")]
for k in (0, 4):                          # TENIR: the green and the blue, frozen
    ice = (150, 190, 235) if k else (205, 226, 232)
    q = []
    for c in PAL[k]:
        y = c[0] * .3 + c[1] * .59 + c[2] * .11
        q.append(tuple(max(0, min(255, round((y * .62 + v * .12) * (.8 if k else .72) + ice[i] * (.22 if k else .3))))
                       for i, v in enumerate(c)))
    PAL.append(q)


def rgb565(c):
    v = (c[0] >> 3) << 11 | (c[1] >> 2) << 5 | c[2] >> 3
    return f"0x{(v >> 8 | (v & 255) << 8):04X}"            # as the screen takes it: high byte first


nz = [rnd() for _ in range(4096)]
sd = 11
tuft = []
y = 36.0
while y < 128:
    d = (y - 34) / 86
    s = 1.2 + d * d * 17 + d * 3
    n = round(150 / (1.3 + s * .62) + 1e-9)
    for i in range(n):
        x = (i + rnd()) * (124 / n) - 2
        yy = y + rnd() * 2.4 * (d + .2)
        z = s * (.6 + .7 * rnd())
        tuft.append((x, yy, z, d, rnd()))
    y += 1 if y < 44 else 1.6 if y < 60 else 2.6 if y < 84 else 4.2
sd = 5
gr = []
for i in range(150):
    x, y0, h = rnd() * 124 - 2, 109 + rnd() * 13, 3 + rnd() * 9
    h += 12 if rnd() > .93 else 0
    gr.append((x, y0, h, rnd()))
sd = 23
bl = []
for i in range(90):
    bl.append((i * 1.36 + rnd() * 2 - 1, rnd(), rnd(), rnd()))

F35 = dict(A="25755", B="65656", C="34443", D="65556", E="74647", F="74644", G="34553", H="55755", I="72227", J="11152",
           K="55655", L="44447", M="57755", N="65555", O="25552", P="65644", Q="25563", R="65655", S="34216", T="72222",
           U="55557", V="55552", W="55775", X="55255", Y="55222", Z="71247", m="00775")
F35.update({"0": "25552", "1": "26227", "2": "61247", "3": "61216", "4": "55711", "5": "74616", "6": "34652", "7": "71222",
            "8": "25252", "9": "25316", ".": "00002", ",": "00024", "-": "00700", " ": "00000", "/": "11244", "+": "02720",
            "#": "57575", "%": "51245", "'": "22000", "<": "12421", ">": "42124", "?": "61202", "!": "22202", ":": "02020"})
small = [0] * 128
for c, g in F35.items():
    v = 0
    for r in g:
        v = v << 3 | int(r)
    small[ord(c)] = v

font = ImageFont.truetype(sys.argv[1], 16)
CH = sorted(set("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789éèêàâîôûùç.,:;!?'-+/#()>_ リイエーテル"))
glyph = []
for c in CH:
    im = Image.new("1", (16, 20), 0)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"
    d.text((0, 0), c, 1, font=font)
    rows = [sum((1 << (15 - x)) for x in range(16) if im.getpixel((x, y))) for y in range(20)]
    glyph.append(f"{{0x{ord(c):04X}, {round(font.getlength(c))}, {{{', '.join(f'0x{r:04X}' for r in rows)}}}}}")

IC = dict(OUVRIR="....#.... ...###... ..#.#.#.. ....#.... #...#...# .#..#..#. ..#####..",
          FERMER="..#####.. .#..#..#. #...#...# ....#.... ..#.#.#.. ...###... ....#....",
          GELER="#...#...# .#..#..#. ..#.#.#.. ######### ..#.#.#.. .#..#..#. #...#...#",
          OCTAVE="......##. ......#.# ....###.. .##.###.. .#.#..... ###...... ###......",
          SOUFFLE=".....##.. .......#. #######.. ......... ######... ......#.. ....##...",
          INFINI="......... .##...##. #..#.#..# #...#...# #..#.#..# .##...##. .........",
          RALENTI="..#####.. .#.....#. #..###..# #..#.#..# #..###..# .#.....#. ..#####..",
          SEUL="##.....## .###.###. ..#####.. ...###... ....#.... ....#.... .........",
          SILENCE="...#...#. ..##..#.. ####.#... #####.... ###.#.... .#.##.... #...#....",
          ACCORD="....#.... ...###... ..#####.. ...###... ....#.... .....#... ....#....",
          OUBLI="....#.... .###.##.. ####...#. ###...##. ####..##. .#####... ..###....")
LI = ["...#... ..###.. .#####. .#####. ..###..", "..##... .####.. ..##.#. ...##.. ...#...",
      "......# ....### ..####. ###.... .......", "#.....# ##.#.## .#####. ...#... .......", ".#####. ##...## #..#..# ##...## .#####."]


def bits(rows, w):
    return [f"0x{sum(1 << (w - 1 - i) for i, q in enumerate(r) if q == '#'):03X}" for r in rows.split()]


out = ["/* SPDX-License-Identifier: MPL-2.0 */\n/* Written by tools/make_art.py: do not edit. The big letters are DotGothic16's\n"
       " * (Copyright 2020 The DotGothic16 Project Authors, SIL OFL 1.1). */\n"]
out.append(arr("NZ", "uint8_t", [str(min(255, int(v * 256))) for v in nz], 32))
out.append("typedef struct { int16_t x, y; uint16_t z; uint8_t d, r; } tuft_t;   /* x, y, z: 1/64 */\n")
out.append(f"#define NTUFT {len(tuft)}\n")
out.append(arr("TUFT", "tuft_t", [f"{{{round(a * 64)},{round(b * 64)},{round(z * 64)},{round(d * 230)},{int(r * 255)}}}"
                                  for a, b, z, d, r in tuft], 8))   # d: 1/230
out.append(arr("GR", "tuft_t", [f"{{{round(a * 64)},{round(b * 64)},{round(z * 64)},0,{int(r * 255)}}}" for a, b, z, r in gr], 8))
out.append(arr("BL", "tuft_t", [f"{{{round(a * 64)},{int(b * 255)},{int(z * 255)},0,{int(r * 255)}}}" for a, b, z, r in bl], 8))
out.append("static const uint16_t PAL[10][16] = {\n" + "".join("    {" + ", ".join(rgb565(c) for c in p) + "},\n" for p in PAL) + "};\n")
out.append(arr("F35", "uint16_t", [f"0x{v:04X}" for v in small]))
out.append("typedef struct { uint16_t c, w, r[20]; } glyph_t;\n#define NGL " + str(len(glyph)) + "\n")
out.append(arr("GL", "glyph_t", glyph, 1))
out.append("static const uint16_t ICON[11][7] = {\n" + "".join("    {" + ", ".join(bits(v, 9)) + "},\n" for v in IC.values()) + "};\n")
out.append("static const uint8_t LICON[5][5] = {\n" + "".join("    {" + ", ".join(bits(v, 7)) + "},\n" for v in LI) + "};\n")
OUT.write_text("".join(out), encoding="utf-8")
print(OUT, OUT.stat().st_size, "tufts", len(tuft))
