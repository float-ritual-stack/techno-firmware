#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# studies/publish.sh - the sound lab's page (make preview-studies runs it after rendering every study that changed).
# Writes site/sketch/studies/ only, and one line in site/sketch/index.html (a link here, after its heading, put back if a
# sketch's publish wrote that page again: tools/preview_sketch.sh rebuilds it from scratch every time).
#   site/sketch/studies/index.html          every study: what it is, the players, its measurements
#   site/sketch/studies/NAME/*.mp3          each WAV of out/studies/NAME/, 128k
#   site/sketch/studies/NAME/sustained.png  its spectrogram;  report.txt, measure.tsv  the numbers
# No file named about.txt here: the sketches' index reads any site/sketch/*/about.txt as a sketch.
# studies/publish.sh NAME ...
set -euo pipefail
cd "$(dirname "$0")/.."
D=site/sketch/studies
COMMIT=$(git rev-parse --short HEAD)
git diff --quiet HEAD -- studies parts && [ -z "$(git ls-files --others --exclude-standard studies parts)" ] || COMMIT="$COMMIT-dirty"
mkdir -p "$D"
for n in "$@"; do
    O=out/studies/$n
    [ -f "$O/section.html" ] || { echo "publish: no $O/section.html (make study S=$n)"; exit 1; }
    rm -rf "${D:?}/$n"
    mkdir -p "$D/$n"
    for w in "$O"/*.wav; do
        ffmpeg -v error -y -i "$w" -c:a libmp3lame -b:a 128k "$D/$n/$(basename "$w" .wav).mp3"
    done
    cp "$O/report.txt" "$O/measure.tsv" "$D/$n/"
    [ -f "$O/sustained.png" ] && cp "$O/sustained.png" "$D/$n/"
done
CSS='body{background:#0b0e12;color:#cfd6dd;font:16px/1.5 system-ui,sans-serif;max-width:900px;margin:0 auto;padding:20px}
a{color:#96e1ff}h1{font-size:22px;letter-spacing:.08em}h2{font-size:19px;margin:44px 0 4px;color:#96e1ff}h3{font-size:15px;margin:18px 0 4px;color:#8b96a1;font-weight:500}
audio{width:100%;height:36px}img{width:100%;border-radius:4px;margin:6px 0}small{color:#8b96a1}
.pl{margin:4px 0}.pl span{font-size:13px;color:#aab4be}
table{border-collapse:collapse;font-size:12px;margin:10px 0;width:100%;display:block;overflow-x:auto}
td,th{padding:3px 8px;border-bottom:1px solid #1c232b;text-align:left;white-space:nowrap}th{color:#8b96a1;font-weight:500}
table.sum td:nth-child(odd){color:#8b96a1}'
{
    echo "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
    echo "<title>TIME MACHINE - studies</title><style>$CSS</style>"
    echo "<p><small><a href='../'>sketches</a></small></p><h1>TIME MACHINE // STUDIES</h1>"
    echo "<p>The sound lab: one voice at a time, alone, before it goes into a sketch. Each has a sustained example, a sweep"
    echo "of every param, the dry stage against the processed one, and a set at one loudness (BS.1770, so louder is not"
    echo "better). The tables are measurements of the voice alone. Nobody but you has heard any of it.</p>"
    for n in "$@"; do cat "out/studies/$n/section.html"; done
    echo "<p><small>published $COMMIT $(date '+%Y-%m-%d %H:%M %Z'). How it is measured: the end of any report.txt.</small></p>"
} > "$D/index.html.tmp"
mv "$D/index.html.tmp" "$D/index.html"

# the link from the sketches' page: one line after its heading, once
I=site/sketch/index.html
if [ -f "$I" ] && ! grep -q "<!-- studies -->" "$I"; then
    awk '{ print } /<h1>TIME MACHINE \/\/ SKETCHES<\/h1>/ && !d { print "<!-- studies --><p><a href='"'"'studies/'"'"'>STUDIES: the sound lab, each voice alone and measured</a></p>"; d = 1 }' "$I" > "$I.tmp"
    if grep -q "<!-- studies -->" "$I.tmp"; then mv "$I.tmp" "$I"; else rm -f "$I.tmp"; echo "publish: no heading in $I to put the link after"; fi
fi
echo "published $* to $D/ ($COMMIT)"
