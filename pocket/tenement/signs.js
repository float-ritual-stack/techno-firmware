// SPDX-License-Identifier: MPL-2.0
// The presets that were put into a loop, as blocks in its open view (TENEMENT's loops.js, HANDS' page): a row for each part of each sound, Voice, Envelope, LFO,
// Pattern, with its own lines under it. A block holds until the next: shove it along, pull an edge, or touch it and it opens into what it is made of. There a finger
// draws along each dial, and it is "Dot, bent": this block, here. The preset is never touched (sketches/tenement/blocks.h does all of it).
// lf1m, 2026-12-31: "break out the name into the values ... i could then go and wiggle and draw on it"
const REST = 4, PART = ["Voice", "Envelope", "LFO", "Pattern"], PT = 32, LEAST = 2, U = (n) => `calc(${n} * var(--u))`, SVG = "http://www.w3.org/2000/svg";
const WAYS = [["Cut", "Each one is there at once, when its turn comes."], ["1 beat", "When its turn comes, it takes a beat to get there."], ["1 bar", "When its turn comes, it takes a bar to get there."], ["All the way", "Always on the way to the next one, and there when its turn comes."]];
const CSS = `
.presets .line { background: var(--ground); } .presets .where { flex: 1; min-width: 0; position: relative; overflow: hidden; margin: ${U(5)} 0; touch-action: pan-y; cursor: grab; }
.presets .where > i { position: absolute; top: 0; bottom: 0; width: 1.5px; background: var(--pale); pointer-events: none; z-index: 3; }
#roll .presets .block { position: absolute; top: 0; bottom: 0; padding: 0 ${U(3)} 0 ${U(5)}; text-align: left; border-left: ${U(2)} solid var(--sand); background: var(--rim); color: var(--pale); font-size: ${U(11)}; letter-spacing: -.03em; white-space: nowrap; overflow: hidden; touch-action: pan-y; box-shadow: inset -1px 0 0 var(--ground); cursor: inherit; }
.presets .block span { display: block; overflow: hidden; pointer-events: none; } .presets .block small { display: block; font-size: ${U(9)}; color: var(--ac); }
#roll .presets .block.on { border-color: var(--ac); color: var(--ac); } #roll .presets .block.tail { border-color: transparent; } #roll .presets .block.open { background: var(--sand); color: var(--ground); } .presets .block.open small { color: inherit; }
.presets .where.goes .block { transition: left .12s, width .12s; } #roll .presets .where.goes .block.held { transition: none; z-index: 2; background: var(--else); color: var(--ground); } .presets .where.pulls { cursor: ew-resize; } .presets .where.goes { cursor: grabbing; }
.presets.wide, .presets.wide .line { background: var(--up); } .presets.wide .line { height: ${U(48)}; } .presets .edit { padding: ${U(4)} 0 ${U(10)}; } .presets .edit > p { color: var(--sand); margin: ${U(5)} ${U(12)} 0; }
.swaps { display: flex; gap: ${U(4)}; overflow-x: auto; overscroll-behavior-x: contain; scrollbar-width: none; padding: ${U(2)} ${U(12)} ${U(6)}; } .swaps::-webkit-scrollbar { display: none; } #roll .swaps .key { flex: none; padding: 0 ${U(9)}; height: ${U(34)}; }
.along { display: flex; height: ${U(40)}; border-top: 1px solid var(--rim); } .along .what { width: ${U(78)}; flex: none; padding: ${U(5)} 0 0 ${U(12)}; overflow: hidden; white-space: nowrap; line-height: 1.25; font-size: ${U(11)}; } .along .what b { display: block; font-weight: 400; color: var(--sand); font-size: ${U(10)}; }
.along .in { flex: 1; min-width: 0; position: relative; margin-right: ${U(12)}; touch-action: none; cursor: crosshair; background: var(--ground); } .along svg { position: absolute; inset: ${U(4)} 0; width: 100%; height: calc(100% - ${U(8)}); overflow: visible; pointer-events: none; }
.along path { fill: none; stroke: var(--sand); stroke-width: 1.5; vector-effect: non-scaling-stroke; } .along.bent path { stroke: var(--ac); stroke-width: 2.5; } .along.bent .what b { color: var(--ac); } .along .in > i { position: absolute; top: 0; bottom: 0; width: 1.5px; background: var(--pale); pointer-events: none; }
.presets .picks { display: grid; grid-template-columns: 1fr 1fr; gap: ${U(14)}; min-height: ${U(42)}; padding: ${U(6)} ${U(12)} 0; } .presets .picks:empty { display: none; }
.beats { display: grid; grid-template-columns: repeat(16, 1fr); gap: ${U(3)}; padding: ${U(4)} ${U(12)}; } #roll .beats button { height: ${U(34)}; background: var(--ground); min-width: 0; } #roll .beats button:nth-child(4n+1) { box-shadow: inset 0 ${U(2)} 0 var(--sand); } #roll .beats button[aria-pressed=true] { background: var(--ac); } .beats .past { opacity: .35; }
#roll .presets .edit .bar { padding: ${U(4)} ${U(12)} ${U(6)}; } .presets .bar .key { flex: 1; }`;

