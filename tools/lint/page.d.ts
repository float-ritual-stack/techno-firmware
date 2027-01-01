// SPDX-License-Identifier: MPL-2.0
// What the browser has on a phone page or in its worklet and TypeScript's own list leaves out.
declare class AudioWorkletProcessor { readonly port: MessagePort; constructor(options?: unknown); }
declare function registerProcessor(name: string, processor: new (options: any) => AudioWorkletProcessor): void;
declare const sampleRate: number;
interface Navigator { audioSession?: { type: string }; }
interface Window { webkitAudioContext?: typeof AudioContext; }
