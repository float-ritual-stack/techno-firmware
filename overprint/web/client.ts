import { render, raster, PALETTES, type View } from "../draw";
import {
  type Snapshot,
  type Action,
  type Instrument,
  MACROS,
  MODES,
  DETAILS,
  copy,
} from "../model";
import { keyAction, MidiInput, GRID_KEYS } from "../input";
import { parameters } from "../engine";
import { COLOUR_CONTROLS, paletteInks, colourInks, expose } from "../colour";
import type { InkFrame, InkJob } from "./renderer";
const $ = <T extends HTMLElement = HTMLElement>(id: string) =>
  document.getElementById(id) as T;
const art = $<HTMLCanvasElement>("art"),
  ctx = art.getContext("2d", { alpha: false })!;
const view = (new URLSearchParams(location.search).get("view") ??
  "mix") as View;
type Display = "ink" | "type" | "fm1";
const preferred =
  new URLSearchParams(location.search).get("display") ??
  localStorage.getItem("overprint-display");
let display: Display =
  preferred === "type" || preferred === "fm1" ? preferred : "ink";
const plate = document.createElement("canvas"),
  plateContext = plate.getContext("2d", { alpha: false })!;
const painter = new Worker("/renderer.js", { type: "module" });
let painting = false,
  revision = 0,
  painterFailed = false;
painter.onmessage = ({ data }: MessageEvent<InkFrame>) => {
  painting = false;
  if (
    data.id !== revision ||
    display === "type" ||
    data.rgb565 !== (display === "fm1")
  )
    return;
  paintInk(data.pixels, data.width, data.height);
};
painter.onerror = () => {
  painting = false;
  painterFailed = true;
  dirty = true;
  painter.terminate();
  toast("Pixel worker unavailable; using the local renderer.");
};
let state: Snapshot,
  knob = 0,
  detail = "spacing",
  built = "",
  dirty = true,
  cols = 120,
  rows = 60,
  midiAccess: any = null;
const midi = new MidiInput();
const toast = (text: string) => {
  $("toast").textContent = text;
  $("toast").classList.add("visible");
  setTimeout(() => $("toast").classList.remove("visible"), 2400);
};
let socket: WebSocket;
function connect() {
  socket = new WebSocket(
    `${location.protocol === "https:" ? "wss:" : "ws:"}//${location.host}/live`,
  );
  socket.onmessage = (event) => {
    const message = JSON.parse(event.data);
    if (message.error) {
      toast(message.error);
      return;
    }
    dirty ||=
      !state || JSON.stringify(message.scene) !== JSON.stringify(state.scene);
    state = message;
    sync();
  };
  socket.onclose = () => {
    $("status").textContent = "RECONNECTING";
    setTimeout(connect, 1200);
  };
  socket.onerror = () => {
    $("status").textContent = "CONNECTION LOST";
  };
}
function send(action: Action) {
  if (socket.readyState === 1) {
    socket.send(JSON.stringify(action));
    if (action.type === "param" && state) showTouch(action.key, action.value);
  } else toast("Reconnecting — action not sent");
}
let touchTimer: ReturnType<typeof setTimeout>;
function showTouch(key: string, value: number) {
  const label =
    [...DETAILS[selected().instrument], ...COLOUR_CONTROLS].find(
      ([k]) => k === key,
    )?.[1] ?? key.toUpperCase();
  $("touchName").textContent = `${state.scene.selected ? "B" : "A"} / ${label}`;
  $("touchValue").textContent = String(Math.round(value * 100));
  $("touchBar").style.width = `${value * 100}%`;
  $("touch").classList.add("visible");
  clearTimeout(touchTimer);
  touchTimer = setTimeout(() => $("touch").classList.remove("visible"), 1500);
}
function displayButtons() {
  for (const button of document.querySelectorAll<HTMLButtonElement>(
    "[data-display]",
  )) {
    button.classList.toggle("active", button.dataset.display === display);
    button.setAttribute(
      "aria-pressed",
      String(button.dataset.display === display),
    );
    button.onclick = () => {
      display = button.dataset.display as Display;
      localStorage.setItem("overprint-display", display);
      displayButtons();
      dirty = true;
    };
  }
}
displayButtons();
function selected() {
  return state.scene.decks[state.scene.selected];
}
function current() {
  return { scene: state.scene, knob, detail };
}
function choose(key: string) {
  const i = MACROS.indexOf(key as any);
  knob = i < 0 ? 4 : i;
  if (i < 0) detail = key;
  $<HTMLSelectElement>("loopParam").value = key;
}
function range(
  parent: HTMLElement,
  key: string,
  label: string,
  description = "",
  macro = false,
) {
  const box = document.createElement("div");
  box.className = macro ? "knob" : "";
  box.innerHTML = `<label for="param-${key}">${label}<span class="value" id="value-${key}"></span></label><input id="param-${key}" aria-label="${label}" type="range" min="0" max="1" step=".005"><p>${description}</p>`;
  const input = box.querySelector("input")!;
  input.addEventListener("pointerdown", () => choose(key));
  input.addEventListener("focus", () => choose(key));
  input.addEventListener("input", () => {
    choose(key);
    send({ type: "param", key, value: Number(input.value) });
  });
  parent.append(box);
}
const descriptions = [
  "A few marks. A dense cloth.",
  "Reflect, repeat, fold.",
  "Let the registers disagree.",
  "How far it wanders.",
];
MACROS.forEach((key, i) =>
  range($("macros"), key, key.toUpperCase(), descriptions[i], true),
);
for (const [key, name] of [
  ["motif", "PHRASE INK"],
  ["rotation", "ROTATION"],
  ["echoes", "OUTLINE ECHOES"],
  ["hatch", "HATCH"],
])
  range($("phraseParams"), key, name);
