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


LINK = re.compile(r' (?:&middot; )?<a id="(?:pocket|coffee-table)"[^>]*>[^<]*</a>')
BUTTON = "display:inline-block;margin:0 0 0 12px;padding:7px 14px;border:1px solid currentColor;border-radius:18px;color:inherit;text-decoration:none"


def table(page, site, s):
    """a toy with another version, for a phone (pocket/README.md) or for a coffee table (coffee/README.md), has a button to it beside the way back"""
    toy, a = page.parent, '&larr; All the toys</a>'
    if toy.parent != site / "sketch":
        return s
    more = ""
    if (site / "pocket" / toy.name / "index.html").is_file():
        more += f' <a {POCKET} href="../../pocket/{toy.name}/" style="{BUTTON}">Phone version &rsaquo;</a>'
    if (site / "coffee" / "toys" / f"{toy.name}.wasm").is_file():
        more += f' <a {TABLE} href="../../coffee/?toy={toy.name}" style="{BUTTON}">Coffee table version &rsaquo;</a>'
    return LINK.sub("", s).replace(a, a + more, 1)


def add(page, site):
    with open(page, encoding="utf-8", newline="") as f:       # keep the page's own line endings
        s = f.read()
    if MARK in s:
        t = table(page, site, s)
        if t == s:
            return "has it"
        put(page, t)
        return "its other versions"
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
