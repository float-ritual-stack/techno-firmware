// SPDX-License-Identifier: MPL-2.0
// The C functions a page calls, as types: what the worklet has (Engine) and what the page may ask it to call (Call), one tagged tuple a function.
// Read from the C each time, so a name or a count of arguments that the firmware no longer has is a type error on the page.
const EXPORTED = /^(?:PH_EXPORT\s+|__attribute__\(\(used, visibility\("default"\)\)\)\s+)?([\w ]+?[ *]+)(?:OUT\((\w+)\)|((?:ph|web)_\w+))\(([^)]*)\)/gm;
export function engineTypes(sources) {
  const fns = new Map();
  for (const text of sources) for (const [line, ret, out, plain, params] of text.matchAll(EXPORTED)) {
    if (!out && !/^(PH_EXPORT|__attribute__)/.test(line)) continue;
    const names = params.trim() === "void" || !params.trim() ? [] : params.split(",").map((p) => /(\w+)(?:\[\w*\])?$/.exec(p.trim())[1]);
    fns.set(out ?? plain, { names, ret: /^(static |const )*void\s*$/.test(ret) ? "void" : "number" });
  }
  const args = (names) => names.map((n) => `${n}_: number`).join(", ");
  return ["// made by tools/lint/engine_types.mjs", "export interface Engine {", "  memory: WebAssembly.Memory;", "  _initialize?: () => void;",
    ...[...fns].map(([f, { names, ret }]) => `  ${f}(${args(names)}): ${ret};`), "}",
    "export type Call =", ...[...fns].map(([f, { names }]) => `  | [${[`f: "${f}"`, args(names)].filter(Boolean).join(", ")}]`), ";", ""].join("\n");
}
