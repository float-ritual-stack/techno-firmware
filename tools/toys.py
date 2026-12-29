#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""All the toys: one page that lists every techno and audio-visual thing, served at /tm/toys/.

    python3 tools/toys.py site/toys

Reads toys/toys.json (what there is), toys/page.html (how it looks) and, beside the page, checks.json and shots/
(what tools/toys_check.mjs found). A thing whose link failed its last check moves to the last section and says so.
The FM-1 sketches are not in the list: the page reads them from ../sketch/ when it opens.
Made from a branch that hasn't got everything on main yet, it takes what is missing from origin/main's list as last fetched,
so publishing one toy never takes another off the page.
"""
import html
import json
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
e = html.escape


def item(t, shots, live):
    body = [f"<h3>{e(t['name'])}</h3>"]
    if live:
        body = [f'<h3><a class="play" href="{e(t["url"])}">{e(t["name"])}</a></h3>']
    body.append(f"<p>{e(t['line'])}</p>")
    if t.get("says"):
        body.append(f'<p class="says">“{e(t["says"])}”</p>')
    meta = " · ".join(x for x in (t.get("by"), t.get("when")) if x)
    if meta:
        body.append(f'<p class="meta">{e(meta)}</p>')
    links = "".join(f'<a href="{e(u)}">{e(n)}</a>' for n, u in t.get("links", []))
    if links:
        body.append(f'<p class="links">{links}</p>')
    if live and t["id"] in shots:
        pic = (f'<a class="pic" href="{e(t["url"])}" tabindex="-1" aria-hidden="true">'
               f'<img loading="lazy" alt="" src="shots/{t["id"]}.jpg"></a>')
        return f"<li>{pic}<div>{''.join(body)}</div></li>"
    return f'<li class="bare"><div>{"".join(body)}</div></li>'


def with_mains(data):
    """data, and what only origin/main's list has, where it stands there"""
    got = subprocess.run(["git", "-C", HERE, "show", "origin/main:toys/toys.json"], capture_output=True, text=True)
    if got.returncode:
        print("no origin/main to compare with: only this checkout's list")
        return data
    mains, ours = json.loads(got.stdout), {s["id"]: s for s in data["sections"]}
    have = {t["id"] for s in data["sections"] for t in s["things"]}
    for s in mains["sections"]:
        for i, t in enumerate(s["things"]):
            if t["id"] not in have and s["id"] in ours:
                ours[s["id"]]["things"].insert(i, t)
                print(f"from main: {t['name']}")
    return data


def main(out):
    data = with_mains(json.load(open(f"{HERE}/toys/toys.json")))
    page = open(f"{HERE}/toys/page.html").read()
    os.makedirs(f"{out}/shots", exist_ok=True)
    shots = {f[:-4] for f in os.listdir(f"{out}/shots") if f.endswith(".jpg")}
    checks = json.load(open(f"{out}/checks.json")) if os.path.exists(f"{out}/checks.json") else {"links": {}}
    bad = {u for u, c in checks["links"].items() if not c["ok"]}

    dead, sections, nav = [], [], ['<a href="#sketches">FM-1 sketches</a>']
    for s in data["sections"]:
        live = s["id"] != "missing"
        things = []
        for t in s["things"]:
            t["links"] = [x for x in t.get("links", []) if x[1] not in bad]
            if live and t["url"] in bad:
                dead.append(dict(t, line=t["line"] + " Its page did not load at the last check."))
            else:
                things.append(t)
        if not live:
            things = dead + things
        rows = "\n".join(item(t, shots, live) for t in things)
        sections.append(f'<section id="{s["id"]}"><h2>{e(s["title"])}</h2>\n<p class="note">{e(s["note"])}</p>\n'
                        f"<ul>\n{rows}\n</ul></section>")
        nav.append(f'<a href="#{s["id"]}">{e(s["title"])}</a>')

    sketches = json.dumps(data["sketches"], ensure_ascii=False).replace("<", "\\u003c")
    for mark, text in (("<!--NAV-->", "\n".join(nav)), ("<!--SECTIONS-->", "\n".join(sections)),
                       ("<!--CHECKED-->", e(checks.get("at", "never"))), ("/*SKETCHES*/{}", sketches)):
        assert page.count(mark) == 1, mark
        page = page.replace(mark, text)
    with open(f"{out}/index.html.new", "w") as f:
        f.write(page)
    os.replace(f"{out}/index.html.new", f"{out}/index.html")
    # /tm/toys/sketch/ is an easy address to guess, and was a 404
    os.makedirs(f"{out}/sketch", exist_ok=True)
    with open(f"{out}/sketch/index.html", "w") as f:
        f.write('<!doctype html><meta charset="utf-8"><meta http-equiv="refresh" content="0;url=../#sketches">'
                '<title>All the toys</title><p><a href="../#sketches">All the toys</a></p>\n')
    print(f"{out}/index.html: {sum(len(s['things']) for s in data['sections'])} things, {len(dead)} not loading")


if __name__ == "__main__":
    main(sys.argv[1].rstrip("/"))