for (const [key, name] of COLOUR_CONTROLS) range($("colourParams"), key, name);
for (const slot of [0, 1, 2] as const) {
  $(`ink${slot}`).oninput = (e) =>
    send({ type: "ink", slot, value: (e.target as HTMLInputElement).value });
}
for (let i = 0; i < 16; i++) {
  const button = document.createElement("button");
  button.textContent = String(i + 1);
  button.title = `Dot ${i + 1} · ${GRID_KEYS[i].toUpperCase()}`;
  button.addEventListener("pointerdown", (event) => {
    event.preventDefault();
    send({ type: "point", point: i });
  });
  $("dots").append(button);
}
PALETTES.forEach((p, i) =>
  $<HTMLSelectElement>("palette").add(
    new Option(p[0].toUpperCase(), String(i)),
  ),
);
MODES.forEach((mode) =>
  $<HTMLSelectElement>("mode").add(new Option(mode.toUpperCase(), mode)),
);
function sync() {
  if (!state) return;
  const s = state.scene,
    d = selected(),
    p = parameters(d),
    tag = `${s.selected}/${d.instrument}`;
  if (built !== tag) {
    built = tag;
    $("details").textContent = "";
    for (const [key, label] of DETAILS[d.instrument])
      range($("details"), key, label);
    $("bitControls").hidden = d.instrument !== "hitomezashi";
    const line = Math.round(2 / (0.11 + (d.p.spacing ?? 0.5) * 0.24)) + 1;
    $<HTMLInputElement>("bitIndex").value = String(line);
    $("bitValue").textContent = String(line);
    detail = DETAILS[d.instrument][0][0];
    knob = 0;
    const select = $<HTMLSelectElement>("loopParam");
    select.textContent = "";
    for (const key of Object.keys(d.p))
      select.add(new Option(key.toUpperCase(), key));
    select.value = "ink";
  }
  const set = (id: string, v: string) => {
    const el = $<HTMLInputElement>(id);
    if (el && document.activeElement !== el) el.value = v;
  };
  for (const [key, value] of Object.entries(p)) {
    set(`param-${key}`, String(value));
    const label = $(`value-${key}`);
    if (label) label.textContent = String(Math.round(value * 100));
  }
  for (const id of [0, 1] as const) {
    const b = $(`deck${id ? "B" : "A"}`);
    b.classList.toggle("active", s.selected === id);
    b.querySelector("span")!.textContent = s.decks[id].instrument.toUpperCase();
  }
  set("instrument", d.instrument);
  set("palette", String(d.palette));
  const inks = paletteInks(d.palette, d.inks);
  const visibleInks = colourInks(d.palette, d.inks, p, d.colourPhase);
  const accent = `rgb(${expose(visibleInks[1], p.brightness).map(Math.round).join(",")})`;
  document.documentElement.style.setProperty("--accent", accent);
  for (const [i, id] of ["deckA", "deckB"].entries()) {
    const deck = s.decks[i];
    const colour = colourInks(
      deck.palette,
      deck.inks,
      parameters(deck),
      deck.colourPhase,
    )[0];
    $(id).style.setProperty(
      "--deck-ink",
      `rgb(${colour.map(Math.round).join(",")})`,
    );
  }
  for (const slot of [0, 1, 2]) {
    set(`ink${slot}`, inks[slot]);
    $(`inkHex${slot}`).textContent = inks[slot].toUpperCase();
    $(`ink${slot}`).style.borderColor =
      `rgb(${expose(visibleInks[slot], p.brightness).map(Math.round).join(",")})`;
  }
  $("colourName").textContent = d.inks
    ? "YOUR INKS / FULL RGB"
    : "THREE INKS / FULL RGB";
  $("value-hue").textContent = `${Math.round(p.hue * 360)}°`;
  $("value-saturation").textContent = `${Math.round(p.saturation * 200)}%`;
  $("value-brightness").textContent =
    `${(2 ** ((p.brightness - 0.5) * 4)).toFixed(2)}×`;
  $("value-cycle").textContent =
    p.cycle > 0 ? `${(4 / p.cycle ** 2).toFixed(1)}s` : "OFF";
  set("mode", s.mode);
  set("mix", String(s.mix));
  set("forget", String(s.forget));
  set("phraseMode", d.phraseMode);
  set("clockSource", s.clock);
  $("mixValue").textContent = `${Math.round(s.mix * 100)}%`;
  $("isolate").classList.toggle("active", s.isolate);
  for (const name of ["hold", "ghost", "strip"])
    document
      .querySelector(`[data-gesture="${name}"]`)!
      .classList.toggle("active", s[name as "hold"]);
  for (const [id, value] of [
    ["auto", s.auto],
    ["simulate", s.simulated],
    ["session", s.sessionEvents],
  ] as const)
    $<HTMLInputElement>(id).checked = value;
  $("detailName").textContent = d.instrument.toUpperCase();
  $("status").textContent = s.hold
    ? "HELD · YOUR HANDS STILL WORK"
    : `${s.stage.toUpperCase()} · ${Math.max(0, Math.ceil(s.next - s.epoch))}s`;
  $("composition").textContent =
    `${String(state.seed).padStart(4, "0")} — ${s.decks[0].instrument.toUpperCase()} × ${s.decks[1].instrument.toUpperCase()} / ${s.mode.toUpperCase()}`;
  $("clock").textContent = `${Math.floor(s.epoch / 60)
    .toString()
    .padStart(2, "0")}:${Math.floor(s.epoch % 60)
    .toString()
    .padStart(2, "0")}`;
  $("direction").textContent = d.recording
    ? "RECORDING YOUR HESITATION."
    : d.owned.length
      ? "YOUR HANDS OWN THESE MARKS. Y TO LET GO."
      : s.hold
        ? "A COMPOSITION WORTH STAYING WITH."
        : "ONE BIT CAN CHANGE THE ENTIRE CLOTH.";
  [...$("dots").children].forEach((el, i) =>
    el.classList.toggle("used", d.phrase.includes(i)),
  );
  const key = $<HTMLSelectElement>("loopParam").value,
    loop = d.loops[key],
    recording = d.recording;
  $("record").textContent = recording ? "■ STOP" : "● RECORD L";
  $("record").classList.toggle("recording", !!recording);
  $("loopInfo").textContent = recording
    ? `${recording.param.toUpperCase()} · ${((state.time - recording.at) / 1000).toFixed(2)}s · ${recording.points.length} touches`
    : loop
      ? `${key.toUpperCase()} · ${loop.duration.toFixed(2)}s · ${loop.speed.toFixed(2)}× · ${loop.playing ? "LOOPING" : "STOPPED"} · ${Object.keys(d.loops).length} independent loops`
      : "Select a knob. Record, move it, stop. Record another.";
  if (loop) {
    set("speed", String(Math.abs(loop.speed)));
    set("erosion", String(loop.erosion));
  }
  const cv = $<HTMLCanvasElement>("curve"),
    c = cv.getContext("2d")!;
  c.clearRect(0, 0, cv.width, cv.height);
  c.strokeStyle = "#e46d51";
  c.lineWidth = 1.5;
  c.beginPath();
  const points =
      recording?.param === key ? recording.points : (loop?.points ?? []),
    duration =
      recording?.param === key
        ? Math.max(0.1, (state.time - recording.at) / 1000)
        : (loop?.duration ?? 1);
  points.forEach(([t, v], i) => {
    const x = (t / duration) * cv.width,
      y = (1 - v) * (cv.height - 10) + 5;
    if (i) c.lineTo(x, y);
    else c.moveTo(x, y);
  });
  c.stroke();
  if (loop) {
    c.strokeStyle = "#ddd7c9";
    const x = (loop.phase / loop.duration) * cv.width;
    c.beginPath();
    c.moveTo(x, 0);
    c.lineTo(x, cv.height);
    c.stroke();
  }
}
function paintInk(bytes: Uint8ClampedArray, columns: number, lines: number) {
  if (plate.width !== columns || plate.height !== lines) {
    plate.width = columns;
    plate.height = lines;
  }
  const data = plateContext.createImageData(columns, lines);
  data.data.set(bytes);
  plateContext.putImageData(data, 0, 0);
  const r = art.getBoundingClientRect(),
    width = Math.max(16, Math.floor(r.width)),
    height = Math.max(16, Math.floor(r.height)),
    size = Math.min(width, height);
  ctx.fillStyle = "#0c0d11";
  ctx.fillRect(0, 0, width, height);
  ctx.imageSmoothingEnabled = false;
  if (display === "fm1")
    ctx.drawImage(plate, (width - size) / 2, (height - size) / 2, size, size);
  else ctx.drawImage(plate, 0, 0, width, height);
  $("dimensions").textContent =
    display === "fm1"
      ? "240 × 240 / RGB565 SCREEN STUDY"
      : `${columns} × ${lines} / INK / ${view.toUpperCase()}`;
}
function draw(synchronous = false) {
  if (!state) return;
  const r = art.getBoundingClientRect();
  const width = Math.max(16, Math.floor(r.width)),
    height = Math.max(16, Math.floor(r.height));
  cols = Math.max(8, Math.min(240, Math.floor(width / 7)));
  rows = Math.max(6, Math.min(120, Math.floor(height / 14)));
  const scale = Math.min(2, devicePixelRatio || 1);
  if (
    art.width !== Math.round(width * scale) ||
    art.height !== Math.round(height * scale)
  ) {
    art.width = Math.round(width * scale);
    art.height = Math.round(height * scale);
  }
  ctx.setTransform(scale, 0, 0, scale, 0, 0);
  revision++;
  if (display !== "type") {
    const ratio = Math.min(
      1,
      320 / Math.min(width, height),
      640 / Math.max(width, height),
    );
    cols = display === "fm1" ? 240 : Math.max(16, Math.round(width * ratio));
    rows = display === "fm1" ? 240 : Math.max(16, Math.round(height * ratio));
    if (synchronous || painterFailed)
      paintInk(
        raster(state.scene, cols, rows, view, display === "fm1"),
        cols,
        rows,
      );
    else {
      const job: InkJob = {
        id: revision,
        scene: state.scene,
        width: cols,
        height: rows,
        view,
        rgb565: display === "fm1",
      };
      painting = true;
      painter.postMessage(job);
    }
    return;
  }
  ctx.fillStyle = "#0c0d11";
  ctx.fillRect(0, 0, width, height);
  const cw = width / cols,
    ch = height / rows,
    cells = render(state.scene, cols, rows, view);
  ctx.font = `${ch * 0.88}px "DejaVu Sans Mono",monospace`;
  ctx.textBaseline = "middle";
  for (let y = 0; y < rows; y++)
    for (let x = 0; x < cols; x++) {
      const c = cells[y * cols + x];
      if (c.bg) {
        ctx.fillStyle = `rgb(${c.bg.map(Math.round).join(",")})`;
        ctx.fillRect(x * cw, y * ch, cw + 0.5, ch + 0.5);
      }
      if (c.ch !== " ") {
        ctx.fillStyle = `rgb(${c.fg.map(Math.round).join(",")})`;
        ctx.fillText(c.ch, x * cw, (y + 0.5) * ch, cw + 0.2);
      }
    }
  $("dimensions").textContent =
    `${cols} × ${rows} / TYPE / ${view.toUpperCase()}`;
}
const observer = new ResizeObserver(() => (dirty = true));
observer.observe(art);
function frame() {
  if (dirty && state && (!painting || display === "type")) {
    draw();
    dirty = false;
  }
  requestAnimationFrame(frame);
}
requestAnimationFrame(frame);
function clean() {
  const yes = document.body.classList.toggle("clean");
  $<HTMLButtonElement>("show").hidden = !yes;
  dirty = true;
}
$("hide").onclick = clean;
$("show").onclick = clean;
$("fullscreen").onclick = () =>
  document.fullscreenElement
    ? document.exitFullscreen()
    : document.documentElement.requestFullscreen();
