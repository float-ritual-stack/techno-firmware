#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# TIME MACHINE sketches - a release of one sketch and fm1-base's web installer for it (make sketch-install S=NAME runs it
# after building the sketch's host simulator and emulator). The dev package (build/sketch/NAME/build/NAME.fwsc, identity
# FM-1_201900) is not touched; the release is made from a copy:
#   build/sketch-rel/NAME/              the staged sketch again, its fm1.toml with the keys a release needs (author,
#                                       description from SK_ABOUT, install, repo, screenshot), screenshot.png from the
#                                       host simulator, then tools/build.py --release SK_REL (the device linker's checks)
#   build/sketch-site/NAME/             fm1-base's tools/make_site.py over it (install/, firmware/, and pages not used)
#   site/sketch/NAME/install/, firmware/   what is published of it (the installer loads no fonts)
#   build/sketch-site/NAME.keep/        the same two, which tools/preview_sketch.sh puts back after it empties the page
# tools/sketch_install.sh SKETCH NAME [version=0.1]
set -euo pipefail
cd "$(dirname "$0")/.."
S=$1
NAME=$2
VER=${3:-0.1}
PY=fm1-base/.venv/bin/python
B=build/sketch/$S
R=build/sketch-rel/$S
W=build/sketch-site/$S
K=build/sketch-site/$S.keep
D=site/sketch/$S
URL=https://bbs.floatbbs.net/tm/sketch

[ -x "$B/build/host/${NAME}_host" ] || { echo "no host simulator for $S (make sketch-host S=$S)"; exit 1; }
[ -f "$B/build/emu/app.wasm" ] || { echo "no emulator for $S (make sketch-web S=$S)"; exit 1; }

# 1. the release copy: the staged sources only (no build/: nothing of the dev build is reused)
rm -rf "$R"
mkdir -p "$R"
find "$B" -maxdepth 1 -type f -exec cp -p {} "$R/" \;
for d in tests web $(cat "sketches/$S/SCENES" 2>/dev/null); do [ -d "$B/$d" ] && cp -pr "$B/$d" "$R/"; done

# the screenshot: the host simulator's screen after four seconds (its shots are 240 x 240, square, as a release wants)
mkdir -p "$R/shot"
printf 'wait 4000\nshot screenshot.png\n' > "$R/shot/shot.txt"
"$B/build/host/${NAME}_host" "$R/shot/shot.txt" "$R/shot" > "$R/shot/host.log" 2>&1 || { tail -20 "$R/shot/host.log"; exit 1; }
mv "$R/shot/screenshot.png" "$R/screenshot.png"
rm -rf "$R/shot"

# the keys a release needs, added to the copy's fm1.toml only (fm1-base's parser has no escapes: no '"', no ' #')
"$PY" - "$R" "$S" "$URL" <<'PY'
import re, sys
from pathlib import Path
sys.path.insert(0, "fm1-base/tools")
from build import read_conf
r, s, url = Path(sys.argv[1]), sys.argv[2], sys.argv[3]
m = re.search(r'#define\s+SK_ABOUT\s+"((?:[^"\\]|\\.)*)"', (r / "core.h").read_text(encoding="utf-8"))
if not m:
    raise SystemExit(f"{r}/core.h: no SK_ABOUT")
about = m.group(1).replace('\\"', "'").replace('"', "'").replace("#", "no.")
about = re.sub(r"\s+", " ", about).strip()
keys = {"author": "Keepers", "description": about, "install": f"{url}/{s}/install/", "repo": f"{url}/",
        "screenshot": "screenshot.png"}
toml = r / "fm1.toml"
conf = read_conf(toml)
add = "".join(f'{k} = "{v}"\n' for k, v in keys.items() if k not in conf)
toml.write_text(toml.read_text(encoding="utf-8").rstrip("\n") + "\n# the release's keys (tools/sketch_install.sh)\n" + add,
                encoding="utf-8")
back = read_conf(toml)
for k, v in keys.items():
    if k not in conf and back.get(k) != v:
        raise SystemExit(f"{toml}: {k} reads back as {back.get(k)!r}, not {v!r}")
PY
# the screen reader's words: the device sends this url with its HELLO, so a release names the public site, where
# tools/preview_sketch.sh and this script put the words files (site/sketch/words/)
sed -i "s|^# url: .*|# url: $URL/words/|" "$R/words.tsv"

# 2. the release build, with the device linker's checks (no doubles, the RAM budget), as make sketch-fw shows them
"$PY" fm1-base/tools/build.py "$R" --release "$VER" > "$R/fw.log" 2>&1 || { tail -60 "$R/fw.log"; exit 1; }
grep -E "^  ok|^  FAIL|^package" "$R/fw.log" || true
PKG=$R/build/$NAME-$VER.fwsc
[ -f "$PKG" ] || { echo "no $PKG after the release build"; tail -20 "$R/fw.log"; exit 1; }

# 3. the installer: make_site wants the emulator and a front page; only install/ and firmware/ are published
mkdir -p "$R/build/emu" "$R/site"
cp -pr "$B/build/emu/." "$R/build/emu/"
printf '# %s\n\nA TIME MACHINE sketch, version {{VERSION}}: [install it](install/).\n' "$NAME" > "$R/site/landing.md"
"$PY" fm1-base/tools/make_site.py "$R" "$PKG" "$VER" "$W"
rm -rf "$K"
mkdir -p "$K"
cp -pr "$W/install" "$W/firmware" "$K/"
# what the installer was made from: tools/preview_sketch.sh puts .keep back only while the sources still hash the same
sketches/sk_hash.sh "$S" > "$K/source.sha256"
mkdir -p "$D"
rm -rf "${D:?}/install" "${D:?}/firmware"
cp -pr "$K/install" "$K/firmware" "$D/"
[ -d "$R/web/words" ] && mkdir -p site/sketch/words && cp -p "$R"/web/words/*.json site/sketch/words/
echo "installer for $S at $D/install/ ($(stat -c %s "$PKG") B, release $VER)"
