#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# THUMBS 3D: THUMBS' engine with its own way of reading the cube, the page, and three.js (vendor/, made by vendor/make.sh), into a folder. Needs clang with wasm32 and wasm-ld.
set -euo pipefail
cd "$(dirname "$0")/../.."
OUT=${1:-build/pocket/site/thumbs3d}
mkdir -p "$OUT/fonts" "$OUT/vendor" build/pocket/thumbs3d
node pocket/thumbs/samples/pack.mjs build/pocket/thumbs3d/samples.h "$OUT"
clang --target=wasm32 -O3 -std=c99 -Wall -Wextra -Werror -nostdlib -ffreestanding -fno-builtin -mbulk-memory -Iparts -Ibuild/pocket/thumbs3d \
    -Wl,--no-entry -Wl,-z,stack-size=65536 -Wl,--strip-all -o "$OUT/thumbs.wasm" pocket/thumbs3d/page.c
cp pocket/thumbs3d/*.html pocket/thumbs3d/*.js pocket/thumbs/worklet.js pocket/tenement/session.js "$OUT/"
cp pocket/thumbs3d/vendor/three.js pocket/thumbs3d/vendor/LICENSE "$OUT/vendor/"
cp pocket/thumbs3d/icon.png "$OUT/"
cp pocket/hands/fonts/Grotesk.woff pocket/hands/fonts/Inter-OFL.txt "$OUT/fonts/"
ID=$(cat "$OUT"/*.wasm "$OUT"/*.pcm "$OUT"/*.js "$OUT"/vendor/*.js "$OUT/index.html" | sha256sum | cut -c1-10)
DIRTY=$(git diff --quiet HEAD -- pocket parts && [ -z "$(git ls-files -o --exclude-standard pocket parts)" ] || echo -dirty)
sed -i "s/{{BUILD}}/$ID/g; s/{{COMMIT}}/$(git rev-parse --short HEAD)$DIRTY/g" "$OUT"/*.html "$OUT"/*.js
sed -i -E "s#(from|import\() ?\"\./([a-z0-9/]+)\.js\"#\1 \"./\2.js?b=$ID\"#g; s#import\( \"#import(\"#g" "$OUT"/{page,hands,saver,sounds,sound,scene,state,glass}.js   # a phone keeps old files: each build has its own
echo "{\"id\": \"$ID\", \"commit\": \"$(git rev-parse --short HEAD)$DIRTY\"}" | tee "$OUT/build.json"
