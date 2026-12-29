// SPDX-License-Identifier: MPL-2.0
// One file out of src/, on top of DEPARTURES' sound and lettering:   node web/desire-lines/build.mjs [OUT]
import { readFileSync as r, writeFileSync, mkdirSync } from 'node:fs';
import { dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
const src = new URL('./src/', import.meta.url), dep = new URL('../departures/src/', import.meta.url);
export const sound = () => [new URL('engine.js', dep), new URL('roads.js', src), new URL('engine.js', src)].map(f => r(f, 'utf8')).join('\n');
if (process.argv[1] === fileURLToPath(import.meta.url)) {
  const out = process.argv[2] || fileURLToPath(new URL('../../build/desire-lines/index.html', import.meta.url));
  const page = r(new URL('page.html', src), 'utf8').replace('@FONT@', () => r(new URL('sign.woff2', dep)).toString('base64')).replace('@SCRIPT@', () => sound() + '\n' + r(new URL('view.js', src), 'utf8'));
  mkdirSync(dirname(out), { recursive: true }); writeFileSync(out, page); console.log(out, page.length);
}
