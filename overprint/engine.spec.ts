import { test, expect } from "bun:test";
import { Overprint, parameters } from "./engine";
import { render, raster } from "./draw";
import { type Action, INSTRUMENTS, MACROS, MODES, copy } from "./model";
import { MidiInput, keyAction } from "./input";
import { hasShape } from "./vendor/saver/glyphs";
import { PALETTES, COLOUR_CONTROLS } from "./colour";
const image = (e: Overprint, w = 96, h = 48) =>
  JSON.stringify([
    render(e.state.scene, w, h),
    Buffer.from(raster(e.state.scene, w, h)).toString("base64"),
  ]);
const act = (e: Overprint, at: number, a: Action) => {
  e.advanceTo(at);
  e.dispatch(a);
};

test("captured performance reproduces every rendered cell across different clock batches and resizing", () => {
  const e = new Overprint(2041);
  for (const [i, p] of [0, 1, 5, 6, 10, 9, 13].entries())
    act(e, 500 + i * 413, { type: "point", point: p });
  act(e, 3800, { type: "record", key: "slip" });
  act(e, 4413, { type: "param", key: "slip", value: 0.6 });
  act(e, 5207, { type: "param", key: "slip", value: 0.61 });
  act(e, 6801, { type: "param", key: "slip", value: 0.13 });
  act(e, 7800, { type: "record", key: "slip" });
  act(e, 9000, { type: "mode", value: "difference" });
  act(e, 12000, { type: "gesture", name: "ghost" });
  e.advanceTo(60000);
  const other = new Overprint();
  other.replay(e.take());
  expect(image(other)).toBe(image(e));
  const before = e.snapshot();
  for (const [w, h] of [
    [160, 12],
    [32, 50],
    [120, 60],
    [15, 9],
  ])
    render(e.state.scene, w, h);
  expect(e.snapshot()).toEqual(before);
  expect(image(other)).toBe(image(e));
  const restored = new Overprint();
  restored.load(JSON.parse(JSON.stringify(e.snapshot())));
  restored.advanceTo(61000);
  e.advanceTo(60500);
  e.advanceTo(61000);
  expect(image(restored)).toBe(image(e));
});
test("HOLD preserves the exact composition; edits still work; AGAIN restores the kept drawing", () => {
  const e = new Overprint();
  e.advanceTo(12000);
  e.dispatch({ type: "gesture", name: "keep" });
  const kept = image(e);
  e.dispatch({ type: "gesture", name: "hold" });
  e.advanceTo(600000);
  expect(image(e)).toBe(kept);
  expect(e.state.time).toBe(600000);
  e.dispatch({ type: "param", key: "ink", value: 0.9 });
  expect(image(e)).not.toBe(kept);
  e.dispatch({ type: "gesture", name: "again" });
  expect(image(e)).toBe(kept);
  e.advanceTo(900000);
  expect(image(e)).toBe(kept);
});
test("seven- and eleven-second loops retain hesitation, run independently, reverse and accept hand ownership", () => {
  const e = new Overprint();
  e.dispatch({ type: "param", key: "drift", value: 0 });
  e.dispatch({ type: "record", key: "slip" });
  act(e, 1000, { type: "param", key: "slip", value: 0.4 });
  act(e, 3000, { type: "param", key: "slip", value: 0.4 });
  act(e, 6000, { type: "param", key: "slip", value: 0.8 });
  act(e, 7000, { type: "record", key: "slip" });
  e.dispatch({ type: "record", key: "fold" });
  act(e, 9000, { type: "param", key: "fold", value: 0.2 });
  act(e, 18000, { type: "record", key: "fold" });
  const d = e.state.scene.decks[0];
  expect(d.loops.slip.duration).toBe(7);
  expect(d.loops.fold.duration).toBe(11);
  expect(d.loops.slip.points).toContainEqual([3, 0.4]);
  e.advanceTo(20000);
  expect(d.loops.slip.phase).toBeCloseTo(6, 5);
  expect(d.loops.fold.phase).toBeCloseTo(2, 5);
  e.dispatch({ type: "loop", key: "fold", speed: -1 });
  e.advanceTo(21000);
  expect(d.loops.fold.phase).toBeCloseTo(1, 5);
  e.dispatch({ type: "param", key: "slip", value: 0.23 });
  e.advanceTo(30000);
  expect(parameters(d).slip).toBe(0.23);
  e.dispatch({ type: "gesture", name: "release" });
  e.advanceTo(30500);
  expect(parameters(d).slip).not.toBe(0.23);
  e.dispatch({ type: "record", key: "slip", overdub: true });
  act(e, 31000, { type: "param", key: "slip", value: 0.91 });
  act(e, 32000, { type: "record", key: "slip" });
  expect(d.loops.slip.duration).toBe(7);
  expect(d.loops.slip.points.some((x) => x[1] === 0.91)).toBe(true);
});
test("CTL-1 banks C/D, channel filter, white-key phrases and note-off share the action boundary", () => {
  const e = new Overprint(),
    m = new MidiInput(),
    ctx = { scene: e.state.scene, knob: 2, detail: "spacing" };
  const input = (b: number[]) => {
    for (const a of m.message(b, 100, ctx)) e.dispatch(a);
  };
  input([0xb0, 16, 127]);
  expect(e.state.scene.decks[0].p.ink).toBe(1);
  input([0xb1, 16, 0]);
  expect(e.state.scene.decks[0].p.ink).toBe(1);
  input([0xb0, 20, 64]);
  expect(e.state.scene.mix).toBe(64 / 127);
  input([0xb0, 23, 0]);
  expect(e.state.scene.decks[0].p.spacing).toBe(0);
  input([0x90, 53, 100]);
  input([0x90, 55, 90]);
  input([0x90, 53, 0]);
  expect(e.state.scene.decks[0].phrase).toEqual([0, 1]);
  const keyboard = keyAction("q", ctx)!;
  e.dispatch(keyboard);
  expect(e.state.scene.decks[0].phrase).toEqual([0, 1, 4]);
});
test("all three instruments render bounded, supported cells at terminal and projector aspect ratios", () => {
  for (const name of INSTRUMENTS)
    for (const [w, h] of [
      [23, 11],
      [120, 13],
      [36, 50],
      [180, 60],
      [211, 55],
    ]) {
      const e = new Overprint();
      e.dispatch({ type: "instrument", name });
      e.dispatch({ type: "mix", value: 0 });
      e.advanceTo(25000);
      const cells = render(e.state.scene, w, h);
      expect(cells.length).toBe(w * h);
      expect(cells.some((c) => c.ch !== " ")).toBe(true);
      for (const c of cells) {
        expect(hasShape(c.ch)).toBe(true);
        expect([...c.ch].length).toBe(1);
        for (const v of [...c.fg, ...(c.bg ?? [])])
          expect(Number.isFinite(v) && v >= 0 && v <= 255).toBe(true);
      }
    }
});
test("small middle turns and both ends of each performance knob change visible material", () => {
  for (const name of INSTRUMENTS)
    for (const key of MACROS) {
      const frames: string[] = [];
      for (const value of [0, 0.45, 0.5, 0.55, 1]) {
        const e = new Overprint(42);
        e.dispatch({ type: "instrument", name });
        e.dispatch({ type: "mix", value: 0 });
        e.dispatch({ type: "param", key, value });
        if (key === "drift") e.advanceTo(16000);
        frames.push(image(e, 160, 80));
      }
      for (let i = 1; i < frames.length; i++)
        expect(frames[i] !== frames[i - 1], `${name}.${key} ${i}`).toBe(true);
    }
});
test("mix operators produce different drawings; isolating the third removes non-intersections", () => {
  const e = new Overprint();
  e.dispatch({ type: "mix", value: 0.5 });
  const prints = new Set<string>();
  for (const mode of MODES) {
    e.dispatch({ type: "mode", value: mode });
    prints.add(image(e));
  }
  expect(prints.size).toBe(MODES.length);
  e.dispatch({ type: "isolate", value: true });
  const third = render(e.state.scene, 96, 48);
  expect(third.some((c) => c.ch === "┼")).toBe(true);
  expect(third.every((c) => c.ch === " " || c.ch === "┼")).toBe(true);
});
test("two hours stay bounded and hand edits survive proposals; silent deck advances", () => {
  const e = new Overprint();
  e.dispatch({ type: "param", key: "ink", value: 0.72 });
  e.dispatch({ type: "mix", value: 0 });
  e.advanceTo(7200000);
  expect(e.state.scene.decks[0].p.ink).toBe(0.72);
  expect(e.state.scene.decks[1].phase).toBeGreaterThan(1);
  expect(e.state.scene.memory.length).toBeLessThanOrEqual(4);
  expect(JSON.stringify(e.snapshot()).length).toBeLessThan(40000);
  expect(image(e).length).toBeGreaterThan(100);
});
test("a damaged composition or performance cannot replace the drawing being played", () => {
  const e = new Overprint();
  e.dispatch({ type: "point", point: 8 });
  const before = e.snapshot();
  const bad = copy(before);
  (bad.scene.decks[0] as any).phase = null;
  expect(() => e.load(bad)).toThrow();
  expect(e.snapshot()).toEqual(before);
  const take = new Overprint(99).take();
  take.actions = [{ at: 50, action: { type: "not-an-action" } as any }];
  take.end = 100;
  expect(() => e.replay(take)).toThrow();
  expect(e.snapshot()).toEqual(before);
});
test("DRIFT zero freezes both fields and their residue while explicit movement loops remain available", () => {
  const e = new Overprint();
  e.advanceTo(12000);
  e.dispatch({ type: "gesture", name: "echo" });
  e.dispatch({ type: "param", key: "drift", value: 0 });
  const before = image(e);
  e.advanceTo(600000);
  expect(image(e) === before).toBe(true);
});
test("every seventh kick advances a visible rule in each instrument, without a screen flash", () => {
  for (const name of INSTRUMENTS) {
    const e = new Overprint();
    e.dispatch({ type: "instrument", name });
    e.dispatch({ type: "mix", value: 0 });
    const before = image(e);
    for (let i = 0; i < 6; i++) e.dispatch({ type: "event", kind: "kick" });
    expect(image(e) === before).toBe(true);
    e.dispatch({ type: "event", kind: "kick" });
    expect(image(e) !== before, name).toBe(true);
  }
});