if (view !== "mix") clean();
$("deckA").onclick = () => send({ type: "deck", deck: 0 });
$("deckB").onclick = () => send({ type: "deck", deck: 1 });
for (const [id, type] of [
  ["instrument", "instrument"],
  ["palette", "palette"],
  ["mode", "mode"],
  ["phraseMode", "phrase-mode"],
] as const)
  $<HTMLSelectElement>(id).onchange = (e) => {
    const v = (e.target as HTMLSelectElement).value;
    send(
      type === "instrument"
        ? { type, name: v as Instrument }
        : type === "palette"
          ? { type, value: Number(v) }
          : ({ type, value: v } as Action),
    );
  };
for (const key of ["mix", "forget"] as const)
  $<HTMLInputElement>(key).oninput = (e) =>
    send({ type: key, value: Number((e.target as HTMLInputElement).value) });
$("isolate").onclick = () =>
  send({ type: "isolate", value: !state.scene.isolate });
for (const button of document.querySelectorAll<HTMLButtonElement>(
  "[data-gesture]",
))
  button.onclick = () => {
    send({ type: "gesture", name: button.dataset.gesture } as Action);
    if (button.dataset.gesture === "keep")
      toast("Kept. J brings this composition back.");
  };
$("erase").onclick = () => send({ type: "erase" });
$("clear").onclick = () => send({ type: "erase", all: true });
$("bitIndex").oninput = (e) => {
  $("bitValue").textContent = (e.target as HTMLInputElement).value;
};
for (const axis of ["X", "Y"])
  $(`flip${axis}`).onclick = () =>
    send({
      type: "flip",
      axis: axis.toLowerCase(),
      index: Number($<HTMLInputElement>("bitIndex").value),
    } as Action);
