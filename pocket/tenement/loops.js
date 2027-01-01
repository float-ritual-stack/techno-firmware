// SPDX-License-Identifier: MPL-2.0
// The looper for the hands on TENEMENT's page (sketches/tenement/hands.h, loops.h): what remembers a finger on a dial or a held key, the
// sixteen loops, and the open view of one, where each thing that moves has a row. HANDS (pocket/hands) has this very file.
// The page gives it its own hands, dials and words, and asks it for: took (what the worklet tells), write, draw, and the touches.
const HEAD = 50, LOOP = 18, LOOPS = 16, DIAL = 5, FIELD = HEAD + LOOPS * LOOP, IS = FIELD + 27 * DIAL, PT = 32;      // loops.h's numbers: checked as it starts
export const ends = { FIELD, DIAL };                       // where a sound's dials begin, for HANDS' page: it had numbers of its own, and they went stale when loops grew (2026-12-30: every dial's handle stood in the wrong place)
const S = { NAME: 2, MAIN: 4, CUR: 5, QUEUE: 6, REC: 7, ERASE: 8, CHAIN: 9, ROUNDS: 10, WAIT: 11, FULL: 13, HELD: 14, BY: 15, PICKED: 17, LOG: 20, SET: 21, LIVE: 25, OFF: 35, HOME: 40, LED: 44, SEEN: 45, CAUGHT: 47, ASIDE: 48, TIGHT: 49 };
const L = { KIND: 0, BARS: 1, SPEED: 2, MUTATE: 3, OFTEN: 4, REST: 5, ANY: 6, ON: 7, FIRE: 8, SOUNDS: 9, AT: 10, LONG: 11, ROUND: 12, SLIDE: 13, PULL: 14, CHANCE: 15, ROLL: 16 };
const HS = { SPEED: 0, MUTATE: 1, REC: 2, CHAIN: 3, ROUNDS: 4, WAIT: 5, ERASE: 6, KIND: 7, OFTEN: 8, REST: 9, PIN: 10, SPEEDS: 11, SLIDE: 12, PULL: 13, CHANCE: 14, ROLL: 15 }, HE = { AMOUNT: 0, SHIFT: 1, SMOOTH: 2, LOCK: 3, REST: 4 };
const NEXT = 0, UNDER = 1, ONCE = 2, ROOM = 6, KEYS = 7, SPEED = ["1/4", "1/2", "1x", "2x"], GROUP = [0, 0, 2, 3, 1, 1, 4, 5], OUTS = 6;   // a key's row; and from OUTS on, a sound that is out (catch.h)
const ALL = Array.from({ length: LOOPS }, (_, k) => k), ROW = 8;   // (a second row of them comes when the first is used up)
const U = (n) => `calc(${n} * var(--u))`;
/* how it looks, on every page that has it: in the page's own units and colours (--u, --ac, --rec, --else, --up, --rim, --sand, --pale, --ground) */
const CSS = `
.slots { flex: none; display: grid; grid-template-columns: repeat(8, minmax(0, 1fr)); gap: ${U(4)}; padding: 0 ${U(16)}; } .slots button { position: relative; min-width: 0; height: ${U(44)}; background: var(--up); color: var(--sand); overflow: hidden; text-align: center; white-space: nowrap; font-size: ${U(11)}; line-height: 1.3; }
.slots b { display: block; font-size: ${U(17)}; } .slots span { font-size: ${U(9)}; display: block; letter-spacing: -.06em; } .slots b, .slots span { position: relative; z-index: 1; } .slots i { position: absolute; left: 0; bottom: 0; height: ${U(5)}; background: var(--ac); width: 0; }
.slots button[hidden] { display: none; } .slots.both button { height: ${U(36)}; line-height: 1.15; } .slots.both b { font-size: ${U(15)}; }
.slots .none b { opacity: .45; } .slots .on { color: var(--ac); } .slots .cur { box-shadow: inset 0 0 0 ${U(1.5)} var(--pale); color: var(--pale); } .slots .soon { animation: next .5s steps(2) infinite; } .slots .rec i { height: 100%; background: var(--rec); opacity: .6; }
@keyframes next { 50% { background: var(--rim); } }
.two { position: relative; line-height: 1.25; } .two span, .two b { display: block; font-weight: 400; } .two span { font-size: ${U(9.5)}; color: var(--sand); white-space: pre; } .two i { position: absolute; left: 0; bottom: 0; height: ${U(5)}; width: 0; background: var(--ac); } .two[aria-pressed=true] span, .two:active span, .two.off span { color: inherit; } .key.off { color: #746c7c; } .key.off[aria-pressed=true] { color: var(--ground); }
.on > .two span, .on > .two b { position: relative; z-index: 1; } .on > .two i { height: 100%; background: var(--rec); opacity: .6; }
.key.rec { color: var(--rec); } .key.rec[aria-pressed=true] { background: var(--rec); color: var(--ground); } .key.rec.waits[aria-pressed=true] { background: none; color: var(--rec); box-shadow: inset 0 0 0 ${U(1.5)} var(--rec); }
#loopline { flex: none; display: flex; gap: ${U(5)}; padding: ${U(6)} ${U(16)} 0; } #loopline .key { min-width: 0; min-height: 0; height: ${U(34)}; padding: 0 ${U(3)}; overflow: hidden; } #loopline .rec { flex: .8; } #loopline .n { flex: none; width: ${U(38)}; font-size: ${U(17)}; } #loopline .n + .n { margin-left: ${U(-5)}; }
#loopline.by .key { flex: 1 1 0; } #loopline.by #grab { flex: 1.15 1 0; } #loopline.by .n { flex: none; } #both { flex: 2.1 1 0; min-width: 0; display: flex; } #both[hidden] { display: none; } #both .key { box-shadow: inset 0 0 0 1px var(--rim); } #both .key + .key { margin-left: -1px; } #both .key[aria-pressed=true] { box-shadow: none; } #both .key[aria-pressed=true] i { background: var(--ground); opacity: .55; }
.makes { flex: 1; min-width: 0; } .makes p { margin: 0; min-height: ${U(18)}; line-height: ${U(18)}; color: var(--ac); font-size: ${U(11.5)}; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; } .makes .slots { padding: ${U(5)} 0; } .makes .slots button { height: ${U(40)}; } .full > :not(.makes) { display: none !important; } #loopline .makes .key, .makes .key { flex: 1; height: ${U(34)}; }
.makes .go { display: flex; gap: ${U(5)}; } .key.ask { color: var(--ac); }
#roll button { text-align: center; white-space: nowrap; }
#roll .bar { display: flex; gap: ${U(5)}; padding: 0 ${U(12)}; flex: none; }
#roll .key { min-width: 0; min-height: 0; height: ${U(36)}; padding: 0 ${U(3)}; overflow: hidden; }
#lslots .slots { padding: ${U(8)} ${U(12)} 0; } #about { margin-top: ${U(6)}; } #about .key { height: ${U(38)}; }
#pick { flex: none; padding: ${U(6)} ${U(12)} 0; } #pick > div { display: grid; grid-auto-flow: column; grid-auto-columns: 1fr; gap: ${U(4)}; } #pick p { margin: ${U(5)} 0 0; color: var(--sand); min-height: 2.6em; }
#go { margin-top: ${U(6)}; } #go .key { height: ${U(40)}; } #erase[aria-pressed=true] { background: var(--pale); }
#ltip { flex: none; height: ${U(18)}; line-height: ${U(18)}; padding: 0 ${U(12)}; color: var(--ac); overflow: hidden; text-overflow: ellipsis; white-space: nowrap; font-size: ${U(10.5)}; }
#roll header { flex: none; padding: ${U(2)} ${U(12)} ${U(6)}; display: flex; align-items: baseline; justify-content: space-between; gap: ${U(8)}; } #lname { font-size: ${U(22)}; white-space: nowrap; } #lwait { color: var(--sand); font-size: ${U(10.5)}; cursor: default; } #lwait.tap { color: var(--ac); cursor: pointer; }
#rows { flex: 1; min-height: 0; overflow-y: auto; overscroll-behavior: contain; touch-action: pan-y; border-top: 1px solid var(--rim); }
#rows > p { padding: ${U(24)}; color: var(--sand); text-align: center; text-wrap: balance; font-size: ${U(13)}; margin: 0; }
.ribbon { border-bottom: 1px solid var(--rim); overflow: hidden; position: relative; } .ribbon .line { display: flex; height: ${U(48)}; touch-action: pan-y; background: var(--ground); }
#roll .ribbon .who { width: ${U(78)}; padding: ${U(8)} 0 0 ${U(12)}; text-align: left; flex: none; overflow: hidden; } .ribbon .who span { display: block; color: var(--sand); font-size: ${U(9.5)}; }
.ribbon canvas { flex: 1; min-width: 0; height: 100%; display: block; } .ribbon .x { width: ${U(40)}; flex: none; color: var(--sand); font-size: ${U(17)}; }
.ribbon.away .who, .ribbon.away canvas { opacity: .4; } .ribbon.wide { background: var(--up); } .ribbon.wide .line { height: ${U(150)}; background: var(--up); } .ribbon.wide canvas { touch-action: none; } .ribbon.lit { box-shadow: inset ${U(4)} 0 0 var(--else); }
.edit { padding: 0 ${U(12)} ${U(10)}; } .edit .three { display: grid; grid-template-columns: repeat(3, 1fr); gap: ${U(14)}; height: ${U(42)}; } #roll .edit .bar { padding: ${U(4)} 0 0; }
#roll #foot { padding: ${U(6)} ${U(12)} ${U(8)}; border-top: 1px solid var(--rim); }
@media (prefers-reduced-motion: reduce) { .slots .soon { animation: none; background: var(--rim); } }`;
const barsOf = (n) => `${+n.toFixed(2)} bar${n === 1 ? "" : "s"}`, clamp = (x, a = 0, b = 1) => Math.min(b, Math.max(a, x));
const drop = (id) => `.ribbon[data-id="${id}"]`;

