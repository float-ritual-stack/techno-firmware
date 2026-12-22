import { deflateSync } from "node:zlib";
import { readFileSync } from "node:fs";
import { homedir } from "node:os";
import { join } from "node:path";
import { GROUND } from "./core";
import type { Cell, RGB } from "./core";
import { glyphMask } from "./glyphs";
// ── The glow raster, built from each cell's halo ────────────────────────────
// Glow pixels per cell (GLOW_X, GLOW_Y below): coarse on purpose, since the terminal stretches them smoothly.
function glowImage(
  cells: Cell[],
  cols: number,
  rows: number,
  GLOW_X = 2,
  GLOW_Y = 4,
) {
  const gw = cols * GLOW_X,
    gh = rows * GLOW_Y;
  const acc = new Float32Array(gw * gh * 3);
  for (let row = 0; row < rows; row++)
    for (let col = 0; col < cols; col++) {
      const h = cells[row * cols + col]!.halo;
      if (!h) continue;
      for (let py = 0; py < GLOW_Y; py++)
        for (let px = 0; px < GLOW_X; px++) {
          const o = ((row * GLOW_Y + py) * gw + col * GLOW_X + px) * 3;
          acc[o] += h[0];
          acc[o + 1] += h[1];
          acc[o + 2] += h[2];
        }
    }
  // Two box-blur passes soften the strokes into a bloom; the ground fills the rest of the screen.
  blur(acc, gw, gh, 3);
  blur(acc, gw, gh, 3);
  const data = new Uint8Array(gw * gh * 4);
  for (let p = 0, q = 0; p < gw * gh; p++, q += 3) {
    const ny = Math.floor(p / gw) / gh - 0.5,
      nx = (p % gw) / gw - 0.5;
    const vignette = 1 - (nx * nx + ny * ny) * 0.5;
    data[p * 4] = Math.min(255, (GROUND[0] + acc[q]! * 0.5) * vignette);
    data[p * 4 + 1] = Math.min(255, (GROUND[1] + acc[q + 1]! * 0.5) * vignette);
    data[p * 4 + 2] = Math.min(255, (GROUND[2] + acc[q + 2]! * 0.5) * vignette);
    data[p * 4 + 3] = 255;
  }
  return { width: gw, height: gh, data };
}

function blur(a: Float32Array, w: number, h: number, r: number) {
  const tmp = new Float32Array(a.length);
  const n = 2 * r + 1;
  for (let y = 0; y < h; y++)
    for (let c = 0; c < 3; c++) {
      let s = 0;
      for (let x = -r; x <= r; x++)
        s += a[(y * w + Math.min(w - 1, Math.max(0, x))) * 3 + c]!;
      for (let x = 0; x < w; x++) {
        tmp[(y * w + x) * 3 + c] = s / n;
        s +=
          a[(y * w + Math.min(w - 1, x + r + 1)) * 3 + c]! -
          a[(y * w + Math.max(0, x - r)) * 3 + c]!;
      }
    }
  for (let x = 0; x < w; x++)
    for (let c = 0; c < 3; c++) {
      let s = 0;
      for (let y = -r; y <= r; y++)
        s += tmp[(Math.min(h - 1, Math.max(0, y)) * w + x) * 3 + c]!;
      for (let y = 0; y < h; y++) {
        a[(y * w + x) * 3 + c] = s / n;
        s +=
          tmp[(Math.min(h - 1, y + r + 1) * w + x) * 3 + c]! -
          tmp[(Math.max(0, y - r) * w + x) * 3 + c]!;
      }
    }
}

// ── Kitty graphics ──────────────────────────────────────────────────────────
const APC = (body: string, payload = "") =>
  `\x1b_G${body}${payload ? ";" + payload : ""}\x1b\\`;