test("full RGB inks and colour controls change the print without changing its geometry, and survive recall/replay", () => {
  for (const instrument of INSTRUMENTS) {
    const e = new Overprint();
    e.dispatch({ type: "instrument", name: instrument });
    e.dispatch({ type: "param", key: "drift", value: 0 });
    e.dispatch({ type: "mix", value: 0 });
    const geometry = render(e.state.scene, 96, 48)
      .map((c) => c.ch)
      .join("");
    const print = () =>
      JSON.stringify(
        render(e.state.scene, 96, 48).map((c) => [
          c.ch,
          c.fg.map(Math.round),
          c.bg?.map(Math.round),
        ]),
      );
    const variants = new Set<string>();
    for (let value = 0; value < PALETTES.length; value++) {
      e.dispatch({ type: "palette", value });
      variants.add(print());
    }
    expect(variants.size).toBe(PALETTES.length);
    e.dispatch({ type: "palette", value: 5 });
    e.dispatch({ type: "ink", slot: 0, value: "#11ff66" });
    for (const [key] of COLOUR_CONTROLS) {
      const before = print();
      e.dispatch({ type: "param", key, value: key === "hue" ? 0.18 : 0.7 });
      e.advanceTo(e.state.time + 250);
      expect(print()).not.toBe(before);
      expect(
        render(e.state.scene, 96, 48)
          .map((c) => c.ch)
          .join(""),
      ).toBe(geometry);
    }
    e.dispatch({ type: "record", key: "hue" });
    act(e, e.state.time + 500, { type: "param", key: "hue", value: 0.5 });
    act(e, e.state.time + 500, { type: "param", key: "hue", value: 0.5 });
    act(e, e.state.time + 500, { type: "record", key: "hue" });
    e.dispatch({ type: "gesture", name: "keep" });
    const kept = print();
    e.advanceTo(e.state.time + 3000);
    expect(print()).not.toBe(kept);
    e.dispatch({ type: "gesture", name: "again" });
    e.advanceTo(e.state.time + 10000);
    expect(print()).toBe(kept);
    const replay = new Overprint();
    replay.replay(e.take());
    expect(image(replay)).toBe(image(e));
    expect(replay.state.scene.decks[0].inks?.[0]).toBe("#11ff66");
  }
});

test("build 01 compositions keep their colours and can acquire new inks without losing the bookmark", () => {
  const e = new Overprint();
  e.dispatch({ type: "palette", value: 0 });
  e.dispatch({ type: "gesture", name: "keep" });
  const before = image(e),
    legacy = e.snapshot();
  for (const scene of [legacy.scene, legacy.saved!])
    for (const d of scene.decks) {
      delete d.inks;
      delete d.colourPhase;
      for (const [key] of COLOUR_CONTROLS) delete d.p[key];
    }
  e.load(legacy);
  expect(image(e)).toBe(before);
  e.dispatch({ type: "palette", value: PALETTES.length - 1 });
  e.dispatch({ type: "gesture", name: "again" });
  expect(image(e)).toBe(before);
  const safe = e.snapshot();
  expect(() => e.dispatch({ type: "ink", slot: 0, value: "red" })).toThrow();
  expect(e.snapshot()).toEqual(safe);
});
