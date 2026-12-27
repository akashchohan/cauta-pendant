#include <metal_stdlib>
using namespace metal;
enum { KIND, YAW, PITCH, CY, SPAN, GY, GZ };
enum { STONE, CAPSULE, COIN, FIGURE, DROP, POUCH };
enum { BODY, GLASS, METAL, CORD, KNIT, WALL, LEAF, SOFT, BEZEL, HOLES };
struct Hit { float d; int m; float3 q; };
static void put(thread Hit &h, float d, int m, float3 q) { if (d < h.d) { h.d = d; h.m = m; h.q = q; } }
static float2x2 rot(float a) { float c = cos(a), s = sin(a); return float2x2(c, s, -s, c); }
static float smin(float a, float b, float k) { float h = max(k - abs(a - b), 0.) / k; return min(a, b) - h * h * k * .25; }
static float smax(float a, float b, float k) { return -smin(-a, -b, k); }
static float ell(float3 p, float3 r) { float a = length(p / r), b = length(p / (r * r)); return a * (a - 1) / max(b, 1e-4); }
static float seg(float3 p, float3 a, float3 b) { float3 u = b - a, v = p - a; return length(v - u * clamp(dot(v, u) / dot(u, u), 0., 1.)); }
static float slab(float d, float z, float r) { float2 w = float2(d + r, abs(z) + r); return min(max(w.x, w.y), 0.) + length(max(w, 0.)) - r; } // z: distance already less the half depth
static float hash(float3 p) { p = fract(p * float3(.1031, .1030, .0973)); p += dot(p, p.yxz + 33.33); return fract((p.x + p.y) * p.z); }
static float noise(float3 p) { float3 i = floor(p), f = fract(p); f = f * f * (3 - 2 * f);
  return mix(mix(mix(hash(i), hash(i + float3(1, 0, 0)), f.x), mix(hash(i + float3(0, 1, 0)), hash(i + float3(1, 1, 0)), f.x), f.y), mix(mix(hash(i + float3(0, 0, 1)), hash(i + float3(1, 0, 1)), f.x), mix(hash(i + float3(0, 1, 1)), hash(i + float3(1, 1, 1)), f.x), f.y), f.z); }
static float ext(float d2, float z, float half_, float r) { float2 w = float2(d2, abs(z) - half_) + r; return min(max(w.x, w.y), 0.) + length(max(w, 0.)) - r; }
constant float WV[15] = {35.504, .473, -2.308, -3.778, -.098, .7, .244, -.08, .017, .189, -.009, .356, -.005, -.015, -.011};
static float rb(float a, float b, float r) { return min(max(a + r, b + r), 0.) + length(float2(max(a + r, 0.), max(b + r, 0.))) - r; }
static float outl(float2 q) { q.y -= 1; const float r = length(q) + 1e-6, c = q.x / r, s = q.y / r; float R = WV[0], sl = 0, ck = 1, sk = 0; for (int n = 1; n < 8; n++) { const float k = ck * c - sk * s; sk = sk * c + ck * s; ck = k; R += WV[2 * n - 1] * ck + WV[2 * n] * sk; sl += n * (WV[2 * n] * ck - WV[2 * n - 1] * sk); } return (r - R) / sqrt(1 + sl * sl / (R * R)); }
static void hung(thread Hit &h, float3 p, float top, float z, bool chain) { // over the neck
  float3 q = float3(abs(p.x), p.y, p.z - z), a = float3(0, top, 0), b = float3(4.6, top + 7.2, -.5); 
  if (!chain) { put(h, seg(q, a, b) - .125, CORD, p); return; }
  float3 u = normalize(b - a); float t = dot(q - a, u); float n = clamp(round(t / .36), 0., 24.); float3 c = q - a - u * n * .36; float3 s = normalize(cross(u, float3(0, 0, 1))), k = fmod(n, 2.) > .5 ? s : float3(0, 0, 1); float along = dot(c, u), side = dot(c, k), other = dot(c, cross(u, k)); float2 r = float2(length(float2(max(abs(along) - .12, 0.), side)) - .105, other); put(h, length(r) - .042, METAL, p); }
