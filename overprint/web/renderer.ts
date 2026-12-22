// Pixel work stays off the controls' thread. The host clock remains authoritative.
import { raster, type View } from "../draw";
import type { Scene } from "../model";
export interface InkJob {
  id: number;
  scene: Scene;
  width: number;
  height: number;
  view: View;
  rgb565: boolean;
}
export interface InkFrame extends Omit<InkJob, "scene"> {
  pixels: Uint8ClampedArray;
  milliseconds: number;
}
self.onmessage = ({ data: job }: MessageEvent<InkJob>) => {
  const start = performance.now();
  const pixels = raster(job.scene, job.width, job.height, job.view, job.rgb565);
  const { scene, ...frame } = job;
  // Transfer ownership: no second full pixel-buffer copy on the UI thread.
  (self as unknown as Worker).postMessage(
    { ...frame, pixels, milliseconds: performance.now() - start },
    [pixels.buffer],
  );
};
