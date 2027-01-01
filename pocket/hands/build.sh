#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# HANDS: TENEMENT's core with the looper in it as a small wasm, its page and its fonts, into a folder. Needs clang with wasm32 and wasm-ld, no Emscripten.
set -euo pipefail
cd "$(dirname "$0")/../.."
OUT=${1:-build/pocket/site/hands}
mkdir -p "$OUT/fonts"
clang --target=wasm32 -O3 -std=c99 -Wall -Wextra -nostdlib -ffreestanding -fno-builtin -mbulk-memory -DTN_ROOMY -Isketches/common -Iparts -Isketches/tenement -Ipocket/tenement \
    -Wl,--no-entry -Wl,-z,stack-size=65536 -Wl,--strip-all -o "$OUT/hands.wasm" pocket/hands/page.c sketches/tenement/core.c
cp pocket/hands/index.html pocket/hands/worklet.js pocket/tenement/session.js pocket/tenement/signs.js pocket/tenement/nudge.js pocket/tenement/loops.js pocket/tenement/fingers.js "$OUT/"
cp pocket/hands/fonts/* "$OUT/fonts/"
ID=$(cat "$OUT"/*.wasm "$OUT"/*.js "$OUT/index.html" | sha256sum | cut -c1-10)
sed -i "s/{{BUILD}}/$ID/g" "$OUT/index.html"
DIRTY=$(git diff --quiet HEAD -- pocket sketches parts && [ -z "$(git ls-files -o --exclude-standard pocket sketches parts)" ] || echo -dirty)
echo "{\"id\": \"$ID\", \"commit\": \"$(git rev-parse --short HEAD)$DIRTY\"}" | tee "$OUT/build.json"
