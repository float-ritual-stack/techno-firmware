// SPDX-License-Identifier: MPL-2.0
// Room for the picture, on a phone. lf1m, 2027-01-02: "can we make the playlist section a drawr or something that can be hid so there's more room for
// the visuals, i still want it to be easy to access so like a swipe up or something". The scene and its takes are a drawer: shut, it is one strip with
// their names. And the same strip puts a mode's dials away, or back. Both stay as they were left. A wide window has room for all of it, always.
/** @typedef {{ drawer?: boolean, tucked?: number, [more: string]: any }} Kept */
/** @typedef {{ $: (id: string) => HTMLElement, el: (tag: string, text?: string, props?: object) => HTMLElement, hand: (on: HTMLElement, h: object) => void, kept: Kept, keep: () => void, note: (what: string, how: string) => void, scene: (by: number) => void, moved: () => void, hush: () => void }} With */
const ENOUGH = 18, ASIDE = 30, TAP = 14;                     // px: up or down and it goes, without waiting for the finger to lift; sideways, the next scene; and what is still a tap

/** @param {With} w */
export function drawer({ $, el, hand, kept, keep, note, scene, moved, hush }) {
  const body = document.body, name = el("span", "", { className: "big" }), take = el("span", "", { className: "cap" });
  let mode = -1;
  $("fold").prepend(name, take);
  const tucks = () => mode >= 0 && mode < 3;                 // (Performance has its pads, and nothing to put away)
  function show() {
    const open = !!kept.drawer, away = tucks() && !!((kept.tucked ?? 0) >> mode & 1);
    body.classList.toggle("drawn", open); body.classList.toggle("tucked", away);
    $("fold").ariaExpanded = String(open);
    $("tuck").hidden = !tucks(); $("tuck").ariaPressed = String(away); $("tuck").textContent = away ? "Show dials" : "Hide dials";
    moved();
  }
  /** @param {boolean} on */
  function pull(on) {
    if (on === !!kept.drawer) return;
    const at = document.activeElement;
    kept.drawer = on; keep(); note("drawer", on ? "open" : "shut"); show();
    if (at === $("fold") || at === $("shutit")) $(on ? "shutit" : "fold").focus();      // (a keyboard goes on from there)
  }
  /* up or down, begun on any of it or on the bar under it: what is under the finger there is not pressed then */
  for (const on of [$("scene"), $("bar")]) {
    /** @type {{ id: number, x: number, y: number } | null} */ let from = null;
    let went = false;
    on.addEventListener("pointerdown", (e) => { went = false; from = e.isPrimary && ($("strip").clientWidth || $("shutit").clientWidth) ? { id: e.pointerId, x: e.clientX, y: e.clientY } : null; });
    on.addEventListener("pointermove", (e) => {
      if (!from || e.pointerId !== from.id || (e.pointerType === "mouse" && !e.buttons)) return;
      const y = e.clientY - from.y;
      if (Math.abs(y) < ENOUGH || Math.abs(y) < 1.2 * Math.abs(e.clientX - from.x)) return;
      from = null; went = true; pull(y < 0);
    });
    on.addEventListener("click", (e) => { if (went && e.detail) { e.stopPropagation(); e.preventDefault(); } went = false; }, true);
  }
  hand($("fold"), { up: (/** @type {{ x: number, x0: number, far: number }} */ f, /** @type {boolean} */ lost) => { const d = f.x - f.x0; if (lost) return; if (f.far < TAP) pull(true); else if (Math.abs(d) > ASIDE && !kept.drawer) scene(d < 0 ? 1 : -1); } });
  $("fold").onclick = (e) => { if (!e.detail) pull(true); };   // (from a keyboard)
  $("shutit").onclick = () => pull(false);
  $("tuck").onclick = () => { hush(); kept.tucked = (kept.tucked ?? 0) ^ 1 << mode; keep(); note("dials", kept.tucked >> mode & 1 ? "away" : "back"); show(); };
  return {
    /** the names, as they stand; soon: it is on its way @param {string} s @param {string} t @param {boolean} soon */
    says(s, t, soon) { if (name.textContent !== s) name.textContent = s; if (take.textContent !== t) take.textContent = t; take.classList.toggle("soon", soon); $("fold").ariaLabel = `${s}, ${t}. Show the scene's takes`; },
    /** @param {number} m */
    enter(m) { mode = m; show(); },
  };
}
