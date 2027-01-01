// SPDX-License-Identifier: MPL-2.0
// What ROSIN's page may send its worklet: a list of these (pocket/tenement/orders.d.ts says how it is held to the C).
import type { Call, Engine } from "./engine.js";
export type { Engine };
export type Order = Call | [f: "keep"];
