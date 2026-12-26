// SPDX-License-Identifier: MPL-2.0
// One toy in coffee table mode, checked without ears.   node coffee/tests/check.mjs build/coffee/site TOY
import { open, measure } from "./toy.mjs";
const [site, toy] = process.argv.slice(2), file = `${site}/toys/${toy}.wasm`;
let bad = 0;
const check = (ok, t) => { console.log(`${ok ? "ok    " : "FAILED"} ${toy}: ${t}`); bad += !ok; };
const values = (t) => Array.from({ length: t.ex.coffee_values() }, (_, p) => t.ex.coffee_value(p));
const apart = (a, b) => { const top = Math.max(...a.oct, ...b.oct) - 55; return a.oct.reduce((s, x, i) => s + Math.abs(Math.max(x, top) - Math.max(b.oct[i], top)), 0) / 10; };

for (let m = 0; m < 4; m++) {
  const at = [];
  for (const d of [0, 0.25, 0.5, 0.75, 1]) {
    const t = await open(file, { mood: m, dial: d });
    t.run(5);
    const x = t.run(12), k = measure(x);
    k.ok = x.l.every(Number.isFinite) && k.peak < 0.99 && k.lufs > -30;
    at.push(k);
    if (d === 0.5) {
      const off = values(t).filter((v, p) => v !== t.ex.coffee_own(p)).length;
      check(off <= 1, `mood ${m}, dial in the middle: the toy's own sound (${off} value kept another way)`);
    }
  }
  check(at.every((k) => k.ok), `mood ${m}: sounds everywhere, nothing clips (peaks ${at.map((k) => k.peak.toFixed(2)).join(" ")})`);
  const steps = at.slice(1).map((k, i) => apart(at[i], k)), loud = at.map((k) => k.lufs);
  check(Math.min(...steps) > 1.5, `mood ${m}: each quarter of the dial is another sound (${steps.map((x) => x.toFixed(1)).join(" ")} dB apart)`);
  check(Math.max(...loud) - Math.min(...loud) < 5, `mood ${m}: it is not a volume knob (${loud.map((x) => x.toFixed(1)).join(" ")} LUFS)`);
}
{ // a fast turn loses nothing; let go, it stays; a while later it wanders, and not far
  const t = await open(file);
  t.run(1);
  for (let i = 0; i < 20; i++) { t.ex.coffee_turn(0.01); t.run(0.01); }
  t.run(2);
  check(Math.abs(t.ex.coffee_pos() - 0.7) < 0.005, `20 quick clicks of 0.01 land where they add up (${t.ex.coffee_pos().toFixed(3)})`);
  t.run(40);
  check(Math.abs(t.ex.coffee_pos() - 0.7) < 0.005, "it stays there for the first 40 s");
  let lo = 1, hi = 0;
  t.run(240, () => { const p = t.ex.coffee_pos(); lo = Math.min(lo, p); hi = Math.max(hi, p); });
  check(hi - lo > 0.08 && lo > 0.53 && hi < 0.87, `then it wanders round it (${lo.toFixed(2)} to ${hi.toFixed(2)} in 4 minutes)`);
  const p = t.ex.coffee_pos();
  t.ex.coffee_turn(0.02);
  t.run(0.5);
  check(Math.abs(t.ex.coffee_pos() - p - 0.02) < 0.01, "a hand takes it from where it had wandered to");
}
{ // turned right down it stays down
  const t = await open(file, { dial: 0 });
  t.run(150);
  check(t.ex.coffee_pos() < 0.001, "right down stays right down");
}
{ // another mood: all of it has arrived in 15 s, and what is a choice only changed on the one
  const t = await open(file, { mood: 2 });
  t.run(3);
  t.ex.coffee_mood(0);
  t.run(15);
  const off = values(t).filter((v, p) => Math.abs(v - t.ex.coffee_own(p)) > Math.max(1, 0.02 * Math.abs(v))).length;
  check(off <= 1, `another mood is all there 15 s later (${off} value kept another way)`);
}
if ("coffee_moods" in (await open(file)).ex) { // moods of its own: four that differ, each its button's, and after a while it goes on by itself
  const four = [];
  for (let m = 0; m < 4; m++) { const t = await open(file, { mood: m }); t.run(8); check(t.ex.coffee_button() === m, `button ${m}: its mood is on`); four.push(measure(t.run(24))); }
  const d = four.flatMap((a, i) => four.slice(i + 1).map((b) => apart(a, b)));
  check(Math.min(...d) > 2, `its four moods are four sounds (${d.map((x) => x.toFixed(1)).join(" ")} dB apart)`);
  const stays = await open(file);
  let left = 0;
  stays.run(420, () => { left += stays.ex.coffee_button() !== 2; });
  check(!left, "the button it opens on stays on for seven minutes");
  const t = await open(file, { mood: 0 }), was = new Set();
  t.run(420, () => was.add(t.ex.coffee_button()));
  check(was.size > 1, `another, left alone for seven minutes, goes on to others (buttons lit: ${[...was].join(" ")})`);
}
{ // a button held, then let go: the kick goes and comes back. The hum has the kick's own pitch, so not how loud the low end is but how
  // much it jumps: under 100 Hz, the loudest 20 ms over the middle one, dB
  const t = await open(file, { mood: 2 });
  t.run(6);
  const jumps = ({ l, r }) => {
    let y = 0, z = 0, k = 1 - Math.exp(-2 * Math.PI * 90 / 44100), e = 0;
    const out = [];
    for (let i = 0; i < l.length; i++) { y += k * (l[i] + r[i] - y); z += k * (y - z); e += z * z; if (i % 882 === 881) { out.push(10 * Math.log10(e / 882 + 1e-9)); e = 0; } }
    out.sort((p, q) => p - q);
    return out[Math.floor(out.length * 0.97)] - out[Math.floor(out.length * 0.5)];
  };
  const a = t.run(4), before = measure(a);
  t.ex.coffee_lean(1);
  t.run(1.5);
  const b = t.run(3), held = measure(b);
  t.ex.coffee_lean(0);
  t.run(5);
  const c = t.run(4);
  const fell = Math.max(before.oct[0], before.oct[1]) - Math.max(held.oct[0], held.oct[1]);
  check(jumps(b) < 0.6 * jumps(a) || fell > 15, `held: the kick is gone (the low end falls ${fell.toFixed(1)} dB; it jumps ${jumps(a).toFixed(1)} dB, then ${jumps(b).toFixed(1)})`);
  check(apart(before, held) > 2, `held: clearly another thing (${apart(before, held).toFixed(1)} dB apart)`);
  check(Math.abs(jumps(c) - jumps(a)) < 3, `let go: the kick is back (${jumps(c).toFixed(1)} dB)`);
}
{ // the mood that is on, tapped again: other sound, nothing broken
  const t = await open(file, { mood: 2 }), u = await open(file, { mood: 2 });
  t.run(3); u.run(3);
  t.ex.coffee_mood(2);
  const x = t.run(8), y = u.run(8);
  check(x.l.some((v, i) => Math.abs(v - y.l[i]) > 0.01), "its own button again: another go of the same mood");
}
if (bad) { console.log(`${toy}: ${bad} FAILED`); process.exit(1); }
