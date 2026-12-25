#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""The way back: a line at the top of a served page that leads to All the toys (/tm/toys/).

    python3 tools/way_back.py SITE PATH ...     SITE: the served folder; PATH: a page, or a folder for every index.html in it

It changes the page only, never the firmware or the build's name, and running it again changes nothing.
tools/sketch_index.sh runs it over every sketch at each publish, so a new sketch has it, and one published from an older
checkout gets it back with the next publish. Links are relative: the same files are served at /tm/ and on the tailnet.
"""
import os
import re
import shutil
import sys
from pathlib import Path

MARK = 'id="way-back"'
TABLE = 'id="coffee-table"'
POCKET = 'id="pocket"'


def pocket(page, site, s):
    """a toy with a page made for a phone (pocket/README.md) says so there too"""
    toy = page.parent
    if POCKET in s or toy.parent != site / "sketch" or not (site / "pocket" / toy.name / "index.html").is_file():
        return s
    a = '&larr; All the toys</a>'
    return s.replace(a, f'{a} &middot; <a {POCKET} href="../../pocket/{toy.name}/" style="color:inherit">On a phone: draw it with your fingers</a>', 1)


def table(page, site, s):
    """a toy that coffee table mode can play (coffee/README.md) says so beside the way back, on its own page"""
    s = pocket(page, site, s)
    toy = page.parent
    if TABLE in s or toy.parent != site / "sketch" or not (site / "coffee" / "toys" / f"{toy.name}.wasm").is_file():
        return s
    a = '&larr; All the toys</a>'
    return s.replace(a, f'{a} &middot; <a {TABLE} href="../../coffee/?toy={toy.name}" style="color:inherit">Coffee table mode: one dial, four buttons</a>', 1)


def add(page, site):
    with open(page, encoding="utf-8", newline="") as f:       # keep the page's own line endings
        s = f.read()
    if MARK in s:
        t = table(page, site, s)
        if t == s:
            return "has it"
        put(page, t)
        return "its other page added"
    href = os.path.relpath(site / "toys", page.parent) + "/"
    line = f'<p {MARK} style="flex:0 0 100%;margin:0 0 10px;font-size:15px"><a href="{href}" style="color:inherit">&larr; All the toys</a></p>\n'
    at = re.search(r"<body[^>]*>\s*(<(header|main)[^>]*>\s*)?", s)   # inside the page's own column
    i = at.end() if at else s.find("<h1")       # the plain lists are written without a body tag
    if i < 0:
        return "NO PLACE for it"
    put(page, table(page, site, s[:i] + line + s[i:]))
    return "added"


def put(page, s):
    new = page.with_name(page.name + ".way-back")
    with open(new, "w", encoding="utf-8", newline="") as f:
        f.write(s)
    shutil.copymode(page, new)
    os.replace(new, page)


def main(site, paths):
    site = Path(site).resolve()
    for p in (Path(x).resolve() for x in paths):
        for page in sorted(p.rglob("index.html")) if p.is_dir() else [p]:
            did = add(page, site)
            if did != "has it":
                print(f"way back: {did}: {page.relative_to(site)}")


if len(sys.argv) < 3:
    raise SystemExit(__doc__)
main(sys.argv[1], sys.argv[2:])
