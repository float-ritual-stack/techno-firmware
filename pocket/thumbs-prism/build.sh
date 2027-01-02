#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
set -euo pipefail
cd "$(dirname "$0")/../.."
OUT=${1:-build/pocket/site/thumbs-prism}
mkdir -p "$OUT/fonts" "$OUT/vendor" build/pocket/thumbs-prism
node pocket/thumbs/samples/pack.mjs build/pocket/thumbs-prism/samples.h "$OUT"
clang --target=wasm32 -O3 -std=c99 -Wall -Wextra -Werror -nostdlib -ffreestanding -fno-builtin -mbulk-memory -Iparts -Ibuild/pocket/thumbs-prism \
  -Wl,--no-entry -Wl,-z,stack-size=65536 -Wl,--strip-all -o "$OUT/thumbs.wasm" pocket/thumbs-prism/page.c
cp pocket/thumbs3d/{page,hands,sounds,sound,scene,state}.js pocket/thumbs/worklet.js pocket/tenement/session.js "$OUT/"
cp pocket/thumbs3d/glass.js "$OUT/geometry.js"
cp pocket/thumbs-prism/{index.html,prism.css,instrument.js,glass.js} "$OUT/"
cp pocket/thumbs3d/vendor/{three.js,LICENSE} "$OUT/vendor/"
cp pocket/hands/fonts/{Grotesk.woff,Inter-OFL.txt} "$OUT/fonts/"
# Independent saves and sessions; shared sound/transport code, no competing clock.
sed -i 's/const KEY = "thumbs3d"/const KEY = "thumbs-prism"/; s/name: "THUMBS3D"/name: "THUMBS-PRISM"/' "$OUT/sound.js"
ID=$(cat "$OUT"/*.wasm "$OUT"/*.pcm "$OUT"/*.js "$OUT"/vendor/*.js "$OUT/index.html" "$OUT/prism.css" | sha256sum | cut -c1-10)
DIRTY=$(git diff --quiet HEAD -- pocket parts && [ -z "$(git ls-files -o --exclude-standard pocket parts)" ] || echo -dirty)
COMMIT=$(git rev-parse --short HEAD)$DIRTY
sed -i "s/{{BUILD}}/$ID/g; s/{{COMMIT}}/$COMMIT/g" "$OUT"/*.html "$OUT"/*.js
sed -i -E "s#(from|import\() ?\"\./([a-z0-9/]+)\.js\"#\1 \"./\2.js?b=$ID\"#g; s#import\( \"#import(\"#g" "$OUT"/*.js
printf '{"id":"%s","commit":"%s","variant":"THUMBS / PRISM"}\n' "$ID" "$COMMIT" | tee "$OUT/build.json"
