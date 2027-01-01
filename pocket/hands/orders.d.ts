// SPDX-License-Identifier: MPL-2.0
// What HANDS' page may send its worklet: a list of these (pocket/tenement/orders.d.ts says how it is held to the C).
import type { Call, Engine } from "./engine.js";
import type { LoopOrder } from "../tenement/orders.js";
export type { Engine };
export type Order = Call | LoopOrder | [f: "empty"] | [f: "save"];
