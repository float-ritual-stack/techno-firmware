#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# SCAB's page for a phone: the core as a small wasm, the page and its fonts, into build/scab-page. Needs clang with wasm32 and wasm-ld, no Emscripten.
set -euo pipefail
cd "$(dirname "$0")/../../.."
OUT=${1:-build/scab-page}
mkdir -p "$OUT/fonts"
clang --target=wasm32 -O3 -std=c99 -Wall -Wextra -nostdlib -ffreestanding -fno-builtin -mbulk-memory -Isketches/common -Iparts -Isketches/scab \
    -Wl,--no-entry -Wl,-z,stack-size=65536 -Wl,--strip-all -o "$OUT/scab.wasm" sketches/scab/page/page.c sketches/scab/core.c
cp sketches/scab/page/index.html sketches/scab/page/worklet.js "$OUT/"
cp fm1-base/web/fonts/BarlowSemiCondensed-{600,700}.woff2 fm1-base/web/fonts/OFL.txt "$OUT/fonts/"
ls -l "$OUT" | awk 'NR > 1 { print $5, $9 }'
