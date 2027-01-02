// SPDX-License-Identifier: MPL-2.0
// THUMBS 3D: the screensaver. The whole screen is the cube, it turns by itself, and the hands go on playing it. Only the view turns: the engine hears
// nothing of it. The way out is the same button: it shows for a while at first, and after a tap beside the cube, so no stray poke ends it.
import { $, buzz, it, later, press } from "./state.js";
import { awake } from "./sound.js";

const SHOWN = 3000, page = document.documentElement;
let hides = 0, /** @type {() => void} */ changed = () => {};
/** the way out, for a while */
export function wayOut() { if (!it.saver) return; $("saver").classList.add("shown"); clearTimeout(hides); hides = setTimeout(() => $("saver").classList.remove("shown"), SHOWN); }
function put(/** @type {boolean} */ to) {
  if (to === it.saver) return;
  it.saver = to; document.body.classList.toggle("saver", to); $("saver").ariaLabel = to ? "Back to the controls" : "Screensaver: only the cube, turning"; changed(); buzz(10);
  if (to) { wayOut(); awake(); page.requestFullscreen?.({ navigationUI: "hide" }).catch(() => {}); } else if (document.fullscreenElement) document.exitFullscreen().catch(() => {});   // (an iPhone has none for a page: from the Home Screen it has no bars to hide)
  later();
}
/** @param {() => void} turns  it was put on, or off */
export function saver(turns) {
  changed = turns; press($("saver"), () => put(!it.saver));
  addEventListener("keydown", (e) => { if (e.key === "Escape") put(false); });
  document.addEventListener("fullscreenchange", () => { if (!document.fullscreenElement && !matchMedia("(pointer: coarse)").matches) put(false); });   // Escape, with a keyboard. On a tablet a swipe down does this too, and a swipe must not end it
}