$<HTMLSelectElement>("loopParam").onchange = (e) =>
  choose((e.target as HTMLSelectElement).value);
const loopKey = () => $<HTMLSelectElement>("loopParam").value;
$("record").onclick = () => send({ type: "record", key: loopKey() });
$("overdub").onclick = () =>
  send({ type: "record", key: loopKey(), overdub: true });
$("reverse").onclick = () => {
  const l = selected().loops[loopKey()];
  if (l) send({ type: "loop", key: loopKey(), speed: -l.speed });
};
$<HTMLInputElement>("speed").oninput = (e) =>
  send({
    type: "loop",
    key: loopKey(),
    speed:
      Number((e.target as HTMLInputElement).value) *
      (selected().loops[loopKey()]?.speed < 0 ? -1 : 1),
  });
$<HTMLInputElement>("erosion").oninput = (e) =>
  send({
    type: "loop",
    key: loopKey(),
    erosion: Number((e.target as HTMLInputElement).value),
  });
$("loopPlay").onclick = () =>
  send({
    type: "loop",
    key: loopKey(),
    playing: !selected().loops[loopKey()]?.playing,
  });
for (const [id, type] of [
  ["auto", "auto"],
  ["simulate", "simulate"],
  ["session", "session"],
] as const)
  $<HTMLInputElement>(id).onchange = (e) =>
    send({ type, value: (e.target as HTMLInputElement).checked });
