// SPDX-License-Identifier: MPL-2.0
// PRISM's interface: projected path and explicit controls. No audio clock, trigger, or mutable musical state here.
import { $, BUILD, COLOR, S, buttons, it, engine, name, press, still } from "./state.js";
COLOR.splice(0, 7, "#ff9b72", "#c2f875", "#bfa3ff", "#ffd677", "#9baeff", "#76e0d1", "#c2f875");
await import("./page.js");
const ways = ["Right", "Left", "Down", "Up", "Snake", "Zigzag", "Spiral", "Slant"];
const sides = ["All six", "Pairs", "In sequence", "Around"];
let tracing = false;
const panel = (/** @type {string} */ id, /** @type {boolean} */ on) => {
  $(id).hidden = !on;
  if (on) for (const other of ["settings", "guide"]) if (other !== id) $(other).hidden = true;
};
press($("routes"), () => panel("settings", $("settings").hidden));
press($("close-settings"), () => panel("settings", false));
press($("help"), () => panel("guide", $("guide").hidden));
press($("close-help"), () => panel("guide", false));
press($("trace"), () => { tracing = !tracing; $("trace").ariaPressed = String(tracing); });
press($("rotate"), () => { if (it.st) it.face = (it.face + 1) % 6; });
buttons("cubes").forEach(b => b.addEventListener("pointerup", () => { panel("settings", false); panel("guide", false); }));
const route = $("route-drawing"), line = /** @type {SVGPolylineElement} */ (route.querySelector("polyline"));
const dots = /** @type {SVGGElement} */ (route.querySelector("g")), ns = "http://www.w3.org/2000/svg";
const heads = Array.from({length: 6}, () => {
  const e = document.createElementNS(ns, "circle"); e.setAttribute("r", "4"); dots.append(e); return e;
});
const start = document.createElementNS(ns, "text"); start.textContent = "01"; dots.append(start);
const put = (/** @type {string} */ id, /** @type {string} */ value) => { const e = $(id); if (e.textContent !== value) e.textContent = value; };
let routeKey = "", /** @type {number[]} */ order = [];
function path(/** @type {Float32Array} */ s) {
  route.style.visibility = tracing && it.under !== 2 ? "visible" : "hidden";
  if (!tracing || !it.cube || it.under === 2) return;
  const c = it.cube, rect = $("c").getBoundingClientRect(); route.setAttribute("viewBox", `0 0 ${rect.width} ${rect.height}`);
  const key = `${s[S.WAY]},${s[S.SIDES]},${it.face}`;
  if (key !== routeKey) {
    routeKey = key; order = Array.from({length: 16}, (_, i) => engine().th_route_cell(s[S.WAY], s[S.SIDES], it.face, i));
  }
  const points = order.map(p => c.shown(c.point(it.face, (p & 3) + .5, (p >> 2) + .5)));
  line.setAttribute("points", points.map(p => `${p.x},${p.y}`).join(" "));
  start.setAttribute("x", String(points[0].x + 8)); start.setAttribute("y", String(points[0].y - 8));
  const visible = new Set(c.sides().map(q => q.f));
  heads.forEach((e, i) => {
    const cell = s[S.HEADS + i], face = cell >> 4;
    e.style.display = cell >= 0 && visible.has(face) ? "" : "none";
    if (cell < 0) return;
    const p = c.shown(c.point(face, (cell & 3) + .5, ((cell & 15) >> 2) + .5));
    e.setAttribute("cx", String(p.x)); e.setAttribute("cy", String(p.y));
  });
}
// A second view of the same state: the six faces at a glance, useful on a wider screen.
const overview = document.createElement("section"); overview.className = "overview"; overview.ariaLabel = "All six patterns";
overview.innerHTML = '<div class="overview-title"><span>THE WHOLE CUBE</span><span>16 STEPS / FACE</span></div>';
const cards = document.createElement("div"); cards.className = "face-cards"; overview.append(cards);
/** @type {HTMLElement} */ (document.querySelector(".console")).prepend(overview);
const faces = Array.from({length: 6}, (_, f) => {
  const b = document.createElement("button"); b.style.setProperty("--face", COLOR[f]); b.ariaLabel = `View face ${f + 1}`;
  const label = document.createElement("span"); label.className = "face-name";
  const grid = document.createElement("span"); grid.className = "mini-grid";
  const tiles = Array.from({length: 16}, () => { const e = document.createElement("i"); grid.append(e); return e; });
  b.append(label, grid); cards.append(b); press(b, () => { if (it.st) it.face = f; });
  return {b, label, tiles};
});
function overviewPaint(/** @type {Float32Array} */ s) {
  if (!overview.offsetWidth) return;
  const reading = new Set(s.subarray(S.HEADS, S.HEADS + 6));
  faces.forEach(({b, label, tiles}, f) => {
    b.classList.toggle("selected", f === it.face); b.ariaPressed = String(f === it.face);
    label.textContent = `0${f + 1} / ${name(f)}`;
    tiles.forEach((tile, i) => {
      const cell = f * 16 + i;
      tile.classList.toggle("lit", !!s[S.CELL + cell]); tile.classList.toggle("read", reading.has(cell));
      tile.style.setProperty("--face", COLOR[s[S.LIVES + cell]]);
    });
  });
}
let last = 0;
function paint(/** @type {number} */ t) {
  requestAnimationFrame(paint);
  if (document.hidden || t - last < 50 || !it.st) return;
  last = t; const s = it.st;
  put("face-title", `${String(it.face + 1).padStart(2, "0")} / ${name(it.face).toUpperCase()}`);
  put("route-name", `${ways[s[S.WAY]]} · ${sides[s[S.SIDES]]}`);
  put("drift-summary", `${s[S.WHO] ? "IN TURN" : "TOGETHER"} / ${["BAR", "BEAT", "HIT"][s[S.WHEN]]}`);
  put("transport-led", it.playing ? `● ${String((s[S.STEP] >> 2) + 1).padStart(2, "0")} / 04` : "○ STANDBY");
  const moving = s.subarray(S.SPIN, S.SPIN + 12).filter(Boolean).length;
  let status = "KICK OUTSIDE THE CUBE";
  if (s[S.DRIFT]) status = moving ? `${moving} ROW${moving === 1 ? "" : "S"} IN DRIFT` : "FLICK A ROW TO START DRIFT";
  put("ownership", status); path(s); overviewPaint(s);
}
requestAnimationFrame(paint);
document.body.dataset.build = BUILD;
if (still.matches) document.body.classList.add("still");
