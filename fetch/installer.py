#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""Serve the existing development package through fm1-base's USB installer.

Run after building: python3 fetch/installer.py
Writes only fetch/build/install/index.html; never accesses a MIDI device.
The upstream full-site generator is for numbered releases. This private
development page keeps the existing package and its exact identity unchanged.
"""
import hashlib
import html
import json
from pathlib import Path
import sys

APP = Path(__file__).resolve().parent
BASE = APP.parent / "fm1-base"
sys.path.insert(0, str(BASE / "tools"))
from make_site import fill, product_of, strip_module  # noqa: E402

manifest = json.loads((APP / "build/manifest.json").read_text())
raw = (APP / "build/fetch.fwsc").read_bytes()
expected = manifest["artifacts"]["fetch.fwsc"]["sha256"]
if hashlib.sha256(raw).hexdigest() != expected:
    raise SystemExit("Firmware differs from build/manifest.json; regenerate the build report first.")
product = product_of(raw)
if not product.startswith("FM-1_7291") or b"FELUCCA-LOADER-1" not in raw:
    raise SystemExit("Expected a FETCH package with its fm1-base update loader.")

page = (BASE / "web/installer.html").read_text()
page = fill(page, {
    "NAME": "FETCH",
    "REPO": "https://github.com/float-ritual-stack/techno-firmware",
    "REPO_SHORT": "github.com/float-ritual-stack/techno-firmware",
    "LICENSE": "MPL-2.0",
    "CREDITS": " FETCH also credits TIME MACHINE, Wiggle and Underpass.",
    "RES": "FETCH data", "RES_JA": "FETCH data",
}, "FETCH development installer")
libraries = "\n".join(strip_module((BASE / "web" / name).read_text())
                      for name in ("fm1ports.js", "fm1pkg.js", "fm1ota.js"))
metadata = {
    "version": manifest["build"].removeprefix("FETCH "),
    "product": product,
    "pkg": "../fetch.fwsc",
    "backup": False, "res": None, "boot": None,
}
page = page.replace("/*LIB*/", libraries).replace("/*META*/", json.dumps(metadata)).replace("/*APP*/", "null")
page = page.replace('<h1>Install FETCH</h1>', '<h1>Install FETCH</h1>\n'
    f'<p><strong>{html.escape(manifest["build"])}</strong><br>'
    'Development firmware; not yet tested on a physical FM-1.</p>\n'
    '<p class="small"><a href="../fetch.fwsc" download>Download the firmware package</a></p>')
page = page.replace("Installing can lose what FETCH has saved.",
                    "Installing FETCH may erase saves from your current firmware. Back them up with that firmware's own tools first.")
page = page.replace('href="../" data-t="manual"', 'href="../play/" data-t="manual"')
out = APP / "build/install/index.html"
out.parent.mkdir(exist_ok=True)
out.write_text(page)
print(f"{out}: {manifest['build']}, {product}; package SHA-256 verified")
