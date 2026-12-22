#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# TIME MACHINE sketches - build a sketch from a commit and put its page live, without anyone staying connected.
#   ssh float-box, then in a worktree that is not the main checkout (its fm1-base/.toolchain, .venv and .emsdk linked):
#   tools/sketch_publish.sh SKETCH COMMIT LIVE        LIVE: the served folder, e.g. ~/projects/techno-firmware/site/sketch/gnomon
# It starts itself again detached and returns at once. In ~/sketch-publish/: SKETCH-COMMIT.log, then .done or .failed.
# LIVE changes only after every check has passed: the sketch's tests, its engine check, the release build, and that the page
# keeps browser saves under the same name as the live one. The old folder is kept as SKETCH-before-COMMIT, takes/ stays.
set -euo pipefail
S=$1 C=$2 LIVE=${3%/}
OUT=~/sketch-publish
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
[ -f "$LIVE/index.html" ] || { echo "no live page at $LIVE"; exit 1; }
[ "$(realpath "$LIVE")" != "$(realpath -m "site/sketch/$S")" ] || { echo "run it in a worktree of its own"; exit 1; }
git diff --quiet HEAD -- . ':!fm1-base' || { echo "tracked files are changed here"; exit 1; }
git fetch origin
git checkout --detach "$C"

make sketch S="$S"
make sketch-check S="$S"
make sketch-install S="$S"

NEW=site/sketch/$S
store() { grep -o 'STORE_KEY = "[^"]*"' "$1/index.html"; }
[ "$(store "$NEW")" = "$(store "$LIVE")" ] || { echo "saves would be lost: $(store "$LIVE") is now $(store "$NEW")"; exit 1; }
[ -f "$NEW/install/index.html" ] || { echo "no installer was made"; exit 1; }

[ -e "$OUT/$S-before-${C:0:7}" ] || cp -a "$LIVE" "$OUT/$S-before-${C:0:7}"
rm -rf "$LIVE.new" "$LIVE.old"
cp -a "$NEW" "$LIVE.new"                 # whole beside it first, then two renames
if [ -d "$LIVE/takes" ]; then rm -rf "$LIVE.new/takes"; cp -a "$LIVE/takes" "$LIVE.new/takes"; fi
mv "$LIVE" "$LIVE.old"
mv "$LIVE.new" "$LIVE" || { mv "$LIVE.old" "$LIVE"; exit 1; }
rm -rf "$LIVE.old"
{ git rev-parse HEAD; store "$LIVE"; (cd "$LIVE" && sha256sum app.wasm firmware/*); } > "$RUN.part"
diff -rq --exclude=takes "$NEW" "$LIVE"
echo "live: $LIVE"
