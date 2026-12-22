// Full RGB inks, shared by browser, terminal and saved compositions.
import { type RGB, GROUND, hex, mix } from "./vendor/saver/core";

// The first five indices stay stable for build 01 compositions.
export const PALETTES = [
  ["bone / vermilion", "#e8ddc4", "#dc4b37", "#5b717d"],
  ["acid / bruised violet", "#cbd97b", "#8271bb", "#374d56"],
  ["indigo / chalk", "#a7bbd5", "#e7d8b8", "#5f6ea0"],
  ["oxidised copper", "#9fbca9", "#e39667", "#6b5659"],
  ["magenta / sulphur", "#c99ab3", "#d2ba70", "#5a7190"],
  ["cyan / hot pink", "#00eaff", "#ff168a", "#553bff"],
  ["ultraviolet / lime", "#b36bff", "#d4ff00", "#00b9aa"],
  ["signal red / ice", "#ff3524", "#80efff", "#3955ff"],
  ["cobalt / tangerine", "#3478ff", "#ff9400", "#db32ce"],
  ["laser green / violet", "#70ff30", "#a647ff", "#00d7b8"],
  ["saffron / electric blue", "#ffdc19", "#405cff", "#ff4c74"],
  ["risograph red / teal", "#ff5b50", "#00d5c1", "#ffe2b1"],
  ["pink / mint / cream", "#ff78c4", "#8effc1", "#fff0c8"],
  ["amber phosphor", "#ffb600", "#ffe873", "#e55812"],
  ["green phosphor", "#a4ff6b", "#1bdf88", "#16a6b0"],
  ["white / silver", "#ffffff", "#b8c2cf", "#647287"],
] as const;

export const COLOUR_CONTROLS = [
  ["hue", "HUE", 0],
  ["saturation", "SATURATION", 0.5],
  ["brightness", "BRIGHTNESS", 0.5],
  ["cycle", "CYCLE RATE", 0],
] as const;
export const COLOUR_DEFAULTS = Object.fromEntries(
  COLOUR_CONTROLS.map(([key, , value]) => [key, value]),
);
export const validInk = (value: unknown): value is string =>
  typeof value === "string" && /^#[0-9a-f]{6}$/i.test(value);
const clamp = (x: number, lo = 0, hi = 1) => Math.max(lo, Math.min(hi, x));
const wrap = (x: number, period: number) => ((x % period) + period) % period;

function tint(rgb: RGB, hue: number, saturation: number): RGB {
  if (hue === 0 && saturation === 0.5) return rgb;
  const [r, g, b] = rgb.map((v) => v / 255);
  const top = Math.max(r, g, b),
    bottom = Math.min(r, g, b),
    delta = top - bottom;
  let h =
    delta === 0
      ? 0
      : top === r
        ? (g - b) / delta
        : top === g
          ? 2 + (b - r) / delta
          : 4 + (r - g) / delta;
  h = wrap(h + hue * 6, 6);
  const s = clamp((top === 0 ? 0 : delta / top) * saturation * 2);
  const chroma = top * s,
    x = chroma * (1 - Math.abs((h % 2) - 1)),
    m = top - chroma;
  const channels =
    h < 1
      ? [chroma, x, 0]
      : h < 2
        ? [x, chroma, 0]
        : h < 3
          ? [0, chroma, x]
          : h < 4
            ? [0, x, chroma]
            : h < 5
              ? [x, 0, chroma]
              : [chroma, 0, x];
  return channels.map((v) => (v + m) * 255) as RGB;
}

export function paletteInks(
  index: number,
  custom?: string[] | null,
): [string, string, string] {
  const p = PALETTES[index];
  return custom
    ? ([...custom] as [string, string, string])
    : [p[1], p[2], p[3]];
}

export function colourInks(
  index: number,
  custom: string[] | null | undefined,
  p: Record<string, number>,
  phase = 0,
): RGB[] {
  const inks = paletteInks(index, custom).map(hex);
  const at = wrap(phase, 3),
    whole = Math.floor(at),
    fraction = at - whole;
  return inks.map((_, i) =>
    tint(
      mix(inks[(i + whole) % 3], inks[(i + whole + 1) % 3], fraction),
      p.hue ?? 0,
      p.saturation ?? 0.5,
    ),
  );
}

// Exposure acts on the drawn mark rather than clipping the palette before it is shaded.
export function expose(rgb: RGB, brightness = 0.5): RGB {
  if (brightness === 0.5) return rgb;
  const gain = 2 ** ((brightness - 0.5) * 4);
  return rgb.map((v, i) =>
    clamp(GROUND[i] + (v - GROUND[i]) * gain, 0, 255),
  ) as RGB;
}
