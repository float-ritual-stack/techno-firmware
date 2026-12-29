/* SPDX-License-Identifier: MPL-2.0 */
/* DEPARTURES' board: a row a sound, a card a letter, and a card that changes falls through a few others first. What a row says, which letter it
 * is at and how much of it stands comes from the firmware (sketches/tenement/board.h, web.c); this only draws it.
 *   row = { name, says, at, hit, here, near, lit, shut, tint: "r,g,b", first: the kick's } */
export const CELLS = 14;
const FACE = "Grotesk, 'Arial Narrow', sans-serif", clamp = (v, a = 0, b = 1) => Math.min(b, Math.max(a, v)), FLIP = 62;
const places = new Map();                                   // the cards of a row, wherever one is drawn: what they show, and what they are falling toward
const letter = () => String.fromCharCode(65 + Math.floor(26 * Math.random()));

function card(g, c, x, y, w, h, now, back, front, u) {
  const half = h / 2, r = Math.min(2.5 * u, w / 6);
  const side = (ch, top, squash = 1, shade = 0) => {        // one half of a card; squash: how far it stands off, seen from the front
    g.save(); g.beginPath(); g.rect(x, top ? y : y + half, w, half); g.translate(0, y + half); g.scale(1, squash); g.translate(0, -y - half);
    g.beginPath(); g.roundRect(x, top ? y : y + half, w, half, top ? [r, r, 0, 0] : [0, 0, r, r]); g.clip();
    g.fillStyle = back; g.fillRect(x, y, w, h);
    if (ch !== " ") { g.fillStyle = front; g.fillText(ch, x + w / 2, y + half + h * .035, w - 1.5 * u); }
    if (shade) { g.fillStyle = `rgba(4,4,8,${shade})`; g.fillRect(x, y, w, h); }
    g.restore();
  };
  if (c.left > 0) {
    if (now - c.t >= FLIP) { c.show = c.next; c.left--; c.t = now; c.next = c.left > 1 ? letter() : c.to; }
  }
  if (c.left > 0 && now >= c.t) {                           // the next one's upper half is there already; this one's falls over the lower
    const f = clamp((now - c.t) / FLIP); side(c.next, true); side(c.show, false);
    if (f < .5) side(c.show, true, 1 - 2 * f, .5 * f); else side(c.next, false, 2 * f - 1, .5 * (1 - f));
  } else { side(c.show, true); side(c.show, false); }
  g.fillStyle = "#08070c"; g.fillRect(x, y + half - .5 * u, w, 1.1 * u);
}

/* cards in a row, w wide and h high in all; where: whose cards these are (the same row may be on two screens). Returns where they end */
export function row(g, where, q, x, y, w, h, now, u, sand) {
  const n = Math.min(CELLS, q.name.length), each = w / CELLS, seen = places.get(where) ?? places.set(where, Array.from({ length: CELLS }, () => ({ show: " ", next: " ", to: " ", left: 0, t: 0 }))).get(where);
  g.font = `700 ${(Math.min(.9 * h, 1.5 * each)).toFixed(1)}px ${FACE}`; g.textAlign = "center"; g.textBaseline = "middle";
  seen.forEach((c, i) => {
    const to = i < n && i < q.here * n - .01 ? q.name[i] : " ";
    if (to !== c.to) { c.to = to; c.left = 2 + (i * 7 + q.name.length) % 4; c.t = now + 28 * i; c.next = c.left > 1 ? letter() : to; }
    const on = q.at === i && !q.shut && c.show !== " ", lit = on && q.hit;
    card(g, c, x + each * i, y, each - 1.6 * u, h, now, lit ? `rgb(${q.tint.map((v) => Math.round(v * (.5 + .5 * q.lit)))})` : on ? "#4a434a" : "#1d1b21", lit ? "#0c0b0e" : `rgba(${sand},${q.shut ? .25 : .38 + .62 * q.near})`, u);
  });
  g.textAlign = "left"; g.textBaseline = "alphabetic";
}
export const saysHue = (s, first) => (/^ON TIME/.test(s) ? "#9cc67e" : /^LEFT|^OFF/.test(s) ? "#8a8290" : /^LEAV/.test(s) ? "#ff6a52" : first ? "#d9cdb8" : "#ffb04c");
function said(g, q, x, y, size, right) {
  g.font = `400 ${size.toFixed(1)}px Draft, monospace`; g.textAlign = right ? "right" : "left"; g.fillStyle = saysHue(q.says, q.first);
  g.fillText(q.says, x, y); g.textAlign = "left";
}
/* a line of the board: its light, its cards, and what became of it at the right */
export function line(g, where, q, x, y, w, h, now, u, sand) {
  const cards = w * .74, high = Math.min(h, 34 * u);
  g.fillStyle = `rgba(${q.tint},${.25 + .75 * q.lit})`; g.fillRect(x, y, 3 * u, high);
  row(g, where, q, x + 7 * u, y, cards - 7 * u, high, now, u, sand); said(g, q, x + w, y + high / 2 + 4 * u, 11 * u, true);
}

/* the whole of it over a picture: rows with their words under them, and a train that goes by behind, brighter as the rails sound */
export function board(g, p, rows, sand, where = "board") {
  const { x, y, w, h, u, now, v, lit } = p, clear = h * (p.clear ?? 1), top = 14 * u, each = (clear - top) / 6, low = each < 52 * u, card_ = Math.min(each - 22 * u, 1.9 * w / CELLS), t = now / 1000;
  g.save(); g.beginPath(); g.rect(x, y, w, h); g.clip(); g.translate(x, y);
  const far = g.createLinearGradient(0, 0, 0, h); far.addColorStop(0, "#0b0a0f"); far.addColorStop(1, `rgba(${sand},${.05 + .16 * lit[3]})`); g.fillStyle = far; g.fillRect(0, 0, w, h);
  const go = (t * (30 + 190 * v[0]) * u) % (96 * u);        // TRAFFIC: how fast its windows go by
  for (let k = -1; k * 96 * u < w; k++) for (let r = 0; r < 6; r++) { g.fillStyle = `rgba(${sand},${.018 + .1 * lit[4] + .05 * lit[2] * (r & 1)})`; g.fillRect(k * 96 * u + (r & 1 ? go : 96 * u - go), top + r * each - 4 * u, 74 * u, each - 6 * u); }
  rows.forEach((q, l) => {
    const yy = top + l * each, x0 = 16 * u;
    if (low) { line(g, where + l, q, x0, yy, w - 2 * x0, each - 5 * u, now, u, sand); return; }   // (little room: its words beside it)
    g.fillStyle = `rgba(${q.tint},${.25 + .75 * q.lit})`; g.fillRect(x0, yy, 3 * u, card_);
    row(g, where + l, q, x0 + 8 * u, yy, w - 2 * x0 - 8 * u, card_, now, u, sand); said(g, q, x0 + 8 * u, yy + card_ + 12.5 * u, 10.5 * u, false);
  });
  g.restore();
}
