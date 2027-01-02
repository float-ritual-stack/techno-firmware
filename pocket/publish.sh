#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# A toy's phone page: build it and put it live.   pocket/publish.sh NAME SITE   (SITE: the served folder, on float-box)
# The toy's own page gets a link to it, and the index of toys is made again. The page before is kept in ~/sketch-publish.
set -euo pipefail
cd "$(dirname "$0")/.."
N=${1:?which toy}
SITE=$(realpath "${2:?the served folder}")
[ -d "$SITE/sketch" ] || { echo "$SITE has no sketch/: not the served folder"; exit 1; }
NEW=build/pocket/site/$N
LIVE=$SITE/pocket/$N
PUBLIC=https://bbs.floatbbs.net/tm/pocket/$N/
mkdir -p ~/sketch-publish "$SITE/pocket"
exec 9> ~/sketch-publish/lock            # one publish at a time, the sketches' too
flock -w 600 9 || { echo "another publish is running"; exit 1; }
pocket/build.sh "$N"
rm -rf "$LIVE.new"
cp -r "$NEW" "$LIVE.new"
[ ! -d "$LIVE" ] || mv "$LIVE" ~/sketch-publish/"pocket-$N-before-$(date +%s)"
mv "$LIVE.new" "$LIVE"
[ ! -d "$SITE/sketch/$N" ] || python3 tools/way_back.py "$SITE" "$SITE/sketch/$N/index.html"
git fetch -q origin main || true             # toys.py adds what only main lists
python3 tools/toys.py "$SITE/toys"
for f in index.html build.json worklet.js $(cd "$LIVE" && ls ./*.wasm; ls ./*.pcm 2> /dev/null || true); do
    curl -fsS --retry 3 --max-time 60 "$PUBLIC${f#./}" | cmp - "$LIVE/$f" || { echo "in place, but $PUBLIC$f is not what is served"; exit 1; }
done
echo "live, and seen at $PUBLIC: $(cat "$LIVE/build.json")"
