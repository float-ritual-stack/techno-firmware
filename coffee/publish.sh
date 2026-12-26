#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# Coffee table mode: build, check, and put it live.   coffee/publish.sh SITE   (SITE: the served folder, on float-box)
# Then the toys it plays get a link to it, and the index of toys is made again. The page before is kept in ~/sketch-publish.
set -euo pipefail
cd "$(dirname "$0")/.."
SITE=$(realpath "${1:?the served folder}")
[ -d "$SITE/sketch" ] || { echo "$SITE has no sketch/: not the served folder"; exit 1; }
NEW=build/coffee/site
LIVE=$SITE/coffee
PUBLIC=https://bbs.floatbbs.net/tm/coffee/
mkdir -p ~/sketch-publish
exec 9> ~/sketch-publish/lock            # one publish at a time, the sketches' too
flock -w 600 9 || { echo "another publish is running"; exit 1; }
coffee/build.sh
NODE=fm1-base/.toolchain/node/bin/node
[ -x "$NODE" ] || NODE=node
for w in "$NEW"/toys/*.wasm; do "$NODE" coffee/tests/check.mjs "$NEW" "$(basename "$w" .wasm)"; done
mkdir "$LIVE.new"
cp -r "$NEW/." "$LIVE.new/"
[ ! -d "$LIVE" ] || mv "$LIVE" ~/sketch-publish/"coffee-before-$(date +%s)"
mv "$LIVE.new" "$LIVE"
python3 tools/way_back.py "$SITE" "$SITE/sketch"
python3 tools/toys.py "$SITE/toys"
for f in index.html build.json coffee_worklet.js worklet.js toys/sinewall.wasm toys/platter.wasm; do
    curl -fsS --retry 3 --max-time 60 "$PUBLIC$f" | cmp - "$LIVE/$f" || { echo "in place, but $PUBLIC$f is not what is served"; exit 1; }
done
echo "live, and seen at $PUBLIC: $(cat "$LIVE/build.json")"
