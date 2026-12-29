#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# A toy's page for a phone (pocket/README.md), into build/pocket/site/NAME.   pocket/build.sh NAME
# The toy is staged as `make sketch-web` stages it and built with pocket/NAME/web.c beside it: the same firmware, another way in.
set -euo pipefail
cd "$(dirname "$0")/.."
N=${1:?which toy: a folder in pocket/}
[ -f "pocket/$N/build.sh" ] || [ -f "pocket/$N/web.c" ] || [ -f "sketches/$N/page/build.sh" ] || { echo "no pocket/$N/web.c"; exit 1; }
PY=fm1-base/.venv/bin/python
[ -x "$PY" ] || PY=python3
B=build/pocket/$N
SITE=build/pocket/site/$N
# shellcheck disable=SC1091
[ ! -f .emsdk/emsdk_env.sh ] || source .emsdk/emsdk_env.sh > /dev/null 2>&1
if [ -f "pocket/$N/build.sh" ]; then     # HANDS': its own script, with the clang that is there or the one that Emscripten brings
    if ! { command -v clang && command -v wasm-ld; } > /dev/null && command -v emcc > /dev/null; then PATH="$(dirname "$(command -v emcc)")/../bin:$PATH"; fi
    rm -rf "$SITE"
    "pocket/$N/build.sh" "$SITE"
    exit
fi
command -v emcc > /dev/null || { echo "no emcc: make setup, or put Emscripten on the PATH"; exit 1; }
if [ ! -f "pocket/$N/web.c" ]; then       # SCAB's: its core alone, built by its own script with the clang that Emscripten brings
    PATH="$(dirname "$(command -v emcc)")/../bin:$PATH"
    rm -rf "$SITE"
    "sketches/$N/page/build.sh" "$SITE" > /dev/null
    echo "{\"id\": \"$(cat "$SITE"/*.wasm "$SITE"/*.js "$SITE/index.html" | sha256sum | cut -c1-10)\", \"commit\": \"$(git rev-parse --short HEAD)\"}" | tee "$SITE/build.json"
    exit
fi
make --no-print-directory sketch-stage S="$N"
rm -rf "$B" "$SITE"
mkdir -p "$B" "$SITE/fonts"
cp -pr "build/sketch/$N/." "$B/"
rm -rf "$B/build"
cp -p "pocket/$N"/*.[ch] "$B/"
MORE=; [ "$N" != tenement ] || MORE=', "-DTN_HANDS"'      # (the looper: the FM-1's build goes without it so far)
printf '\nweb_cflags = ["-DAPP_WEB=1"%s]\n' "$MORE" >> "$B/fm1.toml"
"$PY" fm1-base/tools/build.py "$B" --web > "$B/web.log" 2>&1 || { tail -40 "$B/web.log"; exit 1; }
cp "$B/build/emu/app.wasm" pocket/"$N"/*.js pocket/"$N"/index.html "$SITE/"
cp fm1-base/web/fonts/BarlowSemiCondensed-{600,700}.woff2 fm1-base/web/fonts/OFL.txt "$SITE/fonts/"
[ ! -d "pocket/$N/fonts" ] || cp "pocket/$N"/fonts/* "$SITE/fonts/"
ID=$(cat "$SITE/app.wasm" "$SITE"/*.js "$SITE/index.html" | sha256sum | cut -c1-10)
sed -i "s/{{BUILD}}/$ID/g" "$SITE/index.html"
DIRTY=$(git diff --quiet HEAD -- pocket sketches parts && [ -z "$(git ls-files -o --exclude-standard pocket sketches parts)" ] || echo -dirty)
echo "{\"id\": \"$ID\", \"commit\": \"$(git rev-parse --short HEAD)$DIRTY\"}" | tee "$SITE/build.json"