$<HTMLSelectElement>("clockSource").onchange = (e) =>
  send({
    type: "clock",
    value: (e.target as HTMLSelectElement).value as "internal" | "midi",
  });
function download(name: string, data: Blob) {
  const url = URL.createObjectURL(data),
    a = document.createElement("a");
  a.href = url;
  a.download = name;
  a.click();
  setTimeout(() => URL.revokeObjectURL(url), 5000);
}
$("print").onclick = () => {
  // Capture this exact scene, even if an older frame is still in the worker.
  draw(true);
  (display === "fm1" ? plate : art).toBlob((blob) => {
    if (blob)
      download(
        `overprint-${display}-${state.seed}-${Math.floor(state.time)}.png`,
        blob,
      );
  });
};
$("save").onclick = () =>
  download(
    `overprint-${state.seed}.json`,
    new Blob([JSON.stringify(state, null, 2)], { type: "application/json" }),
  );
$("take").onclick = async () =>
  download(
    `overprint-performance-${state.seed}.json`,
    await (await fetch("/take")).blob(),
  );
$<HTMLInputElement>("load").onchange = async (e) => {
  try {
    const file = (e.target as HTMLInputElement).files?.[0];
    if (!file) return;
    const data = JSON.parse(await file.text());
    const r = await fetch(
      data.schema === "overprint-take/1" ? "/replay" : "/composition",
      {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(data),
      },
    );
    if (!r.ok) throw new Error(await r.text());
    toast("Composition restored.");
  } catch (e) {
    toast(String(e));
  }
};
document.addEventListener("keydown", (e) => {
  if (!state || e.ctrlKey || e.metaKey || e.altKey) return;
  if (e.key === "Escape") {
    e.preventDefault();
    clean();
    return;
  }
  if (/^F[1-8]$/.test(e.key)) {
    e.preventDefault();
    const index = Number(e.key[1]) - 1;
    const key = index < 4 ? MACROS[index] : COLOUR_CONTROLS[index - 4][0];
    choose(key);
    (document.activeElement as HTMLElement)?.blur();
    toast(`${key.toUpperCase()} · arrows turn`);
    return;
  }
  const target = e.target as HTMLElement;
  if (
    target.tagName === "SELECT" ||
    (target.tagName === "INPUT" &&
      (target as HTMLInputElement).type !== "range")
  )
    return;
  if (e.key === "p") {
    e.preventDefault();
    $("print").click();
    return;
  }
  // Tab remains normal within controls; Shift+Tab or Tab on the drawing switches decks.
  if (e.key === "Tab" && target !== document.body && !e.shiftKey) return;
  const action = keyAction(e.key, current());
  if (action) {
    e.preventDefault();
    if (!e.repeat || action.type === "param") send(action);
  }
});
async function attachMidi() {
  try {
    if (!(navigator as any).requestMIDIAccess)
      throw new Error("Use Chrome or Edge on localhost or HTTPS for MIDI.");
    midiAccess = await (navigator as any).requestMIDIAccess({ sysex: false });
    const refresh = () => {
      const select = $<HTMLSelectElement>("midiPort"),
        previous = select.value;
      select.textContent = "";
      for (const input of midiAccess.inputs.values())
        select.add(new Option(input.name, input.id));
      if ([...select.options].some((o) => o.value === previous))
        select.value = previous;
      wire();
    };
    function wire() {
      const chosen = $<HTMLSelectElement>("midiPort").value;
      for (const input of midiAccess.inputs.values())
        input.onmidimessage =
          input.id === chosen
            ? (e: any) => {
                for (const a of midi.message(e.data, e.timeStamp, current()))
                  send(a);
                $("midiInfo").textContent =
                  `${input.name} · lowest white ${midi.base} · channel ${midi.channel + 1}`;
              }
            : null;
    }
    $<HTMLSelectElement>("midiPort").onchange = wire;
    midiAccess.onstatechange = refresh;
    refresh();
    toast("MIDI connected. Select bank C in CTL-1.");
  } catch (e) {
    toast(String(e));
  }
}
$("midi").onclick = attachMidi;
$("learn").onclick = () => {
  midi.learn = true;
  toast("Press the lowest white key on your controller.");
};
$<HTMLInputElement>("channel").onchange = (e) =>
  (midi.channel = Number((e.target as HTMLInputElement).value) - 1);
// The public console interface uses the same actions as hands, MIDI, HTTP and replay.
(window as any).overprint = {
  action: send,
  snapshot: () => copy(state),
  print: () => $("print").click(),
};
connect();
