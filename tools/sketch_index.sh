#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# TIME MACHINE sketches - the list of every sketch published in a folder, made from what is in it
# (tools/preview_sketch.sh and tools/sketch_publish.sh run it).   tools/sketch_index.sh DIR
set -euo pipefail
D=${1%/}

esc() { sed 's/&/\&amp;/g; s/</\&lt;/g; s/>/\&gt;/g'; }
CSS='body{background:#0b0e12;color:#cfd6dd;font:16px/1.5 system-ui,sans-serif;max-width:820px;margin:0 auto;padding:20px}
a{color:#96e1ff}h1{font-size:22px;letter-spacing:.08em}h2{font-size:18px;margin:32px 0 4px;color:#96e1ff}
audio{width:100%}img{width:100%;border-radius:4px}pre{font-size:12px;overflow-x:auto;color:#8b96a1}small{color:#8b96a1}
.big{display:inline-block;padding:10px 16px;margin:8px 0;background:#141a21;border-radius:8px;text-decoration:none}'
{
    echo "<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
    echo "<title>TIME MACHINE - sketches</title><style>$CSS</style>"
    echo "<h1>TIME MACHINE // SKETCHES</h1>"
    echo "<p>Small instruments on the same FM-1. Each has a page to play it in the browser (click once for sound) and a"
    echo "three-minute render left alone. Nobody but you has heard any of them; the reports are what was measured.</p>"
    for d in "$D"/*/; do
        n=$(basename "$d")
        [ -f "$d/about.txt" ] || continue
        echo "<h2>$(head -1 "$d/about.txt" | esc)</h2>"
        echo "<p>$(sed -n 2p "$d/about.txt" | esc)<br><small>knobs: $(tail -n +3 "$d/about.txt" | cut -d' ' -f1,2 | tr '\n' ' ' | esc)"
        echo "&middot; published $(esc < "$d/published.txt")</small></p>"
        echo "<a class=big href='$n/'>Play it</a>"
        [ -f "$d/install/index.html" ] && echo " <a class=big href='$n/install/'>Install on your FM-1</a>"
        [ -f "$d/takes/index.html" ] && echo " <a class=big href='$n/takes/'>Compare the takes</a>"
        for f in "$d"/*.fwsc; do [ -f "$f" ] && echo " <a class=big href='$n/$(basename "$f")' download>dev firmware (.fwsc, FM-1_201900)</a>"; done
        if [ -f "$d/install/index.html" ]; then
            prod=$(grep -o '"product": *"[^"]*"' "$d/install/index.html" | head -1 | sed 's/.*"\([^"]*\)"$/\1/')
            echo "<br><small>Install writes the release ($prod) from Chrome or Edge over USB, and can put M-VAVE's own firmware back."
            echo "The dev .fwsc is the same sketch as a dev build (FM-1_201900), which the web installer does not take. None of these has run on a real FM-1 yet.</small>"
        fi
        echo "<audio controls preload=none src='$n/render.mp3'></audio><img loading=lazy src='$n/render.png' alt='spectrogram'>"
        echo "<details><summary>measured</summary><pre>$(esc < "$d/render.txt")</pre></details>"
    done
} > "$D/index.html.new"
mv "$D/index.html.new" "$D/index.html"
# every page here, the installers' too, leads back to All the toys
python3 "$(dirname "$0")/way_back.py" "$D/.." "$D"
