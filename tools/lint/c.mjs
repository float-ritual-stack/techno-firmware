// SPDX-License-Identifier: MPL-2.0
// The C's own rules, read from its text (no compiler, nothing to install). What the compiler can say it says itself: -Werror=switch in sketches/sketch.mk.
export const MOST = { branches: 15, lines: 80, params: 6, depth: 5 };
const blank = (m) => m.replace(/[^\n]/g, " ");
const code = (text) => text.replace(/\/\*[\s\S]*?\*\/|\/\/[^\n]*|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'/g, blank).replace(/^[ \t]*#(?:[^\n]*\\\n)*[^\n]*/gm, blank);

export function functions(text) {
  const c = code(text), out = [], head = /^(?!else\b|typedef\b|struct\b[^(]*\{|enum\b)[A-Za-z_][\w \t*]*?[ \t*](\w+|OUT\(\w+\))\(([^;{}]*)\)\s*\{/gm;
  for (let m; (m = head.exec(c)); ) {
    let depth = 1, deep = 1, i = head.lastIndex;
    for (; i < c.length && depth; i++) { if (c[i] === "{") deep = Math.max(deep, ++depth); else if (c[i] === "}") depth--; }
    const body = c.slice(head.lastIndex, i), from = c.slice(0, m.index).split("\n").length;
    out.push({ name: m[1], line: from, lines: c.slice(m.index, i).split("\n").filter((l) => l.trim()).length, depth: deep - 1, params: m[2].trim() === "void" ? 0 : m[2].split(",").length,
      branches: 1 + (body.match(/\b(?:if|for|while|case)\b|&&|\|\||\?/g) ?? []).length, body: (m[2] + body).replace(/\s+/g, " ") });
    head.lastIndex = i;
  }
  return out;
}
export function lintC(files) {
  const found = [], same = new Map();
  for (const [file, text] of files) for (const f of functions(text)) {
    for (const k of Object.keys(MOST)) if (f[k] > MOST[k]) found.push({ file, line: f.line, rule: `c/${k}`, by: k === "depth" || k === "params" ? 1 : f[k] - MOST[k], says: `${f.name}: ${f[k]} ${k}, ${MOST[k]} at most` });
    if (f.body.length > 80) { const key = f.body, list = same.get(key) ?? same.set(key, []).get(key); list.push({ file, line: f.line, name: f.name }); }
  }
  for (const list of same.values()) for (const f of list.slice(1)) found.push({ file: f.file, line: f.line, rule: "c/copied", says: `${f.name} is word for word ${list[0].name} in ${list[0].file}:${list[0].line}: share it` });
  return found;
}