/** Same decision as the ep0ch door (packages/door/src/kitty.ts): env first, Herdr's config, else ask. */
function kittyHint(env = process.env): boolean | null {
  if (env.TMUX) return false; // tmux needs passthrough and placeholder placement; stay in text
  if (env.HERDR_ENV === "1") {
    try {
      const home = env.XDG_CONFIG_HOME?.trim() || join(homedir(), ".config");
      const cfg = Bun.TOML.parse(
        readFileSync(
          env.HERDR_CONFIG_PATH || join(home, "herdr", "config.toml"),
          "utf8",
        ),
      ) as {
        terminal?: { kitty_graphics?: unknown };
        experimental?: { kitty_graphics?: unknown };
      };
      return (
        (cfg.terminal?.kitty_graphics ?? cfg.experimental?.kitty_graphics) ===
        true
      );
    } catch {
      return false;
    }
  }
  if (
    env.KITTY_WINDOW_ID ||
    env.TERM === "xterm-kitty" ||
    env.TERM_PROGRAM === "ghostty" ||
    env.TERM === "xterm-ghostty"
  )
    return true;
  return null;
}
const KITTY_QUERY = APC("i=31,s=1,v=1,a=q,t=d,f=24", "AAAA") + "\x1b[c";

/** Uploads each glow frame under a fresh id, places it under the text, then frees the previous one. */
class GlowLayer {
  private shown: number | null = null;
  private nextId = 7_000 + Math.floor(Math.random() * 1_000_000);
  bytes = 0;
  frame(
    img: { width: number; height: number; data: Uint8Array },
    cols: number,
    rows: number,
  ): string {
    const id = this.nextId++;
    const b64 = deflateSync(img.data, { level: 3 }).toString("base64");
    let out = "";
    for (let at = 0; at < b64.length; at += 4096) {
      const more = at + 4096 < b64.length ? 1 : 0;
      const head =
        at === 0
          ? `a=t,f=32,o=z,t=d,i=${id},s=${img.width},v=${img.height},q=2,m=${more}`
          : `m=${more}`;
      out += APC(head, b64.slice(at, at + 4096));
    }
    out +=
      `\x1b7\x1b[1;1H` +
      APC(`a=p,i=${id},p=1,c=${cols},r=${rows},C=1,z=-1,q=2`) +
      "\x1b8";
    if (this.shown !== null) out += APC(`a=d,d=I,i=${this.shown},q=2`);
    this.shown = id;
    this.bytes += out.length;
    return out;
  }
  dispose(): string {
    const out = this.shown !== null ? APC(`a=d,d=I,i=${this.shown},q=2`) : "";
    this.shown = null;
    return out;
  }
}

// ── Pixels: the piece's cells drawn as anti-aliased glyphs, tile by tile ────
type Rgba = { width: number; height: number; data: Uint8Array };

