// SPDX-License-Identifier: MPL-2.0
// The fingers on the glass, on TENEMENT's page and HANDS'. Each has a number the engine knows it by; one the phone has lost is let go of.
// A phone can also lose a finger that is still there and give it back some 17 ms later, over and over: lf1m's walk home of 2027-01-01 has 177 touches on
// HANDS' pads that were 59 fingers. So a pad (`mends`) waits a moment before it believes a lift, and a touch that lands where the last one left is the same finger.
/** @typedef {{ n: number, id: number, on: HTMLElement, hit: HTMLElement, x0: number, y0: number, x: number, y: number, t: number, last: number, ended: number, far: number, box: DOMRect, h: Hand, due?: number, timer?: number, [more: string]: any }} Finger */
/** @typedef {{ mends?: boolean, down?: (f: Finger) => void, move?: (f: Finger) => void, up?: (f: Finger, lost: boolean) => void }} Hand */
const NEAR = 24, SOON = 40, LATER = 80, QUICK = 200;   // px; ms to wait: after a quick tap (two taps stay two), after a longer touch, and what a quick one is

/** @param {() => boolean} ready  whether a touch counts yet */
export function touches(ready) {
  /** @type {Map<number, Finger>} */
  const fingers = new Map();
  /** @param {Finger} f @param {boolean} lost */
  const lift = (f, lost) => { if (fingers.get(f.id) !== f) return; fingers.delete(f.id); clearTimeout(f.due); clearTimeout(f.timer); f.h.up?.(f, lost); };
  /** the phone says it has gone @param {Finger} f @param {boolean} lost @param {string} type */
  const left = (f, lost, type) => {
    if (f.due) return;
    f.ended = performance.now();
    if (!f.h.mends || type === "mouse") lift(f, lost);
    else f.due = window.setTimeout(() => lift(f, lost), f.ended - f.t < QUICK ? SOON : LATER);
  };
  /** @param {Finger} f @param {PointerEvent} e */
  const moved = (f, e) => { f.x = e.clientX; f.y = e.clientY; f.far = Math.max(f.far, Math.hypot(f.x - f.x0, f.y - f.y0)); f.h.move?.(f); };
  /** @param {HTMLElement} on @param {PointerEvent} e */
  const take = (on, e) => { try { on.setPointerCapture(e.pointerId); } catch { /* it goes on without */ } };
  /** the finger that was here a moment ago, if this is it again @param {HTMLElement} on @param {PointerEvent} e */
  const again = (on, e) => {
    const was = [...fingers.values()].filter((f) => f.due && f.on === on), f = was.find((o) => Math.hypot(o.x - e.clientX, o.y - e.clientY) < NEAR);
    if (!f) { for (const o of was) lift(o, false); return false; }
    clearTimeout(f.due); f.due = undefined; fingers.delete(f.id);
    f.id = e.pointerId; f.last = performance.now(); fingers.set(f.id, f); take(on, e); moved(f, e);
    return true;
  };
  /** @param {HTMLElement | null} node @param {Hand} h */
  function hand(node, h) {
    const on = /** @type {HTMLElement} */ (node);
    on.addEventListener("touchstart", (e) => { if (e.cancelable) e.preventDefault(); }, { passive: false });   // no click after it: a phone may give that to the button next door
    on.addEventListener("pointerdown", (e) => {
      if (!ready() || (e.pointerType === "mouse" && e.button)) return;
      e.preventDefault();
      if (again(on, e)) return;
      const same = fingers.get(e.pointerId), t = performance.now();
      if (same) lift(same, true);
      let n = 0; while ([...fingers.values()].some((f) => f.n === n)) n++;
      const f = { h, n, id: e.pointerId, on, x0: e.clientX, y0: e.clientY, x: e.clientX, y: e.clientY, t, last: t, ended: 0, far: 0, box: on.getBoundingClientRect(), hit: /** @type {HTMLElement} */ (e.target) };
      take(on, e);
      fingers.set(e.pointerId, f);
      h.down?.(f);
    });
  }
  addEventListener("pointermove", (e) => { const f = fingers.get(e.pointerId); if (!f || f.due) return; if (e.pointerType === "mouse" && !e.buttons) lift(f, true); else moved(f, e); });
  for (const t of /** @type {const} */ (["pointerup", "pointercancel"])) addEventListener(t, (e) => { const f = fingers.get(e.pointerId); if (f) left(f, t === "pointercancel", e.pointerType); });
  addEventListener("touchend", (e) => { if (!e.touches.length) setTimeout(() => { for (const f of fingers.values()) if (performance.now() - f.last > 80 && !document.hidden) left(f, true, "touch"); }, 60); });
  const gone = () => { for (const f of fingers.values()) lift(f, true); };
  addEventListener("blur", gone); document.addEventListener("visibilitychange", () => { if (document.hidden) gone(); });
  return { fingers, hand, lift, gone };
}
