// OVERPRINT's public action/state format. Pure TypeScript; shared by every host.
import { COLOUR_CONTROLS, PALETTES, validInk } from "./colour";
export const BUILD = "OVERPRINT 03 / WET INK";
export const INSTRUMENTS = ["hitomezashi", "canopy", "loom"] as const;
export type Instrument = (typeof INSTRUMENTS)[number];
export const MODES = [
  "overprint",
  "intersection",
  "difference",
  "weave",
  "aperture",
  "displace",
] as const;
export type Mode = (typeof MODES)[number];
export const MACROS = ["ink", "fold", "slip", "drift"] as const;
export type DeckId = 0 | 1;
export type Params = Record<string, number>;
export const DETAILS: Record<Instrument, [string, string, number][]> = {
  hitomezashi: [
    ["spacing", "STITCH SIZE", 0.5],
    ["mirror", "MIRROR TENSION", 0.8],
    ["needle", "NEEDLE POSITION", 0.3],
    ["cloth", "CLOTH", 0.25],
    ["bias", "STARTING BIAS", 0.5],
    ["reach", "DISTURBANCE WIDTH", 0.15],
    ["orientation", "WARP / WEFT", 0.5],
    ["radius", "FIELD RADIUS", 0.8],
  ],
  canopy: [
    ["x", "VANISH X", 0.5],
    ["y", "VANISH Y", 0.5],
    ["second", "SECOND FIELD", 0.42],
    ["distance", "POINT DISTANCE", 0.45],
    ["frequency", "STRIPE FREQUENCY", 0.45],
    ["width", "STRIPE WIDTH", 0.3],
    ["curve", "CURVATURE", 0.12],
    ["direction", "DIRECTION", 0.5],
  ],
  loom: [
    ["density", "THREAD COUNT", 0.45],
    ["weft", "WEFT WEIGHT", 0.25],
    ["counter", "COUNTER WAVE", 0.35],
    ["window", "WINDOW LENGTH", 0.45],
    ["direction", "DIRECTION", 0.5],
    ["phase", "WEFT PHASE", 0.3],
    ["hole", "HOLE RADIUS", 0],
    ["tension", "TENSION", 0.45],
  ],
};
export const COMMON = [
  "ink",
  "fold",
  "slip",
  "drift",
  "motif",
  "rotation",
  "echoes",
  "hatch",
  ...COLOUR_CONTROLS.map(([key]) => key),
];
export interface Loop {
  points: [number, number][];
  duration: number;
  phase: number;
  speed: number;
  erosion: number;
  playing: boolean;
}
export interface Recording {
  param: string;
  at: number;
  points: [number, number][];
  overdub: boolean;
  offset: number;
}
export interface Deck {
  instrument: Instrument;
  seed: number;
  palette: number;
  inks?: [string, string, string] | null;
  colourPhase?: number;
  p: Params;
  mod: Params;
  targets: Params;
  phase: number;
  phase2: number;
  bitsX: number[];
  bitsY: number[];
  phrase: number[];
  phraseMode: "stamp" | "mask" | "only";
  owned: string[];
  loops: Record<string, Loop>;
  recording: Recording | null;
  tear: number;
  breath: number;
}
export interface Impression {
  deck: Deck;
  age: number;
  offset: number;
}
export interface Scene {
  decks: [Deck, Deck];
  selected: DeckId;
  mode: Mode;
  mix: number;
  mixTarget: number;
  mixOwned: boolean;
  forget: number;
  hold: boolean;
  strip: boolean;
  ghost: boolean;
  isolate: boolean;
  memory: Impression[];
  auto: boolean;
  epoch: number;
  next: number;
  stage: string;
  clock: "internal" | "midi";
  bpm: number;
  simulated: boolean;
  sessionEvents: boolean;
  beat: number;
}
export interface Snapshot {
  schema: "overprint/1";
  seed: number;
  time: number;
  frame: number;
  scene: Scene;
  saved: Scene | null;
}
export type EventKind =
  | "kick"
  | "sub"
  | "wood"
  | "insect"
  | "echo"
  | "phrase"
  | "mute"
  | "return"
  | "tool"
  | "message"
  | "agents";
export type Gesture =
  | "hold"
  | "keep"
  | "again"
  | "ghost"
  | "tear"
  | "breathe"
  | "strip"
  | "echo"
  | "fold"
  | "bleed"
  | "release"
  | "fuck-it";
