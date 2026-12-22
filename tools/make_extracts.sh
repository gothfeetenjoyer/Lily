#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# The two extracts the installer page plays, as the FM-1 plays them, and their notes (the page's landscape moves to them):
# app/site/riziere.mp3, pylone.mp3, extraits.js. Needs ffmpeg.
set -e
cd "$(dirname "$0")/.."
OUT=app/build/engine
mkdir -p "$OUT"
cc -std=c99 -O2 -Iapp/dsp tests/engine/render.c app/dsp/lily.c -lm -o "$OUT/render"
one() {
    "$OUT/render" "$1" 76 "$OUT/$2.wav" "$OUT/$2.json"
    ffmpeg -v error -y -i "$OUT/$2.wav" -af "volume=4dB,alimiter=limit=0.95:level=false,afade=t=in:d=0.6,afade=t=out:st=69:d=7" -codec:a libmp3lame -b:a 112k -map_metadata -1 "app/site/$2.mp3"
}
one 0 riziere &
one 4 pylone &
wait
{ printf '/* tools/make_extracts.sh: the notes of the two extracts, [ms, what (dsp/lily.h E_*), MIDI note] */\nconst EXTRAITS = {v: '
  tr -d '\n' < "$OUT/riziere.json"; printf ',\nb: '; tr -d '\n' < "$OUT/pylone.json"; printf '};\n'; } > app/site/extraits.js
ls -la app/site
