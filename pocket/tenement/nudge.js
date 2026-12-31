// SPDX-License-Identifier: MPL-2.0
// How a loop leaves room for the preset, on TENEMENT's page and HANDS' (hands.h, hd_nudge): HOW MUCH of it there is and how often, the row of its
// steps with some of them skipped, and the line under the two pads that puts a dot back on the preset's spot or holds one for a whole loop.
const U = (n) => `calc(${n} * var(--u))`;
const CSS = `
.steps { flex: none; display: flex; align-items: center; height: ${U(34)}; border-top: 1px solid var(--rim); }
.steps .who { width: ${U(78)}; padding-left: ${U(12)}; flex: none; line-height: 1.25; } .steps .who span { display: block; color: var(--sand); font-size: ${U(9.5)}; }
.steps .cells { flex: 1; min-width: 0; height: 100%; display: flex; touch-action: none; cursor: pointer; } .steps .cells button { flex: 1; min-width: 0; height: 100%; padding: ${U(10)} 1px; touch-action: none; }
.steps .cells i { display: block; height: 100%; background: var(--sand); pointer-events: none; } .steps .bar1 { border-left: 1px solid var(--rim); }
.steps .out i { background: none; box-shadow: inset 0 0 0 1px #746c7c; } .steps .some i { background: linear-gradient(90deg, var(--sand) 50%, transparent 0); box-shadow: inset 0 0 0 1px #746c7c; } .steps .now i { background: var(--ac); } .steps .now.out i { background: none; box-shadow: inset 0 0 0 1px var(--ac); }
.steps .x { width: ${U(40)}; height: 100%; flex: none; color: var(--sand); font-size: ${U(17)}; visibility: hidden; } .steps .x.can { visibility: visible; }
#pick > div.much { grid-auto-columns: 1fr; gap: ${U(14)}; min-height: ${U(40)}; }
.spots { flex: none; display: flex; gap: ${U(5)}; } .spots button { flex: 1 1 auto; padding: 0; min-width: 0; height: ${U(34)}; font-size: ${U(11)}; line-height: 1; text-align: center; white-space: nowrap; box-shadow: inset 0 0 0 1px var(--rim); color: var(--sand); } .spots .can { color: var(--pale); box-shadow: inset 0 0 0 1px var(--sand); } .spots button:active { background: var(--pale); color: var(--ground); }`;
let styled = false;
const style = (el) => { if (!styled) document.head.append(el("style", CSS)); styled = true; };
const size = (bars) => (bars <= 1 ? 1 : bars <= 2 ? 2 : bars <= 4 ? 4 : bars <= 8 ? 8 : 16), LONG = { 1: "a 16th", 2: "an 8th", 4: "a beat", 8: "half a bar", 16: "a bar" };   // hands.h's hd_cell

/* the open loop's steps: tapped or drawn over, they are skipped, and the preset plays there. now(): { bars, at, sounds, holes, any }; set(from, to, out): in 16ths; mark: a step UNDO can take back */
export function steps({ el, put, hand, now, set, mark, say }) {
  style(el);
  const n = el("div", "", { className: "steps", hidden: true }), who = el("div", "Steps", { className: "who" }), sub = el("span"), cells = el("div", "", { className: "cells" }), x = el("button", "\u00d7", { className: "x", ariaLabel: "Play every step again" });
  who.append(sub); n.append(who, cells, x); cells.setAttribute("role", "group"); cells.ariaLabel = "The loop's steps: tap one to skip it";
  let made = 0, holes = [];
  const is = (k) => { const s = size(made); let c = 0; for (let i = k * s; i < (k + 1) * s; i++) c += holes[i >> 4] >> (i & 15) & 1; return c === s ? 1 : c ? 2 : 0; };
  const put1 = (k, out) => { const s = size(made); for (let i = k * s; i < (k + 1) * s; i++) holes[i >> 4] = out ? holes[i >> 4] | 1 << (i & 15) : holes[i >> 4] & ~(1 << (i & 15)); set(k * s, (k + 1) * s, out); paint(); };
  const tells = () => { const c = [...cells.children].filter((_, k) => is(k)).length; say(c ? `${c} step${c > 1 ? "s" : ""} skipped: the preset plays there. A step is ${LONG[size(made)]}` : "Every step plays again"); };
  const paint = () => { let c = 0; [...cells.children].forEach((b, k) => { const v = is(k); c += !!v; b.classList.toggle("out", v === 1); b.classList.toggle("some", v === 2); b.ariaPressed = String(!v); }); put(sub, c ? `${c} skipped` : "all play"); x.classList.toggle("can", !!c); };
  x.onclick = () => { mark(); holes.fill(0); set(0, 256, 0); paint(); tells(); };
  hand(cells, {
    down: (f) => { f.cells = cells.getBoundingClientRect(); f.k = Math.min(cells.children.length - 1, Math.max(0, Math.floor((f.x - f.cells.left) / f.cells.width * cells.children.length))); mark(); put1(f.k, f.out = is(f.k) === 1 ? 0 : 1); },
    move: (f) => { const k = Math.min(cells.children.length - 1, Math.max(0, Math.floor((f.x - f.cells.left) / f.cells.width * cells.children.length))); while (f.k !== k) put1(f.k += Math.sign(k - f.k), f.out); },
    up: () => tells(),
  });
  n.sync = () => {
    const { bars, any, holes: h } = now();
    n.hidden = !any; if (!any) return;
    if (bars !== made) {
      made = bars;
      const s = size(bars), many = 16 * bars / s;
      cells.replaceChildren(...Array.from({ length: many }, (_, k) => { const b = el("button", "", { className: k && k * s % 16 === 0 && s < 16 ? "bar1" : "", ariaLabel: `Step ${k + 1}` }); b.append(el("i")); b.onkeydown = (e) => { if (e.key !== "Enter" && e.key !== " ") return; e.preventDefault(); mark(); put1(k, is(k) === 1 ? 0 : 1); tells(); }; return b; }));
    }
    holes = [...h]; paint();
  };
  n.move = () => { if (n.hidden) return; const { at, sounds } = now(), k = sounds ? Math.floor(at * cells.children.length) : -1; [...cells.children].forEach((b, i) => b.classList.toggle("now", i === k)); };
  return n;
}

