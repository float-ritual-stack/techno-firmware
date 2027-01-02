// SPDX-License-Identifier: MPL-2.0
// A session as text: what was there at the start and every message the page sent its worklet, with the block of sound it came before. The engine is
// the same every time, so that is all of it: tools/session.mjs plays it again, to the sample, and says in words what the hands did.
// It stays in this browser until someone shares it. Two are kept: this one, and the one before it.
const zip = (b) => {                                         // bytes, their runs of zeros counted, in base 64
  const o = []; for (let i = 0; i < b.length; i++) { if (b[i]) { o.push(b[i]); continue; } let n = 1; while (n < 255 && i + n < b.length && !b[i + n]) n++; o.push(0, n); i += n - 1; }
  let s = ""; for (let i = 0; i < o.length; i += 8192) s += String.fromCharCode(...o.slice(i, i + 8192)); return btoa(s);
};
const unzip = (t) => { const s = atob(t), o = []; for (let i = 0; i < s.length; i++) { const c = s.charCodeAt(i); if (c) o.push(c); else for (let n = s.charCodeAt(++i); n; n--) o.push(0); } return Uint8Array.from(o); };
/* a scene's loops, for the browser to keep: mostly empty room, so the same way, behind a run of none, which nothing else begins with. Those kept before this were not */
const MARK = "AAAA";
export const packLoops = (b) => MARK + zip(b), unpackLoops = (s) => (s.startsWith(MARK) ? unzip(s.slice(MARK.length)) : Uint8Array.from(atob(s), (c) => c.charCodeAt(0)));
const packed = (v) => (v instanceof Uint8Array ? { z: zip(v) } : Array.isArray(v) ? v.map(packed) : v && typeof v === "object" ? Object.fromEntries(Object.entries(v).map(([k, q]) => [k, packed(q)])) : v);
const arg = (v) => (typeof v === "number" ? String(v) : "j" + encodeURIComponent(JSON.stringify(packed(v) ?? null)));
const unpacked = (v) => {
  if (!v || typeof v !== "object") return v;
  if (typeof v.z === "string") return unzip(v.z);
  return Array.isArray(v) ? v.map(unpacked) : Object.fromEntries(Object.entries(v).map(([k, q]) => [k, unpacked(q)]));
};
const read = (s) => unpacked(JSON.parse(decodeURIComponent(s.slice(1))));
/* a shared session, as it stood when it was shared: { name, sets, scene, still, ... }. null: it doesn't say. One from before they said so still does
   when HANDS was opened again and nothing was done since: then it is as that last run began */
export function ended(text) {
  const lines = text.split(/\r?\n/), name = /^# (HANDS|TENEMENT) session/.exec(lines.find((l) => l.startsWith("# ")) ?? "")?.[1]; if (!name) return null;
  let from = lines.findLastIndex((l) => l.startsWith("#ended "));
  if (from < 0) { from = lines.findLastIndex((l) => l.startsWith("start ")); if (name !== "HANDS" || from < 0 || lines.slice(from + 1).some((l) => l && !/^\d+:(end$|note,|load,)/.test(l))) return null; }
  try { const v = read(lines[from].trim().split(" ").at(-1)); return v?.sets?.[v.scene] ? { ...v, name } : null; } catch { return null; }
}
const MOST = 60000;                                          // messages: after that the oldest moves are thinned, so that it stays small enough to send

