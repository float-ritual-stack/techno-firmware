import { Overprint } from "./engine";
import { render } from "./draw";
import { INSTRUMENTS, MACROS, DETAILS } from "./model";
const results = [];
for (const name of INSTRUMENTS)
  for (const key of [
    ...MACROS,
    ...DETAILS[name].map((x) => x[0]),
    "motif",
    "rotation",
    "echoes",
    "hatch",
  ]) {
    const frames: string[][] = [];
    for (const value of [0, 0.45, 0.5, 0.55, 1]) {
      const e = new Overprint(42);
      e.dispatch({ type: "instrument", name });
      e.dispatch({ type: "mix", value: 0 });
      for (const point of [0, 1, 5, 6, 10, 9, 13])
        e.dispatch({ type: "point", point });
      e.dispatch({ type: "param", key, value });
      if (key === "drift") e.advanceTo(16000);
      frames.push(
        render(e.state.scene, 160, 80).map((c) =>
          JSON.stringify([c.ch, c.fg.map(Math.round), c.bg?.map(Math.round)]),
        ),
      );
    }
    const changes = frames
      .slice(1)
      .map((f, i) => f.reduce((n, c, k) => n + +(c !== frames[i][k]), 0));
    results.push({ name, key, changedCells: changes, of: 12800 });
  }
await Bun.write(
  "overprint/artifacts/control-response.json",
  JSON.stringify(results, null, 2),
);
console.log(
  JSON.stringify(
    {
      parameters: results.length,
      deadMiddle: results.filter(
        (x) => x.changedCells[1] === 0 && x.changedCells[2] === 0,
      ),
      deadEnds: results.filter((x) => x.changedCells.every((n) => n === 0)),
    },
    null,
    2,
  ),
);