/** Draws cells `vx0..vx0+vw`, `vy0..vy0+vh` of a `vcols`-wide grid into an image, each cell `cw/n` × `ch/n` pixels. */
function rasterCells(
  cells: Cell[],
  vcols: number,
  vx0: number,
  vy0: number,
  vw: number,
  vh: number,
  cw: number,
  ch: number,
  n: number,
): Rgba {
  const px0 = Math.floor((vx0 * cw) / n),
    py0 = Math.floor((vy0 * ch) / n);
  const width = Math.floor(((vx0 + vw) * cw) / n) - px0,
    height = Math.floor(((vy0 + vh) * ch) / n) - py0;
  const data = new Uint8Array(width * height * 4);
  for (let j = 0; j < vh; j++) {
    const y0 = Math.floor(((vy0 + j) * ch) / n) - py0,
      y1 = Math.floor(((vy0 + j + 1) * ch) / n) - py0;
    for (let i = 0; i < vw; i++) {
      const c = cells[(vy0 + j) * vcols + vx0 + i];
      if (!c) continue;
      const x0 = Math.floor(((vx0 + i) * cw) / n) - px0,
        x1 = Math.floor(((vx0 + i + 1) * cw) / n) - px0;
      const gw = x1 - x0,
        gh = y1 - y0;
      if (gw <= 0 || gh <= 0) continue;
      if (c.bg)
        for (let y = y0; y < y1; y++)
          for (let x = x0; x < x1; x++) {
            const o = (y * width + x) * 4;
            data[o] = c.bg[0];
            data[o + 1] = c.bg[1];
            data[o + 2] = c.bg[2];
            data[o + 3] = 255;
          }
      if (c.ch === " ") continue;
      const m = glyphMask(c.ch, gw, gh);
      for (let y = 0; y < gh; y++)
        for (let x = 0; x < gw; x++) {
          const a = m[y * gw + x]!;
          if (!a) continue;
          const o = ((y0 + y) * width + x0 + x) * 4,
            k = a / 255;
          if (data[o + 3] === 255) {
            // Over a filled cell: mix toward the ink.
            data[o] += (c.fg[0] - data[o]!) * k;
            data[o + 1] += (c.fg[1] - data[o + 1]!) * k;
            data[o + 2] += (c.fg[2] - data[o + 2]!) * k;
          } else {
            data[o] = c.fg[0];
            data[o + 1] = c.fg[1];
            data[o + 2] = c.fg[2];
            data[o + 3] = Math.max(data[o + 3]!, a);
          }
        }
    }
  }
  return { width, height, data };
}

/** The screen in tiles of terminal cells: a tile is redrawn and re-sent only when its cells change. */
class PixelLayer {
  static TW = 16;
  static TH = 8;
  private shown = new Map<number, number>(); // tile → image id on screen
  private sigs = new Map<number, string>();
  private nextId = 900_000 + Math.floor(Math.random() * 1_000_000);
  constructor(
    private cw: number,
    private ch: number,
    private n: number,
  ) {}
  reset(): string {
    const out = this.dispose();
    this.sigs.clear();
    return out;
  }
  frame(cells: Cell[], cols: number, rows: number): string {
    const { TW, TH } = PixelLayer,
      n = this.n,
      vcols = cols * n;
    let out = "";
    for (let ty = 0; ty * TH < rows; ty++)
      for (let tx = 0; tx * TW < cols; tx++) {
        const wc = Math.min(TW, cols - tx * TW),
          hc = Math.min(TH, rows - ty * TH);
        const vx0 = tx * TW * n,
          vy0 = ty * TH * n,
          vw = wc * n,
          vh = hc * n;
        let sig = "";
        for (let j = 0; j < vh; j++)
          for (let i = 0; i < vw; i++) {
            const c = cells[(vy0 + j) * vcols + vx0 + i];
            if (c && c.ch !== " ")
              sig += `${i},${j}${c.ch}${c.fg[0] >> 3},${c.fg[1] >> 3},${c.fg[2] >> 3};`;
            if (c?.bg)
              sig += `b${i},${j}${c.bg[0] >> 3},${c.bg[1] >> 3},${c.bg[2] >> 3};`;
          }
        const key = ty * 10_000 + tx;
        if (this.sigs.get(key) === sig) continue;
        this.sigs.set(key, sig);
        const old = this.shown.get(key);
        if (!sig) {
          if (old !== undefined) {
            out += APC(`a=d,d=I,i=${old},q=2`);
            this.shown.delete(key);
          }
          continue;
        }
        const img = rasterCells(
          cells,
          vcols,
          vx0,
          vy0,
          vw,
          vh,
          this.cw,
          this.ch,
          n,
        );
        const id = this.nextId++;
        const b64 = deflateSync(img.data, { level: 1 }).toString("base64");
        for (let at = 0; at < b64.length; at += 4096) {
          const more = at + 4096 < b64.length ? 1 : 0;
          out += APC(
            at === 0
              ? `a=t,f=32,o=z,t=d,i=${id},s=${img.width},v=${img.height},q=2,m=${more}`
              : `m=${more}`,
            b64.slice(at, at + 4096),
          );
        }
        out +=
          `\x1b[${ty * TH + 1};${tx * TW + 1}H` +
          APC(`a=p,i=${id},p=1,c=${wc},r=${hc},C=1,z=1,q=2`);
        if (old !== undefined) out += APC(`a=d,d=I,i=${old},q=2`);
        this.shown.set(key, id);
      }
    return out;
  }
  dispose(): string {
    let out = "";
    for (const id of this.shown.values()) out += APC(`a=d,d=I,i=${id},q=2`);
    this.shown.clear();
    return out;
  }
}

