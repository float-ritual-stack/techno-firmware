#!/usr/bin/env bun
// OVERPRINT's independent terminal host. Terminal lifecycle adapted from saver;
// source attribution is recorded in vendor/saver/NOTICE.md.
import { mkdirSync, chmodSync, existsSync, unlinkSync } from "node:fs";
import { homedir } from "node:os";
import { join } from "node:path";
import {
  Screen,
  PixelLayer,
  kittyHint,
  KITTY_QUERY,
} from "./vendor/saver/render";
import { TerminalInstrument } from "./terminal";
import { BUILD, isAction } from "./model";
import type { View } from "./draw";

const args = process.argv.slice(2);
const flag = (key: string) => args.includes(key);
const option = (key: string) => {
  const i = args.indexOf(key);
  return i < 0 ? undefined : args[i + 1];
};
if (flag("--help")) {
  console.log(`${BUILD}
bun overprint/cli.ts [--text | --pixels] [--follow http://127.0.0.1:8810]
  --view mix|a|b|crop|residue  --seed 4242  --density 1..4
  --kitty forces Kitty graphics; --no-listen disables the Unix event socket.
Ctrl C exits. [ / ] select a macro; ; selects a detail; arrows turn it.`);
  process.exit(0);
}
const view = (option("--view") ?? "mix") as View;
const seed = Number(option("--seed") ?? 4242);
const density = Number(option("--density") ?? 2);
if (
  !["mix", "a", "b", "crop", "residue"].includes(view) ||
  !Number.isInteger(seed) ||
  seed < 0 ||
  seed > 0xffffffff ||
  !Number.isInteger(density) ||
  density < 1 ||
  density > 4
)
  throw new Error("Invalid view, seed or density; see --help");
const output = process.stdout,
  input = process.stdin;
if (!output.isTTY || !input.isTTY) {
  console.error(
    "OVERPRINT needs a terminal. Use server.ts for the browser or render-take.ts for offline images.",
  );
  process.exit(1);
}
const instrument = new TerminalInstrument(seed, option("--follow"), view);
const size = () => [output.columns || 80, output.rows || 24] as const;
let [cols, rows] = size();
let kitty = false,
  running = true,
  pending = "";
const screen = new Screen();
let pixels: PixelLayer | null = null;
const grid = () =>
  flag("--pixels") && kitty
    ? ([cols * density, rows * density] as const)
    : ([cols, rows] as const);
let piece = instrument.piece(...grid());
const write = (value: string) => {
  if (value) output.write(value);
};
// Preserve the existing optional Claude/saver broadcaster protocol, without a checkout dependency.
const socketDir = join(homedir(), ".cache/saver");
const socket = join(socketDir, `${process.pid}.sock`);
let server: ReturnType<typeof Bun.serve> | null = null;
function listen() {
  if (flag("--no-listen")) return;
  mkdirSync(socketDir, { recursive: true });
  chmodSync(socketDir, 0o700);
  server = Bun.serve({
    unix: socket,
    async fetch(req) {
      const path = new URL(req.url).pathname;
      if (path === "/state") return Response.json(instrument.engine.snapshot());
      if (path === "/hello")
        return Response.json({
          piece: "overprint",
          build: BUILD,
          cols,
          rows,
          pixels: !!pixels,
        });
      try {
        const body = await req.json();
        if (path === "/action" && isAction(body)) instrument.action(body);
        else if (
          path === "/pulse" &&
          ["tool", "message", "agents"].includes(body.kind)
        )
          instrument.action({
            type: "event",
            kind: body.kind,
            value: Math.max(0, Math.min(127, body.running ?? 1)),
          });
        else return new Response("Invalid action or route", { status: 400 });
        return new Response("ok");
      } catch {
        return new Response("Invalid JSON action", { status: 400 });
      }
    },
  });
}
function restore() {
  if (!running) return;
  running = false;
  instrument.dispose();
  server?.stop(true);
  if (server && existsSync(socket)) unlinkSync(socket);
  write((pixels?.dispose() ?? "") + "\x1b[0m\x1b[2J\x1b[?25h\x1b[?1049l");
  input.setRawMode(false);
  input.pause();
}
process.on("exit", restore);
for (const signal of ["SIGINT", "SIGTERM", "SIGHUP"] as const)
  process.on(signal, () => {
    restore();
    process.exit(0);
  });