/* now: how it stands, for whoever opens it again (THUMBS has none). move, off: the message a finger sends all the time, and the one when it lets go */
/** @param {{ name: string, key: string, build: string, now?: () => unknown, move?: string, off?: string }} it */
export function session({ name, key, build, now, move = "pg_move", off = "pg_off" }) {
  let runs = [], n = 0, from = 0;
  const later = `${key}-session`, before = `${key}-session-before`, get = (k) => { try { return localStorage.getItem(k); } catch { return null; } };
  try { const was = localStorage.getItem(later); if (was) { localStorage.setItem(before, was); localStorage.removeItem(later); } } catch { /* a page that may not keep anything */ }
  const seconds = () => runs.reduce((s, r) => s + (r.last ?? 0) * 128 / r.rate, 0);
  function thin() {                                          // every second move of the older half goes; where a finger let go stays as it was
    let seen = 0, k = 0; n = 0;
    for (const r of runs) { r.thin = true; r.log = r.log.map(([q, calls]) => [q, calls.filter((c, i) => { seen++; return c[0] !== move || seen > MOST / 2 || calls[i + 1]?.[0] === off || k++ & 1; })]).filter(([, c]) => c.length); for (const [, c] of r.log) n += c.length; }
  }
  function text() {
    const out = [`# ${name} session, ${new Date(from).toISOString()}, build ${build}, ${Math.round(seconds())} s, ${navigator.userAgent}`, "# To hear it again, or to read what was done: node tools/session.mjs THIS_FILE"];
    for (const r of runs) {
      out.push(`start ${new Date(r.at).toISOString()} rate=${r.rate}${r.thin ? " thinned" : ""} ${arg(r.state)}`);
      let at = 0, line = "";
      for (const [q, calls] of r.log) for (const [f, ...a] of calls) {
        const t = q - at; at = q;
        if (f === move) { line += `${line ? " " : ""}${t}~${a.map(arg)}`; if (line.length > 160) { out.push(line); line = ""; } continue; }
        if (line) { out.push(line); line = ""; }
        out.push([`${t}:${f}`, ...a.map(arg)].join());
      }
      if (line) out.push(line);
      out.push(`${(r.last ?? at) - at}:end`);
    }
    const end = now?.(); if (end) out.push(`#ended ${arg(end)}`);
    return out.join("\n") + "\n";
  }
  const save = () => { if (n) try { localStorage.setItem(later, text()); } catch { /* no room: it can still be shared while the page is open */ } };
  document.addEventListener("visibilitychange", () => { if (document.hidden) save(); }); addEventListener("pagehide", save);
  const kb = (t) => `${Math.max(1, Math.round(t.length / 1024))} KB`, long = (s) => (s < 90 ? `${Math.round(s)} seconds` : `${Math.round(s / 60)} minutes`);
  const give = async (/** @type {string} */ t, /** @type {(s: string) => void} */ says) => {
    const f = new File([t], `${name.toLowerCase()}-session-${(/\d{4}-\d\d-\d\dT[\d:]+/.exec(t)?.[0] ?? "before").slice(0, 16).replace(/[T:]/g, "-")}.txt`, { type: "text/plain" });
    if (navigator.canShare?.({ files: [f] })) { try { await navigator.share({ files: [f] }); return; } catch (e) { if (e.name === "AbortError") return; } }
    const a = document.createElement("a"); a.href = URL.createObjectURL(f); a.download = f.name; a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 60000); says("Saved as a file");
  };
  const copy = (/** @type {string} */ t, /** @type {(s: string) => void} */ says) => navigator.clipboard.writeText(t).then(() => says("Copied. Paste it in the chat"), () => says("This browser won't copy it. Share it instead"));
  return {
    text, give, copy, before: () => get(before), any: () => n > 0,
    begins(state, rate) { from ||= Date.now(); runs.push({ at: Date.now(), rate, state, log: [], last: 0 }); },   // (a page that stood still long enough begins another run)
    add(d) { const r = runs.at(-1); if (!r) return; if (d.q) r.last = d.q; if (!d.log) return; for (const e of d.log) { r.log.push(e); n += e[1].length; } if (n > MOST) thin(); },
    /* what a sheet shows of it */
    part(el, says) {
      const box = el("div"), row = el("div", "", { className: "row bar" }), p = el("p", "", { className: "cap" }), was = get(before), sofar = text();
      const button = (t, f) => row.append(el("button", t, { className: "key", onclick: f }));
      button("Share this session", () => give(text(), says));
      button("Copy it", () => copy(text(), says));
      if (was) button("Share the one before", () => give(was, says));
      p.textContent = `${long(seconds())}, ${kb(sofar)}: what you turned, held and looped, not the sound. It stays on this phone until you send it.`;
      box.append(el("h3", "Your session"), row, p);
      return box;
    },
  };
}
