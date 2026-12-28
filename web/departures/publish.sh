#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# Build DEPARTURES and put it live.   web/departures/publish.sh SITE   (SITE: the served folder, on float-box)
# The page before is kept in ~/sketch-publish, and the index of toys is made again.
set -euo pipefail
cd "$(dirname "$0")/../.."
SITE=$(realpath "${1:?the served folder}")
[ -d "$SITE/sketch" ] || { echo "$SITE has no sketch/: not the served folder"; exit 1; }
PUBLIC=https://bbs.floatbbs.net/tm/departures/
mkdir -p ~/sketch-publish "$SITE/departures"
exec 9> ~/sketch-publish/lock
flock -w 600 9 || { echo "another publish is running"; exit 1; }
node web/departures/build.mjs
[ ! -f "$SITE/departures/index.html" ] || cp "$SITE/departures/index.html" ~/sketch-publish/"departures-before-$(date +%s).html"
cp build/departures/index.html "$SITE/departures/index.html.new"
mv "$SITE/departures/index.html.new" "$SITE/departures/index.html"
python3 tools/toys.py "$SITE/toys"
curl -fsS --retry 3 --max-time 60 "$PUBLIC" | cmp - "$SITE/departures/index.html" || { echo "in place, but $PUBLIC is not what is served"; exit 1; }
echo "live, and seen at $PUBLIC"
