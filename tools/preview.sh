#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# TIME MACHINE - publish what the working tree sounds and looks like to site/, which the preview URL serves:
#   site/emu/      the browser emulator (build/emu)
#   site/listen/   one render per run: mp3, spectrogram, the measured report; newest first
#   site/fw/       the firmware package, when one is built
# tools/preview.sh [seconds=1800] [seed=1]     (make preview runs it after building the emulator and the renderer)
#   LABEL=tour EXTRA="256 call=20:0 ..."        a named render with the renderer's own options (make preview-tour)
set -euo pipefail
cd "$(dirname "$0")/.."
SECS=${1:-1800}
SEED=${2:-1}
COMMIT=$(git rev-parse --short HEAD)
git diff --quiet HEAD -- . ':!fm1-base' || COMMIT="$COMMIT-dirty"
STAMP=$(date +%Y%m%d-%H%M%S)
NAME="$STAMP-$COMMIT-${LABEL:-seed$SEED}"
mkdir -p out site/listen site/emu site/words

# shellcheck disable=SC2086
build/render "out/$NAME.wav" "$SECS" "$SEED" ${EXTRA:-} > "site/listen/$NAME.txt"
ffmpeg -v error -y -i "out/$NAME.wav" -c:a libmp3lame -b:a 128k "site/listen/$NAME.mp3"
ffmpeg -v error -y -i "out/$NAME.wav" -lavfi "showspectrumpic=s=1200x500:legend=0:fscale=log:stop=8000:scale=log" \
    "site/listen/$NAME.png"
for f in "out/$NAME.wav" "out/$NAME.wav.events.csv" "out/$NAME.wav.state.csv" "out/$NAME.wav.bars.csv"; do rm -f "$f"; done

cp -r build/emu/. site/emu/
# the emulator page's knobs: a drag whose release was lost went on turning under a bare hover. fm1-base is pinned,
# so the published copy is mended here
python3 - <<'PY'
p = 'site/emu/index.html'
s = open(p).read()
a = "    if (!drag) return;\n    drag.acc += drag.y - e.clientY;"
if s.count(a) == 1:
    s = s.replace(a, "    if (!drag || !e.buttons) { drag = null; return; }\n    drag.acc += drag.y - e.clientY;")
    s = s.replace("  k.hit.addEventListener(\"pointercancel\", end);", "  k.hit.addEventListener(\"pointercancel\", end);\n  k.hit.addEventListener(\"lostpointercapture\", end);", 1)
    open(p, 'w').write(s)
else:
    print('preview: the knob patch found nothing to mend')
PY
cp -r web/words/. site/words/
mkdir -p site/fonts && cp -r fm1-base/web/fonts/. site/fonts/      # the emulator page reads ../fonts/fonts.css
mkdir -p site/guide && cp guide/music-feels-wrong.html site/guide/index.html      # the field guide the arranger follows
if [ -f build/timemachine.fwsc ]; then mkdir -p site/fw && cp build/timemachine.fwsc site/fw/; fi

CSS='body{background:#0b0e12;color:#cfd6dd;font:16px/1.5 system-ui,sans-serif;max-width:820px;margin:0 auto;padding:20px}
a{color:#96e1ff}h1{font-size:22px;letter-spacing:.08em}h2{font-size:16px;margin:28px 0 6px;color:#96e1ff}
audio{width:100%}img{width:100%;border-radius:4px}pre{font-size:12px;overflow-x:auto;color:#8b96a1}
.big{display:block;padding:18px;margin:12px 0;background:#141a21;border-radius:8px;text-decoration:none;font-size:18px}
small{color:#8b96a1}'

{
    echo "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
    echo "<title>TIME MACHINE - listen</title><style>$CSS</style>"
    echo "<h1>TIME MACHINE // LISTEN</h1><p><a href='../'>back</a> &middot; newest first; each is one render of the engine at that commit</p>"
    for mp3 in $(ls -r site/listen/*.mp3); do
        n=$(basename "$mp3" .mp3)
        echo "<h2>$n</h2><audio controls preload=none src='$n.mp3'></audio><img loading=lazy src='$n.png' alt='spectrogram'>"
        echo "<details><summary>measured</summary><pre>$(sed 's/&/\&amp;/g; s/</\&lt;/g' "site/listen/$n.txt")</pre></details>"
    done
} > site/listen/index.html

{
    echo "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
    echo "<title>TIME MACHINE // FM-1</title><style>$CSS</style>"
    echo "<h1>TIME MACHINE // FM-1</h1><p><small>working tree at $COMMIT, published $(date '+%Y-%m-%d %H:%M %Z')</small></p>"
    echo "<a class=big href='toys/'>All the toys<br><small>every sketch, instrument and visual thing, on one page</small></a>"
    echo "<a class=big href='emu/'>Play it: the firmware in the browser<br><small>the same app as on the FM-1; click once for sound; HOME, SEL, LFO, SEQ and FX are pages, the keys send agents</small></a>"
    echo "<a class=big href='listen/'>Listen: renders<br><small>mp3, spectrogram and the measured report per commit</small></a>"
    echo "<a class=big href='guide/'>Music Feels Wrong: the field guide<br><small>symptom, word, what to turn; Wrong and Better played live in the browser; how the arranger answers it</small></a>"
    [ -f site/fw/timemachine.fwsc ] && echo "<a class=big href='fw/timemachine.fwsc'>Firmware package (.fwsc)<br><small>dev build, not yet run on a real FM-1</small></a>"
} > site/index.html

python3 tools/way_back.py site site/emu site/listen site/guide

echo "published $NAME to site/"
