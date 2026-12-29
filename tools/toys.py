#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""All the toys: one page that lists every techno and audio-visual thing, served at /tm/toys/.

    python3 tools/toys.py site/toys

Reads toys/toys.json (what there is), toys/page.html (how it looks) and, beside the page, checks.json and shots/
(what tools/toys_check.mjs found). A thing whose link failed its last check moves to the last section and says so.
The FM-1 sketches are not in the list: the page reads them from ../sketch/ when it opens.
Made from a branch that hasn't got everything on main yet, it takes what is missing, and what main has reworded since the
branch began, from origin/main's list as last fetched: publishing one toy never sets another's entry back.
"""
import glob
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


def listed(ref):
    """toys.json as it is in a commit, or None"""
    got = subprocess.run(["git", "-C", HERE, "show", f"{ref}:toys/toys.json"], capture_output=True, text=True)
    return None if got.returncode else json.loads(got.stdout)


def with_mains(data):
    """data, with what only origin/main's list has, and main's words where this branch has not changed its own"""
    mains = listed("origin/main")
    if not mains:
        print("no origin/main to compare with: only this checkout's list")
        return data
    since = subprocess.run(["git", "-C", HERE, "merge-base", "HEAD", "origin/main"], capture_output=True, text=True).stdout.strip()
    base = listed(since) or {"sections": [], "sketches": {}}
    was = {t["id"]: t for s in base["sections"] for t in s["things"]}
    ours = {s["id"]: s for s in data["sections"]}
    have = {t["id"]: t for s in data["sections"] for t in s["things"]}
    for s in mains["sections"]:
        for i, t in enumerate(s["things"]):
            mine = have.get(t["id"])
            if mine is None and s["id"] in ours:
                ours[s["id"]]["things"].insert(i, t)
                print(f"from main: {t['name']}")
            elif mine and mine != t and mine == was.get(t["id"]):
                mine.clear()
                mine.update(t)
                print(f"main's words: {t['name']}")
    for n, m in mains["sketches"].items():
        if n not in data["sketches"] or data["sketches"][n] == base["sketches"].get(n):
            data["sketches"][n] = m
    return data


def versions(data, out):
    """a toy with a page for a phone (../pocket/NAME/) or for a coffee table: its cards lead to each other"""
    for t in [t for s in data["sections"] for t in s["things"] if t["id"].startswith("pocket-")]:
        name = t["id"][len("pocket-"):]
        data["sketches"].setdefault(name, {}).setdefault("links", []).append(["Phone version", t["url"]])
        if os.path.isdir(f"{HERE}/sketches/{name}") or os.path.isdir(f"{out}/../sketch/{name}"):  # HANDS has no sketch of its own
            t.setdefault("links", []).append(["FM-1 version", f"../sketch/{name}/"])
    for f in sorted(glob.glob(f"{out}/../coffee/toys/*.wasm")):
        name = os.path.basename(f)[:-len(".wasm")]
        data["sketches"].setdefault(name, {}).setdefault("links", []).append(["Coffee table version", f"../coffee/?toy={name}"])


def main(out):
    data = with_mains(json.load(open(f"{HERE}/toys/toys.json")))
    versions(data, out)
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
