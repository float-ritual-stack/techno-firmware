import { type Cell, type RGB, GROUND, mix } from "./vendor/saver/core";
import { canopyDistance, loomWave, stitchOn } from "./vendor/saver/rules";
import { type Deck, type Scene, type Snapshot, clamp } from "./model";
import { parameters } from "./engine";
import { colourInks, expose } from "./colour";
export { PALETTES } from "./colour";
const BOX = [
  "·",
  "╴",
  "╶",
  "─",
  "╵",
  "┘",
  "└",
  "┴",
  "╷",
  "┐",
  "┌",
  "┬",
  "│",
  "┤",
  "├",
  "┼",
];
const mod = (n: number, d: number) => ((n % d) + d) % d;
const inked = (c: Cell) => c.ch !== " " && c.ch !== "·";
const blank = (): Cell => ({ ch: " ", fg: GROUND, bg: GROUND });
export type Surface = "type" | "ink";
// Optical mixing makes an overlap a third ink rather than an average that darkens both.
function over(a: RGB, b: RGB, amount = 1): RGB {
  return a.map(
    (v, i) => 255 - (255 - v) * (1 - ((b[i] - GROUND[i]) * amount) / 255),
  ) as RGB;
}
function ink(ch: string, col: RGB, k = 1, bg = 0): Cell {
  const fg = mix(GROUND, col, clamp(k));
  return { ch, fg, bg: mix(GROUND, col, bg), halo: [0, 0, 0] };
}
function coordinate(
  x: number,
  y: number,
  cols: number,
  rows: number,
  fold: number,
  rotation: number,
  aspect = 2,
): [number, number] {
  // Square geometry at two columns per row; friezes repeat along a pane's long axis.
  const width = cols / aspect,
    short = Math.min(width, rows),
    length = Math.max(width, rows),
    repeat = Math.max(1, Math.floor(length / (short * 1.6)));
  let u = (x + 0.5) / aspect - width / 2,
    v = y + 0.5 - rows / 2;
  if (width > rows && repeat > 1)
    u = mod(u + width / (2 * repeat), width / repeat) - width / (2 * repeat);
  if (rows > width && repeat > 1)
    v = mod(v + rows / (2 * repeat), rows / repeat) - rows / (2 * repeat);
  u = (u / short) * 2;
  v = (v / short) * 2;
  const angle = rotation * Math.PI * 2,
    ca = Math.cos(angle),
    sa = Math.sin(angle);
  const xx = u * ca - v * sa,
    yy = u * sa + v * ca;
  u = xx;
  v = yy;
  // Fold has smooth travel between axes; a small central turn immediately changes the geometry.
  // The hinge travels as it folds; folding an already mirrored quadrant still changes its register.
  u += fold * 0.13;
  v -= fold * 0.19;
  const f = fold * 4,
    n = Math.floor(f),
    frac = f - n;
  for (let i = 0; i < n; i++) {
    if (i % 2 === 0) u = Math.abs(u);
    else v = Math.abs(v);
    const q = u;
    u = (u + v) * 0.70710678;
    v = (v - q) * 0.70710678;
  }
  if (frac > 0) {
    if (n % 2 === 0) u = u * (1 - frac) + Math.abs(u) * frac;
    else v = v * (1 - frac) + Math.abs(v) * frac;
  }
  return [u, v];
}
function phraseField(
  d: Deck,
  p: Record<string, number>,
  u: number,
  v: number,
  pixel: number,
  points: number[][],
  squared = false,
): { on: boolean; inside: boolean; edge: number; ch: string } {
  if (d.phrase.length < 2)
    return { on: false, inside: false, edge: Infinity, ch: "·" };
  const tiles = 1 + Math.floor(p.fold * 3),
    scale = 0.7 / tiles;
  if (tiles > 1) {
    u = mod(u + scale, scale * 2) - scale;
    v = mod(v + scale, scale * 2) - scale;
  }
  let edge = Infinity,
    inside = false,
    ch = "─";
  const echoes = 1 + Math.floor(p.echoes * 4);
  for (let e = 0; e < echoes; e++) {
    const offset = e * 0.035 * (0.2 + p.slip),
      uu = u - offset,
      vv = v + offset;
    for (let i = 1; i < points.length; i++) {
      const a = points[i - 1],
        b = points[i],
        dx = b[0] - a[0],
        dy = b[1] - a[1],
        t = clamp(
          ((uu - a[0]) * dx + (vv - a[1]) * dy) / (dx * dx + dy * dy || 1),
        );
      const ex = uu - a[0] - dx * t,
        ey = vv - a[1] - dy * t,
        dist = squared ? ex * ex + ey * ey : Math.hypot(ex, ey);
      if (dist < edge) {
        edge = dist;
        ch =
          Math.abs(dx) < Math.abs(dy) * 0.4
            ? "│"
            : Math.abs(dy) < Math.abs(dx) * 0.4
              ? "─"
              : dx * dy > 0
                ? "╲"
                : "╱";
      }
    }
  }
  for (let i = 0, j = points.length - 1; i < points.length; j = i++) {
    const a = points[i],
      b = points[j];
    if (
      a[1] > v !== b[1] > v &&
      u < ((b[0] - a[0]) * (v - a[1])) / (b[1] - a[1]) + a[0]
    )
      inside = !inside;
  }
  const threshold = pixel * (0.65 + p.motif * 0.6);
  return {
    on: edge < (squared ? threshold * threshold : threshold),
    inside,
    edge,
    ch,
  };
}
export function renderDeck(
  d: Deck,
  cols: number,
  rows: number,
  strip = false,
  surface: Surface = "type",
): Cell[] {
  const painted = surface === "ink";
  const p = parameters(d),
    [primary, accent, dim] = colourInks(d.palette, d.inks, p, d.colourPhase);
  const scale = 0.7 / (1 + Math.floor(p.fold * 3)),
    points = d.phrase.map((point) => [
      (((point % 4) / 3) * 2 - 1) * scale,
      ((Math.floor(point / 4) / 3) * 2 - 1) * scale,
    ]);
  const phraseMarks = new Uint8Array(cols * rows);
  const cells: Cell[] = new Array(cols * rows),
    short = Math.min(cols / (painted ? 1 : 2), rows),
    pixel = painted ? Math.max(0.007, 2 / short) : 2 / short;
  const density = clamp(p.ink * (1 - d.breath * 0.8)),
    radius = 0.24 + density * 0.88;
  const bits = (a: number[], i: number) => a[mod(i, 64)];
  const centre = Math.round(2 / (0.11 + (p.spacing ?? 0.5) * 0.24));
  const mirrored = (i: number) =>
    Math.round(i + (Math.abs(i - centre) + centre - i) * (p.mirror ?? 0));
  for (let y = 0; y < rows; y++)
    for (let x = 0; x < cols; x++) {
      const i = y * cols + x;
      let [u, v] = coordinate(
        x,
        y,
        cols,
        rows,
        p.fold,
        p.rotation,
        painted ? 1 : 2,
      );
      if (d.instrument === "hitomezashi")
        u += (p.mirror - 0.5) * 0.16 * Math.abs(v);
      // Registration error acts on one side of the sheet, leaving a recognisable anchor.
      if (v > 0) u += (p.slip - 0.18) * 0.5 + d.tear * Math.sin(v * 18) * 0.14;
      let c = blank();
      const radial = Math.max(Math.abs(u), Math.abs(v));
      const available =
        radial <
        radius *
          (d.instrument === "hitomezashi" ? 0.7 + (p.radius ?? 0.8) * 0.6 : 1);
      if (available) {
        if (d.instrument === "hitomezashi") {
          const spacing = 0.11 + (p.spacing ?? 0.5) * 0.24,
            xx = (u + 2) / spacing,
            yy = (v + 2) / spacing;
          const gx = Math.floor(xx),
            gy = Math.floor(yy),
            fx = xx - gx,
            fy = yy - gy;
          const bias = Math.floor((p.bias - 0.5) * 16);
          const h = stitchOn(gx, bits(d.bitsY, mirrored(gy) + bias));
          const vv = stitchOn(gy, bits(d.bitsX, mirrored(gx) + bias));
          const th = Math.min(0.29, (pixel / spacing) * 0.7),
            horizontal = fy < th && h,
            vertical = fx < th && vv;
          const orient = p.orientation ?? 0.5;
          if (horizontal)
            c = ink(
              "─",
              primary,
              (painted ? 1 : 0.55 + density * 0.45) *
                (1 - orient * (painted ? 0.4 : 0.75)),
            );
          if (vertical)
            c = ink(
              "│",
              primary,
              (painted ? 1 : 0.55 + density * 0.45) *
                (painted ? 0.6 + orient * 0.4 : 0.25 + orient * 0.75),
            );
          if (fx < th && fy < th) {
            const mask =
              (stitchOn(gx - 1, bits(d.bitsY, mirrored(gy) + bias)) ? 1 : 0) |
              (h ? 2 : 0) |
              (stitchOn(gy - 1, bits(d.bitsX, mirrored(gx) + bias)) ? 4 : 0) |
              (vv ? 8 : 0);
            c = ink(BOX[mask], primary);
          }
          if (!inked(c) && !strip && p.cloth > 0.01) {
            let parity = 0;
            for (let k = 0; k < mod(gx, 16); k++)
              parity ^= +stitchOn(gy, bits(d.bitsX, mirrored(k) + bias));
            if (painted) {
              // Two woven pigments, with a quiet seam at each stitch boundary.
              const edge = Math.min(fx, fy, 1 - fx, 1 - fy);
              c = ink(" ", primary, 0, 0);
              c.bg = mix(
                GROUND,
                parity ? accent : dim,
                Math.sqrt(p.cloth) *
                  (parity ? 0.9 : 0.5) *
                  Math.min(1, edge * 22),
              );
            } else if (parity)
              c = ink(
                mod(x + y, 4) === 0 ? "╱" : " ",
                dim,
                p.cloth * 0.7,
                p.cloth * 0.2,
              );
          }
          // A dragged needle makes a local, travelling disturbance rather than reseeding the cloth.
          const needle = (p.needle - 0.5) * 1.6,
            reach = 0.015 + p.reach * 0.18;
          if (Math.abs(v - needle) < reach && inked(c))
            c = ink(c.ch, accent, 0.8);
        } else if (d.instrument === "canopy") {
          const angle = (p.direction - 0.5) * Math.PI,
            rx = u * Math.cos(angle) - v * Math.sin(angle),
            ry = u * Math.sin(angle) + v * Math.cos(angle);
          const px = (p.x - 0.5) * 1.8,
            py = (p.y - 0.5) * 1.8;
          const field = (dx: number, dy: number) => {
            const square =
              canopyDistance(dx * 15, dy * 15, painted ? 0.025 : 0.15) / 15;
            return square * (1 - p.curve) + Math.hypot(dx, dy) * p.curve;
          };
          const freq = 3 + p.frequency * 18,
            phase = d.phase + p.slip * 1.7;
          const a = mod(field(rx - px, ry - py) * freq + phase, 1),
            dist = 0.02 + p.distance * 0.8;
          const b = mod(
            field(rx + px + dist, ry + py - dist) * freq * (1 + p.slip * 0.08) -
              phase * p.second,
            1,
          );
          const width = painted ? 0.06 + p.width * 0.8 : 0.035 + p.width * 0.42,
            aa = a < width,
            bb = b < width;
          const second = p.second;
          if (aa && (!bb || second < 0.05))
            c = ink(
              Math.abs(rx - px) > Math.abs(ry - py) ? "│" : "─",
              primary,
              0.65 + 0.35 * density,
            );
          if (second > 0.01 && bb)
            c = ink(
              aa
                ? "┼"
                : Math.abs(rx + px + dist) > Math.abs(ry + py - dist)
                  ? "│"
                  : "─",
              accent,
              second,
            );
          if (painted) {
            // A sharp leading edge and a saturated body; no screen-space blur.
            const band = (t: number) =>
              strip
                ? t < Math.min(width, freq * pixel)
                  ? 1
                  : 0
                : 0.42 + 0.58 * (1 - t / width) ** 2;
            const av = aa ? band(a) * (0.65 + 0.35 * density) : 0,
              bv = bb ? band(b) * second : 0;
            c =
              av || bv
                ? ink(
                    "█",
                    over(mix(GROUND, primary, av), mix(GROUND, accent, bv)),
                  )
                : blank();
          } else if (!strip && aa && a > width * 0.55)
            c.bg = mix(GROUND, primary, 0.12);
        } else {
          const angle = (p.direction - 0.5) * Math.PI,
            rx = u * Math.cos(angle) - v * Math.sin(angle),
            ry = u * Math.sin(angle) + v * Math.cos(angle);
          const count = 4 + p.density * 28,
            position = (rx + 1) * count * 0.5,
            bar = Math.floor(position),
            f = position - bar;
          const wave =
            loomWave(d.phase + p.phase * 6, bar * (0.5 + p.tension), 0) *
              (1 - p.counter * 0.5) +
            loomWave(-d.phase * 0.713 + 2, bar, 1) * p.counter * 0.5;
          const wy = wave * 0.5,
            win = 0.06 + p.window * 0.7,
            inside = Math.abs(ry - wy) < win;
          const edge = f < Math.min(0.4, pixel * count * 0.25),
            rule = Math.abs(Math.abs(ry - wy) - win) < pixel;
          if (edge) c = ink("│", primary, 0.8);
          else if (rule) c = ink("─", accent, 0.9);
          else if (inside && Math.abs(f - 0.5) < pixel * count * 0.15)
            c = ink(Math.abs(ry - wy) < win * 0.55 ? "│" : "╎", accent, 0.75);
          else if (!inside && !strip)
            c = ink(" ", primary, 0.2, 0.08 + density * 0.12);
          const weft = mod((ry + 1) * count * 0.5 + p.phase * 3 + d.phase2, 1);
          if (weft < p.weft * 0.28)
            c = ink(edge ? "┼" : "─", dim, 0.3 + p.weft * 0.6);
          if (painted) {
            // The window cuts through a coloured ribbon; opposing waves comb its edge.
            const thread = bar % 2 === 0 ? primary : mix(primary, dim, 0.55);
            if (!strip && !inside)
              c = ink(
                " ",
                thread,
                0,
                (0.18 + density * 0.38) * (0.55 + 0.45 * Math.sin(f * Math.PI)),
              );
            else c = blank();
            if (edge) c = ink("█", thread, inside ? 0.35 : 0.9);
            if (rule) c = ink("█", accent, 1);
            if (inside && Math.abs(f - 0.5) < pixel * count * 0.15)
              c = ink("█", accent, 0.45);
            if (weft < p.weft * 0.28)
              c = ink(
                "█",
                edge || rule ? over(c.fg, dim) : dim,
                0.35 + p.weft * 0.6,
              );
          }
          if (Math.hypot(rx - p.slip * 0.6, ry) < p.hole * 0.9) c = blank();
        }
      }
      if (d.phrase.length >= 2) {
        const f = phraseField(d, p, u, v, pixel, points, painted);
        if (d.phraseMode === "only") c = blank();
        if (d.phraseMode === "mask" && !f.inside && !f.on) c = blank();
        if (f.on) {
          c = ink(
            f.ch,
            mix(primary, accent, 0.2),
            p.motif * (0.45 + p.ink * 0.55),
          );
          if (!painted) phraseMarks[i] = 1;
        } else if (
          f.inside &&
          p.hatch > 0.02 &&
          (painted
            ? mod((u + v) * 24, 1) < 0.1 + p.hatch * 0.2
            : mod(x + y, Math.max(2, Math.round(10 - p.hatch * 8))) === 0)
        )
          c = ink("╱", accent, p.hatch * 0.65);
        else if (painted && f.inside && !strip && p.hatch > 0.02)
          c.bg = mix(c.bg ?? GROUND, accent, p.hatch * 0.2);
      }
      cells[i] = {
        ...c,
        fg: expose(c.fg, p.brightness),
        bg: c.bg ? expose(c.bg, p.brightness) : null,
      };
    }
  // Join sampled phrase strokes on the actual character grid, including after a reflection.
  if (!painted)
    for (let y = 0; y < rows; y++)
      for (let x = 0; x < cols; x++) {
        const i = y * cols + x;
        if (!phraseMarks[i]) continue;
        const m =
          (x > 0 && phraseMarks[i - 1] ? 1 : 0) |
          (x + 1 < cols && phraseMarks[i + 1] ? 2 : 0) |
          (y > 0 && phraseMarks[i - cols] ? 4 : 0) |
          (y + 1 < rows && phraseMarks[i + cols] ? 8 : 0);
        if (m) cells[i] = { ...cells[i], ch: BOX[m] };
      }
  return cells;
}
function faded(c: Cell, v: number): Cell {
  return {
    ch: c.ch,
    fg: mix(GROUND, c.fg, v),
    bg: c.bg ? mix(GROUND, c.bg, v) : GROUND,
  };
}
export type View = "mix" | "a" | "b" | "residue" | "crop";
export function render(
  scene: Scene,
  cols: number,
  rows: number,
  view: View = "mix",
  surface: Surface = "type",
): Cell[] {
  cols = Math.max(1, Math.floor(cols));
  rows = Math.max(1, Math.floor(rows));
  if (cols * rows > 300000) throw new Error("Surface is too large");
  const single =
    view === "mix" &&
    !scene.isolate &&
    !scene.ghost &&
    (scene.mix === 0 || scene.mix === 1);
  if (view === "a" || view === "b" || single)
    return renderDeck(
      scene.decks[single ? (scene.mix === 0 ? 0 : 1) : view === "a" ? 0 : 1],
      cols,
      rows,
      scene.strip,
      surface,
    );
  const a = renderDeck(scene.decks[0], cols, rows, scene.strip, surface),
    b = renderDeck(scene.decks[1], cols, rows, scene.strip, surface);
  const painted = surface === "ink";
  const out: Cell[] = new Array(cols * rows),
    m = scene.mix;
  for (let y = 0; y < rows; y++)
    for (let x = 0; x < cols; x++) {
      const i = y * cols + x,
        aa = a[i],
        bb = b[i],
        ia = inked(aa),
        ib = inked(bb);
      let c: Cell;
      if (scene.isolate)
        c =
          ia && ib
            ? ink("┼", painted ? over(aa.fg, bb.fg) : mix(aa.fg, bb.fg, 0.5))
            : blank();
      else if (m <= 0) c = aa;
      else if (m >= 1) c = bb;
      else
        switch (scene.mode) {
          case "intersection":
            c =
              ia && ib
                ? ink("┼", painted ? over(aa.fg, bb.fg) : mix(aa.fg, bb.fg, m))
                : faded(m < 0.5 ? aa : bb, Math.abs(m - 0.5) * 2);
            break;
          case "difference":
            c =
              ia !== ib
                ? faded(ia ? aa : bb, ia ? 1 - m * 0.5 : 0.5 + m * 0.5)
                : blank();
            break;
          case "weave":
            c =
              mod(
                (x + (painted ? 1 : 2) * y) *
                  (painted ? 96 / Math.min(cols, rows) : 1),
                12,
              ) <
              m * 12
                ? bb
                : aa;
            break;
          case "aperture": {
            const d = Math.hypot(
              (x / cols - 0.5) * 1.6,
              (y / rows - 0.5) * 1.6,
            );
            c = d < m * 0.85 ? bb : aa;
            break;
          }
          case "displace": {
            const offset = Math.round(
                (ib ? 1 : -1) * m * (painted ? cols / 16 : 8),
              ),
              j = y * cols + clamp(x + offset, 0, cols - 1);
            c = a[j];
            if (ia && ib) c = ink(c.ch, bb.fg);
            break;
          }
          default:
            c =
              ia && ib
                ? ink(
                    "┼",
                    painted
                      ? over(mix(GROUND, aa.fg, 1 - m * 0.6), bb.fg, m)
                      : mix(aa.fg, bb.fg, m),
                  )
                : ia
                  ? faded(aa, 1 - m * 0.75)
                  : ib
                    ? faded(bb, m)
                    : aa;
            if (painted)
              c = {
                ...c,
                bg: over(
                  mix(GROUND, aa.bg ?? GROUND, 1 - m),
                  bb.bg ?? GROUND,
                  m,
                ),
              };
        }
      out[i] = c;
    }
  if ((scene.ghost || view === "residue") && scene.memory.length) {
    if (view === "residue") out.fill(blank());
    for (const mem of scene.memory.slice(-2)) {
      const d = {
        ...mem.deck,
        p: { ...mem.deck.p, slip: clamp(mem.deck.p.slip + mem.offset) },
      };
      const old = renderDeck(d, cols, rows, true, surface),
        opacity =
          Math.max(0.025, Math.exp(-mem.age / (20 + scene.forget * 900))) *
          (painted ? 0.65 : 0.32);
      const shift = 1 + Math.floor(mem.offset * cols);
      for (let y = 0; y < rows; y++)
        for (let x = 0; x < cols; x++) {
          const i = y * cols + x,
            j = y * cols + mod(x - shift, cols);
          if (!inked(out[i]) && inked(old[j])) out[i] = faded(old[j], opacity);
        }
    }
  }
  if (view === "crop")
    return out.map(
      (_, i) =>
        out[
          (Math.floor(rows * 0.25) + Math.floor(Math.floor(i / cols) * 0.5)) *
            cols +
            Math.floor(cols * 0.25) +
            Math.floor((i % cols) * 0.5)
        ],
    );
  return out;
}

/** Pixel output uses the same scene, folds, masks and mix rules as the terminal.
 * RGB565 is a display study, not a claim that this TypeScript runs on the FM-1.
 */
export function raster(
  scene: Scene,
  width: number,
  height: number,
  view: View = "mix",
  rgb565 = false,
): Uint8ClampedArray {
  const cells = render(scene, width, height, view, "ink");
  const pixels = new Uint8ClampedArray(cells.length * 4);
  cells.forEach((c, i) => {
    const colour = inked(c) ? c.fg : (c.bg ?? GROUND);
    for (let k = 0; k < 3; k++) {
      const levels = k === 1 ? 63 : 31;
      pixels[i * 4 + k] = rgb565
        ? Math.round((Math.round((colour[k] / 255) * levels) / levels) * 255)
        : colour[k];
    }
    pixels[i * 4 + 3] = 255;
  });
  return pixels;
}
