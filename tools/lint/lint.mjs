// SPDX-License-Identifier: MPL-2.0
// make lint: the C, the phone pages and the TypeScript, counted file by file against tools/lint/baseline.json.
// A count may go down and never up: old code isn't held to the rules all at once, new code is held to them from the start.
//   node tools/lint/lint.mjs            what got worse, and exit 1 if anything did
//   node tools/lint/lint.mjs --lower    write the baseline again, where nothing got worse
//   node tools/lint/lint.mjs --show X   every finding in the files (or of the rules) whose name has X in it
import { execFileSync, spawnSync } from "node:child_process";
import { cpSync, existsSync, mkdirSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { dirname, join, relative } from "node:path";
import { fileURLToPath } from "node:url";
import { lintC } from "./c.mjs";
import { engineTypes } from "./engine_types.mjs";

const here = dirname(fileURLToPath(import.meta.url)), root = join(here, "../.."), stage = join(root, "build/lint"), bin = (n) => join(here, "node_modules/.bin", n);
const tracked = execFileSync("git", ["ls-files", "-co", "--exclude-standard"], { cwd: root, encoding: "utf8" }).split("\n").filter((f) => f && existsSync(join(root, f)));
const old = /^(archive|studies|fm1-base|web\/textures)\/|\/vendor\/|^sketches\/common\/web\//;      // prior art and other people's code: as they were

/* a page's script is checked as a file of its own, its lines where they are in the page */
const scriptOf = (html) => { let on = false; return html.split("\n").map((l) => { if (on && l.includes("</script")) on = false; const keep = on; if (!on && /<script[^>]*>\s*$/.test(l)) on = true; return keep ? l : ""; }).join("\n"); };
const PAGES = { tenement: ["pocket/tenement/web.c", "pocket/tenement/loops.h"], hands: ["pocket/tenement/loops.h", "pocket/hands/page.c"], quarters: ["pocket/quarters/web.c"], rosin: ["pocket/rosin/web.c"], thumbs: ["pocket/thumbs/page.c"], thumbs3d: ["pocket/thumbs/page.c"], "thumbs-prism": ["pocket/thumbs/page.c", "pocket/thumbs-prism/page.c"] };
const EMU = "fm1-base/web/emu/emu_web.c";

function staged() {
  rmSync(stage, { recursive: true, force: true }); mkdirSync(stage, { recursive: true });
  const put = (f, text) => { const to = join(stage, f); mkdirSync(dirname(to), { recursive: true }); writeFileSync(to, text.replaceAll("?b={{BUILD}}", "")); };
  for (const f of tracked) if (!old.test(f)) {
    if (/\.(m?js|ts|tsx)$/.test(f) && !f.startsWith("tools/lint/node_modules")) put(f, readFileSync(join(root, f), "utf8"));
    else if (/^pocket\/\w+\/index\.html$/.test(f) && f !== "pocket/thumbs3d/index.html") put(f.replace(".html", ".js"), scriptOf(readFileSync(join(root, f), "utf8")));
  }
  for (const [page, files] of Object.entries(PAGES)) put(`pocket/${page}/engine.d.ts`, engineTypes(files.concat(page === "hands" || page.startsWith("thumbs") ? [] : EMU).filter((f) => existsSync(join(root, f))).map((f) => readFileSync(join(root, f), "utf8"))));
  for (const f of ["session", "signs", "nudge", "loops", "fingers"]) put(`pocket/hands/${f}.js`, `export * from "../tenement/${f}.js";\n`);   // (pocket/hands/build.sh copies them)
  put("pocket/thumbs3d/vendor/three.d.ts", "/* eslint-disable */\ndeclare class Any { [k: string]: any; constructor(...a: any[]) }\n" + [...new Set(readFileSync(join(root, "pocket/thumbs3d/scene.js"), "utf8").match(/THREE\.\w+/g))].map((n) => n.slice(6)).map((n) => (/Blending|Side$/.test(n) ? `export const ${n}: number;\n` : `export class ${n} extends Any {}\n`)).join(""));   // three.js without its types: whatever it is asked for
  for (const p of ["thumbs", "thumbs3d", "thumbs-prism"]) put(`pocket/${p}/session.js`, `export * from "../tenement/session.js";\n`);
  // PRISM's build copies these modules; type-check those same imports, without a second source copy.
  for (const f of ["page", "hands", "sounds", "sound", "scene", "state"]) put(`pocket/thumbs-prism/${f}.js`, readFileSync(join(root, `pocket/thumbs3d/${f}.js`), "utf8"));
  put("pocket/thumbs-prism/geometry.js", readFileSync(join(root, "pocket/thumbs3d/glass.js"), "utf8"));
  put("pocket/thumbs-prism/vendor/three.d.ts", 'export * from "../../thumbs3d/vendor/three.js";');
  return (f) => f.replace(/^(pocket\/\w+\/index)\.js$/, "$1.html");
}

/* each is one program: what a page loads together is checked together */
const js = (d) => tracked.filter((f) => f.startsWith(d) && f.endsWith(".js") && !old.test(f));
const PROGRAMS = {
  pages: { files: [...js("pocket/"), ...Object.keys(PAGES).filter((p) => !["thumbs3d", "thumbs-prism"].includes(p)).map((p) => `pocket/${p}/index.js`), "sketches/scab/page/worklet.js"], moduleDetection: "force" },
  departures: { files: js("web/departures/src/") },
  "desire-lines": { files: ["web/departures/src/engine.js", ...js("web/desire-lines/src/")] },
  overprint: { files: tracked.filter((f) => /^overprint\/.*\.ts$/.test(f)), moduleDetection: "force", types: ["bun"] },
};
// What tsc says of one program. One that was killed has said nothing, and that is no pass.
function tsc(name, at) {
  const { stdout, status, signal, error } = spawnSync(bin("tsc"), ["-p", at, "--pretty", "false"], { cwd: stage, encoding: "utf8", maxBuffer: 1 << 28 });
  if (error) throw error;
  if (signal || (status && !stdout.includes("error TS"))) throw new Error(`tsc did not finish on ${name}: ${signal ?? `exit ${status}`}`);
  return stdout;
}
function types(found, named) {
  for (const [name, { files, moduleDetection = "legacy", types: lib = [] }] of Object.entries(PROGRAMS)) {
    const at = join(stage, `tsconfig.${name}.json`), isTs = name === "overprint";
    const vendor = isTs && join(stage, "overprint/vendor"); if (vendor) cpSync(join(root, "overprint/vendor"), vendor, { recursive: true });
    writeFileSync(at, JSON.stringify({ compilerOptions: { target: "ES2022", module: "ESNext", moduleResolution: "Bundler", lib: ["ES2023", "DOM", "DOM.Iterable"], types: lib, typeRoots: [join(here, "node_modules/@types")], strict: true, noImplicitReturns: true,
      noFallthroughCasesInSwitch: true, allowJs: true, checkJs: true, skipLibCheck: true, noEmit: true, moduleDetection }, files: isTs ? files : [...files, join(here, "page.d.ts")] }));
    const out = tsc(name, at);
    for (const m of out.matchAll(/^(.+?)\((\d+),\d+\): error (TS\d+): (.*)$/gm)) {
      const file = relative(stage, join(stage, m[1])); if (!old.test(file) && !(name === "desire-lines" && file.includes("departures"))) found.push({ file: named(file), line: +m[2], rule: `types/${m[3]}`, says: m[4] });
    }
    if (/^error TS/m.test(out)) throw new Error(out.slice(0, 800));
  }
}
function oxlint(found, named) {
  const out = spawnSync(bin("oxlint"), ["-c", join(here, "oxlintrc.json"), "--format", "json", "--no-ignore", "--ignore-pattern", "vendor", "--ignore-pattern", "*.d.ts", "."], { cwd: stage, encoding: "utf8", maxBuffer: 1 << 28 }).stdout;
  for (const d of JSON.parse(out).diagnostics) found.push({ file: named(d.filename), line: d.labels[0]?.span.line ?? 0, rule: `js/${d.code}`, says: d.message });
}

const found = [], named = staged(), args = process.argv.slice(2), show = args[0] === "--show" && (args[1] ?? "");
types(found, named); oxlint(found, named);
const isC = (f) => /\.[ch]$/.test(f) && !old.test(f);
found.push(...lintC(tracked.filter(isC).map((f) => [f, readFileSync(join(root, f), "utf8")])));

const base = join(here, "baseline.json"), was = existsSync(base) ? JSON.parse(readFileSync(base, "utf8")) : null, now = {};
for (const { file, rule, by = 1 } of found) { now[file] ??= {}; now[file][rule] = (now[file][rule] ?? 0) + by; }
if (show !== false) { for (const f of found) if (f.file.includes(show) || f.rule.includes(show)) console.log(`${f.file}:${f.line}  ${f.rule}  ${f.says}`); process.exit(0); }

const worse = [], total = (b) => Object.values(b ?? {}).flatMap((r) => Object.values(r)).reduce((a, n) => a + n, 0);
for (const [file, rules] of Object.entries(now)) for (const [rule, n] of Object.entries(rules)) { const before = was?.[file]?.[rule] ?? 0; if (was && n > before) worse.push({ file, rule, n, before }); }
for (const { file, rule, n, before } of worse) {
  console.log(`\n${file}: ${rule} was ${before}, is ${n}`);
  for (const f of found.filter((q) => q.file === file && q.rule === rule).slice(-5)) console.log(`  ${file}:${f.line}  ${f.says}`);
}
if (worse.length) { console.log(`\n${worse.length} worse than tools/lint/baseline.json. All of a file's: node tools/lint/lint.mjs --show FILE`); process.exit(1); }
if (!was || args[0] === "--lower") {
  const sorted = Object.fromEntries(Object.keys(now).sort().map((f) => [f, Object.fromEntries(Object.entries(now[f]).sort(([a], [b]) => (a < b ? -1 : 1)))]));
  writeFileSync(base, JSON.stringify(sorted, null, 1) + "\n");
}
console.log(`lint: ${total(now)}, the baseline has ${total(was ?? now)}. Nothing got worse.${was && total(now) < total(was) && args[0] !== "--lower" ? " It is lower: make lint-lower keeps it there" : ""}`);
