import { mkdirSync, writeFileSync } from "node:fs";
import { homedir } from "node:os";
import { join } from "node:path";
import { rasterCells, png } from "./vendor/saver/render";
import { Overprint } from "./engine";
import { render, type View } from "./draw";
import { isAction, type Action, type Snapshot, MACROS, DETAILS } from "./model";
import { keyAction } from "./input";
import { COLOUR_CONTROLS } from "./colour";
import type { PieceInstance } from "./vendor/saver/core";
export class TerminalInstrument {
  engine: Overprint;
  knob = 0;
  detail = "spacing";
  private detailIndex = 0;
  private cols = 120;
  private rows = 60;
  private timer: ReturnType<typeof setInterval> | null = null;
  constructor(
    seed: number,
    private follow?: string,
    private view: View = "mix",
  ) {
    this.engine = new Overprint(seed);
    if (follow) {
      const poll = async () => {
        try {
          const s = (await (await fetch(`${follow}/state`)).json()) as Snapshot;
          this.engine.load(s);
        } catch {}
      };
      void poll();
      this.timer = setInterval(poll, 100);
    }
  }
  dispose() {
    if (this.timer) clearInterval(this.timer);
  }
  action(action: Action) {
    if (!isAction(action)) throw new Error("Invalid action");
    if (this.follow)
      void fetch(`${this.follow}/action`, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(action),
      }).catch(() => {});
    else this.engine.dispatch(action);
  }
  key(key: string) {
    if (key === "p") {
      const dir = join(homedir(), ".cache/overprint/captures");
      mkdirSync(dir, { recursive: true });
      const name = join(dir, `overprint-${Date.now()}`);
      writeFileSync(name + ".json", JSON.stringify(this.engine.snapshot()));
      writeFileSync(
        name + ".png",
        png(
          rasterCells(
            render(this.engine.state.scene, this.cols, this.rows, this.view),
            this.cols,
            0,
            0,
            this.cols,
            this.rows,
            10,
            20,
            1,
          ),
        ),
      );
      return;
    }
    if (key === ";") {
      this.detailIndex = (this.detailIndex + 1) % (8 + COLOUR_CONTROLS.length);
      this.knob = 4;
      return;
    }
    if (key === "[" || key === "]") {
      this.knob = (this.knob + (key === "[" ? 3 : 1)) % 4;
      return;
    }
    this.detail = [
      ...DETAILS[
        this.engine.state.scene.decks[this.engine.state.scene.selected]
          .instrument
      ],
      ...COLOUR_CONTROLS,
    ][this.detailIndex][0];
    const action = keyAction(key, {
      scene: this.engine.state.scene,
      knob: this.knob,
      detail: this.detail,
    });
    if (action) this.action(action);
  }
  piece(cols: number, rows: number): PieceInstance {
    this.cols = cols;
    this.rows = rows;
    return {
      tick: (dt) => {
        if (!this.follow)
          this.engine.advanceTo(this.engine.state.time + dt * 1000);
      },
      cells: () => render(this.engine.state.scene, cols, rows, this.view),
      react: (p) =>
        this.action({
          type: "event",
          kind: p.kind,
          value: p.kind === "agents" ? p.running : 1,
        }),
      label: () =>
        `OVERPRINT / ${this.engine.state.scene.decks[this.engine.state.scene.selected].instrument} / ${MACROS[this.knob] ?? this.detail}${this.engine.state.scene.hold ? " / HOLD" : ""}`,
    };
  }
}
