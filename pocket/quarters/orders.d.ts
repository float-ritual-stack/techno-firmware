// SPDX-License-Identifier: MPL-2.0
// What QUARTERS' page may send its worklet: a list of these (pocket/tenement/orders.d.ts says how it is held to the C).
import type { Call, Engine } from "./engine.js";
export type { Engine };
export type Order = Call | [f: "keep"] | [f: "dials"] | [f: "over", store: Uint8Array | null, keep: boolean];