static Hit map(float3 p0, constant float *P) {
  Hit h = {p0.z + 2.6f, WALL, p0}; const int kind = int(P[KIND] + .5); float3 p = p0; p.yz = rot(P[PITCH]) * p.yz; p.xz = rot(P[YAW]) * p.xz; if (length(p0) > 16) return h;
  const float3 g = p - float3(0, P[GY], P[GZ]); const float gr = length(g.xy); const float disc_ = ext(gr - 2.40, g.z + .15, .15, .09); float body; int m = BODY;
  if (kind == STONE) { const float3 q = float3(-p.x * 10, p.y * 10, 11.5 - p.z * 10); const float d = outl(q.xy), f = -.8 - q.z, b = q.z - 23.8, C = .5857864; body = max(max(rb(d, f, 7.), rb(d, b, 5.5)), max(d + 7 * C + f, d + 5.5 * C + b) * .7071) / 10;
    const float cap = max(26 - length(q.xy), 17.4 - q.y); body = max(body, -(max(max(abs(q.z - 11.1) - .13, cap), -d - 1.0) / 10)); body = max(body, -(max(max(abs(cap) - .13, 11.1 - q.z), -d - 1.0) / 10)); // the seam of the cap
    for (int s = 0; s < 2; s++) { const float a0 = s ? 3.735 : 2.548; const float2 e = float2(cos(a0), sin(a0)); const float a = dot(q.xy, e), c = dot(q.xy, float2(-e.y, e.x)); const float key = ext(max(abs(c) - 3.4, abs(q.z - 7.8) - 1.75), a - 20, 40, .2); put(h, max(key, d - .9) / 10, BODY, p); }
    float3 n3 = q; const float ax = abs(q.x); const float top = 30.0 + pow(max(ax - 19, 0.), 1.25) * .95; put(h, (length(float2(q.y - top, q.z - 19.7)) * .62 - 1.25) / 10, CORD, p); (void)n3; }
  else if (kind == CAPSULE) { float2 q = float2(p.x, p.y - clamp(p.y, -1.75, 1.75)); body = ext(length(q) - 2.72, p.z, .98, .70); for (int i = -3; i <= 3; i++) body = max(body, -(length(p.xy - float2(i * .34, -3.15)) - .075) ); put(h, length(float2(length(p.yz - float2(4.62, 0)) - .30, p.x)) - .07, METAL, p); hung(h, p, 4.86, 0, true); }
  else if (kind == COIN) { const float r = length(p.xy); body = ext(r - 2.72, p.z, 1.25, .22); put(h, ext(abs(r - 2.93) - .24, p.z, 1.08, .2), KNIT, float3(atan2(p.x, p.y) * 3.1, p.z, r)); m = METAL; put(h, length(float2(length(p.yz - float2(3.42, 0)) - .30, p.x)) - .075, METAL, p); hung(h, p, 3.68, 0, false); }
  else if (kind == FIGURE) { body = ell(p - float3(0, .85, 0), float3(3.12, 2.92, 1.55)); body = smax(body, p.z - 1.12, .5); float3 q = p; q.x = abs(q.x); float lower = ell(p - float3(0, -2.75, 0), float3(1.95, 1.75, 1.25)); lower = smin(lower, seg(q, float3(1.45, -2.1, .15), float3(2.35, -3.25, .35)) - .46, .35); lower = smin(lower, ell(q - float3(.95, -4.25, .22), float3(.82, .56, .98)), .35); body = smin(body, lower, .42); m = SOFT;
    float3 l = q - float3(.02, 3.70, .25); l.xy = rot(.85) * l.xy; put(h, ell(l - float3(0, .66, 0), float3(.36, .72, .15)), LEAF, l); hung(h, p - float3(0, 0, -.5), 3.7, 0, false); }
  else if (kind == DROP) { float2 q = p.xy - float2(0, -.75); float r = length(q) - 3.02; float2 a = float2(abs(p.x), p.y); float2 n = float2(.836, .549); float cone = max(dot(a - float2(0, 4.75), n), .908 - p.y); r = min(r, cone); body = ext(r, p.z, 1.25, 1.0); body = smax(body, -(length(p.xy - float2(0, 3.72)) - .20), .15); put(h, length(float2(length(p.yz - float2(3.98, 0)) - .34, p.x)) - .06, METAL, p); hung(h, p, 4.28, 0, true); }
  else { float2 q = abs(p.xy + float2(0, .2)) - float2(3.05, 3.55); const float d2 = length(max(q + 1.9, 0.)) + min(max(q.x, q.y) + 1.9, 0.) - 1.9; body = ext(d2, p.z, 1.25, .9); const float gather = smoothstep(2.4, 3.5, p.y); body += .06 * gather * sin(p.x * 9); m = KNIT; put(h, length(float2(gr - 2.58, p.z - 1.23)) - .20, KNIT, float3(atan2(g.x, g.y) * 2.6, 7, 0)); for (float s : {-1., 1.}) put(h, length(float2(length(p.yz - float2(3.40, 0)) - .22, p.x - s * 1.0)) - .06, METAL, p); float3 k = p; k.x = abs(p.x) - 1.0; put(h, seg(k, float3(0, 3.6, 0), float3(3.9, 10.6, -.5)) - .125, CORD, p); }
  const float cutout = ext(gr - 2.45, g.z, .32, .02); body = max(body, -cutout); put(h, body, m, p); put(h, disc_, GLASS, g);
  if (kind == CAPSULE) put(h, length(float2(gr - 2.47, g.z - .0)) - .05, METAL, p);
  if (kind == STONE) put(h, length(float2(gr - 2.46, g.z + .02)) - .035, METAL, p);
  return h; }
