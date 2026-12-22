// Composition imports are checked before replacing a live performance.
import { INSTRUMENTS, MODES, paramKeys } from "./model";
import { COLOUR_DEFAULTS, PALETTES, validInk } from "./colour";
const number = (x: unknown, lo = -1e12, hi = 1e12) =>
  typeof x === "number" && Number.isFinite(x) && x >= lo && x <= hi;
const object = (x: any) =>
  x !== null && typeof x === "object" && !Array.isArray(x);
const points = (x: any) =>
  Array.isArray(x) &&
  x.length <= 12001 &&
  x.every(
    (p: any, i: number) =>
      Array.isArray(p) &&
      p.length === 2 &&
      number(p[0], 0) &&
      number(p[1], 0, 1) &&
      (!i || p[0] >= x[i - 1][0]),
  );
function deck(d: any): boolean {
  if (
    !object(d) ||
    !INSTRUMENTS.includes(d.instrument) ||
    !number(d.seed, 0, 0xffffffff) ||
    !number(d.palette, 0, PALETTES.length - 1) ||
    !Number.isInteger(d.palette)
  )
    return false;
  if (
    !object(d.p) ||
    paramKeys(d.instrument).some(
      (k) => !number(d.p[k] === undefined ? COLOUR_DEFAULTS[k] : d.p[k], 0, 1),
    )
  )
    return false;
  if (
    d.inks != null &&
    (!Array.isArray(d.inks) || d.inks.length !== 3 || !d.inks.every(validInk))
  )
    return false;
  if (d.colourPhase !== undefined && !number(d.colourPhase, 0, 3)) return false;
  if (
    !object(d.mod) ||
    Object.values(d.mod).some((v) => !number(v, -1, 1)) ||
    !object(d.targets) ||
    Object.values(d.targets).some((v) => !number(v, -1, 1))
  )
    return false;
  if (![d.phase, d.phase2, d.tear, d.breath].every((x) => number(x)))
    return false;
  if (
    ![d.bitsX, d.bitsY].every(
      (a) =>
        Array.isArray(a) &&
        a.length === 64 &&
        a.every((v) => v === 0 || v === 1),
    )
  )
    return false;
  if (
    !Array.isArray(d.phrase) ||
    d.phrase.length > 256 ||
    d.phrase.some((v: number) => !Number.isInteger(v) || v < 0 || v > 15) ||
    !["stamp", "mask", "only"].includes(d.phraseMode)
  )
    return false;
  if (
    !Array.isArray(d.owned) ||
    d.owned.length > 32 ||
    d.owned.some((k: string) => !paramKeys(d.instrument).includes(k))
  )
    return false;
  if (!object(d.loops) || Object.keys(d.loops).length > 32) return false;
  for (const [key, l] of Object.entries(d.loops) as [string, any][]) {
    if (
      !paramKeys(d.instrument).includes(key) ||
      !object(l) ||
      !number(l.duration, 0.001, 86400) ||
      !number(l.phase, 0, l.duration) ||
      !number(l.speed, -4, 4) ||
      !number(l.erosion, 0, 1) ||
      typeof l.playing !== "boolean" ||
      !points(l.points) ||
      !l.points.length ||
      l.points.some((p: [number, number]) => p[0] > l.duration)
    )
      return false;
  }
  if (d.recording !== null) {
    const r = d.recording;
    if (
      !object(r) ||
      !paramKeys(d.instrument).includes(r.param) ||
      !number(r.at, 0) ||
      !number(r.offset, 0) ||
      typeof r.overdub !== "boolean" ||
      !points(r.points)
    )
      return false;
  }
  return true;
}
function scene(s: any): boolean {
  if (
    !object(s) ||
    !Array.isArray(s.decks) ||
    s.decks.length !== 2 ||
    !s.decks.every(deck) ||
    ![0, 1].includes(s.selected) ||
    !MODES.includes(s.mode)
  )
    return false;
  if (
    ![s.mix, s.mixTarget, s.forget].every((v) => number(v, 0, 1)) ||
    ![
      s.hold,
      s.strip,
      s.ghost,
      s.isolate,
      s.auto,
      s.simulated,
      s.sessionEvents,
      s.mixOwned,
    ].every((v) => typeof v === "boolean")
  )
    return false;
  if (
    !number(s.epoch, 0) ||
    !number(s.next, 0) ||
    typeof s.stage !== "string" ||
    s.stage.length > 120 ||
    !["internal", "midi"].includes(s.clock) ||
    !number(s.bpm, 30, 240) ||
    !number(s.beat, 0)
  )
    return false;
  if (
    !Array.isArray(s.memory) ||
    s.memory.length > 4 ||
    !s.memory.every(
      (m: any) =>
        object(m) && deck(m.deck) && number(m.age, 0) && number(m.offset, 0),
    )
  )
    return false;
  return true;
}
export function validSnapshot(s: any): boolean {
  return (
    object(s) &&
    s.schema === "overprint/1" &&
    number(s.seed, 0, 0xffffffff) &&
    number(s.time, 0) &&
    Number.isInteger(s.frame) &&
    number(s.frame, 0, 1e10) &&
    Math.floor(s.time / 20) === s.frame &&
    scene(s.scene) &&
    (s.saved === null || scene(s.saved))
  );
}
