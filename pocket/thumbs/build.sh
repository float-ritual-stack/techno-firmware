#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# THUMBS: the cube and the kit as a small wasm, its page and its fonts, into a folder. Needs clang with wasm32 and wasm-ld, no Emscripten.
set -euo pipefail
cd "$(dirname "$0")/../.."
OUT=${1:-build/pocket/site/thumbs}
mkdir -p "$OUT/fonts" build/pocket/thumbs
node pocket/thumbs/samples/pack.mjs build/pocket/thumbs/samples.h "$OUT"
clang --target=wasm32 -O3 -std=c99 -Wall -Wextra -nostdlib -ffreestanding -fno-builtin -mbulk-memory -Iparts -Ibuild/pocket/thumbs \
    -Wl,--no-entry -Wl,-z,stack-size=65536 -Wl,--strip-all -o "$OUT/thumbs.wasm" pocket/thumbs/page.c
cp pocket/thumbs/index.html pocket/thumbs/worklet.js pocket/tenement/session.js "$OUT/"
cp pocket/hands/fonts/Grotesk.woff pocket/hands/fonts/Inter-OFL.txt "$OUT/fonts/"
ID=$(cat "$OUT"/*.wasm "$OUT"/*.pcm "$OUT"/*.js "$OUT/index.html" | sha256sum | cut -c1-10)
DIRTY=$(git diff --quiet HEAD -- pocket parts && [ -z "$(git ls-files -o --exclude-standard pocket parts)" ] || echo -dirty)
sed -i "s/{{BUILD}}/$ID/g; s/{{COMMIT}}/$(git rev-parse --short HEAD)$DIRTY/g" "$OUT/index.html"
echo "{\"id\": \"$ID\", \"commit\": \"$(git rev-parse --short HEAD)$DIRTY\"}" | tee "$OUT/build.json"