/* why some dials are gray, said before anyone touches them. lf1m, 2026-12-31: "why are soem values grayed out?" rows: [a dial's name, what it needs ("NEEDS MORE DEPTH", core.c's TN_WAIT)] */
const listed = (of) => (of.length > 1 ? `${of.slice(0, -1).join(", ")} and ${of.at(-1)}` : of[0]);
/* what isn't another dial's doing. For the dials of the whole it is core.c's tn_quiet, by number (QT_): how to say it, and what is in their way, by the names the page gives why() */
export const OTHER = {
  1: [(of) => `Take the solo off to hear ${of}`, "SOLO"],
  2: [(of) => `More than Kick and Low has to play to hear ${of}`],
  3: [(of) => `Turn up Wander or Two minds to hear ${of}`, "WANDER", "TWO MINDS"],
  4: [(of) => `Light one of the four below to hear ${of}`, "FROM"],
  5: [(of) => `Take Stay like this off to hear ${of}`, "STAY"],
  6: [(of) => `No two sounds are in each other's way: ${of} has nothing to do`],
  7: [(of) => `Turn up Room to hear ${of}`, "ROOM"],
  8: [(of) => `Nothing plays between the eighths, so ${of} does nothing`],
  9: [(of) => `No sound with a note is playing, so ${of} does nothing`],
  level: [() => "Its level is at 0: turn it up on the Sound sheet", "SOUND"],
};
export function wakes(rows, soft) {
  const by = new Map();
  for (const [name, needs] of rows) if (needs) by.set(needs, [...(by.get(needs) ?? []), soft(name)]);
  return [...by].map(([needs, of]) => OTHER[needs] ? OTHER[needs][0](of.length > 3 ? "the gray ones" : listed(of), of.length) : `Turn ${/^needs less/i.test(needs) ? "down" : "up"} ${soft(needs.replace(/^needs (less|more) /i, ""))} to hear ${listed(of)}`).join(". ");
}
/* over a group of dials, [its element, its name, what it needs or ""] each: the gray ones are gray, the one in their way has a color of its own, and the line over
   them says it in words. Once it has been so for a moment (a loop can take a dial through 0 and back); gone at once. of: whose dials these are. lf1m, 2026-12-31:
   "even like changing the colour of the thing(s) that are blocking it/related to it somehow would help" */
export function why(group, dials, soft, of) {
  const now = performance.now(), anew = group.whyOf !== of, held = [];
  group.whyOf = of;
  for (const [d, name, needs] of dials) {
    if (!needs) d.waits = d.waitsAt = 0; else { d.waitsAt ||= now; if (d.waits || anew || now - d.waitsAt > 600) d.waits = needs; }
    d.classList.toggle("waits", !!d.waits); held.push([name, d.waits]);
  }
  const by = new Set(held.filter((h) => h[1]).flatMap((h) => OTHER[h[1]]?.slice(1) ?? h[1].replace(/^needs (less|more) /i, "").toUpperCase())), t = wakes(held, soft);
  for (const [d, name] of dials) d.classList.toggle("blocks", !!name && by.has(name.toUpperCase()));
  if (!t) delete group.dataset.why; else if (group.dataset.why !== t) group.dataset.why = t;
}

/* $, el, put, pressed, soft: the page's small helpers. hand, dial: how a finger and a slider work there. send: messages for the worklet, act: one that
   changes the sound (so it is kept). says: a line of words. kit: names. done: the last thing done was the loops'. presets: signs.js's row. nudge: nudge.js, all of it. play: the page is to be seen, for FIND. all: is it a page where CATCH always takes all that was heard (Generative)? Elsewhere it takes what the hands did, and all that was heard if they did nothing, or threw it (hd_take)
   still: what it says in Generative when nothing wanders and nothing is held. always: the buttons about a loop are there with the view shut too (HANDS). seen(open): the view came or went. grew: a row more or less over what is under it */
