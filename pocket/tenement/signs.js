// SPDX-License-Identifier: MPL-2.0
// The presets that were put into a loop, as one row of its open view (TENEMENT's loops.js, HANDS' page): each name stands where it comes, and holds
// until the next. Touched, the row opens: how the loop goes from one to the next, and a line for each, to delete.
const REST = 4, PART = ["voice", "envelope", "LFO", "pattern"], PT = 32, U = (n) => `calc(${n} * var(--u))`;
const WAYS = [["Cut", "Each one is there at once, when its turn comes."], ["1 beat", "When its turn comes, it takes a beat to get there."], ["1 bar", "When its turn comes, it takes a bar to get there."], ["All the way", "Always on the way to the next one, and there when its turn comes."]];
const CSS = `
.presets .line { height: auto !important; min-height: ${U(48)}; } .presets .where { flex: 1; min-width: 0; position: relative; overflow: hidden; display: block; margin: ${U(6)} 0; min-height: ${U(36)}; }
.presets .where i { position: absolute; top: ${U(-6)}; bottom: ${U(-6)}; width: 1.5px; background: var(--pale); }
.presets .where span { position: absolute; height: ${U(17)}; line-height: ${U(17)}; padding-left: ${U(3)}; border-left: ${U(2)} solid var(--sand); background: var(--rim); color: var(--pale); font-size: ${U(10)}; letter-spacing: -.03em; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
.presets .where .on { border-color: var(--ac); color: var(--ac); } .presets .where .tail { border-color: transparent; }
.presets.wide .line { background: var(--up); } .presets .ways { display: grid; grid-template-columns: 1fr 1fr 1fr 1.4fr; gap: ${U(5)}; } .presets .edit p { color: var(--sand); margin: ${U(5)} 0; }
.presets .one { display: flex; align-items: center; min-height: ${U(40)}; border-top: 1px solid var(--rim); gap: ${U(8)}; } .presets .one span { color: var(--sand); } .presets .one .t { width: ${U(66)}; flex: none; } .presets .one b { font-weight: 400; flex: 1; min-width: 0; overflow: hidden; white-space: nowrap; }
.presets .one button { width: ${U(44)}; height: ${U(40)}; flex: none; color: var(--sand); font-size: ${U(17)}; }`;

/* the page's small helpers; lanes: the sounds' names; now(): the open loop's { bars, at, sounds, slide }; off(ids): delete these; way(k): go so from now on */
export function presets({ el, put, pressed, soft, lanes, now, off, way, turned }) {
  document.head.append(el("style", CSS));
  const n = el("div", "", { className: "ribbon presets" }), line = el("div", "", { className: "line" }), who = el("button", "", { className: "who" }), map = el("button", "", { className: "where" }), x = el("button", "\u00d7", { className: "x", ariaLabel: "Delete every preset in this loop" });
  const name = el("div", "Presets"), sub = el("span"), head = el("i"), edit = el("div", "", { className: "edit" }), ways = el("div", "", { className: "ways" }), says = el("p"), list = el("div");
  let signs = [], sig = "", wide = false;
  who.append(name, sub); line.append(who, map, x); n.append(line, edit); edit.append(ways, says, list); map.ariaLabel = "The presets in this loop, and where they come";
  WAYS.forEach(([t], k) => { const b = el("button", t, { className: "key", onclick: () => way(k) }); b.sync = () => pressed(b, now().slide === k); ways.append(b); });
  who.onclick = map.onclick = () => { n.open(!wide); turned(); };
  x.onclick = () => off(signs.map((q) => q.id));
  const when = (at) => { const b = Math.floor(at / PT) + 1, q = Math.floor(at % PT / 8) + 1; return `Bar ${b}${q > 1 ? `.${q}` : ""}`; };
  n.open = (on) => { wide = on; n.classList.toggle("wide", on); edit.hidden = !on; };
  n.open(false);
  n.fill = (s) => {
    const caught = s.some((q) => q.part === REST), { bars } = now(), all = bars * PT, to = JSON.stringify([s, bars]);
    signs = s; if (to === sig) return; sig = to;
    put(name, caught ? "Sounds" : "Presets"); ways.hidden = says.hidden = sub.hidden = caught;   // (all of each sound, as it was caught: one line a sound)
    if (caught) s = s.filter((q) => q.part === 0 || q.part === REST && !s.some((o) => o.lane === q.lane && o.part === 0));
    const rows = [...new Set(s.map((q) => q.lane * 5 + q.part))].sort((a, b) => a - b), bits = [];
    rows.forEach((r, k) => {                                 // a line for each part of each sound
      const own = s.filter((q) => q.lane * 5 + q.part === r).sort((a, b) => a.at - b.at), bit = (q, from, till, tail) => { if (till <= from) return; const b = el("span", tail ? "" : soft(q.name) || "Out", { className: `${q.on ? "on" : ""} ${tail ? "tail" : ""}` }); b.style.cssText = `left:${100 * from / all}%;width:calc(${100 * (till - from) / all}% - 1px);top:${U(19 * k)}`; bits.push(b); };
      own.forEach((q, i) => bit(q, q.at, own[i + 1]?.at ?? all));
      bit(own.at(-1), 0, own[0].at, true);                   // (the last one goes on over the end of the loop)
    });
    map.replaceChildren(...bits, head); map.style.minHeight = U(Math.max(36, 19 * rows.length));
    if (caught) {
      const by = [...new Set(s.map((q) => q.lane))].sort((a, b) => a - b);
      list.replaceChildren(...by.map((l) => { const o = el("div", "", { className: "one" }), all = [...new Set(s.filter((q) => q.lane === l).sort((a, b) => a.at - b.at).map((q) => soft(q.name) || "Out"))].join(", "); o.append(el("span", soft(lanes[l]), { className: "t" }), el("b", all), el("button", "\u00d7", { ariaLabel: `${soft(lanes[l])}: not in this loop`, onclick: () => off(signs.filter((q) => q.lane === l).map((q) => q.id)) })); return o; }));
      return;
    }
    list.replaceChildren(...[...s].sort((a, b) => a.at - b.at || a.lane - b.lane).map((q) => { const o = el("div", "", { className: "one" }); o.append(el("span", when(q.at), { className: "t" }), el("b", soft(q.name)), el("span", `${soft(lanes[q.lane])}${q.part ? ` ${PART[q.part]}` : ""}`), el("button", "\u00d7", { ariaLabel: `Delete ${soft(q.name)}`, onclick: () => off([q.id]) })); return o; }));
  };
  n.sync = () => { const { slide } = now(); put(sub, slide ? ["", "glide 1 beat", "glide 1 bar", "gliding"][slide] : "cut"); put(says, `${WAYS[slide][1]}${slide ? " Another kind of voice still cuts." : ""}`); for (const b of ways.children) b.sync(); };
  n.move = () => { const { at, sounds } = now(); head.hidden = !sounds; head.style.left = `${100 * at}%`; };
  return n;
}