static float3 normal(float3 p, constant float *P) { const float2 e = float2(1, -1) * .004; return normalize(e.xyy * map(p + e.xyy, P).d + e.yyx * map(p + e.yyx, P).d + e.yxy * map(p + e.yxy, P).d + e.xxx * map(p + e.xxx, P).d); }
static float shade(float3 p, float3 l, constant float *P) { float s = 1, t = .08; for (int i = 0; i < 36 && t < 9; i++) { const float d = map(p + l * t, P).d; s = min(s, .5 + .5 * d / (.17 * t)); if (s < 0) break; t += clamp(d * .8, .05, .5); } s = max(s, 0.); return s * s * (3 - 2 * s); }
static float open(float3 p, float3 n, constant float *P) { float o = 0, w = 1; for (int i = 1; i <= 5; i++) { const float t = .16 * i * (1 + .25 * i); o += w * max(0., t - map(p + n * t, P).d); w *= .55; } return clamp(1 - .55 * o, 0., 1.); }
static float3 studio(float3 r, float soft) { float3 c = mix(float3(.16, .15, .14), float3(.62, .62, .62), smoothstep(-.7, 1., r.y)); float3 w = normalize(float3(-.55, .55, .63)), u = normalize(cross(float3(0, 1, 0), w)), v = cross(w, u); float2 k = float2(dot(r, u), dot(r, v)) / max(dot(r, w), .01); c += float3(1, .97, .93) * 2.6 * (dot(r, w) > 0) * smoothstep(.40 + soft, .34 - soft * .8, max(abs(k.x) * .8, abs(k.y))); c += float3(.9, .95, 1) * .9 * smoothstep(.86 - soft, .97, dot(r, normalize(float3(.92, .08, .22)))); return c; }
static float3 seen(float3 o, float3 v, constant float *P, texture2d<float> screen) {
  float t = 24; Hit h; for (int i = 0; i < 170 && t < 60; i++) { h = map(o + v * t, P); if (h.d < .0015) break; t += h.d * .72; }
  const float3 p = o + v * t; float3 n = normal(p, P); const float3 key = normalize(float3(-.50, .62, .72)); const float occ = open(p, n, P); const int kind = int(P[KIND] + .5); float3 c = .5; float gloss = .04, soft = .3, wrap = .15;
  if (h.m == WALL) { c = float3(.66, .63, .585); gloss = 0; }
  else if (h.m == METAL) { c = kind == COIN ? float3(.86, .68, .42) : float3(.84, .84, .85); const float3 r = reflect(v, n); return c * (studio(r, .12) * .85 + .04) * (.35 + .65 * occ) * (.45 + .55 * shade(p + n * .03, key, P)); }
  else if (h.m == CORD) { c = kind == FIGURE ? float3(.55, .50, .42) : float3(.045, .032, .026); c *= .75 + .5 * noise(h.q * 14); gloss = .02; }
  else if (h.m == LEAF) { c = float3(.17, .40, .14); wrap = .5; }
  else if (h.m == GLASS) { const float2 g = h.q.xy; const float R = length(g); float3 e = 0; if (R < 2.33 && h.q.z > -.05) { constexpr sampler s(filter::linear); e = screen.sample(s, float2(.5 + g.x / 4.66, .5 - g.y / 4.66)).rgb; e = e * 1.7; } const float3 r = reflect(v, n); const float f = .035 + .9 * pow(1 - max(dot(n, -v), 0.), 5.); return float3(.004) + e + studio(r, .1) * f * .55; }
  else if (h.m == KNIT) { const float3 q = h.q; const bool collar = q.y == 7; c = kind == COIN ? float3(.10, .125, .115) : float3(.62, .50, .36); float a, b;
    if (kind == COIN) { a = sin(q.x * 13 + (fmod(floor(q.y * 5.2 + 50), 2.) > .5 ? 1.57 : -1.57)), b = sin(q.y * 32.7); } else if (collar) { a = sin(q.x * 15), b = .2; } else { a = abs(fract(q.x * 3.4) - .5) * 2, b = sin(q.y * 24 + a * 4.2); a = 1 - a * 1.2; }
    const float k = .5 + .25 * a + .25 * b; c *= .55 + .75 * k; c *= .9 + .25 * noise(p * 26); gloss = 0; wrap = .35; n = normalize(n + .16 * float3(a, b, 0)); }
  else if (h.m == SOFT) { c = float3(.40, .60, .46); c = mix(c, float3(.80, .87, .78), smoothstep(.25, -.25, length((p.xy - float2(0, -2.8)) / float2(1.05, 1.15)) - .95) * .75 * step(0., p.z)); wrap = .5; gloss = .03; soft = .4; c *= .94 + .1 * noise(p * 22); }
  else if (kind == STONE) { const float a = noise(h.q * 1.1 + 3), b = noise(h.q * 9), d = noise(h.q * 38); c = mix(float3(.070, .078, .080), float3(.155, .160, .158), a * .6 + b * .25) * (.80 + .4 * d); const float vein = abs(noise(h.q * float3(.55, .9, .7) + 9) - .5); c = mix(c, float3(.36, .36, .345), .38 * smoothstep(.013, .002, vein)); gloss = .035; soft = .3; n = normalize(n + .05 * (float3(noise(h.q * 30), noise(h.q * 30 + 7), noise(h.q * 30 + 15)) - .5)); }
  else if (kind == CAPSULE) { c = float3(.83, .81, .775); gloss = .05; soft = .2; }
  else if (kind == DROP) { const float3 r = reflect(v, n); const float nv = max(dot(n, -v), 0.); const float glow = pow(1 - nv, 1.4); c = mix(float3(.05, .27, .20), float3(.30, .78, .58), glow); const float k = max((dot(n, key) + .7) / 1.7, 0.); return c * (.35 + 1.0 * k * mix(.45, 1., shade(p + n * .03, key, P))) * (.5 + .5 * occ) + float3(.10, .36, .26) * smoothstep(3.6, 2.4, length(p.xy - float2(0, -.75))) * .35 + studio(r, .05) * (.05 + .75 * pow(1 - nv, 5.)); }
  const float k = max((dot(n, key) + wrap) / (1 + wrap), 0.), sh = k > 0 ? shade(p + n * .03, key, P) : 0; const float3 r = reflect(v, n); const float nv = max(dot(n, -v), 0.);
  return c * (float3(1, .965, .91) * 1.28 * k * mix(.05, 1., sh) + mix(float3(.17, .155, .14), float3(.33, .34, .36), n.y * .5 + .5) * occ) + studio(r, soft) * (gloss + .35 * gloss / .05 * pow(1 - nv, 5.)) * occ; }
kernel void draw(texture2d<float, access::read_write> out [[texture(0)]], texture2d<float> screen [[texture(1)]], constant float *P [[buffer(0)]], constant uint2 &pass [[buffer(1)]], uint2 at [[thread_position_in_grid]]) {
  const float2 size = float2(out.get_width(), out.get_height()); const uint i = pass.x, n = pass.y; const float2 j = float2(fract((i + .5) * .7548776662), fract((i + .5) * .5698402910)); float2 xy = (float2(at) + j) / size - .5; xy.y = -xy.y;
  const float3 eye = float3(0, P[CY] + .5, 38), to = normalize(float3(xy.x * P[SPAN], P[CY] + xy.y * P[SPAN], 0) - eye); float3 c = seen(eye, to, P, screen); c *= .50; c = c * (2.51 * c + .03) / (c * (2.43 * c + .59) + .14); float4 was = i ? out.read(at) : 0; out.write(was + float4(clamp(c, 0., 1.), 1) / float(n), at); }