/** @param {{ send: (...m: import("./orders.js").LoopOrder[]) => void, act: (...m: import("./orders.js").LoopOrder) => void, [it: string]: any }} page */
export function looper({ $, el, put, pressed, soft, hand, dial, send, act, says, kit, done, play = () => {}, presets, nudge, all = () => false, always = false, still = () => "", seen = () => {}, grew = () => {} }) {
  document.head.append(el("style", CSS));
  const { steps: stepRow, much, muchIs, spots } = nudge;
  if ([1, 2, 3, 4, 5].map((k) => kit.size(k)).join() !== [HEAD, LOOP, LOOPS, DIAL, 27].join()) throw new Error("loops.h's numbers are others");
  let st = null, rows = [], signs = [], holes = Array(16).fill(0), sawSigns = new Set(), every = false, steps = 0, choose = null, finding = false, wide = -1, lit = -1, grabBars = 4, lastHeld = -1, eraser = false, trail = new Map(), open = false, tipTimer = 0, making = null, stood = null, until = 0;
  /** @type {(...m: import("./orders.js").LoopOrder) => void} */ const call = (...m) => send(m);
  /** @type {(...m: import("./orders.js").LoopOrder) => void} */ const change = (...m) => { done(); send(["mark"], m); };   // (change: a step UNDO can take back)
  const loop = (k, i = st[S.CUR]) => st[HEAD + LOOP * i + k], cur = () => st[S.CUR], realBars = (i = cur()) => loop(L.LONG, i) / PT;
  const say = (t, ms = 3200) => { until = performance.now() + ms; if (!open) { says(t, ms); return; } put($("ltip"), t); clearTimeout(tipTimer); tipTimer = setTimeout(() => put($("ltip"), ""), ms); };
  const writes = () => st[S.REC] || st[S.ERASE], goOn = () => { if (st[S.WAIT]) call("pg_set", HS.WAIT, 0); };   // (a loop that is made is to be heard)

/* ---- FIND: with it on, what is touched isn't played: its row in the open loop is shown */
function found(l, f) {
  if (!finding) return false;
  finding = false;
  const r = rows.find((q) => q.lane === l && (f === null || q.f === f || q.now === f)), name = l === KEYS ? soft(kit.holds[GROUP.indexOf(f)]) : l === ROOM ? soft(kit.big(f)) : f === null ? soft(kit.lanes[l]) : `${soft(kit.lanes[l])} ${soft(kit.field(f)).toLowerCase()}`;
  if (!r) { say(`Loop ${cur() + 1} has nothing of ${name}`); write(); return true; }
  lit = r.id; wide = f === null ? -1 : r.id; view(true); rowsNow();
  document.querySelector(drop(r.id))?.scrollIntoView({ block: "nearest" });
  return true;
}
/* a finger on a dial of a sound (its lane), on one of the four big ones (ROOM), or on a held key: the loops are written from these. id: a number no other finger has */
const touch = (id, l, f) => { if (writes()) { done(); send(["mark"]); } act("pg_touch", id, l, f); };
const key = (k, down) => { if (down && writes()) { done(); send(["mark"]); } act("pg_key", k, down ? 1 : 0); };

/* ---- the loops, on the page and over the open one; and the page's one line of buttons */
const strips = [], about = [], ABOUT = ["bars", "speed", "much", "kind", "order", "mutate"];
function strip() { const n = el("div", "", { className: "slots" }); n.ariaLabel = "The loops"; n.setAttribute("role", "group"); for (const i of ALL) { const b = el("button", "", { hidden: i >= ROW }); b.append(el("b", String(i + 1), { className: "big" }), el("span"), el("i")); b.onclick = () => slot(i); n.append(b); } strips.push(n); return n; }
const two = (caption, props) => { const b = el("button", "", { className: "key two", ...props }); b.append(el("span", caption), el("b")); return b; };
const waiting = () => (st[S.REC] > 1 ? st[S.REC] - 1 : 0);   // a new loop stands at its start until the bar comes: the beats left, 5 with the band stopped
const anyLoop = () => ALL.some((i) => loop(L.ANY, i));
const rec = () => {
  const on = !st[S.REC];
  if (on) { eraseOff(); goOn(); done(); send(["mark"], ["pg_set", HS.REC, 2]); } else { if (waiting() && !loop(L.ANY)) say(`Loop ${cur() + 1} hadn't started yet: nothing is in it`); call("pg_set", HS.REC, 0); }
  if (on && !loop(L.ANY)) say(st[0] ? `Loop ${cur() + 1} starts when you press Play` : `Loop ${cur() + 1} starts on the next bar. Move a dial or hold a key`);
};
const line = el("div", "", { id: "loopline" }), recs = [el("button", "\u25cf Rec", { className: "key rec", onclick: rec }), $("lrec")], which = two("", { id: "which", onclick: () => { if (stuck()) make("empty"); else view(true); } }), grab = two("Catch the last", { id: "grab", onclick: () => { if (st[S.ASIDE]) make("way"); else if (always && stuck()) make("empty"); else if (all()) change("pg_catch", grabBars); else { change("pg_take", grabBars); goOn(); } } }), roam = el("button", "Wander", { id: "roam", className: "key", onclick: () => { if (held()) call("pg_let"); } }), hold = two("", { id: "hold", onclick: () => {
  const h = held() ? showing() : -1, k = kin();
  if (h >= 0) { if (cur() !== h) call("pg_pick", h); view(true); return; }   // (as the numbers do: again, and it is open)
  if (k < 0) return;
  goOn(); if (cur() !== k || st[S.MAIN] !== k) call("pg_pick", k); if (loop(L.KIND, k) === UNDER) call("pg_set", HS.REST, 0); if (loop(L.KIND, k) === ONCE) call("pg_fire", k);
} }), both = el("div", "", { id: "both", ariaLabel: "What plays" });
hold.append(el("i")); both.append(roam, hold); both.setAttribute("role", "group");
/* Generative's two: it wanders, or a catch is held. By what was asked for, not by what sounds this very moment: a catch whose CHANCE has it away for a round is still the one */
const isCaught = (k) => !!(st[S.CAUGHT] >> k & 1), holding = () => { const q = st[S.QUEUE]; if (q >= 0 && isCaught(q)) return q; return ALL.findIndex((k) => isCaught(k) && (loop(L.SOUNDS, k) || loop(L.FIRE, k))); };
/* loops that take turns, a catch among them: held too, whichever has its turn */
const inTurn = () => { if (!st[S.CHAIN] || st[S.WAIT]) return false; const go = ALL.filter((k) => loop(L.ANY, k) && !loop(L.KIND, k)); return go.length > 1 && go.some(isCaught); }, held = () => holding() >= 0 || inTurn(), showing = () => (inTurn() && st[S.MAIN] >= 0 ? st[S.MAIN] : Math.max(0, holding()));
const kin = () => { if (!isCaught(lastHeld)) lastHeld = isCaught(cur()) ? cur() : ALL.findLastIndex(isCaught); return lastHeld; };   // the catch HOLD brings back: the one held last
recs[1].onclick = rec;
const less = el("button", "\u2212", { id: "less", className: "key n", ariaLabel: "Catch fewer bars" }), more = el("button", "+", { id: "more", className: "key n", ariaLabel: "Catch more bars" });
for (const [b, by] of [[less, .5], [more, 2]]) b.onclick = () => { grabBars = clamp(grabBars * by, 1, 16); write(); };
which.append(el("i")); line.append(recs[0], which, both, grab, less, more);
$("lslots").append(strip());
/* no loop free, or no room: the way to make some, where the button was that asked for it, for as long as it takes. "way": a catch waits (it is kept safe
   meanwhile) and goes into the loop that is tapped. "empty": what is recorded doesn't fit, and the loop that is tapped is emptied. Nobody's loop goes by itself */
const room = el("div", "", { className: "makes", hidden: true }), asks = el("p"), those = el("div", "", { className: "slots" }), later = el("button", "", { className: "key", onclick: () => make(null) }), noMore = el("button", "Let it go", { className: "key", onclick: () => { call("pg_aside_off"); make(null); say("Let go. Every loop is as it was"); } }), foot = el("div", "", { className: "go" });
those.setAttribute("role", "group"); those.ariaLabel = "Which loop makes way"; foot.append(later, noMore); room.append(asks, those, foot); line.append(room);
for (const k of ALL) { const b = el("button"); b.append(el("b", String(k + 1), { className: "big" }), el("span"), el("i")); b.onclick = () => { if (making === "way") { goOn(); change("pg_aside", k); } else if (loop(L.ANY, k)) { change("pg_empty", k); say(`Loop ${k + 1} is empty. Undo brings it back`); if (!tight()) make(null); } }; those.append(b); }
const free = () => ALL.filter((k) => !loop(L.ANY, k)), tight = () => !!st[S.TIGHT], stuck = () => !!st[S.FULL] && !!st[S.REC];
function make(what) { making = what; room.hidden = !what; room.parentNode?.classList.toggle("full", !!what); if (what) hush(); write(); measure(); grew(); }
const hush = () => { if (performance.now() > until) return; until = 0; clearTimeout(tipTimer); put($("ltip"), ""); says("", 0); };   // (what was said about the loops is over)
function roomNow() {
  if (room.parentNode?.parentNode !== stood || (making === "way" && !st[S.ASIDE])) { const moved = stood && room.parentNode?.parentNode !== stood; stood = room.parentNode?.parentNode; if (making) { making = null; room.hidden = true; room.parentNode.classList.remove("full"); measure(); grew(); } if (moved) hush(); }
  if (!making) return;
  const e = free();
  put(asks, making === "empty" ? "Full. Tap a loop to empty it" : e.length && !tight() ? `Kept safe. Loop ${e[0] + 1} is empty: tap it` : "Kept safe. Tap the loop that makes way"); put(later, making === "way" ? "Later" : "Done"); noMore.hidden = making !== "way";
  [...those.children].forEach((b, k) => { const any = loop(L.ANY, k), on = any && loop(L.SOUNDS, k); b.className = `${any ? "" : "none"}${on ? " on" : ""}`; put(b.children[1], any ? barsOf(loop(L.BARS, k)) : "empty"); b.children[2].style.width = on ? `${100 * loop(L.AT, k)}%` : "0"; b.ariaLabel = `Loop ${k + 1}${any ? (making === "way" ? " makes way" : ", empty it") : ", empty"}`; });
}
ABOUT.forEach((k) => { const b = two("", { onclick: () => { choose = choose === k ? null : k; chooser(); write(); } }); about.push(b); $("about").append(b); });
/* ERASE: held, for as long as it is held; tapped, until it is tapped again */
hand($("erase"), { down: (f) => { f.was = st[S.ERASE]; if (st[S.REC]) call("pg_set", HS.REC, 0); done(); send(["mark"], ["pg_set", HS.ERASE, 1]); say("Hold a dial or a key: what goes by in it is wiped"); }, up: (f) => { if (f.was || performance.now() - f.t > 350) call("pg_set", HS.ERASE, 0); } });
$("find").onclick = () => { finding = !finding; if (finding) { if (open) view(false); play(); say("Touch a dial, a key or a sound: its row is shown", 6000); } write(); };
$("lundo").onclick = () => call("undo");
$("shut").onclick = () => view(!open);
$("last").onclick = () => { goOn(); change("pg_last"); };
$("copy").onclick = () => change("pg_copy");
$("lkeep").onclick = () => { if (!loop(L.MUTATE) && loop(L.CHANCE) >= 100) { say("Mutate is at 0: what plays is what you made"); return; } change("pg_keep"); say("This variation is the loop now. Undo brings yours back"); };
$("clear").onclick = () => { change("pg_wipe", -1, 0, 0); wide = -1; say(`Loop ${cur() + 1} is empty. Undo brings it back`); };
$("lwait").onclick = () => { if (st[S.WAIT]) goOn(); };
const eraseOff = () => { if (st[S.ERASE]) call("pg_set", HS.ERASE, 0); };
function slot(i) {
  const kind = loop(L.KIND, i), was = cur() === i;
  wide = lit = -1; trail.clear();
  if (!was) call("pg_pick", i);
  if (kind === ONCE && loop(L.ANY, i)) { call("pg_fire", i); }
  else if (kind === UNDER && was && loop(L.ANY, i)) change("pg_set", HS.REST, loop(L.REST, i) ? 0 : 1);
  else if (kind === NEXT && !was && !loop(L.ANY, i)) say(`Loop ${i + 1} is empty. Rec, and move something`);
}
const SAYS = [
  () => "Loops of this kind take turns: one goes round at a time.",
  () => "Goes on under whichever loop has its turn. Tap its number again: off, or back.",
  () => "Comes when you tap its number, once, on top of the rest, and leaves.",
];
const mutes = (m) => (m ? `Each move comes back ${100 - m} to ${100 + m}% as big and up to ${m === 100 ? "a beat" : (m / 100).toFixed(2).replace(/0$/, "") + " of a beat"} early or late. A new variation every 2 bars, always from what you made.` : "It plays exactly what you made.");
function chooser() {
  const box = $("pick"); box.hidden = !choose; box.replaceChildren();
  if (!choose) return;
  const line = el("div"), p = el("p"), choice = (list, is, set, words) => { for (const [v, t] of list) { const b = el("button", t, { className: "key", onclick: () => set(v) }); b.sync = () => pressed(b, is() === v); line.append(b); } p.sync = () => put(p, words()); };
  if (choose === "bars") choice([1, 2, 3, 4, 5, 6, 7, 8, 12, 16].map((n) => [n, String(n)]), () => loop(L.BARS), (n) => change("pg_bars", n), () => "Longer: what is there goes on into the new bars. Shorter: the rest is kept for later.");
  if (choose === "speed") {
    choice(SPEED.map((t, k) => [k, t]), () => loop(L.SPEED), (k) => change("pg_set", every ? HS.SPEEDS : HS.SPEED, k), () => every ? `All loops at ${SPEED[loop(L.SPEED)]}. Tap All again to change loop ${cur() + 1} alone.` : `Its ${barsOf(loop(L.BARS))} take ${barsOf(realBars())} to go round. Held keys stay as short as you played them.`);
    const b = el("button", "All", { className: "key", onclick: () => { every = !every; if (every) change("pg_set", HS.SPEEDS, loop(L.SPEED)); write(); } }); b.sync = () => pressed(b, every); line.append(b);
  }
  if (choose === "kind") {
    choice([[NEXT, "Next"], [UNDER, "Under"], [ONCE, "Once"]], () => loop(L.KIND), (k) => change("pg_set", HS.KIND, k), () => SAYS[loop(L.KIND)]() + (loop(L.KIND) === ONCE && loop(L.OFTEN) ? ` And by itself every ${loop(L.OFTEN)} turns.` : ""));
    for (const [n, t] of [[0, "By hand"], [2, "Every 2"], [4, "Every 4"], [8, "Every 8"]]) { const b = el("button", t, { className: "key", onclick: () => change("pg_set", HS.OFTEN, n) }); b.sync = () => { b.hidden = loop(L.KIND) !== ONCE; pressed(b, loop(L.OFTEN) === n); }; line.append(b); }
  }
  if (choose === "order") {
    choice([[0, "Stay"], [1, "In order"], [2, "Wander"]], () => st[S.CHAIN], (k) => change("pg_set", HS.CHAIN, k), () => (st[S.CHAIN] ? `${st[S.CHAIN] === 1 ? "The Next loops take turns in order" : "Any other Next loop comes after"}, each ${st[S.ROUNDS] === 1 ? "once" : st[S.ROUNDS] + " times"} round. It waits while you record.` : "The loop you chose goes round until you choose another."));
    for (const n of [1, 2, 4, 8]) { const b = el("button", `${n}x`, { className: "key", onclick: () => change("pg_set", HS.ROUNDS, n) }); b.sync = () => { b.hidden = !st[S.CHAIN]; pressed(b, st[S.ROUNDS] === n); }; line.append(b); }
  }
  if (choose === "mutate") {
    line.style.gridAutoColumns = "3fr 1fr"; let v = null;
    line.append(dial(() => ({ v: v ?? loop(L.MUTATE), lo: 0, hi: 100, name: "Mutate", text: `${v ?? loop(L.MUTATE)}%` }), (x) => { v = x; call("pg_set", HS.MUTATE, v); }, { down: () => { done(); call("mark"); }, up: () => { setTimeout(() => { v = null; }, 200); } }), el("button", "Keep it", { className: "key", onclick: () => $("lkeep").onclick() }));
    p.sync = () => put(p, mutes(v ?? loop(L.MUTATE)));
  }
  if (choose === "much") {
    const m = much({ el, pressed, slide: (read, set, up) => dial(read, set, { down: () => { done(); call("mark"); }, up }), now: () => ({ amount: loop(L.PULL), chance: loop(L.CHANCE), roll: loop(L.ROLL), kit: isCaught(cur()) }), set: (k, v) => call("pg_set", k === "amount" ? HS.PULL : HS.CHANCE, v), roll: (k) => change("pg_set", HS.ROLL, k) });
    p.sync = () => put(p, m.words() + (st[S.REC] ? " While you record all of it is heard." : "")); box.append(...m.parts, p); return;
  }
  box.append(line, p);
}
function view(on) {
  if (on && !st) return;
  open = on; send(["note", "loops", on ? "open" : "shut"]); $("roll").hidden = !on; if (on) finding = false;
  call("pg_set", HS.PIN, on ? 1 : 0);                      // (the loop you look at isn't sent away by the order)
  if (!on) { lit = -1; signRow.shut(); }
  seen(on); rowsNow(); write(); measure();
}

/* ---- the two pads' dots: back to the preset's spot, or one spot for the whole of the open loop. p -1: both pads; v: where */
const moved = (k) => Math.abs(st[S.OFF + k]) > .4 || rows.some((r) => r.lane === ROOM && r.f === k && !r.rest);
const four = (p) => (p < 0 ? [0, 1, 2, 3] : [2 * p, 2 * p + 1]);
function home(p) {
  const had = four(p).some(moved), was = four(p).some((k) => Math.abs(st[S.SET + k] - st[S.HOME + k]) > 3);
  done(); send(["mark"]); if (p < 0) act("pg_home", -1); else four(p).forEach((k) => act("pg_home", k));
  say(!had && !was ? (p < 0 ? "Both are where the preset has them" : "It is where the preset has it") : `Back on the preset${had ? ". Undo brings the loop's part back" : ""}`, 3600);
}
function here(p, v) {
  if (!st[S.REC] && !four(p).some(moved)) { say("No loop moves it: it stays where you leave it"); return; }
  goOn(); done(); send(["mark"]); if (!loop(L.SOUNDS) && loop(L.KIND) === NEXT) call("pg_pick", cur());
  four(p).forEach((k, i) => act("pg_here", k, v?.[i] ?? st[S.LIVE + k]));
  say(`Held there for the whole of loop ${cur() + 1}`, 3600);
}

/* ---- the open loop: a row for each thing that moves */
const rowNodes = new Map(), signRow = presets({ el, put, pressed, soft, hand, dial, say, lanes: kit.lanes, now: () => ({ bars: loop(L.BARS), at: loop(L.AT), sounds: loop(L.SOUNDS), slide: loop(L.SLIDE) }), turned: () => rowsNow(),
  call, change: (...calls) => { done(); send(["mark"], ...calls); } });
const stepsRow = stepRow({ el, put, hand, say, mark: () => { done(); call("mark"); }, set: (from, to, out) => call("pg_hole", from, to, out), now: () => ({ bars: loop(L.BARS), at: loop(L.AT), sounds: loop(L.SOUNDS), holes, any: loop(L.ANY) }) });
$("rows").before(stepsRow);
function rowsNow() {
  const box = $("rows");
  if (!open) return;
  const list = [...rows].sort((a, b) => (b.lane === KEYS) - (a.lane === KEYS) || (b.lane === ROOM) - (a.lane === ROOM) || a.lane - b.lane || a.f - b.f);
  for (const [id, n] of rowNodes) { const r = rows.find((q) => q.id === id); if (!r || r.lane !== n.r.lane || r.f !== n.r.f || n.wide !== (wide === id)) { n.remove(); rowNodes.delete(id); } }
  box.querySelector(":scope > p")?.remove();
  const order = signRow.rows(signs).map(([n, lane, part]) => [n, lane, part, -1]), first = order.length;   // a part's presets, and under them the lines of its dials
  if (!list.length && !first) box.append(el("p", `Nothing in loop ${cur() + 1} yet. Press Rec, then Play, and move a dial, hold a key or pick a preset. Each one gets a row here.`));
  list.forEach((r, k) => {
    let n = rowNodes.get(r.id);
    if (!n) { n = ribbon(r); rowNodes.set(r.id, n); }
    n.r = r;
    put(n.name, r.lane === KEYS && r.f >= OUTS ? "Out" : soft(r.name)); put(n.sub, `${soft(kit.lanes[r.lane === KEYS && r.f >= OUTS ? r.f - OUTS : r.lane])}${r.asleep ? ", asleep" : r.rest ? ", off" : r.lock ? ", locked" : ""}`);
    n.classList.toggle("away", !!(r.rest || r.asleep)); n.classList.toggle("lit", lit === r.id);
    order.push([n, r.lane, r.part, k]);
  });
  const high = (l) => (l === KEYS ? -2 : l === ROOM ? -1 : l);
  order.sort((a, b) => high(a[1]) - high(b[1]) || a[2] - b[2] || a[3] - b[3]).forEach(([n], k) => { if (box.children[k] !== n) box.insertBefore(n, box.children[k] ?? null); });
  measure();
}
const away = (id) => { change("pg_wipe", id, 0, 1e6); rows = rows.filter((r) => r.id !== id); if (wide === id) wide = -1; rowsNow(); say("Gone. Undo brings it back"); };
function ribbon(r) {
  const n = el("div", "", { className: "ribbon" }), line = el("div", "", { className: "line" }), who = el("button", "", { className: "who" }), c = el("canvas"), x = el("button", "×", { className: "x" });
  n.dataset.id = r.id; n.r = r; n.wide = wide === r.id; n.classList.toggle("wide", n.wide); n.name = el("div"); n.sub = el("span"); n.c = c;
  who.append(n.name, n.sub); line.append(who, c, x); n.append(line);
  const flip = () => { wide = n.wide ? -1 : r.id; lit = -1; rowsNow(); document.querySelector(drop(r.id))?.scrollIntoView({ block: "nearest" }); };
  who.onclick = () => { if (!n.slid) flip(); }; x.onclick = () => away(r.id); x.ariaLabel = "Delete it";
  /* a swipe to the left: gone. (Up and down is the list's own) */
  let s = null;
  const end = (e, lost) => { if (!s || e.pointerId !== s.id) return; const dx = s.x - s.x0; s = null; line.style.transform = ""; n.slid = Math.abs(dx) > 8; setTimeout(() => { n.slid = false; }, 50); if (!lost && dx < -90) away(r.id); };
  line.addEventListener("pointerdown", (e) => { if (n.wide && e.target === c || e.target === x) return; s = { id: e.pointerId, x0: e.clientX, x: e.clientX }; });
  line.addEventListener("pointermove", (e) => { if (!s || e.pointerId !== s.id) return; s.x = e.clientX; const dx = Math.min(0, s.x - s.x0); if (dx < -8) line.style.transform = `translateX(${dx}px)`; });
  line.addEventListener("pointerup", (e) => end(e, false)); line.addEventListener("pointercancel", (e) => end(e, true));
  if (!n.wide) { c.onclick = () => { if (!n.slid) flip(); }; return n; }
  /* large: a finger draws in it, or wipes */
  const at = (f) => clamp((f.x - f.box.left) / f.box.width, 0, .99999), up = (f) => clamp(1 - 2 * (f.y - f.box.top - 8) / (f.box.height - 16), -1, 1), keys = r.lane === KEYS;
  let which = 1;
  hand(c, {
    down: (f) => { f.box = c.getBoundingClientRect(); done(); call("mark"); f.p = at(f); f.v = up(f); if (!keys) draw1(f, f.p, f.v); },
    move: (f) => { if (!keys) draw1(f, at(f), up(f)); else n.adding = [f.p, at(f)]; },
    up: (f, lost) => {
      n.adding = null; if (!keys || lost) return;
      const all = loop(L.LONG), a = f.p * all, b = at(f) * all, q = n.r.taps.find((t) => ((a - t.a) % all + all) % all < t.n);
      if (eraser) { call("pg_wipe", r.id, Math.floor(Math.min(a, b)), Math.ceil(Math.max(a, b)) + 1); return; }
      if (f.far < 6) { if (q) call("pg_tap_off", q.id); else call("pg_tap_add", r.id, Math.floor(a / 8) * 8, Math.floor(a / 8) * 8 + 8, which); return; }
      const lo = Math.round(Math.min(a, b) / 2) * 2, hi = Math.round(Math.max(a, b) / 8) * 8; call("pg_tap_add", r.id, lo, Math.max(hi, lo + 2), which);   // (it lets go on a beat)
    },
  });
  const draw1 = (f, p, v) => {
    const m = loop(L.BARS) * PT, i = Math.floor(f.p * m), j = Math.floor(p * m), ln = n.r.line;
    if (eraser) call("pg_wipe", r.id, Math.min(i, j), Math.max(i, j) + 1); else call("pg_draw", r.id, i, j, f.v, v);
    if (ln) for (let k = Math.min(i, j); k <= Math.max(i, j); k++) ln[k] = eraser ? 0 : 127 * (i === j ? v : f.v + (v - f.v) * (k - i) / (j - i));
    f.p = p; f.v = v;
  };
  const ed = el("div", "", { className: "edit" }), three = el("div", "", { className: "three" }), bar = el("div", "", { className: "bar" });
  const edit = (what, name, key, lo, hi, words) => { let v = null; return dial(() => ({ v: v ?? n.r[key], lo: lo(), hi: hi(), name, text: words(v ?? n.r[key]) }), (x) => { call("pg_edit", r.id, what, v = x); }, { down: () => { done(); call("mark"); }, up: () => { setTimeout(() => { v = null; }, 250); } }); };
  const beats = (p) => { const b = p / 8 / (keys ? 1 : [.25, .5, 1, 2][loop(L.SPEED)]); return +b.toFixed(2); }, len = () => (keys ? loop(L.LONG) : loop(L.BARS) * PT);
  if (!keys) three.append(edit(HE.AMOUNT, "Amount", "amount", () => -100, () => 150, (v) => `${v}%`));
  three.append(edit(HE.SHIFT, "Shift", "shift", () => -Math.min(64, len() / 2), () => Math.min(64, len() / 2), (v) => `${v > 0 ? "+" : ""}${beats(v)} beat${Math.abs(beats(v)) === 1 ? "" : "s"}`));
  if (!keys) three.append(edit(HE.SMOOTH, "Smooth", "smooth", () => 0, () => 32, (v) => (v ? `${beats(v)} beats` : "off")));
  const b = (t, f, is) => { const k = el("button", t, { className: "key", onclick: f }); if (is) { k.sync = () => pressed(k, is()); } bar.append(k); return k; };
  if (keys && r.f < 2) { const names = r.f ? ["Stutter", "Stutter 4"] : ["No kick", "Only kick"]; const k = b(names[0], () => { which = 3 - which; put(k, names[which - 1]); }); }
  b("Wipe", () => { eraser = !eraser; say(eraser ? "A finger in the row wipes" : "A finger in the row draws"); }, () => eraser);
  b("Lock", () => { change("pg_edit", r.id, HE.LOCK, n.r.lock ? 0 : 1); say(n.r.lock ? "Mutate may touch it again" : "Mutate leaves this one alone"); }, () => n.r.lock);
  b("Off", () => change("pg_edit", r.id, HE.REST, n.r.rest ? 0 : 1), () => n.r.rest);
  b("Lift", () => change("pg_lift", r.id));
  b("Delete", () => away(r.id));
  ed.append(three, bar); n.append(ed);
  return n;
}

/* ---- pictures */
const canvases = () => [...[...rowNodes.values()].map((n) => n.c)];
function measure() { const r = Math.min(3, devicePixelRatio || 1); for (const c of canvases()) { const w = Math.round(c.clientWidth * r), h = Math.round(c.clientHeight * r); if (w && h && (c.width !== w || c.height !== h)) { c.width = w; c.height = h; } } }
const css = (k) => getComputedStyle(document.documentElement).getPropertyValue(k).trim();
let colour = {};
function drawRow(n) {
  const c = n.c, r = n.r, g = c.getContext("2d"), w = c.width, h = c.height, at = loop(L.AT), all = loop(L.LONG), bars = realBars(), pad = 8 * h / (c.clientHeight || 1), mid = h / 2, big = n.wide || !r.line ? 1 : Math.max(.2, ...Array.from(r.line, (v) => Math.abs(v) / 127)), Y = (v) => mid - clamp(v / big, -1.2, 1.2) * (h / 2 - pad), T = trail.get(r.id), px = w / (c.clientWidth || 1);
  g.clearRect(0, 0, w, h);
  g.fillStyle = colour.rim; const step = bars > 16 ? 4 : 1; for (let b = 0; b < bars; b += step) { g.globalAlpha = b % 4 ? .45 : 1; g.fillRect(w * b / bars, 0, px, h); }
  g.globalAlpha = 1;
  if (r.lane === KEYS) {
    const block = (a, len, v, on, fill) => { for (const o of [-all, 0, all]) { const x = w * (a + o) / all; if (x > w || x + w * len / all < 0) continue; g.fillStyle = fill; g.globalAlpha = on ? 1 : .55; g.fillRect(x + px, v === 2 ? h * .5 : h * .18, Math.max(3 * px, w * len / all - px), r.f < 2 ? h * .3 : h * .62); } };
    for (const t of r.taps) block(t.a, t.n, t.v, ((at * all - t.a) % all + all) % all < t.n, colour.ac);
    if (n.adding) block(Math.min(...n.adding) * all, Math.abs(n.adding[1] - n.adding[0]) * all, 1, true, eraser ? colour.rec : colour.pale);
  } else {
    g.fillRect(0, mid, w, px);
    const ln = r.line, m = ln?.length ?? 0;
    g.strokeStyle = loop(L.MUTATE) && !r.lock ? colour.sand : colour.ac; g.globalAlpha = loop(L.MUTATE) && !r.lock ? .7 : 1; g.lineWidth = 1.6 * px; g.beginPath(); for (let i = 0; i < m; i++) g.lineTo(w * (i + .5) / m, Y(ln[i] / 127)); g.stroke();
  }
  g.globalAlpha = 1;
  if (T && loop(L.SOUNDS)) {                                 // as it is played this time round
    g.strokeStyle = g.fillStyle = st[S.REC] ? colour.rec : colour.ac; g.lineWidth = 2.6 * px;
    if (r.lane === KEYS) { for (const [x, v] of T) if (v > .5) g.fillRect(w * x, h - 5 * px, 2 * px, 3 * px); }
    else { g.beginPath(); for (const [x, v] of T) g.lineTo(w * x, Y(v)); g.stroke(); }
  }
  g.fillStyle = colour.ground; g.globalAlpha = .72; const many = 16 * loop(L.BARS); if (!st[S.REC]) for (let i = 0; i < many; i++) if (holes[i >> 4] >> (i & 15) & 1) g.fillRect(w * i / many, 0, w / many + .5, h);   // skipped
  g.globalAlpha = 1;
  if (loop(L.SOUNDS)) { g.fillStyle = colour.pale; g.fillRect(w * at - px / 2, 0, 1.5 * px, h); }
}
let frames = 0;
function draw() {
  if (!open || !st) return;
  if (frames++ % 60 === 0) { colour = Object.fromEntries(["ac", "pale", "sand", "rim", "rec", "ground"].map((k) => [k, css("--" + k)])); measure(); }
  if (signs.length) signRow.move(); stepsRow.move();
  for (const n of rowNodes.values()) { const y = n.offsetTop - $("rows").scrollTop - $("rows").offsetTop; if (y < $("rows").clientHeight && y > -n.offsetHeight) drawRow(n); }
}

/* ---- what has changed, in words */
const meet = () => {                                         // two lengths at once: when they begin together again
  const on = ALL.filter((i) => loop(L.ANY, i) && loop(L.SOUNDS, i) && loop(L.KIND, i) !== ONCE), g = (a, b) => (b ? g(b, a % b) : a), len = on.map((i) => loop(L.LONG, i));
  return on.length > 1 && new Set(len).size > 1 ? `Loops ${on.map((i) => i + 1).join(" and ")} meet every ${barsOf(len.reduce((a, b) => a * b / g(a, b)) / PT)}` : "";
};
function write() {
  if (!st) return;
  const i = cur();
  roomNow();
  const more_ = i >= ROW || ALL.some((k) => k >= ROW && loop(L.ANY, k)) || free().every((k) => k >= ROW) || st[S.QUEUE] >= ROW;
  for (const n of strips) if (n.classList.contains("both") !== more_) { n.classList.toggle("both", more_); [...n.children].forEach((b, k) => { b.hidden = k >= ROW && !more_; }); measure(); grew(); }
  for (const n of strips) if (n.offsetParent) [...n.children].forEach((b, k) => {
    const any = loop(L.ANY, k), on = any && loop(L.SOUNDS, k) || (st[S.REC] && k === i), kind = loop(L.KIND, k);
    b.className = [!any && "none", on && "on", k === i && "cur", (st[S.QUEUE] === k || loop(L.FIRE, k)) && "soon", k === i && st[S.REC] && "rec", k === i && waiting() && "soon"].filter(Boolean).join(" ");
    put(b.children[1], !any && k !== i ? "\u00a0" : kind === UNDER ? (loop(L.REST, k) ? "off" : "under") : kind === ONCE ? "once" : barsOf(loop(L.BARS, k)));
    b.children[2].style.width = on ? `${100 * loop(L.AT, k)}%` : "0"; b.ariaLabel = `Loop ${k + 1}${any ? "" : ", empty"}`; pressed(b, k === i);
  });
  for (const b of recs) { pressed(b, st[S.REC]); put(b, waiting() ? (waiting() > 4 ? "Waits" : `● in ${waiting()}`) : "\u25cf Rec"); b.classList.toggle("waits", !!waiting()); }
  if (line.offsetParent) {
    const near = strips.some((n) => n.offsetParent), by = all(); recs[0].hidden = which.hidden = by; both.hidden = !by; line.classList.toggle("by", by);          // (the numbers are right over it: they say how far round it is)
    put(which.children[0], near ? "Open" : `Loop ${i + 1}  \u203a`); put(which.children[1], near ? `Loop ${i + 1}  \u203a` : barsOf(loop(L.BARS))); line.classList.toggle("on", !!st[S.REC]); which.children[2].style.width = !near && (loop(L.SOUNDS) || st[S.REC]) ? `${100 * loop(L.AT)}%` : "0";
    if (by) {
      const h = held() ? showing() : -1, k = h >= 0 ? (isCaught(h) && (lastHeld = h), h) : kin();
      put(roam, h >= 0 ? "Wander" : still() || "Wandering"); pressed(roam, h < 0); pressed(hold, h >= 0); hold.classList.toggle("off", k < 0);
      put(hold.children[0], k < 0 ? "No catch" : h >= 0 ? "Holding" : "Hold"); put(hold.children[1], k < 0 ? "yet" : `${h >= 0 && inTurn() ? "in turn" : `loop ${k + 1}`}${h >= 0 ? "  \u203a" : ""}`); hold.children[2].style.width = h >= 0 ? `${100 * loop(L.AT, h)}%` : "0";
    }
  }
  if (grab.offsetParent) {
    put(grab.children[0], "Catch the last"); put(grab.children[1], barsOf(grabBars)); less.classList.toggle("off", grabBars === 1); more.classList.toggle("off", grabBars === 16); grab.classList.toggle("off", !st[S.ASIDE] && !st[S.SEEN]);
    const no = st[S.ASIDE] ? ["Kept safe", "Pick a loop  \u203a"] : always && stuck() ? ["Full", "Make room  \u203a"] : !free().length || tight() ? [tight() ? "Nearly full" : `All ${LOOPS} used`, grab.children[1].textContent] : null; grab.classList.toggle("ask", !!no);   // (before it is pressed: it will ask which loop makes way)
    if (no) no.forEach((t, k) => put(grab.children[k], t));
  }
  if (line.offsetParent) { which.classList.toggle("ask", stuck()); if (stuck()) { put(which.children[0], "Full"); put(which.children[1], "Make room  \u203a"); } }
  if (!open && !always) return;
  [[`Loop ${i + 1}`, barsOf(loop(L.BARS))], ["Speed", SPEED[loop(L.SPEED)]], ["How much", muchIs(loop(L.PULL), loop(L.CHANCE))], ["Its turn", ["Next", "Under", "Once"][loop(L.KIND)]], ["All loops", ["Stay", "In order", "Wander"][st[S.CHAIN]]], ["Mutate", `${loop(L.MUTATE)}%`]].forEach((t, k) => { put(about[k].children[0], t[0]); put(about[k].children[1], t[1]); pressed(about[k], choose === ABOUT[k]); });
  pressed($("erase"), st[S.ERASE]); pressed($("find"), finding); $("lundo").classList.toggle("off", !steps); $("last").classList.toggle("off", !loop(L.ANY) || !loop(L.ROUND));
  for (const n of $("pick").querySelectorAll("*")) if (!n.classList.contains("dial")) n.sync?.();
  if (!open) return;
  put($("lname"), `Loop ${i + 1}`);
  put($("lwait"), st[S.WAIT] ? "Loops wait. Tap: on" : meet() || (loop(L.SPEED) === 2 ? barsOf(loop(L.BARS)) : `${barsOf(loop(L.BARS))} at ${SPEED[loop(L.SPEED)]}: ${barsOf(realBars())} round`)); $("lwait").classList.toggle("tap", !!st[S.WAIT]);
  signRow.sync(); stepsRow.sync();
  for (const n of $("rows").querySelectorAll(".edit .key")) n.sync?.();
}
function took(d) {                                          // from the worklet
  if (d.undone !== undefined) { done(d.undone); say(d.undone ? "Back one step" : "Nothing left to take back"); return; }
  if (d.did && d.got < 0 && d.waits && ["pg_take", "pg_catch", "pg_aside"].includes(d.did)) { st[S.ASIDE] = d.waits; if (open) view(false); make("way"); if (d.did === "pg_aside") say("There is no room for it there. Try a longer one"); return; }   // (kept safe, and the page asks which loop makes way)
  if (d.did === "pg_home" || (d.did === "pg_here" && d.got >= 0)) return;   // (the page said it)
  if (d.did) {
    if (d.got < 0) say({ pg_take: "Nothing has played yet", pg_catch: "Nothing has played yet", pg_aside: "It is gone", pg_last: free().length ? "It hasn't been round once yet" : `All ${LOOPS} loops are used. Clear one first`, pg_lift: free().length ? "Nothing moves in it" : `All ${LOOPS} loops are used. Clear one first`, pg_copy: free().length ? "No room for a copy. Clear a loop first" : `All ${LOOPS} loops are used. Clear one first`, pg_here: "No room for it. Clear a loop first" }[d.did]);
    else say({ pg_catch: `Caught in loop ${d.got + 1}. UNDO takes it back`, pg_aside: `Caught: it is loop ${d.got + 1} now. Undo brings the old one back`, pg_take: d.heard ? `Caught as you heard it, in loop ${d.got + 1}. Undo takes it back` : `Caught what your hands did: loop ${d.got + 1}`, pg_last: `That round is loop ${d.got + 1} now, as it was played`, pg_lift: `Lifted into loop ${d.got + 1}. Tap ${d.got + 1}: it comes once`, pg_copy: `A copy is in loop ${d.got + 1}` }[d.did]);
    return;
  }
  if (!d.lp) return;
  const was = st; st = d.lp; steps = d.steps;
  if (was && st[S.FULL] && !was[S.FULL] && st[S.REC]) say("No room for this. Tap Full to make some");   // (once, as it happens: the button goes on saying so)
  if (was && was[S.FULL] && !st[S.FULL] && was[S.REC]) hush();
  if (making === "empty" && was && was[S.TIGHT] && !tight()) make(null);   // (there is room now, whichever loop it was)
  if (d.rows) { const n = signs.length; rows = d.rows; signs = d.signs; holes = d.holes; rowsNow(); signRow.took(d.block); if (signs.length > n && st[S.REC]) say(`${soft(signs.reduce((a, b) => (sawSigns.has(b.id) ? a : b)).name)} is in loop ${cur() + 1} from ${waiting() ? "its start" : "here"}`); sawSigns = new Set(signs.map((q) => q.id)); }
  if (was && (was[S.CUR] !== st[S.CUR] || was[S.NAME] >> 2 !== st[S.NAME] >> 2)) { trail.clear(); if (was[S.NAME] >> 2 !== st[S.NAME] >> 2) wide = -1; }
  const at = loop(L.AT);
  for (const r of rows) { let T = trail.get(r.id); if (!T || (T.length && at < T.at(-1)[0])) trail.set(r.id, T = []); T.push([at, st[IS + r.id]]); }
}
window.addEventListener("resize", () => { measure(); requestAnimationFrame(measure); });
return {
  took, write, draw, view, touch, key, found, strip, line, room, catches: [grab, less, more],
  foundSign: () => { finding = false; if (signs.length) view(true); else { say(`Loop ${cur() + 1} has no presets`); write(); } },   // (FIND, and then the presets' own buttons)
  get open() { return open; }, get finding() { return finding; }, get steps() { return steps; }, get ready() { return !!st; }, get rec() { return st[S.REC]; }, get beats() { return waiting(); }, get erase() { return st[S.ERASE]; }, get led() { return st ? st[S.LED] : 0; }, get waits() { return st[S.WAIT]; }, get holds() { return !!st && held(); }, get aCatch() { return !!st && (held() || (st[S.MAIN] >= 0 && isCaught(st[S.MAIN])) || ALL.every((i) => !loop(L.ANY, i) || isCaught(i))); },
  get cur() { return cur(); }, get held() { return st[S.HELD]; }, get mine() { return st[S.BY]; },
  any: anyLoop, sounds: () => ALL.some((i) => loop(L.ANY, i) && loop(L.SOUNDS, i)),
  home, here, preset: (k) => (st ? st[S.HOME + k] : 0), away: (p) => !!st && four(p).some((k) => moved(k) || Math.abs(st[S.SET + k] - st[S.HOME + k]) > 3), moves: (p) => !!st && (!!st[S.REC] || four(p).some(moved)),
  spots: (o) => spots({ el, home, name: (k) => soft(kit.big(k)), ...o }), off: (k) => (st ? st[S.OFF + k] : 0), fieldOff: (f) => (st ? st[FIELD + DIAL * f + 4] : 0), has: (l, f) => rows.some((r) => r.lane === l && (f === undefined || r.now === f)),
  recOff: () => { if (st[S.REC]) rec(); else eraseOff(); }, wait: (on) => call("pg_set", HS.WAIT, on ? 1 : 0), undo: () => call("undo"),
};
}
