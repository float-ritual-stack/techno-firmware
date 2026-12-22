#!/usr/bin/env bun
import { join } from "node:path";
import { mkdirSync, chmodSync, unlinkSync, existsSync } from "node:fs";
import { homedir } from "node:os";
import { Overprint } from "./engine";
import { isAction, BUILD } from "./model";
import { render, type View } from "./draw";
const root = import.meta.dir,
  port = Number(process.env.OVERPRINT_PORT ?? 8810);
const build = await Bun.build({
  entrypoints: [join(root, "web/client.ts"), join(root, "web/renderer.ts")],
  outdir: join(root, "dist"),
  target: "browser",
  minify: false,
});
if (!build.success) {
  console.error(build.logs);
  process.exit(1);
}
const engine = new Overprint(Number(process.env.OVERPRINT_SEED ?? 4242));
let origin = performance.now();
const sockets = new Set<any>();
const advance = () => engine.advanceTo(performance.now() - origin);
function push() {
  const data = JSON.stringify(engine.snapshot());
  for (const ws of sockets) ws.send(data);
}
const portAllowed = (req: Request) => {
  const o = req.headers.get("origin");
  return !o || o === new URL(req.url).origin;
};
async function handler(req: Request): Promise<Response> {
  const url = new URL(req.url),
    path = url.pathname;
  if (
    req.method !== "GET" &&
    (!portAllowed(req) ||
      !req.headers.get("content-type")?.startsWith("application/json"))
  )
    return new Response("Same-origin JSON required", { status: 403 });
  if (Number(req.headers.get("content-length") ?? 0) > 5000000)
    return new Response("Too large", { status: 413 });
  advance();
  try {
    if (path === "/state") return Response.json(engine.snapshot());
    if (path === "/take") return Response.json(engine.take());
    if (path === "/hello")
      return Response.json({
        piece: "overprint",
        build: BUILD,
        seed: engine.state.seed,
      });
    if (path === "/render") {
      const cols = Math.floor(Number(url.searchParams.get("cols") ?? 128)),
        rows = Math.floor(Number(url.searchParams.get("rows") ?? 64));
      if (
        !Number.isFinite(cols) ||
        !Number.isFinite(rows) ||
        cols < 1 ||
        rows < 1 ||
        cols * rows > 30000
      )
        throw new Error("Invalid dimensions");
      const view = (url.searchParams.get("view") ?? "mix") as View;
      if (!["mix", "a", "b", "crop", "residue"].includes(view))
        throw new Error("Invalid view");
      return Response.json({
        cols,
        rows,
        cells: render(engine.state.scene, cols, rows, view),
      });
    }
    if (path === "/action" && req.method === "POST") {
      const a = await req.json();
      if (!isAction(a)) throw new Error("Invalid action");
      engine.dispatch(a);
      push();
      return Response.json({ ok: true, time: engine.state.time });
    }
    if (path === "/composition" && req.method === "POST") {
      engine.load(await req.json());
      origin = performance.now() - engine.state.time;
      push();
      return Response.json({ ok: true });
    }
    if (path === "/replay" && req.method === "POST") {
      const take = await req.json();
      engine.replay(take);
      origin = performance.now() - engine.state.time;
      push();
      return Response.json({ ok: true });
    }
    if (path === "/pulse" && req.method === "POST") {
      const p = await req.json();
      if (!["tool", "message", "agents"].includes(p.kind))
        throw new Error("Invalid pulse");
      engine.dispatch({
        type: "event",
        kind: p.kind,
        value: Math.max(0, Math.min(127, p.running ?? 1)),
      });
      push();
      return new Response("ok");
    }
    const files: Record<string, string> = {
      "/": "web/index.html",
      "/client.js": "dist/client.js",
      "/renderer.js": "dist/renderer.js",
      "/style.css": "web/style.css",
    };
    if (files[path])
      return new Response(Bun.file(join(root, files[path])), {
        headers: { "Cache-Control": "no-store" },
      });
    return new Response("Not found", { status: 404 });
  } catch (e) {
    return Response.json({ error: String(e) }, { status: 400 });
  }
}
const server = Bun.serve({
  hostname: "127.0.0.1",
  port,
  fetch(req, server) {
    if (new URL(req.url).pathname === "/live") {
      if (!portAllowed(req))
        return new Response("Origin refused", { status: 403 });
      if (server.upgrade(req)) return;
      return new Response("WebSocket expected", { status: 400 });
    }
    return handler(req);
  },
  websocket: {
    open(ws) {
      sockets.add(ws);
      ws.send(JSON.stringify(engine.snapshot()));
    },
    message(ws, message) {
      try {
        const a = JSON.parse(String(message));
        if (!isAction(a)) throw new Error("Invalid action");
        advance();
        engine.dispatch(a);
        push();
      } catch (e) {
        ws.send(JSON.stringify({ error: String(e) }));
      }
    },
    close(ws) {
      sockets.delete(ws);
    },
  },
});
const dir = join(homedir(), ".cache/saver");
mkdirSync(dir, { recursive: true });
chmodSync(dir, 0o700);
const socket = join(dir, `overprint-${process.pid}.sock`);
const unix = Bun.serve({ unix: socket, fetch: handler });
const timer = setInterval(() => {
  advance();
  if (sockets.size) push();
}, 50);
const close = () => {
  clearInterval(timer);
  server.stop();
  unix.stop();
  if (existsSync(socket)) unlinkSync(socket);
  process.exit(0);
};
for (const signal of ["SIGINT", "SIGTERM"]) process.on(signal, close);
console.log(`${BUILD} · http://127.0.0.1:${port}/ · ${socket}`);
