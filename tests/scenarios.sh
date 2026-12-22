#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Every scenario on the host simulator, several at once (the simulator's exit: 0 passed, 1 a check failed, anything else
# a crash or a sanitizer's stop).
#   sh tests/scenarios.sh [app/build/host/lily_host [OUTDIR]]
cd "$(dirname "$0")/.."
HOST="${1:-app/build/host/lily_host}"
OUT="${2:-app/build/scenarios}"
mkdir -p "$OUT"
ls tests/scenarios/*.txt | xargs -P 4 -I F sh -c 'n=$(basename F .txt); mkdir -p "$2/$n"
    "$1" F "$2/$n" > "$2/$n.log" 2>&1; echo $? > "$2/$n.rc"' _ "$HOST" "$OUT"
bad=""
for f in tests/scenarios/*.txt; do
    n="$(basename "$f" .txt)"
    if [ "$(cat "$OUT/$n.rc")" != 0 ] || grep -q "ERROR: AddressSanitizer\|runtime error:" "$OUT/$n.log"; then
        bad="$bad $n"
        echo "== $n (exit $(cat "$OUT/$n.rc"))"
        grep -E "FAIL|expect|Sanitizer|runtime error|#[0-6] " "$OUT/$n.log" | head -20
    fi
done
[ -z "$bad" ] && echo "scenarios: all well" || { echo "FAILED:$bad"; exit 1; }
