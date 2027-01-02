// SPDX-License-Identifier: MPL-2.0
// The sampled kits for the page: node pocket/thumbs/samples/pack.mjs HEADER OUTDIR. One file a kit (its sounds one after the other, 16 bits, no
// headers), which the page fetches when it wants one, and the table page.c finds them in.
import { readFileSync, writeFileSync } from "node:fs";
const [header, out] = process.argv.slice(2), here = new URL(".", import.meta.url), { kits, slots } = JSON.parse(readFileSync(new URL("kits.json", here), "utf8"));
let at = 0, n = 0;
const rows = [], starts = [], sets = [];
kits.forEach((kit, k) => {
  const all = kit.sounds.map((s) => { const wav = readFileSync(new URL(s.file, here)); if (wav.toString("latin1", 36, 40) !== "data" || wav.readUInt32LE(24) !== 44100) throw new Error(`${s.file}: not as make.py writes them`); return wav.subarray(44); });
  starts.push(at); sets.push(`{ ${slots.map((w) => n + kit.sounds.findIndex((s) => s.slot === w)).join(", ")} }`);
  kit.sounds.forEach((s, i) => { rows.push(`    { "${s.name}", SK_${s.kind.toUpperCase()}, ${k}, ${s.choke ?? 0}, ${s.root ? 1 : 0}, ${s.db.toFixed(1)}f, ${at}, ${all[i].length / 2} },`); at += all[i].length / 2; n++; });
  writeFileSync(`${out}/${kit.id}.pcm`, Buffer.concat(all));
});
writeFileSync(header, `/* made by pack.mjs */
#define PCM_KITS ${kits.length}
#define PCM_N ${n}
#define PCM_FRAMES ${at}
static const pcm_sound PCM[PCM_N] = {
${rows.join("\n")}
};
static const uint32_t PCM_FROM[PCM_KITS + 1] = { ${[...starts, at].join(", ")} };
static const uint8_t PCM_SET[PCM_KITS][7] = { ${sets.join(", ")} };   /* ${slots.join(", ")} */
static const char *const PCM_NAME[PCM_KITS] = { ${kits.map((k) => `"${k.name}"`).join(", ")} };
static const char *const PCM_FILE[PCM_KITS] = { ${kits.map((k) => `"${k.id}.pcm"`).join(", ")} };
`);