/* the page's small helpers, and its hand and dial; lanes: the sounds' names; now(): the open loop's { bars, at, sounds, slide }; change(...calls): a step that Undo takes
 * back; call(...): a part of one; turned(): a row came, went or grew; say: the page's line of words */
export function presets({ el, put, pressed, soft, hand, dial, lanes, now, change, call, turned, say }) {
  document.head.append(el("style", CSS));
  let signs = [], open = -1, block = null, shown = "", unfolded = new Set(), drawing = null, told = false;
  const nodes = new Map(), all = () => now().bars * PT, mod = (a, n) => ((a % n) + n) % n, clamp = (x, a, b) => Math.min(b, Math.max(a, x));
  const called = (q) => soft(q.name) || "Out";
  /* its ring: each with where it begins and how long it holds, in points */
  const ring = (own) => { const n = all(), s = [...own].sort((a, b) => a.at - b.at); return s.map((q, i) => ({ q, at: q.at, len: s.length < 2 ? n : mod(s[(i + 1) % s.length].at - q.at, n) })); };
  const show = (id) => { open = open === id ? -1 : id; block = null; shown = ""; call("pg_block_open", open); if (open >= 0 && !told) { told = true; say("Draw along a line. A tap makes it level"); } turned(); };

  /* ---- a row: one part of one sound. lane, part; whole: a sound of a catch, folded, one line for all of it */
  function row(lane, part, whole) {
    const n = el("div", "", { className: "ribbon presets" }), line = el("div", "", { className: "line" }), who = el("button", "", { className: "who" }), map = el("div", "", { className: "where" }), x = el("button", "\u00d7", { className: "x" }), head = el("i"), edit = el("div", "", { className: "edit" });
    const name = el("div"), sub = el("span"), bits = new Map();
    n.dataset.row = `${lane}.${whole ? "all" : part}`; who.append(name, sub); line.append(who, map, x); map.append(head); n.append(line, edit); edit.hidden = true;
    let own = [], sig = "", grab = null, slid = false;
    const place = (b, at, len) => { const m = all(); b.style.left = `${100 * at / m}%`; b.style.width = `${100 * len / m}%`; };
    const lay = (r, held) => {                               // the last one goes on over the loop's end: a second piece of it
      const seen = new Set(), m = all();
      for (const { q, at, len } of r) for (const [k, from, long] of [["", at, Math.min(len, m - at)], ["tail", 0, at + len - m]]) {
        if (long <= 0) continue;
        const key = q.id + k; let b = bits.get(key);
        if (!b) { b = el("button", "", { className: "block" }); b.t = el("span"); b.s = el("small"); b.append(b.t, b.s); b.onclick = () => { if (slid) return; if (whole) fold(); else show(b.q.id); }; b.onkeydown = keys; bits.set(key, b); map.append(b); }
        seen.add(key); b.q = q; if (held !== q.id) place(b, from, long);
        put(b.t, k ? "" : called(q)); put(b.s, !k && q.bent && !whole ? "bent" : ""); b.tabIndex = k ? -1 : 0; b.ariaLabel = `${called(q)}${q.bent ? ", bent" : ""}, ${soft(lanes[lane])} ${PART[part].toLowerCase()}`;
        b.className = `block ${k} ${q.on ? "on" : ""} ${q.id === open ? "open" : ""} ${held === q.id ? "held" : ""}`;
      }
      for (const [key, b] of bits) if (!seen.has(key)) { b.remove(); bits.delete(key); }
    };
    const fold = () => { if (unfolded.has(lane)) unfolded.delete(lane); else unfolded.add(lane); turned(); };
    const order = (id, to) => change(["pg_block_order", id, to]);
    const keys = (e) => {
      const r = ring(own), k = r.findIndex((o) => o.q.id === e.currentTarget.q.id), by = { ArrowLeft: -1, ArrowRight: 1 }[e.key];
      if (whole || k < 0) return;
      if (by && r.length > 1) { e.preventDefault(); e.stopPropagation(); order(r[k].q.id, clamp(k + by, 0, r.length - 1)); }
      if (e.key === "Delete" || e.key === "Backspace") { e.preventDefault(); e.stopPropagation(); off(r[k].q.id); }
    };
    who.onclick = () => { if (whole || part === 0 && unfolded.has(lane)) fold(); else { const r = ring(own), is = r.find((o) => o.q.id === open) ?? r.find((o) => o.q.on) ?? r[0]; if (is) show(is.q.id); } };
    x.ariaLabel = `Delete ${whole ? "all of it" : "this row"}`;
    x.onclick = () => { change(...n.ids.map((i) => ["pg_sign_off", i])); say("Gone. Undo brings it back"); };

    /* a finger on it: near where two meet it pulls that edge, else it takes the block along. (Up and down is the list's own) */
    const point = (e) => { const b = map.getBoundingClientRect(); return { at: clamp((e.clientX - b.left) / b.width, 0, .99999) * all(), px: all() / b.width }; };
    const near = (e) => {                                    // the block whose start is under it, or -1
      const { at, px } = point(e), r = ring(own), m = all();
      if (r.length < 2) return -1;
      for (const [k, o] of r.entries()) { const before = r[(k + r.length - 1) % r.length], d = mod(at - o.at + m / 2, m) - m / 2; if (d < 0 ? -d < Math.min(10 * px, before.len / 4) : d < Math.min(10 * px, o.len / 4)) return k; }
      return -1;
    };
    map.addEventListener("pointermove", (e) => { if (!grab && !whole && e.pointerType === "mouse") map.classList.toggle("pulls", near(e) >= 0); });
    map.addEventListener("pointerdown", (e) => {
      if (whole || grab || (e.pointerType === "mouse" && e.button)) return;
      const r = ring(own), { at } = point(e), edge = near(e), k = edge >= 0 ? edge : r.findIndex((o) => mod(at - o.at, all()) < o.len);
      if (k >= 0 && r.length > 1) grab = { id: e.pointerId, x0: e.clientX, at, r, k, edge: edge >= 0, on: false, by: 0, to: k };
    });
    map.addEventListener("pointermove", (e) => {
      const g = grab; if (!g || e.pointerId !== g.id) return;
      if (!g.on) { if (Math.abs(e.clientX - g.x0) < 6) return; g.on = true; map.setPointerCapture(e.pointerId); if (!g.edge) map.classList.add("goes"); }
      const m = all(), q = g.r[g.k], px = point(e).px, moved = (e.clientX - g.x0) * px;
      if (g.edge) {
        const before = g.r[(g.k + g.r.length - 1) % g.r.length];
        g.by = clamp(Math.round((q.at + moved) / LEAST) * LEAST - q.at, LEAST - before.len, q.len - LEAST);
        lay(g.r.map((o) => (o === q ? { q: o.q, at: mod(o.at + g.by, m), len: o.len - g.by } : o === before ? { ...o, len: o.len + g.by } : o)));
        return;
      }
      const rest = g.r.filter((o) => o !== q), base = g.r[0].at, mid = clamp(mod(q.at - base, m) + moved, 0, m - q.len) + q.len / 2;
      let to = 0, u = 0;
      for (const o of rest) { if (mid > u + o.len / 2 + (to >= g.k ? q.len : 0) * .5) to++; u += o.len; }
      g.to = to; rest.splice(to, 0, q); u = base;
      lay(rest.map((o) => { const at = mod(u, m); u += o.len; return { ...o, at }; }), q.q.id);
      place(bits.get(`${q.q.id}`), mod(mid - q.len / 2 + base, m), q.len);
    });
    const end = (e, lost) => {
      const g = grab; if (!g || e.pointerId !== g.id) return;
      grab = null; map.classList.remove("goes");
      if (!g.on) return;
      slid = true; setTimeout(() => { slid = false; }, 60);
      if (lost) { lay(ring(own)); return; }
      const id = g.r[g.k].q.id;
      if (g.edge ? g.by : g.to !== g.k) {                    // (here it is so already; the worklet says the same in a moment)
        if (g.edge) change(["pg_block_edge", id, g.by]); else order(id, g.to);
      } else lay(ring(own));
    };
    map.addEventListener("pointerup", (e) => end(e, false)); map.addEventListener("pointercancel", (e) => end(e, true));

    n.fill = (s, ids) => {
      own = s; n.ids = ids;
      put(name, whole ? soft(lanes[lane]) : PART[part]); put(sub, whole ? "all of it" : soft(lanes[lane])); who.ariaLabel = `${soft(lanes[lane])} ${whole ? "" : PART[part].toLowerCase()}`;
      const to = JSON.stringify([s, all(), open]); if (to === sig || grab?.on) return; sig = to; lay(ring(own));
    };
    n.move = ({ at, sounds }) => { head.hidden = !sounds; head.style.left = `${100 * at}%`; };
    n.edit = edit;
    return n;
  }
  const off = (id) => { if (open === id) { open = -1; call("pg_block_open", -1); } change(["pg_block_off", id]); say("Gone. Undo brings it back"); };

  /* ---- the open one: what it is made of. A line for each dial, as long as the block; what is a choice and no amount has a slider with its names */
  let lines = [], picks = [], keysOf = [], beats = [], swaps = null, ways = null, says = null, plain = null, near = null;
  const has = (f) => block?.dials.find((d) => d.f === f);
  function along(f) {
    const n = el("div", "", { className: "along" }), what = el("div", "", { className: "what" }), t = el("span"), v = el("b"), on = el("div", "", { className: "in" }), svg = document.createElementNS(SVG, "svg"), path = document.createElementNS(SVG, "path"), head = el("i");
    svg.setAttribute("preserveAspectRatio", "none"); svg.append(path); what.append(t, v); on.append(svg, head); n.append(what, on); on.tabIndex = 0; on.setAttribute("role", "slider");
    const at = (e) => clamp(Math.floor((e.x - e.box.left) / e.box.width * block.len), 0, block.len - 1), up = (e) => clamp(1 - (e.y - e.box.top - 4) / (e.box.height - 8), 0, 1);
    const trace = () => { const l = has(f)?.line; if (!l) return; svg.setAttribute("viewBox", `0 0 ${Math.max(1, l.length - 1)} 255`); path.setAttribute("d", `M${Array.from(l, (y, i) => `${i} ${255 - y}`).join("L")}`); };
    const level = (y) => { const d = has(f); call("pg_block_draw", block.id, f, 0, block.len - 1, y, y); d.line.fill(255 * y); trace(); };
    hand(on, {
      down: (e) => { if (!block) return; e.box = on.getBoundingClientRect(); drawing = f; change(); e.i = at(e); e.v = up(e); },
      move: (e) => {
        const d = has(f); if (!d || drawing !== f || (e.far < 5 && !e.drew)) return;
        const i = at(e), y = up(e), j = e.i, w = e.v; e.drew = true;
        call("pg_block_draw", block.id, f, j, i, w, y);
        for (let k = Math.min(i, j); k <= Math.max(i, j); k++) d.line[k] = 255 * (i === j ? y : w + (y - w) * (k - j) / (i - j));
        e.i = i; e.v = y; n.classList.add("bent"); trace();
      },
      up: (e, lost) => { if (drawing !== f) return; if (!lost && !e.drew && has(f)) level(e.v); drawing = null; },
    });
    on.onkeydown = (e) => { const by = { ArrowUp: .02, ArrowRight: .02, ArrowDown: -.02, ArrowLeft: -.02 }[e.key], d = has(f); if (!by || !d) return; e.preventDefault(); e.stopPropagation(); change(); level(clamp(d.line[0] / 255 + by, 0, 1)); };
    n.sync = () => { const d = has(f); if (!d) return; put(t, soft(d.name)); put(v, soft(d.says)); on.ariaLabel = soft(d.name); on.ariaValueText = soft(d.says); n.classList.toggle("bent", d.lined); if (drawing !== f) trace(); };
    n.move = (x) => { head.hidden = x < 0; head.style.left = `${100 * x}%`; };
    return n;
  }
  function build(edit) {
    const b = (t, f, is) => { const k = el("button", t, { className: "key", onclick: f }); if (is) { k.sync = () => pressed(k, is()); keysOf.push(k); } return k; }, id = block.id, bar = el("div", "", { className: "bar" }), wayRow = el("div", "", { className: "bar" }), pickRow = el("div", "", { className: "picks" });
    keysOf = []; beats = [];
    swaps = el("div", "", { className: "swaps" }); swaps.ariaLabel = "Another preset in its place";
    swaps.append(...block.list.map(([what, name]) => b(soft(name), () => change(["pg_block_swap", id, what]), () => block?.name === name)));
    lines = block.dials.filter((d) => !d.pick).map((d) => along(d.f));
    picks = block.dials.filter((d) => d.pick).map((d) => dial(() => { const q = has(d.f) ?? d; return { v: q.v, lo: q.lo, hi: q.hi, name: soft(q.name), text: soft(q.says) }; }, (v) => { const q = has(d.f); if (q) q.v = v; call("pg_block_set", id, d.f, v); }, { down: () => { change(); }, up: () => {} }));
    pickRow.append(...picks);
    near = el("p", `${soft(lanes[block.lane])} is in front while this is open. Close it and the mix is yours again.`, { className: "near" });
    if (block.part === 3) { const g = el("div", "", { className: "beats" }); for (let i = 0; i < 32; i++) { const k = el("button", "", { onclick: () => change(["pg_block_step", id, i]), ariaLabel: `Step ${i + 1}` }); k.sync = () => { if (!block) return; k.hidden = i >= Math.max(block.written, block.round); k.classList.toggle("past", i >= block.round); pressed(k, block.bits >>> i & 1); }; beats.push(k); g.append(k); } edit.replaceChildren(swaps, bar, g, pickRow); }
    else edit.replaceChildren(swaps, bar, ...lines, pickRow);
    plain = b("As it was", () => change(["pg_block_plain", id])); plain.sync = () => { plain.disabled = !block?.bent; plain.classList.toggle("off", !block?.bent); }; keysOf.push(plain);
    bar.append(b("Split", () => { if (block && block.len < 2 * LEAST) say("It is as short as it gets"); else change(["pg_block_split", id]); }), plain, b("Delete", () => off(id)));
    ways = WAYS.map(([t], k) => b(t, () => change(["pg_set", 12, k]), () => now().slide === k)); wayRow.append(...ways); says = el("p");
    bar.after(near);
    edit.append(el("p", "From one to the next, in this loop:"), wayRow, says);
  }
  const fresh = () => { if (near) near.hidden = !block?.front; for (const n of [...lines, ...picks, ...keysOf, ...beats]) n.sync?.(); const { slide } = now(); if (says) put(says, `${WAYS[slide][1]}${slide ? " Another kind of voice still cuts." : ""}`); };

  const it = {
    /* the rows there are now, in their order: [node, lane, part] */
    rows(s) {
      signs = s;
      const caught = new Set(s.filter((q) => q.part === REST).map((q) => q.lane)), out = [], live = new Set();
      if (open >= 0 && !s.some((q) => q.id === open)) { open = -1; block = null; shown = ""; call("pg_block_open", -1); }
      const add = (lane, part, whole, own, ids) => { const key = `${lane}.${whole ? "all" : part}`; let n = nodes.get(key); if (!n) nodes.set(key, n = row(lane, part, whole)); live.add(key); n.fill(own, ids); const wide = !whole && own.some((q) => q.id === open); n.classList.toggle("wide", wide); n.edit.hidden = !wide || !block; if (!wide && n.edit.firstChild) n.edit.replaceChildren(); out.push([n, lane, part]); };
      for (const lane of [...new Set(s.map((q) => q.lane))].sort((a, b) => a - b)) {
        const own = s.filter((q) => q.lane === lane);
        if (caught.has(lane)) {                              // (caught as it was heard: one line for all of a sound, until it is unfolded)
          const main = own.filter((q) => q.part === 0);
          add(lane, 0, true, main.length ? main : own.filter((q) => q.part === REST), own.map((q) => q.id));
          if (!unfolded.has(lane)) continue;
        }
        for (let p = 0; p < REST; p++) { const some = own.filter((q) => q.part === p); if (some.length) add(lane, p, false, some, some.map((q) => q.id)); }
      }
      for (const [key, n] of nodes) if (!live.has(key)) { n.remove(); nodes.delete(key); }
      return out;
    },
    took(b) {                                                // from the worklet: the open one, or null
      if (b && b.id !== open) return;
      if (!b) { block = null; return; }
      if (drawing !== null && block) { const l = has(drawing)?.line, d = b.dials.find((q) => q.f === drawing); if (l && d && l.length === d.line.length) d.line = l; }   // (what a finger draws just now is further on)
      block = b;
      const n = nodes.get(`${b.lane}.${b.part}`), is = [b.id, b.dials.map((d) => d.f), b.list.length, b.dials.map((d) => d.name)].join();
      if (!n) return;
      if (is !== shown || !n.edit.firstChild) { const first = !shown.startsWith(`${b.id},`); shown = is; build(n.edit); n.edit.hidden = false; fresh(); if (first) { n.scrollIntoView({ block: "nearest" }); swaps.scrollLeft = (swaps.querySelector("[aria-pressed=true]")?.offsetLeft ?? 0) - 60; } }
      fresh();
    },
    sync() { if (block) fresh(); },
    move() {
      const t = now(); for (const n of nodes.values()) n.move(t);
      if (!block) return;
      const x = t.sounds ? mod(t.at * all() - block.at, all()) / block.len : -1; for (const n of lines) n.move(x < 1 ? x : -1);
    },
    shut() { if (open >= 0) { open = -1; block = null; shown = ""; call("pg_block_open", -1); } unfolded = new Set(); },
  };
  return it;
}
