// SPDX-License-Identifier: MPL-2.0
// THUMBS 3D: how a tile looks. Every tile is one small sheet that lies on a rounded cube and goes round its corners when its row turns; all of that
// is done here, on the graphics chip. One sheet, drawn five ways (LAYER): the sides behind, the core that shows between the tiles, the tiles, what bends
// them, and the light round a hit.
export const LAYER = { BEHIND: 0, CORE: 1, TILE: 2, BEND: 3, GLOW: 4 };
const BELT = `
vec3 belt(float p, float z, mat3 w) {
  float m = mod(p, 16.0), q = floor(m / 4.0), s = m - 4.0 * q - 2.0;
  vec2 c = q < 0.5 ? vec2(1, 0) : q < 1.5 ? vec2(0, 1) : q < 2.5 ? vec2(-1, 0) : vec2(0, -1);
  return w * vec3(2.0 * c + s * vec2(-c.y, c.x), z);
}`;
export const ROUNDED = .34;
export const VERTEX = `
uniform mat3 way[3];                                   // where a ring starts, which way it goes, what it goes round: in columns (cube.h)
uniform float layer, grow, push, wring, t;
attribute vec4 ringed;                                 // how far round its ring, how far across, which three rings, 0
attribute vec4 turned;                                 // from the sheet's own sides to the side's right and down
attribute vec4 look;                                   // which mark, how hard a hit, how hot, is it read now
attribute vec4 tint;                                   // its colour, and 1: heard
attribute vec4 spun;                                   // did its row just turn: how lit and which way, how far that light has run; and its column
attribute vec2 more;                                   // how it is bent, and does its row go on by itself
varying vec2 at; varying vec4 vLook, vTint; varying vec2 vMore; varying float front; varying vec2 vE; varying vec4 vSpun;
${BELT}
void main() {
  vec2 e = (uv - 0.5) * grow;
  mat3 w = ringed.z < 0.5 ? way[0] : ringed.z < 1.5 ? way[1] : way[2];
  vec3 p = belt(ringed.x + 0.5 + e.x, clamp(ringed.y + 0.5 + e.y, -2.3, 2.3), w);
  const float H = 2.0 - ${ROUNDED};
  vec3 q = clamp(p, -H, H), n = normalize(p - q);
  p = q + n * (${ROUNDED} + push + (0.07 * look.z + 0.09 * max(abs(spun.x), abs(spun.z))) * step(1.5, layer));   // (a hit stands out a little, and so does a row that turned)
  float a = wring * p.y; mat2 r = mat2(cos(a), sin(a), -sin(a), cos(a));
  p.xz = r * p.xz; n.xz = r * n.xz;
  vec4 eye = modelViewMatrix * vec4(p, 1.0);
  front = dot(normalize(normalMatrix * n), normalize(-eye.xyz));
  at = vec2(dot(e, turned.xy), dot(e, turned.zw)); vLook = look; vTint = tint; vMore = more; vE = e; vSpun = spun;
  gl_Position = projectionMatrix * eye;
}`;
export const FRAGMENT = `
uniform float layer, bending, kick, slip, t;
uniform vec3 hot;
uniform sampler2D marks;
varying vec2 at; varying vec4 vLook, vTint; varying vec2 vMore; varying float front; varying vec2 vE; varying vec4 vSpun;
float box(vec2 p, vec2 b, float r) { vec2 q = abs(p) - b + r; return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r; }
float rim(vec2 p, float w, float aa) { return 1.0 - smoothstep(w, w + aa, abs(box(p, vec2(0.45), 0.1))); }
float mark(vec2 p) {
  vec2 q = p / 0.62 + 0.5;
  if (q.x < 0.0 || q.y < 0.0 || q.x > 1.0 || q.y > 1.0) return 0.0;
  return texture2D(marks, (vec2(mod(floor(vLook.x + 0.5), 3.0), floor((vLook.x + 0.5) / 3.0)) + q) / 3.0).r;
}
vec3 three(vec2 p, float w, float aa) {                // three lines for one, a little out of register
  vec2 s = vec2(slip, -0.4 * slip);
  return vec3(rim(p - s, w, aa), rim(p, w, aa), rim(p + s, w, aa));
}
vec3 marked(vec2 p) { vec2 s = vec2(slip, 0.0); return vec3(mark(p - s), mark(p), mark(p + s)); }
float rail(float along, float across, vec2 s, float aa) {   // a row that turned: lights run along both its edges, the way it went
  float run = fract((s.y - sign(s.x) * along) / 4.0), edge = 1.0 - smoothstep(0.03, 0.03 + aa, abs(abs(across) - 0.44));
  float light = smoothstep(0.0, 0.1, run) * pow(1.0 - run, 2.0);
  return abs(s.x) * (edge * (0.25 + 1.8 * light) + 0.2 * light);
}
void main() {
  float hit = vLook.y, lamp = vLook.z, head = vLook.w, heard = vTint.a, aa = max(fwidth(at.x), fwidth(at.y)) * 1.2, d = box(at, vec2(0.45), 0.1);
  vec3 tint = vTint.rgb; float lit = hit > 0.0 ? mix(0.25, 0.55 + 0.45 * hit, heard) : 0.0;
  if (layer < 0.5) {                                   // behind: thin, and its hits shine through
    if (front > 0.0) discard;
    vec3 c = three(at, 0.008, aa) * vec3(0.5, 0.55, 0.75) * 0.13 + (1.0 - smoothstep(0.0, aa, d)) * tint * (0.06 * lit + 0.9 * lamp * heard);
    gl_FragColor = vec4(c, 1.0); return;
  }
  if (front <= 0.0) discard;
  if (layer < 1.5) { gl_FragColor = vec4(hot * (0.05 + 0.95 * kick * kick), 0.55 + 0.35 * kick); return; }
  if (layer < 2.5) {
    float in_ = 1.0 - smoothstep(-aa, 0.0, d), soft = 1.0 - smoothstep(0.0, 0.62, length(at));
    float dim = bending > 0.5 ? 0.4 : 1.0;
    vec3 body = vec3(0.022, 0.024, 0.04) + tint * lit * (0.2 + 0.35 * soft) * dim + tint * 0.02;
    vec3 wire = three(at, 0.011 + 0.014 * lit, aa) * (hit > 0.0 ? mix(tint, vec3(1.0), 0.25) * (0.35 + 0.75 * lit) : vec3(0.3, 0.34, 0.46) * 0.75) * dim;
    wire += three(at, 0.01, aa) * vMore.y * (0.3 + 0.3 * sin(9.0 * (at.x + at.y) - 5.0 * t)) * vec3(0.8, 0.85, 1.0);
    vec3 sign = marked(at) * (hit > 0.0 ? mix(tint, vec3(1.0), 0.45) * (0.3 + 0.9 * lit) : tint * 0.34) * dim;
    vec3 c = body + sign + wire + lamp * heard * (0.5 * vec3(1.0, 0.95, 0.88) * (0.35 + soft) + 0.5 * tint);
    c += (rail(vE.x, vE.y, vSpun.xy, aa) + rail(vE.y, vE.x, vSpun.zw, aa)) * vec3(0.62, 0.86, 1.0);
    c += head * (1.0 - smoothstep(0.02, 0.03 + aa, abs(box(at, vec2(0.415), 0.07)))) * mix(hot, vec3(1.0), 0.35);
    gl_FragColor = vec4(c, in_ * 0.94); return;
  }
  if (layer < 3.5) {                                   // what bends it: from the middle up or down
    float b = vMore.x, tall = max(0.02, abs(b) * 0.4), y = b > 0.0 ? at.y + tall : at.y - tall;
    float q = 1.0 - smoothstep(0.0, aa, max(abs(at.x) - 0.33, abs(y) - tall));
    vec3 c = b > 0.0 ? vec3(1.0, 0.82, 0.5) : b < 0.0 ? vec3(0.42, 0.55, 1.0) : vec3(0.6);
    gl_FragColor = vec4(c, q * bending * (abs(b) > 0.0 ? 0.85 : 0.35)); return;
  }
  float r = length(at);
  gl_FragColor = vec4(mix(tint, vec3(1.0, 0.9, 0.8), 0.25) * (lamp * heard * 0.75 + 0.1 * lit) * pow(max(0.0, 1.0 - r), 2.5), 1.0);
}`;