input.setRawMode(true);
input.resume();
write("\x1b[?1049h\x1b[?25l\x1b[0m\x1b[2J");
const reply = /\x1b_G[^\x1b]*\x1b\\|\x1b\[\?[\d;]*c|\x1b\[[\d;]*t/g;
let probing: ((reply: string) => void) | null = null;
input.on("data", (buffer: Buffer) => {
  pending += buffer.toString("latin1");
  if (pending.includes("\x03")) {
    restore();
    process.exit(0);
  }
  if (probing) {
    probing(pending);
    return;
  }
  const keys = pending.replace(reply, "");
  pending = "";
  const special: Record<string, string> = {
    "\x1b[A": "ArrowUp",
    "\x1b[B": "ArrowDown",
    "\x1b[C": "ArrowRight",
    "\x1b[D": "ArrowLeft",
    "\t": "Tab",
    "\x7f": "Backspace",
  };
  for (const token of keys.match(/\x1b\[[ABCD]|[\s\S]/g) ?? [])
    instrument.key(special[token] ?? token);
});
output.on("resize", () => {
  [cols, rows] = size();
  screen.prev = [];
  write((pixels?.reset() ?? "") + "\x1b[0m\x1b[2J");
  piece = instrument.piece(...grid());
});
async function detectKitty(): Promise<boolean> {
  if (flag("--text")) return false;
  if (flag("--kitty")) return true;
  const hint = kittyHint();
  if (hint !== null) return hint;
  return new Promise((resolve) => {
    const done = (value: boolean) => {
      clearTimeout(timer);
      probing = null;
      pending = "";
      resolve(value);
    };
    const timer = setTimeout(() => done(false), 400);
    probing = (s) => {
      if (/\x1b_Gi=31;OK\x1b\\/.test(s)) done(true);
      else if (/\x1b\[\?[\d;]*c/.test(s)) done(false);
    };
    write(KITTY_QUERY);
  });
}
async function cellSize(): Promise<[number, number]> {
  return new Promise((resolve) => {
    const done = (value: [number, number]) => {
      clearTimeout(timer);
      probing = null;
      pending = "";
      resolve(value);
    };
    const timer = setTimeout(() => done([10, 20]), 400);
    probing = (s) => {
      const m = /\x1b\[6;(\d+);(\d+)t/.exec(s);
      if (m) done([Number(m[2]), Number(m[1])]);
    };
    write("\x1b[16t");
  });
}
kitty = await detectKitty();
if (flag("--pixels") && !kitty) {
  restore();
  console.error("This terminal does not report Kitty graphics; use --text.");
  process.exit(1);
}
if (flag("--pixels")) {
  const [width, height] = await cellSize();
  pixels = new PixelLayer(width, height, density);
}
piece = instrument.piece(...grid());
let last = performance.now(),
  pixelClock = 0;
const loop = () => {
  if (!running) return;
  const now = performance.now(),
    dt = Math.min((now - last) / 1000, 0.1);
  last = now;
  piece.tick(dt);
  const cells = piece.cells();
  let frame = "\x1b[?2026h";
  pixelClock += dt;
  if (pixels) {
    if (pixelClock >= 1 / 15 && output.writableLength < 2_000_000) {
      pixelClock = 0;
      frame += "\x1b7" + pixels.frame(cells, cols, rows) + "\x1b8";
    }
  } else frame += screen.paint(cells, cols, rows);
  write(frame + "\x1b[?2026l");
  setTimeout(loop, Math.max(0, 1000 / 30 - (performance.now() - now)));
};
listen();
loop();
