// SPDX-License-Identifier: MPL-2.0
// What TENEMENT's page may send its worklet: a list of these. The first word says which, and make lint holds the rest to it.
// Call is every function web.c and loops.h export, read from the C (tools/lint/engine_types.mjs).
import type { Call, Engine } from "./engine.js";
export type { Engine };
export type Sets = Record<string, Uint8Array>;             // a scene's number: its loops, as bytes
export type Guest = { sets: Sets; scene: number; still: number | boolean; mode: number; p: number[]; trim?: number[] };
export type LoopOrder = Extract<Call, [f: `pg_${string}`, ...number[]]>   // the looper's own (loops.js), for this page and HANDS'
  | [f: "mark"]                                            // before a gesture: a step UNDO can take back
  | [f: "undo"]
  | [f: "note", ...says: (string | number)[]];             // for the session only: where on the page they are
export type Order = Call | LoopOrder
  | [f: "keep"]
  | [f: "sets", sets: Sets, wait: boolean]                 // the loops of every scene at once
  | [f: "over", store: Uint8Array | null, keep: boolean, stop: number, fresh: boolean, wait: boolean, sets?: Sets, guest?: Guest, trim?: number[]];
