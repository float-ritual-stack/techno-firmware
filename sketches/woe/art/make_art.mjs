// SPDX-License-Identifier: MPL-2.0
// The art as tables for the FM-1: node sketches/woe/art/make_art.mjs writes sketches/woe/art.h
// The ANSI parser is the w0e Chronicles page's, cut down to what these files use.
import { readdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

const here = dirname(fileURLToPath(import.meta.url));
const W = 80, MAX_ROWS = 130;
const NAME = [                           // what the screen calls each, in the files' order: the sparse ones first
  "NEW USER", "EPOCH", "NEO JELLO", "TORTURE", "FOR ESCAPE",
  "AUTO-MESSAGE", "U_R", "HACK SHACK FILES", "SEALED FATE", "EPOCH, THE FIRST",
  "HACK SHACK IN S", "REV-X", "EPOCH MESSAGES", "EPOCH EYES", "WOE NUV",
  "EUPHORIA", "DAMAGE INC", "MATRIX FOR CERTS", "EPOCH MENU", "HOW NOT TO",
  "HELLCOR", "DEMONS DEN", "EPOCH LOGIN", "FUDGE INTERFACE", "THE LAST ONE",
  "COLLY",
];

function parse(b) {
  const n = b.length;
  let end = n >= 128 && b.subarray(n - 128, n - 121).toString("latin1") === "SAUCE00" ? n - 128 : n;
  const eof = b.indexOf(26);
  if (eof >= 0 && eof < end) end = eof;
  const rows = [];
  const row = (y) => { while (rows.length <= y) rows.push(Array.from({ length: W }, () => [32, 7])); return rows[y]; };
  let x = 0, y = 0, fg = 7, bg = 0, bold = false, sx = 0, sy = 0;
  for (let i = 0; i < end; i++) {
    const c = b[i];
    if (c === 27 && b[i + 1] === 91) {
      let j = i + 2, p = "";
      while (j < end && ((b[j] >= 48 && b[j] <= 59) || b[j] === 63 || b[j] === 61)) p += String.fromCharCode(b[j++]);
      i = j;
      const a = p.replace(/[?=]/g, "").split(";").map((v) => (v === "" ? 0 : parseInt(v, 10))), n1 = a[0] || 1;
      switch (String.fromCharCode(b[j])) {
        case "m":
          for (const v of a) {
            if (v === 0) { fg = 7; bg = 0; bold = false; }
            else if (v === 1) bold = true;
            else if (v === 22) bold = false;
            else if (v >= 30 && v <= 37) fg = v - 30;
            else if (v >= 40 && v <= 47) bg = v - 40;
          }
          break;
        case "C": x = Math.min(W - 1, x + n1); break;
        case "D": x = Math.max(0, x - n1); break;
        case "A": y = Math.max(0, y - n1); break;
        case "B": y += n1; break;
        case "H": case "f": y = Math.max(0, (a[0] || 1) - 1); x = Math.max(0, (a[1] || 1) - 1); break;
        case "s": sx = x; sy = y; break;
        case "u": x = sx; y = sy; break;
        case "J": if (a[0] === 2) { rows.length = 0; x = y = 0; } break;
        case "K": { const r = row(y); for (let k = x; k < W; k++) r[k] = [32, 7 | bg << 4]; } break;
      }
      continue;
    }
    if (c === 13) { x = 0; continue; }
    if (c === 10) { y++; x = 0; continue; }
    if (c === 9) { x = Math.min(W - 1, (x + 8) & ~7); continue; }
    if (x >= W) { x = 0; y++; }
    row(y)[x++] = [c, fg + (bold ? 8 : 0) | bg << 4];
  }
  const blank = (r) => r.every(([c, a]) => (c === 32 || c === 0) && a >> 4 === 0);
  while (rows.length > 1 && blank(rows[rows.length - 1])) rows.pop();
  return rows;
}

// a phone number of 1997 is dots now in three files; their tunes are still the hash of the file as it was in the pack
const SEED = { "02": 3055523533, "21": 1224306752, "14": 4041971926 };
const seedOf = (b) => { let h = 2166136261; for (const c of b) { h ^= c; h = Math.imul(h, 16777619); } return h >>> 0; };
const ROOT = { 1: 9, 2: 2, 3: 5, 4: 0, 5: 4, 6: 7, 7: 11, 9: 9, 10: 2, 11: 5, 12: 0, 13: 4, 14: 7, 15: 11 };   // a colour's key
const shade = (c) => c >= 176 && c <= 178, block = (c) => c >= 219 && c <= 223;

const font = readFileSync(join(here, "vga8x16.bin"));
const out = [];
out.push("/* SPDX-License-Identifier: MPL-2.0 */", "/* Written by sketches/woe/art/make_art.mjs from the files beside it: do not edit.",
  " * The art is shypht's (lf1m), from the w0e packs, 1996 to 1998. */");
const list = (t, name, v, per = 24) => {
  out.push(`static const ${t} ${name}[${v.length}] = {`);
  for (let i = 0; i < v.length; i += per) out.push("    " + v.slice(i, i + per).join(",") + ",");
  out.push("};");
};
const pieces = [];
for (const f of readdirSync(here).filter((f) => /^\d\d-.*\.(ans|asc)$/.test(f)).sort()) {
  const raw = readFileSync(join(here, f)), rows = parse(raw), id = f.slice(0, 2);
  if (rows.length > MAX_ROWS) throw new Error(`${f}: ${rows.length} rows`);
  const count = new Array(16).fill(0);
  let sh = 0, bl = 0, all = 0;
  for (const r of rows) for (const [c, a] of r) {
    if (c === 32 || c === 0) continue;
    const fg = a & 15;
    all++;
    if (shade(c)) sh++; else if (block(c)) bl++;
    if (![0, 7, 8, 15].includes(fg)) count[fg]++;
  }
  const most = Math.max(...count), dom = count.indexOf(most);       // (all of them 0: the page's first, colour 0)
  list("uint8_t", `ART_${id}`, rows.flat(2), 40);
  list("uint8_t", `FULL_${id}`, rows.map((r) => r.filter(([c]) => c !== 32).length), 40);
  pieces.push(`    { "${NAME[id - 1]}", ART_${id}, FULL_${id}, ${rows.length}, ${SEED[id] ?? seedOf(raw)}u, ${ROOT[dom] ?? 9}, ${Math.round(100 * sh / (all || 1))}, ${Math.round(100 * bl / (all || 1))} },`);
}
out.push(`#define WOE_PIECES ${pieces.length}`, "const woe_piece WOE_PIECE[WOE_PIECES] = {", ...pieces, "};");
writeFileSync(join(here, "../art.h"), out.join("\n") + "\n");

// the characters at 3 x 6, each point 0..4, for 80 columns on a screen of 240; at 3 x 8 for the art alone (a monitor of 1997 drew
// them that tall); and as they are, for the row in hand
const small = (high) => {
const glyph = [];
for (let c = 0; c < 256; c++) for (let y = 0; y < high; y++) for (let x = 0; x < 3; x++) {
  let on = 0, area = 0;
  const x0 = x * 8 / 3, x1 = x0 + 8 / 3, y0 = y * 16 / high, y1 = y0 + 16 / high;
  for (let j = Math.floor(y0); j < Math.ceil(y1); j++) for (let i = Math.floor(x0); i < Math.ceil(x1); i++) {
    const w = (Math.min(i + 1, x1) - Math.max(i, x0)) * (Math.min(j + 1, y1) - Math.max(j, y0));
    area += w;
    if (font[c * 16 + j] >> (7 - i) & 1) on += w;
  }
  const v = on / area;
  glyph.push(Math.round(4 * (shade(c) ? v : Math.pow(v, 0.7))));   // (thin strokes would vanish; the shades keep their steps)
}
return glyph;
};
out.length = 0;
out.push("/* SPDX-License-Identifier: MPL-2.0 */", "/* Written by sketches/woe/art/make_art.mjs: do not edit. The PC's 256 characters. */");
list("uint8_t", "VGA", [...font], 32);
list("uint8_t", "TINY", small(6), 36);
list("uint8_t", "TALL", small(8), 48);
writeFileSync(join(here, "../glyphs.h"), out.join("\n") + "\n");
console.log(`${pieces.length} pieces`);
