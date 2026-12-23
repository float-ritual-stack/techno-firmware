#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# What tools/sketch_render.c is to the other sketches: FLIP is three apps and their joins, so its render is the host simulator's, with a
# hand that only flips (make sketch-render, make preview-sketch; make copies this to build/sketch/flip/render).
#   render about | render render OUT.wav SECS [seed=.. aud=..: not used]
set -euo pipefail
B=$(cd "$(dirname "$0")" && pwd)
if [ "$1" = about ]; then
    sed -n 's/^#define SK_ABOUT "\(.*\)"$/\1/p' "$B/core.h"
    exit 0
fi
OUT=$(realpath -m "$2") SECS=${3%.*}
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
{
    echo "master 4096"
    echo "wav out.wav"
    at=0
    # a scene for 24 seconds, then the next: about sixteen of them are the join
    while [ $((at + 24)) -lt "$SECS" ]; do echo "wait 24000"; echo "tap OCT+"; at=$((at + 24)); done
    echo "wait $(((SECS - at) * 1000))"
    echo "wavstop"
    echo "expect clips_all 0"
} > "$T/s.txt"
"$B/build/host/flip_host" "$T/s.txt" "$T" > "$T/log" || { cat "$T/log"; exit 1; }
mkdir -p "$(dirname "$OUT")"
mv "$T/out.wav" "$OUT"
echo "FLIP: SINE WALL, WOE, GNOMON and round again, OCT+ every 24 seconds, a join eight bars long"
tail -1 "$T/log"
python3 "$B/tests/measure.py" level "$OUT"
