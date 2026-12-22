#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# LILY's engine tests: app/dsp/ built with the computer's own C compiler (no FM-1 toolchain, no fm1-base).
#   tests/engine/run.sh [OUTDIR]     also builds OUTDIR/render (tests/engine/render.c: a landscape into a WAV)
set -e
cd "$(dirname "$0")/../.."
OUT="${1:-app/build/engine}"
mkdir -p "$OUT"
CC="${CC:-cc}"
# the device build rejects double precision: an error here on any float that gets promoted
"$CC" -std=c99 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Wfloat-conversion -Iapp/dsp -c app/dsp/lily.c -o "$OUT/lily.o"
"$CC" -std=c99 -O2 -Wall -Wextra -Iapp/dsp tests/engine/test_engine.c "$OUT/lily.o" -lm -o "$OUT/test_engine"
"$CC" -std=c99 -O2 -Wall -Iapp/dsp tests/engine/render.c "$OUT/lily.o" -lm -o "$OUT/render"
for i in 0 1 2 3 4 5; do                      # its six parts at once
    "$OUT/test_engine" $i > "$OUT/part$i.log" 2>&1 &
    eval "p$i=\$!"
done
rc=0
for i in 0 1 2 3 4 5; do
    eval "wait \$p$i" || rc=1
    cat "$OUT/part$i.log"
done
exit $rc
