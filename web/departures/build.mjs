// SPDX-License-Identifier: MPL-2.0
// One file out of src/:   node web/departures/build.mjs [OUT]
import { readFileSync as r, writeFileSync, mkdirSync } from 'node:fs';
import { dirname } from 'node:path';
const src = new URL('./src/', import.meta.url), out = process.argv[2] || new URL('../../build/departures/index.html', import.meta.url).pathname;
const js = ['engine.js', 'station.js', 'view.js'].map(f => r(new URL(f, src), 'utf8')).join('\n');
const page = r(new URL('page.html', src), 'utf8').replace('@FONT@', () => r(new URL('sign.woff2', src)).toString('base64')).replace('@SCRIPT@', () => js);
mkdirSync(dirname(out), { recursive: true }); writeFileSync(out, page); console.log(out, page.length);
