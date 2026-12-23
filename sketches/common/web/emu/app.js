// SPDX-License-Identifier: MPL-2.0
// What each key, button and knob does now, written on the drawn FM-1. The toy says it (web_labels() in its app.c), a line a control:
//   KIND INDEX STATE WORDS     KIND: w white key, k black key (0 is the first), b button (plat.h's B_*), e knob (EN_*)
//                              STATE: 0 off or empty, 1 on, 2 on or off, and the one in hand;  | in WORDS starts a new line
// It uses the page's own `panel` and `keys` (fm1-base/web/emu/index.html).
const KEY = "sk-key-labels";
const shown = new Map();
let last = "", on = true;
try { on = localStorage.getItem(KEY) !== "off"; } catch { /* a private window */ }

function place(kind, i) {                             // the control, the middle of its first line, how wide, its size and ink
  if (kind === "w" || kind === "k") {
    const c = panel.keys[(kind === "w" ? PANEL_WHITE_K : PANEL_BLACK_K)[i]];
    if (!c) return null;
    const b = c.g.querySelector(".keyface").getBBox();
    return { c, x: b.x + b.width / 2, y: b.y + (kind === "w" ? 34 : 32), w: b.width - 5, size: 12.5, ink: "#17181a" };
  }
  if (kind === "b") {
    const c = panel.buttons[i];
    if (!c) return null;
    const b = c.g.querySelector(".btnface").getBBox(), oct = b.width > 60;
    return { c, x: b.x + b.width / 2, y: b.y + b.height - (oct ? 5 : 6), w: b.width - 5, size: 11, ink: "#ffd9a0", button: true };
  }
  const c = panel.byRole[i];
  return c ? { c, x: c.x, y: c.y + c.r + (c.r < 24 ? 19 : 18), w: 96, size: 13, ink: "#ffd9a0" } : null;
}

function write(kind, i, state, words) {
  const id = kind + i, lines = words.split("|"), was = shown.get(id);
  if (was && was.words === words && was.state === state) return;
  if (was) was.t.remove();
  const p = place(kind, i);
  if (!p) return;
  const t = panel.el("text", { x: p.x, y: p.y, "text-anchor": "middle", "font-family": "'Barlow Semi Condensed', 'Arial Narrow', Arial, sans-serif",
    "font-weight": state ? 700 : 500, fill: p.ink, class: "says" + (p.button ? " onbutton" : ""), opacity: state ? 1 : .72, "pointer-events": "none" }, p.c.g);
  if (state === 2) t.setAttribute("text-decoration", "underline");
  lines.forEach((s, k) => {
    const l = panel.el("tspan", { x: p.x, dy: k ? p.size + 2 : 0, "font-size": p.size }, t);
    l.textContent = s;
    const w = l.getComputedTextLength();
    if (w > p.w) l.setAttribute("font-size", (p.size * p.w / w).toFixed(2));
  });
  shown.set(id, { t, words, state, c: p.c });
  if (p.c.hit) {                                      // a screen reader hears it too; the page adds "lit" to c.name itself
    p.c.plain = p.c.plain || p.c.name;
    p.c.name = words ? `${p.c.plain}: ${words.replace(/\|/g, " ").toLowerCase()}` : p.c.plain;
    p.c.hit.setAttribute("aria-label", p.c.name + (p.c.light ? `, ${p.c.light}` : ""));
    p.c.hit.title = p.c.name;
  }
}

function draw() {
  document.documentElement.classList.toggle("no-says", !on);
  for (const line of last.split("\n")) {
    const m = /^([wkbe])(\d+) (\d) (.*)$/.exec(line);
    if (m) write(m[1], +m[2], +m[3], m[4]);
  }
}

// Holding a key, where the page loses count (lf1m's session of 2026-12-23: a key held for four seconds went down once more by itself as
// it was let go). Shift-click or right-click still keeps a key down on purpose.
function holding() {
  const down = new Map(), device = document.getElementById("device");   // each pointer that is down, and the key or button it went down on
  addEventListener("pointerdown", (e) =>
    down.set(e.pointerId, [...panel.keys, ...panel.buttons].find((c) => c && c.hit && c.hit.contains(e.target))), true);
  for (const what of ["pointerup", "pointercancel"]) addEventListener(what, (e) => {
    const c = down.get(e.pointerId);
    down.delete(e.pointerId);
    // the page takes a click over two seconds after its press for a screen reader's, and presses the key again: so count from here
    if (c) c.pointerAt = performance.now();
  }, true);
  addEventListener("pointermove", (e) => {            // the mouse has no button down any more, and nobody said so
    if (e.pointerType !== "mouse" || e.buttons || !down.delete(e.pointerId)) return;
    device.dispatchEvent(new PointerEvent("pointercancel", { pointerId: e.pointerId, pointerType: "mouse", bubbles: true }));
  }, true);
  addEventListener("keydown", (e) => {                // a Mac tells nobody that a letter is let go while Cmd is down: let go of all, as
    if (e.key === "Meta") dispatchEvent(new Event("blur"));   // when the window loses the keyboard
  }, true);
}

export function attach() {
  holding();
  const css = document.createElement("style");
  css.textContent = ".no-says .says { display: none; } .lit .says.onbutton { fill: #2a140a; }\n" +
    "html:not(.no-says) .has-says text.btn { transform: translateY(-8px); }";
  document.head.appendChild(css);
}

export function message(m) {
  if (m.labels === undefined) return;
  const first = !last;
  last = m.labels;
  draw();
  if (first) {                                        // this toy has them, so the page gets its switch
    for (const b of panel.buttons) if (b && shown.has("b" + b.bit)) b.g.classList.add("has-says");
    const l = document.createElement("label"), box = document.createElement("input");
    l.className = "keys";
    box.type = "checkbox";
    box.id = "key-labels";
    box.checked = on;
    box.addEventListener("change", () => {
      on = box.checked;
      try { localStorage.setItem(KEY, on ? "on" : "off"); } catch { /* this visit only */ }
      draw();
    });
    l.append(box, " What each key does");
    document.getElementById("shortcuts").closest("label").after(l);
  }
}