/* ---- the light a hit leaves behind it: a long sheet on the same rounded cube, from the tile back the way the reading came */
export const LONG = 3.4;
export const TRAIL_VERTEX = `
uniform mat3 way[3]; uniform float wring;
attribute vec4 ringed; attribute vec4 tint;             // as above, and in ringed.w how much is left: below 0, it lies the other way
varying vec2 at; varying vec4 vTint; varying float front, left;
${BELT}
void main() {
  left = abs(ringed.w); at = vec2(uv.x, uv.y * 2.0 - 1.0); vTint = tint;
  mat3 w = ringed.z < 0.5 ? way[0] : ringed.z < 1.5 ? way[1] : way[2];
  vec3 p = belt(ringed.x + 0.5 + sign(ringed.w) * (0.4 - ${LONG} * uv.x), ringed.y + 0.5 + (uv.y - 0.5) * 0.84, w);
  const float H = 2.0 - ${ROUNDED};
  vec3 q = clamp(p, -H, H), n = normalize(p - q); p = q + n * ${ROUNDED + .03};
  float a = wring * p.y; mat2 r = mat2(cos(a), sin(a), -sin(a), cos(a)); p.xz = r * p.xz; n.xz = r * n.xz;
  vec4 eye = modelViewMatrix * vec4(p, 1.0); front = dot(normalize(normalMatrix * n), normalize(-eye.xyz));
  gl_Position = left < 0.01 ? vec4(2.0, 2.0, 2.0, 1.0) : projectionMatrix * eye;   // (none left: nothing to draw)
}`;
export const TRAIL_FRAGMENT = `
varying vec2 at; varying vec4 vTint; varying float front, left;
void main() {
  if (front <= 0.0) discard;
  float x = at.x, body = pow(1.0 - x, 0.9 + 3.0 * (1.0 - left)) * left, thin = 1.0 - smoothstep(0.25, 1.0, abs(at.y) / (1.0 - 0.55 * x));
  vec3 c = mix(mix(vec3(1.0, 0.95, 0.9), vTint.rgb, smoothstep(0.0, 0.16, x)), vec3(0.42, 0.2, 1.0), smoothstep(0.25, 0.85, x));
  gl_FragColor = vec4(c * body * thin * (0.55 + 0.4 * smoothstep(0.1, 0.35, x)), 1.0);
}`;
