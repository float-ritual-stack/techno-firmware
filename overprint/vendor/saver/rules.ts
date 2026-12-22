// Geometry shared by the original savers and OVERPRINT. No clock, IO or renderer.
export const stitchOn = (position: number, bit: number) => ((position + bit) & 1) === 0;
export function canopyDistance(dx: number, dy: number, zigzag = 0.6) {
  const along = Math.abs(dx) > Math.abs(dy) ? dy : dx;
  const zig = Math.abs(((along * 1.2) % 2 + 2) % 2 - 1) * zigzag;
  return Math.max(Math.abs(dx), Math.abs(dy)) + zig;
}
export const loomWave = (phase: number, bar: number, wave: number) =>
  Math.sin(phase * (1 + wave * 0.37) - bar * (0.32 + wave * 0.11) + wave * 1.7);