// ── Text output, writing only the cells that changed ────────────────────────
const sgr = (c: RGB, bg = false) =>
  `\x1b[${bg ? 48 : 38};2;${c[0] | 0};${c[1] | 0};${c[2] | 0}m`;
// Colours that differ by less than a step of 8 are the same colour: not worth sending again.
const same = (a: RGB | null, b: RGB | null) =>
  a === b ||
  (!!a &&
    !!b &&
    a[0] >> 3 === b[0] >> 3 &&
    a[1] >> 3 === b[1] >> 3 &&
    a[2] >> 3 === b[2] >> 3);

class Screen {
  prev: Cell[] = [];
  paint(cells: Cell[], cols: number, rows: number): string {
    let out = "",
      cx = -1,
      cy = -1;
    let fg: RGB | null = null,
      bg: RGB | null | undefined = undefined;
    for (let row = 0; row < rows; row++)
      for (let col = 0; col < cols; col++) {
        const i = row * cols + col,
          c = cells[i]!,
          p = this.prev[i];
        if (p && p.ch === c.ch && same(p.fg, c.fg) && same(p.bg, c.bg))
          continue;
        if (cy !== row || cx !== col) out += `\x1b[${row + 1};${col + 1}H`;
        if (!same(fg, c.fg)) {
          out += sgr(c.fg);
          fg = c.fg;
        }
        if (bg === undefined || !same(bg, c.bg)) {
          out += c.bg ? sgr(c.bg, true) : "\x1b[49m";
          bg = c.bg;
        }
        out += c.ch;
        cx = col + 1;
        cy = row;
      }
    this.prev = cells;
    return out;
  }
}

// ── Snapshot: one frame to disk, without a terminal ─────────────────────────
function png(img: { width: number; height: number; data: Uint8Array }): Buffer {
  const crcTable = Array.from({ length: 256 }, (_, n) => {
    let c = n;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
    return c >>> 0;
  });
  const crc = (b: Buffer) => {
    let c = 0xffffffff;
    for (const x of b) c = crcTable[(c ^ x) & 0xff]! ^ (c >>> 8);
    return (c ^ 0xffffffff) >>> 0;
  };
  const chunk = (type: string, data: Buffer) => {
    const len = Buffer.alloc(4);
    len.writeUInt32BE(data.length);
    const td = Buffer.concat([Buffer.from(type), data]);
    const c = Buffer.alloc(4);
    c.writeUInt32BE(crc(td));
    return Buffer.concat([len, td, c]);
  };
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(img.width, 0);
  ihdr.writeUInt32BE(img.height, 4);
  ihdr[8] = 8;
  ihdr[9] = 6;
  const raw = Buffer.alloc((img.width * 4 + 1) * img.height);
  for (let y = 0; y < img.height; y++)
    Buffer.from(
      img.data.buffer,
      img.data.byteOffset + y * img.width * 4,
      img.width * 4,
    ).copy(raw, y * (img.width * 4 + 1) + 1);
  return Buffer.concat([
    Buffer.from([137, 80, 78, 71, 13, 10, 26, 10]),
    chunk("IHDR", ihdr),
    chunk("IDAT", deflateSync(raw)),
    chunk("IEND", Buffer.alloc(0)),
  ]);
}

export {
  glowImage,
  rasterCells,
  PixelLayer,
  GlowLayer,
  Screen,
  png,
  kittyHint,
  KITTY_QUERY,
};