export type Action =
  | { type: "param"; key: string; value: number; deck?: DeckId }
  | { type: "deck"; deck: DeckId }
  | { type: "instrument"; name: Instrument; deck?: DeckId }
  | { type: "palette"; value: number; deck?: DeckId }
  | { type: "ink"; slot: 0 | 1 | 2; value: string; deck?: DeckId }
  | { type: "mix"; value: number }
  | { type: "mode"; value: Mode }
  | { type: "forget"; value: number }
  | { type: "isolate"; value: boolean }
  | { type: "point"; point: number; deck?: DeckId }
  | { type: "erase"; all?: boolean; deck?: DeckId }
  | { type: "phrase-mode"; value: "stamp" | "mask" | "only"; deck?: DeckId }
  | { type: "flip"; axis: "x" | "y"; index: number; deck?: DeckId }
  | { type: "gesture"; name: Gesture }
  | { type: "record"; key: string; overdub?: boolean; deck?: DeckId }
  | {
      type: "loop";
      key: string;
      speed?: number;
      erosion?: number;
      playing?: boolean;
      deck?: DeckId;
    }
  | { type: "auto"; value: boolean }
  | { type: "simulate"; value: boolean }
  | { type: "session"; value: boolean }
  | { type: "clock"; value: "internal" | "midi"; bpm?: number }
  | { type: "event"; kind: EventKind; value?: number };
export interface Take {
  schema: "overprint-take/1";
  initial: Snapshot;
  actions: { at: number; action: Action }[];
  end: number;
}
export const clamp = (x: number, lo = 0, hi = 1) =>
  Math.max(lo, Math.min(hi, x));
export const copy = <T>(x: T): T => JSON.parse(JSON.stringify(x));
export const paramKeys = (name: Instrument) => [
  ...COMMON,
  ...DETAILS[name].map((x) => x[0]),
];
export function isAction(x: unknown): x is Action {
  if (!x || typeof x !== "object") return false;
  const a = x as Record<string, unknown>,
    n = (v: unknown, lo: number, hi: number) =>
      typeof v === "number" && Number.isFinite(v) && v >= lo && v <= hi;
  if (a.deck !== undefined && a.deck !== 0 && a.deck !== 1) return false;
  const keys = new Set([
    ...COMMON,
    ...Object.values(DETAILS)
      .flat()
      .map((x) => x[0]),
  ]);
  switch (a.type) {
    case "param":
      return typeof a.key === "string" && keys.has(a.key) && n(a.value, 0, 1);
    case "deck":
      return a.deck === 0 || a.deck === 1;
    case "instrument":
      return INSTRUMENTS.includes(a.name as Instrument);
    case "palette":
      return n(a.value, 0, PALETTES.length - 1) && Number.isInteger(a.value);
    case "ink":
      return [0, 1, 2].includes(a.slot as number) && validInk(a.value);
    case "mix":
    case "forget":
      return n(a.value, 0, 1);
    case "mode":
      return MODES.includes(a.value as Mode);
    case "isolate":
    case "auto":
    case "simulate":
    case "session":
      return typeof a.value === "boolean";
    case "point":
      return n(a.point, 0, 15) && Number.isInteger(a.point);
    case "erase":
      return a.all === undefined || typeof a.all === "boolean";
    case "phrase-mode":
      return ["stamp", "mask", "only"].includes(a.value as string);
    case "flip":
      return (
        ["x", "y"].includes(a.axis as string) &&
        n(a.index, 0, 63) &&
        Number.isInteger(a.index)
      );
    case "gesture":
      return [
        "hold",
        "keep",
        "again",
        "ghost",
        "tear",
        "breathe",
        "strip",
        "echo",
        "fold",
        "bleed",
        "release",
        "fuck-it",
      ].includes(a.name as string);
    case "record":
      return (
        keys.has(a.key as string) &&
        (a.overdub === undefined || typeof a.overdub === "boolean")
      );
    case "loop":
      return (
        keys.has(a.key as string) &&
        (a.speed === undefined || n(a.speed, -4, 4)) &&
        (a.erosion === undefined || n(a.erosion, 0, 1)) &&
        (a.playing === undefined || typeof a.playing === "boolean")
      );
    case "clock":
      return (
        ["internal", "midi"].includes(a.value as string) &&
        (a.bpm === undefined || n(a.bpm, 30, 240))
      );
    case "event":
      return (
        [
          "kick",
          "sub",
          "wood",
          "insect",
          "echo",
          "phrase",
          "mute",
          "return",
          "tool",
          "message",
          "agents",
        ].includes(a.kind as string) &&
        (a.value === undefined || n(a.value, 0, 127))
      );
    default:
      return false;
  }
}
