#!/usr/bin/env bun
export {};
// Agent/player access to the exact same public actions. --socket also reaches a terminal pane.
const args = process.argv.slice(2),
  socket = args[0] === "--socket" ? args.splice(0, 2)[1] : undefined;
const command = args[0] ?? "state",
  url = process.env.OVERPRINT_URL ?? "http://127.0.0.1:8810";
const opts: any = {};
if (socket) opts.unix = socket;
if (command === "action") {
  opts.method = "POST";
  opts.headers = { "Content-Type": "application/json" };
  opts.body = args[1];
}
if (command === "load") {
  opts.method = "POST";
  opts.headers = { "Content-Type": "application/json" };
  opts.body = await Bun.file(args[1]).text();
}
const path =
  command === "load"
    ? "composition"
    : command === "action"
      ? "action"
      : command === "take"
        ? "take"
        : "state";
const response = await fetch(`${socket ? "http://saver" : url}/${path}`, opts);
const body = await response.text();
if (!response.ok) {
  console.error(body);
  process.exit(1);
}
console.log(body);