/* what its button says, of an AMOUNT and a CHANCE */
export const muchIs = (amount, chance) => (chance >= 100 ? `${amount}%` : amount >= 100 ? `${chance}% luck` : `${amount}%, ${chance}%`);
const ROLL = [[1, "Each beat"], [0, "Each bar"], [2, "Each round"]];
/* its page: two dials, how often it is asked, and words. slide(read, set): the page's own slider. now(): { amount, chance, roll } */
export function much({ el, pressed, slide, now, set, roll }) {
  style(el);
  const dials = el("div", "", { className: "much" }), when = el("div"), held = [null, null];
  ["amount", "chance"].forEach((key, k) => dials.append(slide(() => { const v = held[k] ?? now()[key]; return { v, lo: 0, hi: 100, name: k ? "Chance" : "Amount", text: `${v}%` }; }, (v) => { held[k] = v; set(key, v); }, () => setTimeout(() => { held[k] = null; }, 200))));
  for (const [k, t] of ROLL) { const b = el("button", t, { className: "key", onclick: () => roll(k) }); b.sync = () => { const always = (held[1] ?? now().chance) >= 100; pressed(b, !always && now().roll === k); b.classList.toggle("off", always); }; when.append(b); }
  const words = () => {
    const n = now(), a = held[0] ?? n.amount, c = held[1] ?? n.chance;
    if (n.kit) return a >= 100 && c >= 100 ? "All of it, every time." : `Its sounds stay. ${!a || !c ? "Nothing in it moves." : `What moves in it goes ${a < 100 ? `${a}% as far` : "all the way"}${c < 100 ? ", when it comes" : ""}.${a < 50 ? " Its held keys sit out." : ""}`}`;   // (a catch: hd_away_by)
    if (!a || !c) return "Only the preset is heard.";
    return (a >= 100 ? "" : `From where the preset has it, ${a}% as far as you went.${a < 50 ? " Its held keys sit out." : ""} `) + (c >= 100 ? (a >= 100 ? "All of it, every time." : "Every time.") : "When it doesn't come, the preset plays.");
  };
  return { parts: [dials, when], words };
}

/* the line under the two pads. pad p has the dials 2p and 2p + 1. is(p): "away" from the preset, or "" ; loops(p): a loop has it; home(p), p -1: both; here(p): the whole loop stays there */
export function spots({ el, home, here, away, loops, name }) {
  style(el);
  const n = el("div", "", { className: "spots" }), b = (t, label, f) => { const k = el("button", t, { onclick: f }); k.ariaLabel = label; n.append(k); return k; };
  const pair = (p) => `${name(2 * p)} and ${name(2 * p + 1)}`;
  const r0 = b("Reset", "", () => home(0)), w0 = b("Whole loop", "", () => here(0)), both = b("Reset both", "Put both dots back where the preset has them", () => home(-1)), w1 = b("Whole loop", "", () => here(1)), r1 = b("Reset", "", () => home(1));
  n.sync = () => { const a = [away(0), away(1)]; [[r0, a[0]], [r1, a[1]], [both, a[0] || a[1]], [w0, loops(0)], [w1, loops(1)]].forEach(([k, on]) => k.classList.toggle("can", !!on)); [[r0, 0], [r1, 1]].forEach(([k, p]) => { k.ariaLabel = `Put ${pair(p)} back where the preset has them`; }); [[w0, 0], [w1, 1]].forEach(([k, p]) => { k.ariaLabel = `Hold ${pair(p)} here for the whole loop`; }); };
  return n;
}
