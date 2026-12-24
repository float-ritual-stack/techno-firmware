// SPDX-License-Identifier: MPL-2.0
// Coffee table mode's part of the emulator's worklet (fm1-base/web/emu/worklet.js, loaded after it): the page's { type: "app" } messages
// go to the toy's coffee_* functions (coffee/coffee.h), and where the dial stands goes back.
globalThis.fm1App = {
  message(fm1, m) {
    const ex = fm1.ex;
    if (m.off) { fm1.ex = fm1.mem = null; return; }   // taken off the table: it costs nothing more
    if (m.open) ex.coffee_open(m.open.seed >>> 0, m.open.mood, m.open.dial);
    if (m.turn) ex.coffee_turn(m.turn);
    if (m.mood !== undefined) ex.coffee_mood(m.mood);
    if (m.lean !== undefined) ex.coffee_lean(m.lean ? 1 : 0);
  },
  process(fm1) {
    fm1.ex.coffee_run(128);
    fm1.cfWait = (fm1.cfWait | 0) - 1;
    if (fm1.cfWait > 0) return;
    fm1.cfWait = 11;                                  // some thirty times a second
    fm1.port.postMessage({ type: "app", dial: fm1.ex.coffee_pos(), step: fm1.ex.coffee_step(), button: fm1.ex.coffee_button() });
  },
};
