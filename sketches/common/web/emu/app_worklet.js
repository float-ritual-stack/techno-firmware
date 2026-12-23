// SPDX-License-Identifier: MPL-2.0
// What the keys do, from the toy itself: ten times a second its web_labels() is read (one line a control, see app.js beside this)
// and sent to the page when it has changed. A toy without web_labels() sends nothing.
let sent = null, wait = 0;
globalThis.fm1App = {
  load() { sent = null; },
  process(fm1) {
    if (!fm1.ex.web_labels || --wait > 0) return;
    wait = 34;                                        // quanta of 128 frames
    const at = fm1.ex.web_labels(), b = new Uint8Array(fm1.mem.buffer);
    let s = "";
    for (let i = at; b[i] && i < at + 4096; i++) s += String.fromCharCode(b[i]);
    if (s === sent) return;
    sent = s;
    fm1.port.postMessage({ type: "app", labels: s });
  },
};
