import {
  type Action,
  type DeckId,
  type Scene,
  MACROS,
  MODES,
  INSTRUMENTS,
  clamp,
} from "./model";
export const GRID_KEYS = "1234qwerasdfzxcv";
export interface InputContext {
  scene: Scene;
  knob: number;
  detail: string;
}
export function keyAction(key: string, ctx: InputContext): Action | null {
  const s = ctx.scene,
    d = s.decks[s.selected],
    dot = GRID_KEYS.indexOf(key.toLowerCase());
  if (dot >= 0 && key.length === 1) return { type: "point", point: dot };
  if (key === "Tab") return { type: "deck", deck: (1 - s.selected) as DeckId };
  if (key === "Backspace" || key === "Delete")
    return { type: "erase", all: key === "Delete" };
  if (
    key === "ArrowLeft" ||
    key === "ArrowDown" ||
    key === "ArrowRight" ||
    key === "ArrowUp"
  ) {
    const k = ctx.knob < 4 ? MACROS[ctx.knob] : ctx.detail;
    return {
      type: "param",
      key: k,
      value: clamp(
        (d.p[k] ?? 0.5) +
          (["ArrowLeft", "ArrowDown"].includes(key) ? -0.02 : 0.02),
      ),
    };
  }
  const gestures: Record<string, string> = {
    " ": "hold",
    h: "hold",
    k: "keep",
    j: "again",
    g: "ghost",
    t: "tear",
    b: "breathe",
    n: "strip",
    y: "release",
    i: "echo",
    u: "fuck-it",
  };
  if (gestures[key]) return { type: "gesture", name: gestures[key] } as Action;
  if (key === "m")
    return {
      type: "mode",
      value: MODES[(MODES.indexOf(s.mode) + 1) % MODES.length],
    };
  if (key === "o")
    return {
      type: "instrument",
      name: INSTRUMENTS[
        (INSTRUMENTS.indexOf(d.instrument) + 1) % INSTRUMENTS.length
      ],
    };
  if (key === "l" || key === "L")
    return {
      type: "record",
      key: ctx.knob < 4 ? MACROS[ctx.knob] : ctx.detail,
      overdub: key === "L",
    };
  if (key === "," || key === ".")
    return { type: "mix", value: clamp(s.mix + (key === "," ? -0.04 : 0.04)) };
  const current = ctx.knob < 4 ? MACROS[ctx.knob] : ctx.detail,
    l = d.loops[current];
  if (key === "\\" && l) return { type: "loop", key: current, speed: -l.speed };
  if ((key === "-" || key === "=") && l)
    return {
      type: "loop",
      key: current,
      speed: clamp(l.speed * (key === "-" ? 0.9 : 1.1), -4, 4),
    };
  return null;
}
// MIDI is translated to the same actions; no Web MIDI, ports or OS inside this adapter.
// CTL-1 revision 57fac24: C 16..19, D 20..23, Play page (PATCH), factory CC map.
export class MidiInput {
  base = 53;
  channel = 0;
  learn = false;
  private pulses = 0;
  private running = true;
  private held = new Set<number>();
  message(bytes: ArrayLike<number>, ms: number, ctx: InputContext): Action[] {
    const [status, data = 0, value = 0] = Array.from(bytes),
      s = ctx.scene;
    if (status === 0xf8) {
      if (s.clock !== "midi" || !this.running) return [];
      this.pulses++;
      return this.pulses % 24 === 0 ? [{ type: "event", kind: "kick" }] : [];
    }
    if (status === 0xfa) {
      this.pulses = 0;
      this.running = true;
      return [];
    }
    if (status === 0xfb) {
      this.running = true;
      return [];
    }
    if (status === 0xfc) {
      this.running = false;
      return [];
    }
    if ((status & 15) !== this.channel) return [];
    const type = status & 0xf0;
    if (type === 0xb0) {
      if (data >= 16 && data <= 19)
        return [{ type: "param", key: MACROS[data - 16], value: value / 127 }];
      if (data === 20) return [{ type: "mix", value: value / 127 }];
      if (data === 21) return [{ type: "forget", value: value / 127 }];
      if (data === 22)
        return [
          {
            type: "loop",
            key: ctx.knob < 4 ? MACROS[ctx.knob] : ctx.detail,
            speed: 0.25 + (value / 127) * 1.75,
          },
        ];
      if (data === 23)
        return [{ type: "param", key: ctx.detail, value: value / 127 }];
      return [];
    }
    if (type === 0x80 || (type === 0x90 && value === 0)) {
      const ghost = this.held.has(data);
      this.held.delete(data);
      if (ghost && s.ghost) return [{ type: "gesture", name: "ghost" }];
      return [];
    }
    if (type !== 0x90) return [];
    if (this.learn) {
      this.base = data;
      this.learn = false;
      return [];
    }
    const whites: number[] = [];
    for (let n = this.base; n < this.base + 40 && whites.length < 16; n++)
      if ([0, 2, 4, 5, 7, 9, 11].includes(n % 12)) whites.push(n);
    const point = whites.indexOf(data);
    if (point >= 0) return [{ type: "point", point }];
    const blacks: number[] = [];
    for (let n = this.base; n < this.base + 28; n++)
      if (![0, 2, 4, 5, 7, 9, 11].includes(n % 12)) blacks.push(n);
    const i = blacks.indexOf(data);
    if (i === 0) return [{ type: "gesture", name: "hold" }];
    if (i === 4) {
      if (!s.ghost) {
        this.held.add(data);
        return [{ type: "gesture", name: "ghost" }];
      }
      return [];
    }
    const actions: Action[] = [
      { type: "gesture", name: "keep" },
      { type: "gesture", name: "again" },
      { type: "deck", deck: (1 - s.selected) as DeckId },
      { type: "gesture", name: "ghost" },
      { type: "gesture", name: "breathe" },
      { type: "gesture", name: "strip" },
      { type: "gesture", name: "release" },
      { type: "record", key: MACROS[Math.min(3, ctx.knob)] },
    ];
    return actions[i - 1] ? [actions[i - 1]] : [];
  }
}
