#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# TIME MACHINE sketches - build a sketch from a commit and put its page live, without anyone staying connected.
#   ssh float-box, then in a worktree that is not the main checkout (its fm1-base/.toolchain, .venv and .emsdk linked):
#   tools/sketch_publish.sh SKETCH COMMIT LIVE        LIVE: the served folder, e.g. ~/projects/techno-firmware/site/sketch/gnomon
# It starts itself again detached and returns at once. In ~/sketch-publish/: SKETCH-COMMIT.log, then .done or .failed.
# LIVE changes only after every check has passed: the sketch's tests, its engine check, the release build, and that the page
# keeps browser saves under the same name as the live one. The old folder is kept as SKETCH-before-COMMIT, takes/ stays.
# A sketch that has no page yet: SK_FIRST=1 in front. It gets one beside the others, and nothing of theirs is touched but the list.
# .done means the public address itself served the new page and its sound; until then nobody can hear the build.
set -euo pipefail
S=$1 C=$2 LIVE=${3%/}
OUT=~/sketch-publish
PUBLIC=${SK_PUBLIC:-https://bbs.floatbbs.net/tm/sketch/$S/}
RUN=$OUT/$S-${C:0:7}
cd "$(dirname "$0")/.."

if [ -z "${SK_DETACHED:-}" ]; then
    mkdir -p "$OUT"
    rm -f "$RUN.done" "$RUN.failed"
    cp "$0" "$RUN.sh"                    # the checkout below may change this file while it runs
    SK_DETACHED=$PWD setsid nohup bash "$RUN.sh" "$S" "$C" "$LIVE" > "$RUN.log" 2>&1 < /dev/null &
    echo "started: $RUN.log, then .done or .failed"
    exit 0
fi

cd "$SK_DETACHED"
trap 'rc=$?; [ $rc = 0 ] && mv "$RUN.part" "$RUN.done" || echo "exit $rc" > "$RUN.failed"' EXIT
exec 9> "$OUT/lock"
flock -n 9 || { echo "another publish is running"; exit 1; }
if [ -n "${SK_FIRST:-}" ]; then
    [ ! -e "$LIVE" ] && [ -f "$(dirname "$LIVE")/index.html" ] || { echo "not a first page: $LIVE is there, or no sketches beside it"; exit 1; }
else
    [ -f "$LIVE/index.html" ] || { echo "no live page at $LIVE (a first one: SK_FIRST=1)"; exit 1; }
fi
[ "$(realpath "$LIVE")" != "$(realpath -m "site/sketch/$S")" ] || { echo "run it in a worktree of its own"; exit 1; }
git diff --quiet HEAD -- . ':!fm1-base' || { echo "tracked files are changed here"; exit 1; }
git fetch origin
git checkout --detach "$C"

make sketch S="$S"
make sketch-check S="$S"
make sketch-install S="$S"

NEW=site/sketch/$S
store() { grep -o 'STORE_KEY = "[^"]*"' "$1/index.html"; }
[ -n "${SK_FIRST:-}" ] || [ "$(store "$NEW")" = "$(store "$LIVE")" ] || { echo "saves would be lost: $(store "$LIVE") is now $(store "$NEW")"; exit 1; }
[ -f "$NEW/install/index.html" ] || { echo "no installer was made"; exit 1; }

[ -n "${SK_FIRST:-}" ] || [ -e "$OUT/$S-before-${C:0:7}" ] || cp -a "$LIVE" "$OUT/$S-before-${C:0:7}"
rm -rf "$LIVE.new" "$LIVE.old"
cp -a "$NEW" "$LIVE.new"                 # whole beside it first, then two renames
if [ -d "$LIVE/takes" ]; then rm -rf "$LIVE.new/takes"; cp -a "$LIVE/takes" "$LIVE.new/takes"; fi
python3 tools/sketch_stamp.py up "$LIVE.new"      # the page says when it went up: now
[ -n "${SK_FIRST:-}" ] || mv "$LIVE" "$LIVE.old"
mv "$LIVE.new" "$LIVE" || { [ ! -d "$LIVE.old" ] || mv "$LIVE.old" "$LIVE"; exit 1; }
rm -rf "$LIVE.old"
bash tools/sketch_index.sh "$(dirname "$LIVE")"
{ git rev-parse HEAD; store "$LIVE"; (cd "$LIVE" && sha256sum app.wasm firmware/*); } > "$RUN.part"
diff -rq --exclude=takes --exclude=index.html --exclude=build.json --exclude=published.txt "$NEW" "$LIVE"

# the address people open, asked as a browser asks it: the page names this build, and the sound it loads is this one's
ID=$(python3 -c 'import json, sys; print(json.load(open(sys.argv[1]))["id"])' "$LIVE/build.json")
GOT=$(mktemp -d)
curl -fsS --retry 3 --max-time 60 -D "$GOT/head" -o "$GOT/index.html" "$PUBLIC"
grep -i '^cache-control\|^etag\|^last-modified' "$GOT/head" || true
cmp "$GOT/index.html" "$LIVE/index.html" || { echo "in place, but $PUBLIC still serves another page"; exit 1; }
curl -fsS --retry 3 --max-time 60 -o "$GOT/app.wasm" "${PUBLIC}app.wasm?b=$ID"
cmp "$GOT/app.wasm" "$LIVE/app.wasm" || { echo "in place, but $PUBLIC still serves another app.wasm"; exit 1; }
curl -fsS --retry 3 --max-time 60 -o "$GOT/build.json" "${PUBLIC}build.json"
cmp "$GOT/build.json" "$LIVE/build.json" || { echo "in place, but $PUBLIC still serves another build.json"; exit 1; }
rm -rf "$GOT"
{ echo "public: $PUBLIC"; cat "$LIVE/build.json"; } | tee -a "$RUN.part"
echo "live, and seen at $PUBLIC"
