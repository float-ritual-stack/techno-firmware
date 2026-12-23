# SPDX-License-Identifier: MPL-2.0
"""Says on a sketch's page which build it is, so nobody plays an old one while hearing about a new one.

  sketch_stamp.py stamp DIR NAME COMMIT   on a freshly made page (tools/preview_sketch.sh)
  sketch_stamp.py up DIR                  sets the time it went up to now (tools/sketch_publish.sh, just before the swap)

NAME is the plain name in sketches/SKETCH/BUILD_NAME: change it with every build someone is meant to hear.
The page (fm1-base's web/emu/index.html, which is not edited there) gets a line over the panel with the name and the time in
Toronto, the same in the first line of a copied session, and under the panel a link when build.json names another build. It
never reloads a page that is playing. What it loads is asked for by build, so a browser's cache cannot mix two builds."""
import hashlib
import json
import re
import sys
from datetime import datetime, timezone
from pathlib import Path
from zoneinfo import ZoneInfo

OPEN, CLOSE = "/*build*/", "/*end build*/"

JS = r"""
// ---------------------------------------------------------------- which build this is (tools/sketch_stamp.py)
const BUILD = @INFO@;
(() => {
  const line = $("build-line"), newer = $("build-newer");
  line.textContent = `This is “${BUILD.name}”, up since ${BUILD.when} (Toronto).`;
  const fresh = async () => {                    // past the browser's cache, then the page again
    try { await fetch(location.pathname, { cache: "reload" }); } catch { /* offline: the reload will say so */ }
    location.reload();
  };
  // once for each build, so a page that cannot be refreshed does not reload for ever
  const freshOnce = (id) => {
    try {
      if (sessionStorage.getItem("sk-fresh") === id) return false;
      sessionStorage.setItem("sk-fresh", id);
    } catch { return false; }
    fresh();
    return true;
  };
  const off = () => !node && !$("go").disabled;  // not switched on, nor starting
  let first = true;
  async function look() {
    let now;
    try {
      const r = await fetch("build.json", { cache: "no-store" });
      if (!r.ok) return;
      now = await r.json();
    } catch { return; }
    const opening = first;
    first = false;
    if (!now.id || now.id === BUILD.id) { newer.hidden = true; return; }
    if (opening && off() && freshOnce(now.id)) return;    // the browser opened an old copy: nothing is playing yet
    newer.textContent = `A newer build is up: “${now.name}”, ${now.when} (Toronto). `;
    const a = document.createElement("a");
    a.href = location.pathname;
    a.textContent = "Reload to hear it";
    a.addEventListener("click", (e) => { e.preventDefault(); fresh(); });
    newer.append(a);
    newer.hidden = false;
  }
  look();
  setInterval(look, 60000);
  document.addEventListener("visibilitychange", () => { if (!document.hidden) look(); });
  // switched on after the page was replaced: the sound that came back is not the one this page names
  BUILD.check = async (wasm) => {
    if (!globalThis.crypto || !crypto.subtle) return wasm;
    const h = [...new Uint8Array(await crypto.subtle.digest("SHA-256", wasm))].map((b) => b.toString(16).padStart(2, "0")).join("");
    if (h === BUILD.wasm) return wasm;
    if (freshOnce(h)) await new Promise(() => {});
    throw new Error("the page and its sound are from two builds; reload the page");
  };
})();
"""


def info_text(info):
    return OPEN + json.dumps(info, ensure_ascii=False).replace("<", "\\u003c") + CLOSE


def when(t):
    t = t.astimezone(ZoneInfo("America/Toronto"))
    return f"{t:%a} {t.day} {t:%b}, {t.hour % 12 or 12}:{t:%M %p}"


def once(s, old, new):
    if s.count(old) != 1:
        raise SystemExit(f"sketch_stamp: {s.count(old)} of {old!r} on the page, not 1")
    return s.replace(old, new)


def write(d, info):
    (d / "build.json").write_text(json.dumps(info, ensure_ascii=False) + "\n", encoding="utf-8")
    (d / "published.txt").write_text(f"{info['name']} ({info['commit']}), {info['when']} Toronto\n", encoding="utf-8")


def stamp(d, name, commit):
    page = d / "index.html"
    s = page.read_text(encoding="utf-8")
    now = datetime.now(timezone.utc)
    wasm = hashlib.sha256((d / "app.wasm").read_bytes()).hexdigest()
    # the page's own text counts too: a build that changes only the page is another build
    bid = hashlib.sha256(f"{name}\n{commit}\n{wasm}\n{s}".encode()).hexdigest()[:12]
    info = {"id": bid, "name": name, "commit": commit, "wasm": wasm, "when": when(now), "up": now.isoformat(timespec="seconds")}
    v = "?b=" + bid
    s = once(s, '<div class="devicebox">', '<p id="build-line" style="margin:0 0 .6rem;color:var(--muted)"></p>\n<div class="devicebox">')
    s = once(s, '<div class="bar">', '<p id="build-newer" role="status" style="margin:.9rem 0 0;font-weight:600" hidden></p>\n<div class="bar">')
    s = once(s, 'new Date().toISOString() + ", " + navigator.userAgent',
             'new Date().toISOString() + ", build \\"" + BUILD.name + "\\" (" + BUILD.commit + "), up since " + BUILD.when'
             ' + " Toronto, " + navigator.userAgent')
    s = once(s, 'fetch("app.wasm")', f'fetch("app.wasm{v}")')
    s = once(s, "return r.arrayBuffer(); })", "return r.arrayBuffer(); }).then(BUILD.check)")
    for f in ('addModule("app_worklet.js")', 'addModule("worklet.js")', 'import("./app.js")', 'import("./reader/words.js")',
              'import("./reader/tts.js")'):
        s = once(s, f, f.replace('.js"', f'.js{v}"'))
    s = once(s, '$("go").addEventListener("click", switchOn);',
             '$("go").addEventListener("click", switchOn);' + JS.replace("@INFO@", info_text(info)))
    for js in d.glob("*.js"):                      # what those load in turn: parts/
        t = js.read_text(encoding="utf-8")
        u = re.sub(r'((?:import|from)\s+")(\./[^"?]+\.js)"', lambda m: f'{m[1]}{m[2]}{v}"', t)
        if u != t:
            js.write_text(u, encoding="utf-8")
    page.write_text(s, encoding="utf-8")
    write(d, info)


def up(d):
    now = datetime.now(timezone.utc)
    info = json.loads((d / "build.json").read_text(encoding="utf-8"))
    page = d / "index.html"
    s = page.read_text(encoding="utf-8")
    old = info_text(info)
    info.update(when=when(now), up=now.isoformat(timespec="seconds"))
    page.write_text(once(s, old, info_text(info)), encoding="utf-8")
    write(d, info)


if len(sys.argv) == 5 and sys.argv[1] == "stamp":
    stamp(Path(sys.argv[2]), sys.argv[3], sys.argv[4])
elif len(sys.argv) == 3 and sys.argv[1] == "up":
    up(Path(sys.argv[2]))
else:
    raise SystemExit(__doc__)
