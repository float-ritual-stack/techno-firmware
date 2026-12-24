#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# Coffee table mode: each toy in coffee/toys/ built for the browser with its web.c, and the page, into build/coffee/site (coffee/README.md).
# The toy's own sources are staged as `make sketch-web` stages them and are not changed; the page brings its own copy of each toy,
# so a new build of a toy's own page changes nothing here until this is run again.
set -euo pipefail
cd "$(dirname "$0")/.."
PY=fm1-base/.venv/bin/python
[ -x "$PY" ] || PY=python3
SITE=build/coffee/site
# shellcheck disable=SC1091
source .emsdk/emsdk_env.sh > /dev/null 2>&1
mkdir -p "$SITE/toys" "$SITE/fonts"
cp fm1-base/web/fonts/BarlowSemiCondensed-*.woff2 fm1-base/web/fonts/OFL.txt "$SITE/fonts/"
for d in coffee/toys/*/; do
    n=$(basename "$d")
    make --no-print-directory sketch-stage S="$n"
    mkdir -p "build/coffee/$n"
    cp -pr "build/sketch/$n/." "build/coffee/$n/"
    cp -p "$d/web.c" coffee/coffee.h "build/coffee/$n/"
    printf '\nweb_cflags = ["-DAPP_WEB=1"]\n' >> "build/coffee/$n/fm1.toml"
    "$PY" fm1-base/tools/build.py "build/coffee/$n" --web > "build/coffee/$n.log" 2>&1 || { tail -40 "build/coffee/$n.log"; exit 1; }
    cp "build/coffee/$n/build/emu/app.wasm" "$SITE/toys/$n.wasm"
    echo "coffee: $n"
done
cp fm1-base/web/emu/worklet.js coffee/coffee_worklet.js coffee/index.html "$SITE/"
ID=$(cat "$SITE"/toys/*.wasm "$SITE"/*.js coffee/index.html | sha256sum | cut -c1-10)
OWN=$(cd "$SITE/toys"; grep -l coffee_moods -- *.wasm | sed "s/.wasm//" | paste -sd " " || true)   # the toys built here that have moods of their own
sed -i "s/{{BUILD}}/$ID/g; s/{{OWN}}/$OWN/g" "$SITE/index.html"
DIRTY=$(git diff --quiet HEAD -- coffee sketches parts || echo -dirty)
echo "{\"id\": \"$ID\", \"commit\": \"$(git rev-parse --short HEAD)$DIRTY\"}" | tee "$SITE/build.json"
