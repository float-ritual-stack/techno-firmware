import { validSnapshot } from "./validate";
import { rng } from "./vendor/saver/core";
import { COLOUR_DEFAULTS, paletteInks } from "./colour";
import {
  type Action,
  type Deck,
  type DeckId,
  type Scene,
  type Snapshot,
  type Take,
  type Loop,
  DETAILS,
  INSTRUMENTS,
  clamp,
  copy,
  isAction,
} from "./model";

export function newDeck(seed: number, instrument: Deck["instrument"]): Deck {
  const r = rng(seed),
    p: Record<string, number> = {
      ink: 0.48,
      fold: 0,
      slip: 0.18,
      drift: 0.12,
      motif: 1,
      rotation: 0,
      echoes: 0.25,
      hatch: 0,
      ...COLOUR_DEFAULTS,
    };
  for (const [key, , value] of DETAILS[instrument]) p[key] = value;
  return {
    instrument,
    seed,
    p,
    palette: 5 + (seed % 2),
    inks: null,
    colourPhase: 0,
    phase: 0,
    phase2: 0,
    mod: {},
    targets: {},
    bitsX: Array.from({ length: 64 }, () => +(r() > 0.5)),
    bitsY: Array.from({ length: 64 }, () => +(r() > 0.5)),
    phrase: [],
    phraseMode: "stamp",
    owned: [],
    loops: {},
    recording: null,
    tear: 0,
    breath: 0,
  };
}
export function valueAt(loop: Loop): number {
  const p = loop.points;
  if (!p.length) return 0.5;
  const t = ((loop.phase % loop.duration) + loop.duration) % loop.duration;
  let i = 0;
  while (i < p.length - 1 && p[i + 1][0] <= t) i++;
  const a = p[i],
    b = p[i + 1] ?? [loop.duration, p[0][1]],
    k = clamp((t - a[0]) / Math.max(0.00001, b[0] - a[0]));
  const value = a[1] + (b[1] - a[1]) * k;
  const mean = p.reduce((s, x) => s + x[1], 0) / p.length;
  return value * (1 - loop.erosion * 0.9) + mean * loop.erosion * 0.9;
}
export function parameters(d: Deck): Record<string, number> {
  const p = { ...d.p };
  for (const [key, loop] of Object.entries(d.loops))
    if (loop.playing && !d.owned.includes(key)) p[key] = valueAt(loop);
  for (const [key, v] of Object.entries(d.mod))
    if (!d.owned.includes(key)) p[key] = clamp((p[key] ?? 0.5) + v);
  return p;
}
export class Overprint {
  state: Snapshot;
  private initial: Snapshot;
  private log: Take["actions"] = [];
  constructor(seed = 4242) {
    this.state = {
      schema: "overprint/1",
      seed,
      time: 0,
      frame: 0,
      saved: null,
      scene: {
        decks: [newDeck(seed, "hitomezashi"), newDeck(seed + 17, "canopy")],
        selected: 0,
        mode: "overprint",
        mix: 0.24,
        mixTarget: 0.24,
        mixOwned: false,
        forget: 0.3,
        hold: false,
        strip: false,
        ghost: false,
        isolate: false,
        memory: [],
        auto: true,
        epoch: 0,
        next: 36,
        stage: "inhabit",
        clock: "internal",
        bpm: 122,
        simulated: false,
        sessionEvents: false,
        beat: 0,
      },
    };
    this.initial = copy(this.state);
  }
  snapshot(): Snapshot {
    return copy(this.state);
  }
  load(snapshot: Snapshot) {
    if (!validSnapshot(snapshot))
      throw new Error("Invalid OVERPRINT composition");
    const s = copy(snapshot);
    const upgrade = (scene: Scene) => {
      for (const deck of [...scene.decks, ...scene.memory.map((m) => m.deck)]) {
        deck.p = { ...COLOUR_DEFAULTS, ...deck.p };
        deck.colourPhase ??= 0;
        deck.inks ??= null;
      }
    };
    upgrade(s.scene);
    if (s.saved) upgrade(s.saved);
    this.state = s;
    this.initial = copy(s);
    this.log = [];
  }
  take(): Take {
    return {
      schema: "overprint-take/1",
      initial: copy(this.initial),
      actions: copy(this.log),
      end: this.state.time,
    };
  }
  replay(take: Take, until = take.end) {
    if (
      take?.schema !== "overprint-take/1" ||
      !Array.isArray(take.actions) ||
      take.actions.length > 100000 ||
      !validSnapshot(take.initial) ||
      !Number.isFinite(take.end) ||
      take.end < take.initial.time ||
      !Number.isFinite(until) ||
      until < take.initial.time
    )
      throw new Error("Not an OVERPRINT take");
    let last = take.initial.time;
    for (const row of take.actions) {
      if (
        !Number.isFinite(row.at) ||
        row.at < last ||
        row.at > take.end ||
        !isAction(row.action)
      )
        throw new Error("Invalid performance action");
      last = row.at;
    }
    this.load(take.initial);
    for (const row of take.actions) {
      if (row.at > until) break;
      this.advanceTo(row.at);
      this.dispatch(row.action);
    }
    this.advanceTo(until);
  }
  advanceTo(ms: number) {
    if (!Number.isFinite(ms) || ms < this.state.time) return;
    const target = Math.floor(ms / 20);
    while (this.state.frame < target) {
      this.state.frame++;
      this.step(0.02);
    }
    this.state.time = ms;
  }
  private remember(d: Deck) {
    const s = this.state.scene;
    s.memory.push({ deck: copy(d), age: 0, offset: 0 });
    if (s.memory.length > 4) s.memory.shift();
  }
  private flip(d: Deck, axis: "x" | "y", index: number) {
    const bits = axis === "x" ? d.bitsX : d.bitsY;
    bits[index] ^= 1;
    if (d.p.mirror > 0.5) bits[63 - index] = bits[index];
  }
  dispatch(action: Action) {
    if (!isAction(action)) throw new Error("Invalid OVERPRINT action");
    this.log.push({ at: this.state.time, action: copy(action) });
    // A long-running installation keeps a bounded replay, rebasing on its current composition.
    if (this.log.length > 60000) {
      this.initial = copy(this.state);
      this.log = [{ at: this.state.time, action: copy(action) }];
    }
    const s = this.state.scene,
      id = ("deck" in action ? action.deck : undefined) ?? s.selected,
      d = s.decks[id];
    switch (action.type) {
      case "deck":
        s.selected = action.deck;
        break;
      case "param": {
        if (!(action.key in d.p)) break;
        // The performance DRIFT is the instrument's permission to wander.
        // An explicitly addressed deck can still have an independent drift rate.
        if (action.key === "drift" && action.deck === undefined)
          for (const deck of s.decks) deck.p.drift = action.value;
        if (action.key !== "drift") s.mixOwned = true;
        const previous = d.p[action.key];
        d.p[action.key] = action.value;
        delete d.mod[action.key];
        if (action.key !== "drift" && !d.owned.includes(action.key))
          d.owned.push(action.key);
        if (
          action.key === "needle" &&
          Math.round(previous * 63) !== Math.round(action.value * 63)
        )
          this.flip(d, "y", Math.round(action.value * 63));
        if (d.recording?.param === action.key) {
          const rec = d.recording,
            t = (this.state.time - rec.at) / 1000;
          if (rec.points.length < 12000) rec.points.push([t, action.value]);
        }
        break;
      }
      case "instrument": {
        s.mixOwned = true;
        this.remember(d);
        const next = newDeck(d.seed, action.name);
        next.phrase = copy(d.phrase);
        next.phraseMode = d.phraseMode;
        next.palette = d.palette;
        next.inks = copy(d.inks ?? null);
        next.colourPhase = d.colourPhase ?? 0;
        for (const key of [
          "ink",
          "fold",
          "slip",
          "drift",
          "motif",
          "rotation",
          "echoes",
          "hatch",
          ...Object.keys(COLOUR_DEFAULTS),
        ])
          next.p[key] = d.p[key];
        s.decks[id] = next;
        break;
      }
      case "palette":
        d.palette = action.value;
        d.inks = null;
        s.mixOwned = true;
        break;
      case "ink":
        d.inks = paletteInks(d.palette, d.inks);
        d.inks[action.slot] = action.value.toLowerCase();
        s.mixOwned = true;
        break;
      case "mix":
        s.mix = action.value;
        s.mixTarget = action.value;
        s.mixOwned = true;
        break;
      case "mode":
        s.mode = action.value;
        break;
      case "forget":
        s.forget = action.value;
        break;
      case "isolate":
        s.isolate = action.value;
        break;
      case "point":
        s.mixOwned = true;
        if (d.phrase.length < 256) d.phrase.push(action.point);
        d.owned = [...new Set([...d.owned, "motif"])];
        break;
      case "erase":
        if (action.all) d.phrase = [];
        else d.phrase.pop();
        break;
      case "phrase-mode":
        d.phraseMode = action.value;
        break;
      case "flip":
        this.flip(d, action.axis, action.index);
        break;
      case "record": {
        if (d.recording) {
          this.stopRecording(d);
          break;
        }
        const l = d.loops[action.key];
        d.recording = {
          param: action.key,
          at: this.state.time,
          points: [[0, parameters(d)[action.key] ?? 0.5]],
          overdub: !!action.overdub && !!l,
          offset: l?.phase ?? 0,
        };
        break;
      }
      case "loop": {
        const l = d.loops[action.key];
        if (!l) break;
        if (action.speed !== undefined) l.speed = action.speed;
        if (action.erosion !== undefined) l.erosion = action.erosion;
        if (action.playing !== undefined) {
          l.playing = action.playing;
          if (l.playing) d.owned = d.owned.filter((x) => x !== action.key);
        }
        break;
      }
      case "auto":
        s.auto = action.value;
        break;
      case "simulate":
        s.simulated = action.value;
        break;
      case "session":
        s.sessionEvents = action.value;
        break;
      case "clock":
        s.clock = action.value;
        if (action.bpm) s.bpm = action.bpm;
        break;
      case "event":
        this.event(action.kind, action.value ?? 1);
        break;
      case "gesture":
        switch (action.name) {
          case "hold":
            s.hold = !s.hold;
            break;
          case "keep":
            this.state.saved = copy(s);
            break;
          case "again":
            if (this.state.saved) {
              this.state.scene = copy(this.state.saved);
              this.state.scene.hold = true;
            }
            break;
          case "ghost":
            s.ghost = !s.ghost;
            if (!s.memory.length) this.remember(d);
            break;
          case "tear":
            d.tear = 1;
            break;
          case "breathe":
            d.breath = 1;
            break;
          case "strip":
            s.strip = !s.strip;
            break;
          case "fold":
            d.p.fold = (d.p.fold + 0.25) % 1.01;
            break;
          case "bleed":
            s.mode = "intersection";
            s.mix = 0.5;
            s.isolate = true;
            break;
          case "release":
            s.mixOwned = false;
            for (const deck of s.decks) deck.owned = [];
            s.hold = false;
            s.auto = true;
            s.next = s.epoch + 4;
            break;
          case "echo":
            if (d.phrase.length) {
              d.p.echoes = clamp(d.p.echoes + 0.25);
              d.p.slip = clamp(d.p.slip + 0.08);
            } else {
              this.remember(d);
              s.ghost = true;
            }
            break;
          case "fuck-it": {
            this.remember(d);
            const r = rng(d.seed + Math.floor(s.epoch) * 97 + d.phrase.length);
            const at = Math.floor(r() * 64);
            this.flip(d, r() > 0.5 ? "x" : "y", at);
            if (d.phrase.length)
              d.phrase[Math.floor(r() * d.phrase.length)] = Math.floor(
                r() * 16,
              );
            d.p.slip = clamp(d.p.slip + (r() - 0.5) * 0.4);
            d.p.rotation = (d.p.rotation + 0.125) % 1;
            d.tear = 0.7;
            break;
          }
        }
    }
  }
  private stopRecording(d: Deck) {
    const r = d.recording!;
    const duration = Math.max(0.08, (this.state.time - r.at) / 1000);
    r.points.push([duration, d.p[r.param] ?? 0.5]);
    if (r.overdub && d.loops[r.param]) {
      const loop = d.loops[r.param],
        start = ((r.offset % loop.duration) + loop.duration) % loop.duration;
      const covered = (t: number) =>
        (t - start + loop.duration) % loop.duration <= duration;
      const samples = r.points.map(
        ([t, v]) => [(t + start) % loop.duration, v] as [number, number],
      );
      loop.points = [...loop.points.filter(([t]) => !covered(t)), ...samples]
        .sort((a, b) => a[0] - b[0])
        .slice(-12000);
      loop.playing = true;
    } else
      d.loops[r.param] = {
        points: r.points,
        duration,
        phase: 0,
        speed: 1,
        erosion: 0,
        playing: true,
      };
    d.owned = d.owned.filter((x) => x !== r.param);
    d.recording = null;
  }
  private event(kind: string, value: number) {
    const s = this.state.scene,
      d = s.decks[s.selected];
    if (["tool", "message", "agents"].includes(kind) && !s.sessionEvents)
      return;
    if (s.hold) return;
    const mark = (axis: "x" | "y", offset: number) => {
      if (d.instrument === "hitomezashi") {
        const centre = Math.round(2 / (0.11 + d.p.spacing * 0.24));
        // The mirrored centre itself can fall between sampled stitch rows.
        // Walk the three neighbouring rows, keeping the intervention in the cloth.
        this.flip(d, axis, (centre + 1 + (offset % 3)) % 64);
      } else {
        // The same pulse advances a stripe or a thread window on the other instruments.
        d.phase += d.instrument === "canopy" ? 0.125 : 0.18;
      }
    };
    if (kind === "kick") {
      s.beat++;
      if (s.beat % 7 === 0) mark("y", s.beat / 7 - 1);
    }
    if (kind === "sub") d.mod.curve = clamp(value) * 0.12;
    if (kind === "wood" || kind === "tool") {
      mark("x", s.beat * 3 + Math.floor(s.epoch));
    }
    if (kind === "insect") mark("y", s.beat * 5);
    if (kind === "echo") {
      this.remember(d);
      s.ghost = true;
    }
    if (kind === "phrase" || kind === "message") d.phase2 += 0.12;
    if (kind === "mute") this.remember(d);
    if (kind === "return" && s.memory.length) {
      const old = s.memory[0].deck;
      d.phrase = copy(old.phrase);
      d.bitsX = copy(old.bitsX);
      s.ghost = true;
    }
    if (kind === "agents") d.mod.slip = clamp(value / 6) * 0.1;
  }
  private step(dt: number) {
    const s = this.state.scene;
    // The transport remains alive during HOLD; all visible state, including tails, stays exact.
    if (s.hold) return;
    const previous = s.epoch;
    s.epoch += dt;
    if (
      s.simulated &&
      s.clock === "internal" &&
      Math.floor((previous * s.bpm) / 60) !== Math.floor((s.epoch * s.bpm) / 60)
    )
      this.event("kick", 1);
    for (const d of s.decks) {
      const p = parameters(d),
        freedom = s.auto ? p.drift : 0;
      d.colourPhase =
        ((d.colourPhase ?? 0) + dt * (p.cycle ?? 0) ** 2 * 0.75) % 3;
      d.phase += dt * freedom * 0.22;
      d.phase2 += dt * freedom * 0.1337;
      d.tear *= Math.exp(-dt / 6);
      d.breath *= Math.exp(-dt / 12);
      for (const l of Object.values(d.loops))
        if (l.playing)
          l.phase =
            (((l.phase + dt * l.speed) % l.duration) + l.duration) % l.duration;
      if (freedom > 0)
        for (const key of new Set([
          "slip",
          "fold",
          ...Object.keys(d.targets ?? {}),
        ]))
          if (!d.owned.includes(key)) {
            const goal =
              (d.targets?.[key] ?? 0) +
              (key === "ink"
                ? 0
                : Math.sin(
                    d.phase * (key === "fold" ? 0.17 : 0.31) + (d.seed % 7),
                  ) *
                  freedom *
                  0.06);
            d.mod[key] =
              (d.mod[key] ?? 0) + (goal - (d.mod[key] ?? 0)) * dt * 0.05;
          }
    }
    if (s.auto && !s.mixOwned && s.decks.some((d) => d.p.drift > 0))
      s.mix += (s.mixTarget - s.mix) * dt * 0.025;
    for (const m of s.decks.some((d) => d.p.drift > 0) ? s.memory : []) {
      m.age += dt;
      m.offset += dt * 0.00012 * (0.1 + s.forget);
    }
    if (s.auto && s.epoch >= s.next) {
      const freedom = Math.max(...s.decks.map((d) => d.p.drift));
      if (freedom === 0) {
        s.next = s.epoch + 1;
        return;
      }
      const r = rng(this.state.seed + Math.round(s.next) * 17),
        d = s.decks[s.mix < 0.5 ? 1 : 0];
      // Proposals affect the quiet deck. The player releases owned controls explicitly.
      if (!d.owned.length) {
        this.remember(d);
        this.flip(d, r() > 0.5 ? "x" : "y", Math.floor(r() * 64));
        d.targets = {
          slip: (r() - 0.5) * 0.3 * freedom,
          fold: (r() - 0.5) * 0.16 * freedom,
          ink: (r() - 0.5) * 0.5 * freedom,
        };
        if (d.phrase.length && r() > 0.7)
          d.phrase[Math.floor(r() * d.phrase.length)] = (d.phrase[0] + 1) % 16;
      }
      if (!s.mixOwned && r() > 0.35) s.mixTarget = s.mix < 0.5 ? 0.7 : 0.18;
      s.stage = [
        "remove one line",
        "inhabit",
        "shift registration",
        "let the ink settle",
      ][Math.floor(r() * 4)];
      s.next =
        s.epoch +
        (r() < 0.23 ? 120 + r() * 480 : 12 + r() * 60) / (0.25 + freedom);
    }
  }
}
