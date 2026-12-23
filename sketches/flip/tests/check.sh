#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# make sketch-check S=flip: each scene here against its own sketch, sample by sample, while knobs and keys are turned; and the joins, both ways
# round, never silent, nothing clipped. Builds the three sketches' simulators first.   sketches/flip/tests/check.sh   (from the top)
set -euo pipefail
cd "$(dirname "$0")/../../.."
B=build/sketch
for s in $(cat sketches/flip/SCENES) flip; do make --no-print-directory sketch-host "S=$s" > /dev/null; done
mkdir -p $B/flip
cc -O2 -std=c99 -Wall -Wextra -Wshadow -Wdouble-promotion -Wfloat-conversion -Werror -fno-stack-protector -c sketches/flip/core.c -o $B/flip/core.o
if nm -u $B/flip/core.o | grep -q .; then echo "core links something (no libm, no libc on the FM-1):"; nm -u $B/flip/core.o; exit 1; else echo "core links nothing: ok"; fi
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
bad=0
hands='wait 9000\nturn K1 5\nwait 1000\ntap FX\nturn K2 -6\nwait 9000\ntapkey w3\nwait 5000\ntapkey b2\nwait 5000\nwavstop\n'
i=0
for s in $(cat sketches/flip/SCENES); do
    printf "wav own-$s.wav\n$hands" > "$T/own-$s.txt"
    printf "wav here-$s.wav\n$hands" > "$T/here-$s.txt"
    $B/$s/build/host/${s}_host "$T/own-$s.txt" "$T" > /dev/null &
    FLIP_START=$i $B/flip/build/host/flip_host "$T/here-$s.txt" "$T" > /dev/null &
    i=$((i + 1))
done
for way in + -; do
    { echo "wav join$way.wav"; echo "wait 12000"; for _ in 1 2 3; do echo "tap OCT$way"; echo "wait 22000"; done; echo wavstop; echo "expect joins 3"; echo "expect clips_all 0"; } > "$T/join$way.txt"
    { $B/flip/build/host/flip_host "$T/join$way.txt" "$T" > "$T/join$way.log" || touch "$T/failed"; } &
done
wait
for s in $(cat sketches/flip/SCENES); do
    r=$(python3 sketches/flip/tests/measure.py same "$T/own-$s.wav" "$T/here-$s.wav" "$(sed -n 's/^#define LEVEL \([0-9.]*\)f.*/\1/p' "sketches/flip/scene_${s}_app.c")") || { bad=1; r="$r: FAILED"; }
    echo "$s, here and by itself: $r"
done
# as loud as one another, by ear's measure (LUFS): no jump when one turns into the next
lo=0 hi=-99
for s in $(cat sketches/flip/SCENES); do
    l=$(ffmpeg -hide_banner -nostats -i "$T/here-$s.wav" -af ebur128 -f null - 2>&1 | awk '/^ +I:/ { print $2 }' | tail -1)
    echo "$s in here: $l LUFS (MASTER at the simulator's quarter)"
    lo=$(echo "$l $lo" | awk '{ print ($1 < $2 ? $1 : $2) }') hi=$(echo "$l $hi" | awk '{ print ($1 > $2 ? $1 : $2) }')
done
echo "$lo $hi" | awk '{ print "loudest over quietest: " $2 - $1 " dB, under 2.5"; exit ($2 - $1 > 2.5) }' || { echo FAILED; bad=1; }
for way in + -; do
    for t in 12 34 56; do
        r=$(python3 sketches/flip/tests/measure.py alive "$T/join$way.wav" $t $((t + 20))) || { bad=1; r="$r: FAILED"; }
        echo "join OCT$way, $r"
    done
done
[ -e "$T/failed" ] && { bad=1; grep -h FAIL "$T"/join*.log; }
exit $bad
