// SPDX-License-Identifier: MPL-2.0
// THUMBS 3D: the cube on the screen, and what of it is under a thumb. It is the one big thing: the side to play on faces the hand, and two more stay
// in view. What a tile looks like is in glass.js; who turns what, in hands.js. Nothing here sends the engine anything.
import * as THREE from "./vendor/three.js";
import { COLOR, MARK, S, it, kindOf, mod, on, still } from "./state.js";
import { FRAGMENT, LAYER, TRAIL_FRAGMENT, TRAIL_VERTEX, VERTEX } from "./glass.js";

/** @typedef {[number, number, number]} V3 */
/** @typedef {{ x: number, y: number }} XY */
/** @typedef {{ face: number, u: number, v: number, cell: number }} Spot   u, v: in tiles, from the side's upper left corner */
const /** @type {V3[][]} */ ROUND = [[[0, 0, 1], [1, 0, 0], [0, -1, 0]], [[0, 0, 1], [0, 1, 0], [1, 0, 0]], [[1, 0, 0], [0, 1, 0], [0, 0, 1]]];   // cube.h's OUT, ALONG, AXIS
const /** @type {V3[][]} */ SIDE = [[[0, 0, 1], [1, 0, 0], [0, -1, 0]], [[1, 0, 0], [0, 0, -1], [0, -1, 0]], [[0, 0, -1], [-1, 0, 0], [0, -1, 0]], [[-1, 0, 0], [0, 0, 1], [0, -1, 0]], [[0, 1, 0], [1, 0, 0], [0, 0, 1]], [[0, -1, 0], [1, 0, 0], [0, 0, -1]]];   // CB_FACE: out, right, down
const LOOK = [[0, 0], [-1, 0], [2, 0], [1, 0], [0, 1], [0, -1]];            // quarter turns, round and up, that bring a side to the front
const TILT = { yaw: .4, up: .34, d: 15 };
const dot = (/** @type {V3} */ a, /** @type {V3} */ b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const vec = (/** @type {V3} */ a) => new THREE.Vector3(a[0], a[1], a[2]);
const turnedBy = (/** @type {number} */ yaw, /** @type {number} */ up) => new THREE.Quaternion().setFromAxisAngle(vec([1, 0, 0]), up).multiply(new THREE.Quaternion().setFromAxisAngle(vec([0, 1, 0]), yaw));

function marks() {                                                          // the nine marks, three by three
  const c = document.createElement("canvas"), g = /** @type {CanvasRenderingContext2D} */ (c.getContext("2d")); c.width = c.height = 768;
  g.fillRect(0, 0, 768, 768); g.strokeStyle = "#fff"; g.lineWidth = 2.1; g.lineCap = g.lineJoin = "round";
  MARK.forEach((m, i) => { g.save(); g.translate(i % 3 * 256 + 16, Math.floor(i / 3) * 256 + 16); g.scale(224 / 24, 224 / 24); g.stroke(new Path2D(m)); g.restore(); });
  const t = new THREE.CanvasTexture(c); t.flipY = false; t.anisotropy = 4; return t;
}
/** ninety-six sheets, and what each is told  @param {[string, number][]} told  @param {number} nx  @param {number} ny */
function sheets(told, nx, ny) {
  const flat = new THREE.PlaneGeometry(1, 1, nx, ny), g = new THREE.InstancedBufferGeometry(); g.index = flat.index; g.setAttribute("position", flat.attributes.position); g.setAttribute("uv", flat.attributes.uv); g.instanceCount = 96;
  const /** @type {Record<string, Float32Array>} */ of = {}, /** @type {any[]} */ all = [];
  for (const [name, n] of told) { of[name] = new Float32Array(96 * n); const a = new THREE.InstancedBufferAttribute(of[name], n); a.setUsage(35048); all.push(a); g.setAttribute(name, a); }
  return { g, of, sent: () => { for (const a of all) a.needsUpdate = true; } };
}
const /** @type {[string, number][]} */ TILE = [["ringed", 4], ["turned", 4], ["look", 4], ["tint", 4], ["more", 2], ["spun", 4]], /** @type {[string, number][]} */ TRAIL = [["ringed", 4], ["tint", 4]];
const LAYERS = [[LAYER.BEHIND, 1, 0], [LAYER.CORE, 1.02, -.05], [LAYER.TILE, 1, 0], [LAYER.BEND, 1, .012], [LAYER.GLOW, 2.6, .05]];   // which, how big a sheet, how far out

/** which way out a ring is at a place, and which way it goes there  @param {number} r  @param {number} p  @returns {[V3, V3]} */
function going(r, p) {
  const [o, a] = ROUND[r >> 2], [cx, cy] = [[1, 0], [0, 1], [-1, 0], [0, -1]][Math.floor(mod(p + .5, 16) / 4)], of = (/** @type {V3} */ u, /** @type {number} */ x, /** @type {V3} */ v, /** @type {number} */ y) => /** @type {V3} */ ([0, 1, 2].map((i) => u[i] * x + v[i] * y));
  return [of(o, cx, a, cy), of(a, cx, o, -cy)];
}
/** where a tile of a ring is, and which way up. p: how far round, in tiles  @param {Float32Array} ringed  @param {Float32Array} turned  @param {number} c  @param {number} r  @param {number} p */
function put(ringed, turned, c, r, p) {
  const axis = ROUND[r >> 2][2], [out, along] = going(r, p), [, right, down] = SIDE.find((s) => dot(s[0], out) > .5) ?? SIDE[0];
  ringed.set([p, (r & 3) - 2, r >> 2, 0], c * 4); turned.set([dot(along, right), dot(axis, right), dot(along, down), dot(axis, down)], c * 4);
}
/** the light along a row that turned, as a tile of it has it: which way and how much, and how far it has run  @param {number} at  @param {number} way  @returns {[number, number]} */
const ran = (at, way) => { const r = at >> 4, left = it.spun[r], to = it.went[r] * way; return left ? [left * to, 6 * (1 - left) - it.went[r] * ((at & 15) + it.offs[0][r])] : [0, 0]; };
const onRing = (/** @type {number} */ c, /** @type {Float32Array} */ off) => { const [a, b] = on[c]; return Math.abs(off[a >> 4]) >= Math.abs(off[b >> 4]) ? a : b; };

/* ---- what every sheet is told for a frame  (colors: one a sound) */
function dressed(/** @type {ReturnType<typeof sheets>} */ hits, /** @type {any[]} */ colors, /** @type {Float32Array} */ s) {
  const { ringed, turned, look, tint, more, spun } = hits.of, read = new Set(s.subarray(S.HEADS, S.HEADS + 6)), off = it.offs[0], drifts = s[S.DRIFT] ? 1 : 0;
  for (let c = 0; c < 96; c++) {
    const at = onRing(c, off), r = at >> 4, who = s[S.LIVES + c], hue = colors[who], heard = s[S.MUTE] >> who & 1 ? 0 : 1, goes = drifts && on[c].some((q) => s[S.SPIN + (q >> 4)]) ? 1 : 0;
    put(ringed, turned, c, r, (at & 15) + off[r]);
    look.set([kindOf(who), s[S.CELL + c] / 3, it.flare[c] * (s[S.CELL + c] ? 1 : .4), read.has(c) ? 1 : it.wake[c] * .4], c * 4); tint.set([hue.r, hue.g, hue.b, heard], c * 4); more.set([s[S.BEND + c], goes], c * 2);
    const other = on[c][0] === at ? on[c][1] : on[c][0]; spun.set([...ran(at, 1), ...ran(other, dot(going(other >> 4, other & 15)[1], ROUND[r >> 2][2]))], c * 4);
  }
  hits.sent();
}
function trailed(/** @type {ReturnType<typeof sheets>} */ trails, /** @type {any[]} */ colors, /** @type {Float32Array} */ s) {                         // what a hit leaves: along the row it was read in, back the way the reading came
  const { ringed, tint } = trails.of;
  for (let c = 0; c < 96; c++) {
    const r = it.tail[c] >> 1, at = on[c].find((q) => q >> 4 === r) ?? on[c][0], cross = on[c][0] === at ? on[c][1] : on[c][0], left = it.trail[c] * Math.max(0, 1 - Math.abs(it.offs[0][cross >> 4])), hue = colors[s[S.LIVES + c]];
    ringed.set([(at & 15) + it.offs[0][at >> 4], (at >> 4 & 3) - 2, at >> 6, it.tail[c] & 1 ? -left : left], c * 4); tint.set([hue.r, hue.g, hue.b, 1], c * 4);
  }
  trails.sent();
}
function bent(/** @type {ReturnType<typeof sheets>} */ bends, /** @type {Float32Array} */ s) {
  const { ringed, turned, more } = bends.of, off = it.offs[1];
  for (let c = 0; c < 96; c++) { const at = onRing(c, off), r = at >> 4; put(ringed, turned, c, r, (at & 15) + off[r]); more[c * 2] = s[S.BEND + c]; }
  bends.sent();
}

/** @param {HTMLCanvasElement} canvas */
export function cubeOn(canvas) {
  const gl = new THREE.WebGLRenderer({ canvas, antialias: true, alpha: true, powerPreference: "high-performance" }), scene = new THREE.Scene(), cam = new THREE.PerspectiveCamera(30, 1, .1, 60), cube = new THREE.Group();
  gl.outputColorSpace = "srgb-linear"; gl.sortObjects = true;                  // (the colours are written as they are to be seen)
  const hits = sheets(TILE, 10, 10), bends = sheets(TILE, 10, 10), trails = sheets(TRAIL, 24, 2), colors = COLOR.map((c) => new THREE.Color().setStyle(c, "srgb-linear"));
  const shared = { way: { value: ROUND.map(([o, a, x]) => new THREE.Matrix3().set(o[0], a[0], x[0], o[1], a[1], x[1], o[2], a[2], x[2])) }, marks: { value: marks() }, hot: { value: colors[6] }, bending: { value: 0 }, kick: { value: 0 }, slip: { value: .012 }, wring: { value: 0 }, t: { value: 0 } };
  let /** @type {THREE.Mesh | undefined} */ bar;
  for (const [layer, grow, push] of LAYERS) {
    const light = layer === LAYER.BEHIND || layer === LAYER.GLOW, m = new THREE.ShaderMaterial({ vertexShader: VERTEX, fragmentShader: FRAGMENT, transparent: true, depthTest: false, depthWrite: false, side: THREE.DoubleSide, blending: light ? THREE.AdditiveBlending : THREE.NormalBlending, uniforms: { ...shared, layer: { value: layer }, grow: { value: grow }, push: { value: push } } });
    const mesh = new THREE.Mesh(layer === LAYER.BEND ? bends.g : hits.g, m); mesh.frustumCulled = false; if (layer === LAYER.BEND) bar = mesh; mesh.renderOrder = layer; cube.add(mesh);
  }
  const after = new THREE.Mesh(trails.g, new THREE.ShaderMaterial({ vertexShader: TRAIL_VERTEX, fragmentShader: TRAIL_FRAGMENT, transparent: true, depthTest: false, depthWrite: false, side: THREE.DoubleSide, blending: THREE.AdditiveBlending, uniforms: shared })); after.frustumCulled = false; after.renderOrder = LAYER.BEND + .5; cube.add(after);
  scene.add(cube); cam.position.set(0, 0, TILT.d);
  const box = { w: 1, h: 1, x: 0, y: 0 }, rolling = { on: false }, MID = { k: 60, x: 0, y: 0 }, /** where its middle is on the screen, and how big: as it is, and as it should be */ seen = { ...MID, glides: 0 }, goal = { ...MID }, wander = { spin: new THREE.Vector3(), to: new THREE.Vector3(), until: 0 };
  let pose = turnedBy(0, 0);
  const tilt = () => turnedBy((it.left ? 1 : -1) * TILT.yaw, TILT.up), posed = (/** @type {number} */ f) => turnedBy(LOOK[f][0] * Math.PI / 2, LOOK[f][1] * Math.PI / 2);
  const shown = (/** @type {V3} */ p) => { const v = vec(p).applyQuaternion(cube.quaternion).project(cam); return { x: (v.x + 1) / 2 * box.w, y: (1 - v.y) / 2 * box.h }; };
  const point = (/** @type {number} */ f, /** @type {number} */ u, /** @type {number} */ v) => /** @type {V3} */ ([0, 1, 2].map((i) => 2 * SIDE[f][0][i] + (u - 2) * SIDE[f][1][i] + (v - 2) * SIDE[f][2][i]));

  function size() {                                                         // as big as it fits, standing as it does when a side is played on. The screensaver: as big as it fits however it stands
    const r = canvas.getBoundingClientRect(); [box.w, box.h, box.x, box.y] = [r.width, r.height, r.left, r.top]; if (!box.w || !box.h) return;
    gl.setPixelRatio(Math.min(devicePixelRatio || 1, 2) * it.sharp); gl.setSize(box.w, box.h, false); cam.aspect = box.w / box.h;
    if (it.saver) Object.assign(goal, { k: Math.min(box.w * 1.15, box.h) / 2 / 3.24,   /* (upright a corner may go off the sides for a moment: bigger tiles) */ x: box.x + box.w / 2, y: box.y + box.h / 2 }); else fits();
    if (!seen.glides) Object.assign(seen, goal);
    aim();
  }
  function fits() {
    const q = cube.quaternion.clone(); cube.quaternion.copy(tilt()); cam.clearViewOffset(); cam.fov = 30; cam.updateProjectionMatrix(); cam.updateMatrixWorld();
    const all = [0, 1, 2, 3, 4, 5, 6, 7].map((i) => shown([i & 1 ? 1.93 : -1.93, i & 2 ? 1.93 : -1.93, i & 4 ? 1.93 : -1.93])), xs = all.map((p) => p.x), ys = all.map((p) => p.y), [l, r, t, b] = [Math.min(...xs), Math.max(...xs), Math.min(...ys), Math.max(...ys)];
    const k = Math.min((box.w - 14 * it.pt) / (r - l), (box.h - 10 * it.pt) / (b - t), 620 * it.pt / (r - l)), mid = (/** @type {number} */ whole, /** @type {number} */ c) => whole / 2 - (c - whole / 2) * k;
    Object.assign(goal, { k: k * box.h / 2 / (TILT.d * Math.tan(Math.PI / 12)), x: box.x + mid(box.w, (l + r) / 2), y: box.y + mid(box.h, (t + b) / 2) }); cube.quaternion.copy(q);
  }
  function aim() { cam.fov = 2 * Math.atan(box.h / 2 / (TILT.d * seen.k)) * 180 / Math.PI; cam.setViewOffset(box.w, box.h, box.x + box.w / 2 - seen.x, box.y + box.h / 2 - seen.y, box.w, box.h); cam.updateProjectionMatrix(); }
  /** the picture gets another place on the screen: it goes there, and doesn't jump */
  const glides = () => { seen.glides = still.matches ? 0 : 1.2; };
  function glide(/** @type {number} */ dt) { if (!seen.glides) return; seen.glides = Math.max(0, seen.glides - dt); const q = seen.glides ? 1 - Math.exp(-dt * 5) : 1; for (const a of /** @type {("k" | "x" | "y")[]} */ (["k", "x", "y"])) seen[a] += (goal[a] - seen[a]) * q; aim(); }
  /** a screen point on the plane of a side, in tiles. It goes on past the edge  @param {number} f  @param {number} x  @param {number} y */
  function onSide(f, x, y) {
    const back = cube.quaternion.clone().invert(), from = cam.position.clone().applyQuaternion(back), to = new THREE.Vector3(x / box.w * 2 - 1, 1 - y / box.h * 2, .5).unproject(cam).applyQuaternion(back).sub(from), out = vec(SIDE[f][0]);
    const k = (2 - from.dot(out)) / to.dot(out), p = from.add(to.multiplyScalar(k)); return { u: p.dot(vec(SIDE[f][1])) + 2, v: p.dot(vec(SIDE[f][2])) + 2, seen: to.dot(out) < 0 };
  }
  const four = (/** @type {number} */ v) => Math.max(0, Math.min(3, Math.floor(v)));
  /** the tile under a point, or a little beside the side that is played on. null: it is not on the cube  @returns {Spot | null} */
  function pick(/** @type {number} */ x, /** @type {number} */ y, slack = .3) {
    const spot = (/** @type {number} */ f, /** @type {number} */ near) => { const { u, v, seen } = onSide(f, x, y); return seen && u >= -near && v >= -near && u <= 4 + near && v <= 4 + near ? { face: f, u, v, cell: f * 16 + four(v) * 4 + four(u) } : null; };
    for (let f = 0; f < 6; f++) { const s = spot(f, 0); if (s) return s; }
    return it.saver ? null : spot(it.face, slack);
  }
  /** how far on the screen a tile to the right is, and a tile down  @param {number} f  @param {number} u  @param {number} v  @returns {[XY, XY]} */
  function axes(f, u, v) { const a = shown(point(f, u, v)), b = shown(point(f, u + 1, v)), c = shown(point(f, u, v + 1)); return [{ x: b.x - a.x, y: b.y - a.y }, { x: c.x - a.x, y: c.y - a.y }]; }

  /* ---- rolled by hand: it turns with the thumb, and what comes to the front is the side to play on */
  function roll(/** @type {number} */ dx, /** @type {number} */ dy) {
    const k = Math.PI / 2 / (150 * it.pt); pose = new THREE.Quaternion().setFromAxisAngle(vec([0, 1, 0]), dx * k).premultiply(new THREE.Quaternion().setFromAxisAngle(vec([1, 0, 0]), dy * k)).multiply(pose); rolling.on = true; return nearest(pose);
  }
  const nearest = (/** @type {any} */ q) => SIDE.map((s, f) => ({ f, z: vec(s[0]).applyQuaternion(q).z })).reduce((a, b) => (b.z > a.z ? b : a)).f;
  /** let go, still going that way: the next side  @param {number} sx  @param {number} sy */
  function thrown(sx, sy) { const f = nearest(new THREE.Quaternion().setFromAxisAngle(vec(sx ? [0, 1, 0] : [1, 0, 0]), (sx || sy) * Math.PI / 3).multiply(pose)); rolling.on = false; return f; }
  const rested = () => { rolling.on = false; };
  /* ---- the screensaver: it turns by itself, slowly, every ten seconds or so another way. Only how it is looked at: no row of it moves. Under a thumb it waits; pushed, it goes that way for a while */
  function wanders(/** @type {number} */ t, /** @type {number} */ dt, /** @type {boolean} */ waits) {
    if (t > wander.until) { const a = Math.random() * 2 * Math.PI, z = Math.random() * 1.2 - .6, w = Math.sqrt(1 - z * z), slow = (.16 + .16 * Math.random()) * (still.matches ? .5 : 1); wander.to.set(w * Math.cos(a), w * Math.sin(a), z).multiplyScalar(slow); wander.until = t + 8000 + 6000 * Math.random(); }
    wander.spin.lerp(waits ? new THREE.Vector3() : wander.to, 1 - Math.exp(-dt * (waits ? 14 : 1.1)));
    const n = wander.spin.length(); if (n > .0001 && !rolling.on) pose = new THREE.Quaternion().setFromAxisAngle(wander.spin.clone().divideScalar(n), n * dt).multiply(pose);
  }
  /** let go while it still went: points a ms  @param {number} vx  @param {number} vy */
  function pushed(vx, vy) { const k = Math.PI / 2 / (150 * it.pt) * 1000; wander.spin.set(vy * k, vx * k, 0).clampLength(0, 9); rolling.on = false; }
  /** it only turns by itself, slowly: nobody has pushed it lately, and it isn't on its way to another place or size */
  const calm = () => !rolling.on && !seen.glides && wander.spin.length() < .4;
  /** the side that looks at the hand most */
  const facing = () => nearest(pose);

  /** @param {number} t  @param {number} dt  @param {number} wrung  how hard it is held  @param {boolean} waits  a thumb is on it */
  function frame(t, dt, wrung, waits) {
    const s = it.st; if (!s || !on.length || !box.w) return;
    glide(dt); if (it.saver) wanders(t, dt, waits); else if (!rolling.on) pose.slerp(posed(it.face), still.matches ? 1 : 1 - Math.exp(-dt * 13));
    cube.quaternion.copy(tilt()).multiply(pose);
    shared.kick.value = s[S.KICK]; shared.slip.value = .011 + .02 * s[S.KICK] * s[S.KICK] + .03 * Math.abs(wrung); shared.wring.value = still.matches ? 0 : wrung * (.07 + .02 * Math.sin(t * .07)); shared.t.value = t / 1000 % 1000; shared.bending.value = it.under === 1 ? 1 : 0;
    if (bar) bar.visible = it.under === 1;
    after.visible = it.under !== 1; dressed(hits, colors, s); if (it.under === 1) bent(bends, s); else trailed(trails, colors, s); gl.render(scene, cam);
  }
  /** the sides in view, and where their names go: the far upper corner of each */
  const sides = () => SIDE.flatMap((_, f) => { const c = shown(point(f, 2, 2)), { seen } = onSide(f, c.x, c.y); return seen ? [{ f, ...shown(point(f, 2, f === it.face ? 4.18 : 2)) }] : []; });
  return { size, pick, onSide, axes, roll, thrown, rested, glides, pushed, calm, facing, frame, sides, shown, point, lost: () => gl.getContext().isContextLost() };
}
/** @typedef {ReturnType<typeof cubeOn>} Cube */
