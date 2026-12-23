#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# TIME MACHINE sketches - publish one sketch to site/sketch/ (make preview-sketch S=NAME runs it after building the sketch's
# emulator and renderer). Touches site/sketch/ only: site/emu, site/listen, site/guide and site/index.html are TIME MACHINE's.
#   site/sketch/NAME/             the sketch's emulator (build/sketch/NAME/build/emu), and beside it:
#   site/sketch/NAME/render.mp3   SK_PREVIEW_SECS (180) of the core from the seed, its knob script SK_SCRIPT
#   site/sketch/NAME/render.png   its spectrogram;  render.txt  the measured report (with the audibility table)
#   site/sketch/NAME/NAME.fwsc    the firmware, when one is built (make sketch-fw S=NAME)
#   site/sketch/index.html        every sketch published so far, made again from what is in site/sketch/
#   site/sketch/fonts, words      what the emulator pages read (../fonts/fonts.css, ../words/)
# tools/preview_sketch.sh SKETCH NAME [seed=1]
set -euo pipefail
cd "$(dirname "$0")/.."
S=$1
NAME=$2
SEED=${3:-1}
SECS=${SK_PREVIEW_SECS:-180}
B=build/sketch/$S
D=site/sketch/$S
COMMIT=$(git rev-parse --short HEAD)
git diff --quiet HEAD -- . ':!fm1-base' && [ -z "$(git ls-files --others --exclude-standard sketches parts tools)" ] || COMMIT="$COMMIT-dirty"
mkdir -p "$D" site/sketch/fonts site/sketch/words out
rm -rf "${D:?}"/*

cp -r "$B/build/emu/." "$D/"
# the installer, when one was made (make sketch-install S=NAME, tools/sketch_install.sh): kept beside the build
KEEP=build/sketch-site/$S.keep
# only while the sketch's sources are the ones it was made from: an older installer would write another sound than the page plays
if [ -f "$KEEP/install/index.html" ]; then
    if [ "$(cat "$KEEP/source.sha256" 2>/dev/null)" = "$(sketches/sk_hash.sh "$S")" ]; then
        cp -pr "$KEEP/install" "$KEEP/firmware" "$D/"
    else
        echo "installer stale (the sources changed since it was made): make sketch-install S=$S"
    fi
fi
# the emulator page's knobs: a drag whose release was lost went on turning under a bare hover (as tools/preview.sh mends it)
python3 - "$D/index.html" <<'PY'
import sys
p = sys.argv[1]
s = open(p).read()
a = "    if (!drag) return;\n    drag.acc += drag.y - e.clientY;"
if s.count(a) == 1:
    s = s.replace(a, "    if (!drag || !e.buttons) { drag = null; return; }\n    drag.acc += drag.y - e.clientY;")
    s = s.replace("  k.hit.addEventListener(\"pointercancel\", end);", "  k.hit.addEventListener(\"pointercancel\", end);\n  k.hit.addEventListener(\"lostpointercapture\", end);", 1)
    open(p, 'w').write(s)
else:
    print('preview-sketch: the knob patch found nothing to mend')
PY
[ -d "$B/web/words" ] && cp -r "$B/web/words/." site/sketch/words/
cp -r fm1-base/web/fonts/. site/sketch/fonts/
[ -f "$B/build/$NAME.fwsc" ] && cp "$B/build/$NAME.fwsc" "$D/"
# the page's way onto a real FM-1: the installer when there is one, the dev package said plainly when there is one
python3 - "$D" "$NAME" <<'PY'
import os, sys
d, name = sys.argv[1], sys.argv[2]
p = os.path.join(d, "index.html")
s = open(p).read()
links = []
if os.path.isfile(os.path.join(d, "install", "index.html")):
    links.append("<a href='install/'>Install on your FM-1</a> (Chrome or Edge, over USB)")
if os.path.isfile(os.path.join(d, name + ".fwsc")):
    links.append(f"<a href='{name}.fwsc' download>dev firmware {name}.fwsc</a> (a dev build, identity FM-1_201900: "
                 "the web installer takes only the release)")
a = "<header>\n  <h1>"
if links and s.count(a) == 1:
    i = s.index("</h1>", s.index(a)) + len("</h1>")
    s = s[:i] + "\n  <p class='sk-install' style='margin:.3em 0 0'>" + " &middot; ".join(links) + "</p>" + s[i:]
    open(p, "w").write(s)
elif links:
    print("preview-sketch: no <header><h1> on the page for the install link")
PY

"$B/render" about > "$D/about.txt"
# shellcheck disable=SC2086
"$B/render" render "out/sketch-$S-preview.wav" "$SECS" "seed=$SEED" ${SK_SCRIPT:-} > "$D/render.txt"
ffmpeg -v error -y -i "out/sketch-$S-preview.wav" -c:a libmp3lame -b:a 128k "$D/render.mp3"
ffmpeg -v error -y -i "out/sketch-$S-preview.wav" -lavfi "showspectrumpic=s=1200x500:legend=0:fscale=log:stop=8000:scale=log" "$D/render.png"
rm -f "out/sketch-$S-preview.wav"
# which build it is, on the page and in build.json and published.txt (the name: sketches/NAME/BUILD_NAME)
python3 tools/sketch_stamp.py stamp "$D" "$(head -1 "sketches/$S/BUILD_NAME" 2>/dev/null || echo "$S")" "$COMMIT"

tools/sketch_index.sh site/sketch
echo "published $S to site/sketch/$S/ ($COMMIT)"
