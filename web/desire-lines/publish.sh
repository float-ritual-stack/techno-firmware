#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# Build DESIRE LINES and put it live.   web/desire-lines/publish.sh SITE   (SITE: the served folder, on float-box)
# The page before is kept in ~/sketch-publish, and the index of toys is made again.
set -euo pipefail
cd "$(dirname "$0")/../.."
SITE=$(realpath "${1:?the served folder}")
[ -d "$SITE/sketch" ] || { echo "$SITE has no sketch/: not the served folder"; exit 1; }
PUBLIC=https://bbs.floatbbs.net/tm/desire-lines/
mkdir -p ~/sketch-publish "$SITE/desire-lines"
exec 9> ~/sketch-publish/lock
flock -w 600 9 || { echo "another publish is running"; exit 1; }
node web/desire-lines/build.mjs
[ ! -f "$SITE/desire-lines/index.html" ] || cp "$SITE/desire-lines/index.html" ~/sketch-publish/"desire-lines-before-$(date +%s).html"
cp build/desire-lines/index.html "$SITE/desire-lines/index.html.new"
mv "$SITE/desire-lines/index.html.new" "$SITE/desire-lines/index.html"
python3 tools/toys.py "$SITE/toys"
curl -fsS --retry 3 --max-time 60 "$PUBLIC" | cmp - "$SITE/desire-lines/index.html" || { echo "in place, but $PUBLIC is not what is served"; exit 1; }
echo "live, and seen at $PUBLIC"
