// Cauta's figure, a small plush toy: its shape as distances, soft pile, and a little studio of light. One picture for each set of numbers.
#include <metal_stdlib>
using namespace metal;
enum { WHO, BREATH, YAW, PITCH, ROLL, ARML, ARMR, LIDL, LIDR, SMILE, OPEN, WIDE, LOOKX, LOOKY, HOP, SQUASH, LEAN, FWDL, FWDR, GLOW,
       BASE, SECOND = 23, ACCENT = 26, BROWL = 29, BROWR, BROWS, EYE, APART, BLUSH, HEADW, HEADH, BODYW, BODYH, PILE, CROOKED, LIDTILT, STEP, SPAN, CX, CY, ELBOWL, ELBOWR, SIT, DEPTH, CHAIR, CLOTHS, COUNT = CLOTHS + 3 };
enum { CAUTA, ROMANTIC, FUNNY, STRICT, COACH, CHILL, ATTITUDE, WISE };
enum { FUR, BELLY, BEAD, KNIT, METAL, LEAF, LAMP, GLASS, CLOTH, LID, BROW, FELT, HORN, SEAT, WOOD };
struct Hit { float d; int m; float3 q; };
constant float PI = 3.14159265;
static float3 col(constant float *P, int i) { float3 c = float3(P[i], P[i + 1], P[i + 2]); c = c * c * (.3 * c + .7); return mix(float3(dot(c, float3(.3, .6, .1))), c, .86); } // to linear light, about
static float2x2 rot(float a) { float c = cos(a), s = sin(a); return float2x2(c, s, -s, c); }
static float smin(float a, float b, float k) { float h = max(k - abs(a - b), 0.) / k; return min(a, b) - h * h * k * .25; }
static float ell(float3 p, float3 r) { float a = length(p / r), b = length(p / (r * r)); return a * (a - 1) / max(b, 1e-4); }
static float cone(float3 p, float3 a, float3 b, float r1, float r2) { float3 u = b - a, v = p - a; float t = clamp(dot(v, u) / dot(u, u), 0., 1.); return length(v - u * t) - mix(r1, r2, t); }
static float torus(float3 p, float R, float r) { return length(float2(length(p.xz) - R, p.y)) - r; }
static float box(float3 p, float3 b, float r) { float3 q = abs(p) - b + r; return length(max(q, 0.)) + min(max(q.x, max(q.y, q.z)), 0.) - r; }
static float hash(float3 p) { p = fract(p * float3(.1031, .1030, .0973)); p += dot(p, p.yxz + 33.33); return fract((p.x + p.y) * p.z); }
static float noise(float3 p) { float3 i = floor(p), f = fract(p); f = f * f * (3 - 2 * f);
  return mix(mix(mix(hash(i), hash(i + float3(1, 0, 0)), f.x), mix(hash(i + float3(0, 1, 0)), hash(i + float3(1, 1, 0)), f.x), f.y),
             mix(mix(hash(i + float3(0, 0, 1)), hash(i + float3(1, 0, 1)), f.x), mix(hash(i + float3(0, 1, 1)), hash(i + float3(1, 1, 1)), f.x), f.y), f.z); }
static void put(thread Hit &h, float d, int m, float3 q) { if (d < h.d) { h.d = d; h.m = m; h.q = q; } }

static float3 inBody(float3 p, constant float *P) {
  p.y -= P[HOP]; p.y += 1.08; p.xy = rot(P[LEAN]) * p.xy; float s = P[SQUASH]; p.y /= s; p.xz *= sqrt(s); p.y -= 1.08; return p; }
static float3 inHead(float3 p, constant float *P) {
  p -= float3(0, -.08, 0); p.xy = rot(P[ROLL]) * p.xy; p.yz = rot(P[PITCH]) * p.yz; p.xz = rot(-P[YAW]) * p.xz; return p - float3(0, .50, 0); }
static float headOnly(float3 h, constant float *P) { // wide at the cheeks, a little narrower on top
  float w = P[HEADW], t = P[HEADH]; float3 r = float3(w, t, w * .86);
  float3 q = h; q.x *= 1 + .16 * smoothstep(-.1, .6, h.y); return ell(q, r) * .92; }
static float front(float2 xy, constant float *P) { // where the face's surface is
  float w = P[HEADW], t = P[HEADH], x = xy.x * (1 + .16 * smoothstep(-.1, .6, xy.y)); return w * .86 * sqrt(max(0., 1 - x * x / (w * w) - xy.y * xy.y / (t * t))); }

static Hit map(float3 world, constant float *P) {
  const int who = int(P[WHO] + .5); Hit h = {1e3, FUR, world};
  if (P[CHAIR] > 0) { // a small soft armchair that stands behind it
    const float3 c = world - float3(0, -1.10, -P[CHAIR]); float3 a = float3(abs(c.x), c.yz); float3 k = c - float3(0, .62, -.56); k.yz = rot(-.14) * k.yz; k.x *= 1 - .16 * k.y;
    float soft = box(c - float3(0, .27, -.06), float3(.50, .105, .50), .10); soft = smin(soft, box(k, float3(.70, .66, .125), .12), .05); soft = smin(soft, box(a - float3(.60, .37, -.10), float3(.115, .20, .46), .112), .05); put(h, soft, SEAT, c);
    put(h, cone(a, float3(.46, .17, .30), float3(.50, .0, .34), .040, .026), WOOD, c); put(h, cone(a, float3(.46, .17, -.44), float3(.50, .0, -.50), .040, .026), WOOD, c); }
  world.z += P[DEPTH];
  float3 p = inBody(world, P); const float breath = P[BREATH];
  // body: a pear, two short legs, two soft arms
  float bw = P[BODYW] + .012 * breath, bh = P[BODYH];
  float3 b = p - float3(0, -.50, 0); b.x *= 1 + .22 * smoothstep(-.2, .5, b.y);
  float body = ell(b, float3(bw, bh, bw * .86));
  float3 s = float3(abs(p.x), p.yz);
  const float apart = .10 * P[SIT]; { const float a = 1.16 * P[SIT] + (p.x > 0 ? 1 : -1) * P[STEP]; if (a != 0) { const float3 hip = float3(.205, -.74, .02); s -= hip; s.xz = rot(.34 * P[SIT]) * s.xz; s.yz = rot(a) * s.yz; s.y += apart; s += hip; } } // sitting: its legs lie forward. Walking: one after the other
  float legs = cone(s, float3(.205, -.72, 0), float3(.225, -.945, .02), .175, .165); legs = smin(legs, ell(s - float3(.235, -.985, .09), float3(.175, .115, .225)), .08);
  body = smin(body, legs, .09 - .055 * P[SIT]); if (P[SIT] < .01) body = max(body, -(p.y + 1.10));
  float arms = 1e3;
  for (int i = 0; i < 2; i++) { const float side = i ? 1 : -1, a = P[ARML + i], f = P[FWDL + i], e = P[ELBOWL + i];
    float3 at = float3(side * (bw - .125), -.30, .02), d = float3(side * sin(a) * cos(f), -cos(a) * cos(f), sin(f)), el = at + d * .25;
    float a2 = a + e; float3 d2 = float3(side * sin(a2) * cos(f), -cos(a2) * cos(f), sin(f) + .25 * abs(sin(e))); d2 = normalize(d2);
    arms = min(arms, smin(cone(p, at, el, .110, .112), cone(p, el, el + d2 * .20, .112, .124), .05)); }
  float fur = smin(body, arms, .075);
  float3 q = inHead(p, P); float head = headOnly(q, P);
  if (who == ROMANTIC || who == STRICT || who == ATTITUDE || who == WISE) { // a soft tip, like that of a drop, that falls to one side
    const float to = who == ROMANTIC ? -1 : 1, tall = who == STRICT ? .10 : who == WISE ? .19 : .17; float3 l = q - float3(0, P[HEADH] - .07, 0); const float lean = to * (who == STRICT ? .02 : .13);
    float tip = smin(cone(l, float3(0), float3(lean * .45, tall * .75, 0), .15, .075), cone(l, float3(lean * .45, tall * .75, 0), float3(lean * 1.15, tall * 1.02, 0), .075, .042), .05); head = smin(head, tip, .13); }
  const bool onHead = head < fur; put(h, smin(fur, head, .07), FUR, onHead ? q + float3(0, 7, 0) : p);
  if (h.d > 1.2) return h;
  // eyes: beads that sit in the pile, and lids of its own fabric
  const float ex = P[APART], ey = .015, r = P[EYE];
  for (int i = 0; i < 2; i++) { const float side = i ? 1 : -1, big = who == FUNNY ? (i ? .90 : 1.12) : 1, R = r * big; float3 c = float3(side * ex, ey, 0); c.z = front(c.xy, P) + .012 - R * .45;
    if (P[LIDL + i] > .93) continue; // closed: a line in its face, see look()
    float3 e = q - c; put(h, ell(e, float3(R, R * 1.14, R * .92)), BEAD, float3(e.x, e.y, e.z) / R);
    const float lid = min(P[LIDL + i], .84); if (lid > .01) { const float tilt = P[LIDTILT] * -side; float cut = R * 1.25 - lid * R * 2.45; float3 l = e; l.xy = rot(tilt) * l.xy; float shell = ell(e, float3(R, R * 1.14, R * .92) + .020); put(h, max(shell, cut - l.y) * .8, LID, q + float3(0, 7, 0)); }
    if (P[BROWS] > 0) { const float a = P[BROWL + i]; float3 o = float3(side * ex, ey + R * 1.14 + .085, 0); float3 k = q - o; k.xy = rot(-side * a) * k.xy; o.z = front(o.xy, P); k.z = q.z - o.z; put(h, cone(k, float3(-R * .85, 0, 0), float3(R * .85, 0, 0), .024 * P[BROWS], .024 * P[BROWS]), BROW, k); }
  }
  // the little lamp on its chest: Cauta's light
  { float3 l = p - float3(0, -.335, 0); const float z = bw * .86 * sqrt(max(0., 1 - pow(.165 / bh, 2.))); l.z -= z - .008; if (who != ROMANTIC && who != STRICT && who != CHILL && who != COACH) { put(h, ell(l, float3(.052, .052, .030)), LAMP, l); } }
  const float top = P[HEADH];
  if (who == CAUTA) { // a sprout with two leaves
    float3 l = q - float3(0, top - .02, 0); put(h, cone(l, float3(0, 0, 0), float3(.012, .17, 0), .021, .015), LEAF, l * 9);
    for (int i = 0; i < 2; i++) { const float side = i ? 1 : -1; float3 k = l - float3(.012, .165, 0); k.xy = rot(side * (i ? .66 : .86)) * k.xy; k.x *= side; const float len = i ? .165 : .130; k.x -= len * .95; k.y -= .30 * (len * len - k.x * k.x) / len * .35; k.yz = rot(-.38) * k.yz; k.z += 1.2 * k.y * k.y;
      const float u = clamp(k.x / len, -1., 1.), w = (i ? .082 : .066) * pow(max(0., 1 - u * u), .66) * (1 - .25 * u); const float leaf = length(float3(max(abs(k.x) - len, 0.), max(abs(k.y) - w, 0.), k.z)) - .010; put(h, leaf * .65, LEAF, float3(k.x, k.y, 0)); } }
  if (who == ROMANTIC) { // a scarf, and a heart that it holds
    float3 k = p - float3(0, -.10, 0); k.y += .05 * k.z; put(h, length(float2((length(k.xz * float2(1, 1.08)) - .335), k.y)) - .085, KNIT, float3(atan2(k.x, k.z), k.y, 0));
    float3 l = p - float3(0, -.50, bw * .86 + .075); float2 c = float2(abs(l.x), l.y + .105) / .205; // a heart, one unit high
    float two = c.y + c.x > 1 ? length(c - float2(.25, .75)) - .35355 : sqrt(min(dot(c - float2(0, 1), c - float2(0, 1)), dot(c - .5 * max(c.x + c.y, 0.), c - .5 * max(c.x + c.y, 0.)))) * sign(c.x - c.y); two *= .205;
    const float in = clamp(-two / .075, 0., 1.), thick = .062 * sqrt(max(0., 1 - (1 - in) * (1 - in))); const float heart = length(float2(max(two, 0.), max(abs(l.z) - thick, 0.))) - .012; put(h, heart * .55, FELT, l); }
  if (who == FUNNY) { // a pompom on a spring
    float3 l = q - float3(.02, top - .03, 0); l.xy = rot(.20) * l.xy; float3 w = l; w.x -= .030 * sin(l.y * 17); put(h, cone(w, float3(0), float3(0, .12, 0), .020, .015) * .8, BROW, l); put(h, length(l - float3(-.01, .18, 0)) - .076, FELT, l); }
  if (who == STRICT) { // a neat collar and a tie, and a parting
    float3 k = p - float3(0, -.105, 0); const float open_ = .075 * smoothstep(.24, .0, abs(k.x)) * step(0., k.z); float ring = length(k.xz * float2(1, 1.06)) - .345 - .22 * (-k.y); put(h, max(max(abs(ring) - .016, abs(k.y + open_ * .9) - .062 - .3 * open_), .024 - abs(k.x) - (k.z < 0 ? 1. : 0.) - max(0., k.y) * -.6) * .7, CLOTH, k);
    float3 l = p - float3(0, -.20, bw * .80); l.yz = rot(-.12) * l.yz; put(h, box(l, float3(.048, .038, .03), .018), FELT, l); float w = mix(.036, .070, clamp((-l.y - .03) / .26, 0., 1.)); if (l.y < -.27) w = max(.0, .070 - (-l.y - .27) * 1.1); put(h, box(l - float3(0, -.17, .012), float3(w, .155, .020), .012) * .8, FELT, l);
  }
  if (who == COACH) { // a band around its head, and a whistle
    float3 k = q - float3(0, .235, 0); k.yz = rot(-.10) * k.yz; const float w = P[HEADW], at = sqrt(max(0., 1 - pow(.235 / top, 2.))); const float e = length(k.xz / float2(w * at * .955, w * .86 * at)); put(h, box(float3((e - 1) * w * at * .85, k.y, 0), float3(.030, .066, 1), .026), KNIT, float3(atan2(k.x, k.z), k.y, 1));
    float3 c = p - float3(0, -.17, 0); c -= float3(0, -.10, .11); c.yz = rot(-.66) * c.yz; put(h, length(float2(length(c.xz * float2(1.12, .92)) - .372, c.y)) - .014, FELT, c);
    float3 l = p - float3(-.02, -.505, bw * .86 + .040); put(h, smin(ell(l, float3(.062, .062, .042)), box(l - float3(.065, .036, 0), float3(.062, .024, .030), .012), .015), METAL, l); }
  if (who == CHILL) { // headphones
    float3 k = q; const float w = P[HEADW] * .97; float band = length(float2(length(k.xy * float2(1, w / (top + .05))) - w - .035, k.z + .02)); band = max(length(float2(max(abs(length(k.xy * float2(1, w / (top + .055))) - w - .03) - .014, 0.), max(abs(k.z + .02) - .045, 0.))) - .012, -(k.y - .02)); put(h, band * .85, CLOTH, k);
    float3 e = float3(abs(q.x) - P[HEADW] - .015, q.y - .0, q.z + .02); float cup = length(float2(max(length(e.yz) - .135, 0.), max(abs(e.x) - .036, 0.))) - .034; put(h, cup, CLOTH, k); float ring = length(float2(max(length(e.yz) - .085, 0.), max(abs(e.x - .062) - .008, 0.))) - .012; put(h, ring, METAL, k); }
  if (who == ATTITUDE) { // sunglasses pushed up, and a swept tuft
    float3 k = q; k.yz = rot(.50) * k.yz; const float z = P[HEADW] * .86; for (int i = 0; i < 2; i++) { const float side = i ? 1 : -1; float3 l = k - float3(side * .150, .175, z * .985); l.xz = rot(side * .30) * l.xz; put(h, length(float2(max(length(l.xy * float2(.92, 1.06)) - .098, 0.), max(abs(l.z) - .008, 0.))) - .016, GLASS, l); }
    put(h, cone(k, float3(-.045, .195, z + .012), float3(.045, .195, z + .012), .018, .018), METAL, k);
    float3 a = float3(abs(k.x), k.yz); put(h, cone(a, float3(.250, .20, z * .95), float3(P[HEADW] * .97, .16, .06), .015, .015), METAL, k); }
  if (who == WISE) { // round glasses, and brows of white
    for (int i = 0; i < 2; i++) { const float side = i ? 1 : -1; float3 c = float3(side * ex, ey, 0); c.z = front(c.xy, P) + .072; float3 l = q - c; l.xz = rot(side * .30) * l.xz; put(h, length(float2(length(l.xy) - r * 1.95, l.z)) - .0135, METAL, l); }
    float3 b2 = q - float3(0, ey + .02, front(float2(0, ey), P) + .085); put(h, cone(float3(abs(b2.x), b2.y + 1.5 * b2.x * b2.x, b2.z), float3(0), float3(ex - r * 1.90, 0, 0), .0125, .0125), METAL, b2);
    float3 a = float3(abs(q.x), q.yz); const float ax = ex + r * 1.80; put(h, cone(a, float3(ax, ey + .03, front(float2(ax, ey), P) + .03), float3(P[HEADW] * .99, .06, .05), .011, .011), METAL, q); }
  return h; }

static float3 normal(float3 p, constant float *P) { const float2 e = float2(1, -1) * .0022; return normalize(e.xyy * map(p + e.xyy, P).d + e.yyx * map(p + e.yyx, P).d + e.yxy * map(p + e.yxy, P).d + e.xxx * map(p + e.xxx, P).d); }
static float shade(float3 p, float3 l, constant float *P) { float s = 1, t = .05; for (int i = 0; i < 20 && t < 1.6; i++) { const float d = map(p + l * t, P).d; s = min(s, .5 + .5 * d / (.16 * t)); if (s < 0) break; t += clamp(d, .03, .14); } s = max(s, 0.); return s * s * (3 - 2 * s); }
static float open(float3 p, float3 n, constant float *P) { float o = 0, w = 1; for (int i = 1; i <= 5; i++) { const float t = .045 * i * (1 + .25 * i); o += w * max(0., t - map(p + n * t, P).d); w *= .62; } return clamp(1 - 1.55 * o, 0., 1.); }
static float3 studio(float3 r) { // what a shiny thing sees: a large soft window, a strip of light, dark all around
  float3 c = mix(float3(.010, .011, .013), float3(.055, .058, .066), smoothstep(-.4, 1., r.y));
  float2 a = float2(dot(r, normalize(float3(.78, 0, .62))), dot(r, normalize(float3(-.30, .86, -.42)))); // the window, up and left
  float3 w = normalize(float3(-.50, .62, .60)); float3 u = normalize(cross(float3(0, 1, 0), w)), v = cross(w, u); float2 k = float2(dot(r, u), dot(r, v)) / max(dot(r, w), .01); (void)a;
  c += float3(1.0, .97, .92) * 3.4 * (dot(r, w) > 0) * smoothstep(.36, .26, max(abs(k.x), abs(k.y)));
  c += float3(.60, .76, 1.0) * .8 * smoothstep(.90, .97, dot(r, normalize(float3(.86, .05, .30)))); return c; }

static float mouth(float2 m, constant float *P, thread float &inside) { // how far a point of the face is from the line of its mouth
  inside = 1; const float w = P[WIDE], s = P[SMILE]; m.x -= 0; m = rot(-P[CROOKED]) * m; const float x = clamp(m.x, -w, w), u = x / w; const float line = -s * (1 - u * u);
  float d = length(float2(m.x - x, (m.y - line) / sqrt(1 + pow(2 * s * u / w, 2.)))); 
  if (P[OPEN] > .004) { const float low = line - P[OPEN] * sqrt(max(0., 1 - u * u)); const float in = max(max(m.y - line, low - m.y), abs(m.x) - w); inside = in; if (in < 0) d = 0; else d = min(d, length(float2(m.x - x, m.y - low))); } return d; }

static float3 light(float3 p, float3 n, float3 v, float3 c, float soft, float occ, constant float *P, float sheen) {
  const float3 key = normalize(float3(-.52, .72, .62)), rimR = normalize(float3(.86, .28, -.50)), rimL = normalize(float3(-.82, .30, -.62));
  const float k = (dot(n, key) + soft) / (1 + soft), sh = k > 0 ? shade(p + n * .02, key, P) : 0; const float nv = max(dot(n, v), 0.);
  float3 sum = c * float3(1.0, .955, .89) * 1.62 * max(k, 0.) * mix(.06, 1., sh);
  sum += c * mix(float3(.085, .075, .080), float3(.20, .22, .26), n.y * .5 + .5) * occ * 1.15; // the room
  sum += c * float3(.95, .97, 1.0) * .15 * max(dot(n, normalize(float3(.35, .05, .93))), 0.) * occ; // a soft one from the front
  sum += c * c * .16 * (1 - occ); // light that goes through the cloth
  const float edge = pow(1 - nv, 2.6);
  sum += (c * .65 + .20) * float3(.78, .88, 1.0) * (1.5 * max(dot(n, rimR) + .15, 0.) + .85 * max(dot(n, rimL) + .15, 0.)) * edge * sheen * occ; return sum; }

static float4 look(float3 o, float3 v, constant float *P, float seed) {
  const float pile = P[PILE]; float t = 4.2; Hit h; bool hit = false; const float end = P[CHAIR] > 0 || P[DEPTH] > 0 ? 12.5 : 8.2;
  for (int i = 0; i < 110 && t < end; i++) { h = map(o + v * t, P); const float thick = h.m == FUR ? pile : 0; if (h.d < thick + .0008) { hit = true; break; } t += max((h.d - thick) * .85, .0012); }
  if (!hit) return 0;
  float3 base = col(P, BASE), second = col(P, SECOND), accent = col(P, ACCENT);
  if (h.m == FUR) { // through the pile
    float4 sum = 0; const float step = pile / 11; float3 n = normal(o + v * t, P); const float3 q0 = h.q; const float occ = open(o + v * t, n, P);
    float3 lit = -1; float a = 0; const int who = int(P[WHO] + .5);
    for (int i = 0; i < 110 && a < .985; i++) { const float3 p = o + v * t; const Hit g = map(p, P);
      if (g.m != FUR && g.d < .001) { // something lies in it
        float4 r; h = g; float3 m = normal(p, P); (void)m; break; }
      if (g.d > pile * 1.02) { t += max(step, (g.d - pile) * .8); if (g.d > pile * 6 && i > 3) { // out at the other side: go on
            for (int j = 0; j < 50 && t < end; j++) { h = map(o + v * t, P); if (h.d < (h.m == FUR ? pile : 0) + .001) break; t += max((h.d - (h.m == FUR ? pile : 0)) * .85, .0015); } if (t >= end) return sum; n = normal(o + v * t, P); lit = -1; } h = g; continue; }
      h = g; const float deep = clamp(g.d / pile, 0., 1.); float3 r = g.q - n * g.d + float3(.25, -.55, .1) * g.d * (.5 + noise(g.q * 7)); // it lies down a little
      const float s = .50 * noise(r * 92) + .50 * noise(r * 171 + 5); const float lie = .80 + .34 * noise(g.q * 4.2);
      float much = smoothstep(deep * .74 / lie, deep * .74 / lie + .24, s); if (g.d < pile * .06) much = 1;
      if (much > .01) {
        if (lit.x < 0) lit = light(p, normalize(n + .10 * (float3(noise(g.q * 23), noise(g.q * 23 + 9), noise(g.q * 23 + 17)) - .5)), -v, 1, .42, occ, P, 1.0);
        const bool head = g.q.y > 4; float3 q = head ? g.q - float3(0, 7, 0) : g.q; float3 c = base;
        if (!head) { const float belly = smoothstep(.12, -.05, length((q.xy - float2(0, -.52)) / float2(1, 1.12)) - P[BODYW] * .58) * smoothstep(0., .12, q.z); c = mix(c, second, belly * .34); c = mix(c, base * .86, .5 * smoothstep(-.93, -1.02, q.y));
          if (P[SIT] > .3) { float3 s = float3(abs(q.x), q.yz); const float3 hip = float3(.205, -.74, .02); s -= hip; s.xz = rot(.34 * P[SIT]) * s.xz; s.yz = rot(1.16 * P[SIT] + (q.x > 0 ? 1 : -1) * P[STEP]) * s.yz; s.y += .10 * P[SIT]; s += hip; // the soles of its feet
            const float pad = smoothstep(.105, .075, length((s.xz - float2(.235, .10)) * float2(1, .82))) * smoothstep(-1.035, -1.06, s.y); c = mix(c, second, pad * .75 * P[SIT]); c *= 1 - .25 * P[SIT] * smoothstep(.02, .0, abs(s.y + .80)) * smoothstep(.0, .3, q.z); } }
        else if (q.z > 0) { // its face: lighter around the eyes, warm cheeks, and the mouth
          const float mask = smoothstep(.10, -.06, length((q.xy - float2(0, -.075)) / float2(1.36, 1.)) - .285); c = mix(c, second, mask * .56);
          const float2 k = float2(abs(q.x) - P[APART] - .105, q.y + .135); c = mix(c, mix(c, float3(.92, .20, .16), .62), P[BLUSH] * exp(-dot(k, k) * 95));
          for (int i = 0; i < 2; i++) if (P[LIDL + i] > .93) { const float R = P[EYE] * .98, x = q.x - (i ? 1 : -1) * P[APART], in_ = clamp(x, -R, R), u = in_ / R, y = q.y + .030 + .036 * (1 - u * u); const float line = smoothstep(.0165, .0085, length(float2(x - in_, y / sqrt(1 + .85 * u * u)))); c = mix(c, float3(.030, .014, .014), line); if (line > .5) much = max(much, .8); }
          float in; const float d = mouth(q.xy - float2(0, -.150), P, in); 
          if (in < 0) { const float2 g2 = q.xy - float2(0, -.150 - P[SMILE] - P[OPEN] * .95); c = mix(float3(.055, .012, .014), float3(.62, .13, .13), smoothstep(.075, .045, length(g2 * float2(.8, 1.1)))); much = 1; } else { const float line = smoothstep(.0165, .0085, d); c = mix(c, float3(.030, .014, .014), line); if (line > .5) much = max(much, .8); } }
        else { c = mix(c, base, 1); if (abs(q.x) > P[HEADW] * .8) c = mix(c, second, 0); }
        c *= .93 + .12 * hash(floor(r * 92)); const float root = mix(.74, 1.05, smoothstep(0., .75, deep + .15));
        const float take = much * min(1., 1.5 * step / pile * 5) * (1 - a); sum.rgb += c * lit * root * take; a += take; }
      if (g.d < 0) { a = 1; break; } t += step; }
    if (h.m == FUR || a > .97) { sum.a = max(a, sum.a); (void)who; (void)q0; if (a > .97) return float4(sum.rgb, 1); }
    // the rest of the way ends on something hard
    for (int i = 0; i < 40; i++) { h = map(o + v * t, P); if (h.d < .001) break; t += max(h.d * .9, .001); if (t > end) return float4(sum.rgb, a); }
    base = col(P, BASE); float3 p = o + v * t, m = normal(p, P); float3 c = h.m == BEAD ? float3(.01) : h.m == FUR ? base * .5 : accent; return float4(sum.rgb + (1 - a) * light(p, m, -v, c, .2, open(p, m, P), P, .5), 1); }
  const float3 p = o + v * t; float3 n = normal(p, P); const float occ = open(p, n, P); const float3 r = reflect(v, n); const float nv = max(dot(n, -v), 0.), fresnel = pow(1 - nv, 5.); float3 c;
  if (h.m == BEAD) { const float2 e = h.q.xy - float2(P[LOOKX], P[LOOKY]) * .30; const float far = length(e); float3 iris = mix(float3(.006), accent * .20 + float3(.030, .016, .008), smoothstep(-.10, -.85, e.y)); c = mix(float3(.004), iris, smoothstep(.40, .52, far) * smoothstep(.98, .80, far)); c = light(p, n, -v, c, .3, 1, P, .1) + studio(r) * (.055 + .9 * fresnel);
    const float2 s1 = h.q.xy - float2(-.30, .38) - float2(P[LOOKX], P[LOOKY]) * .10, s2 = h.q.xy - float2(.30, -.34); c += 2.6 * smoothstep(.255, .205, length(s1)) + .30 * smoothstep(.12, .06, length(s2)); }
  else if (h.m == METAL) { c = mix(float3(.95, .74, .42), float3(.90, .92, .95), int(P[WHO] + .5) == WISE || int(P[WHO] + .5) == COACH ? 0. : 1.); c = c * (studio(r) * 1.2 + studio(normalize(r + n * .7)) * .5 + .06) * (.4 + .6 * occ) + c * .22 * max(dot(n, normalize(float3(-.5, .7, .6))), 0.) * shade(p + n * .02, normalize(float3(-.52, .72, .62)), P); }
  else if (h.m == GLASS) { const bool rim = length(h.q.xy * float2(.92, 1.06)) > .096; c = rim ? float3(.012) : mix(accent * .14, accent * .55, smoothstep(.08, -.09, h.q.y)); c = light(p, n, -v, c, .2, occ, P, .3) + studio(r) * (.10 + .8 * fresnel); }
  else if (h.m == LAMP) { const float g = P[GLOW]; c = mix(second * .5, float3(.10, .80, .36), g) * (.35 + 1.1 * g) * (.55 + .6 * nv) + studio(r) * .05; }
  else { c = h.m == KNIT || h.m == FELT ? accent : h.m == LID ? mix(base, second, .45) * .74 : h.m == BROW ? mix(base * .28, accent * .30, .35) : h.m == LEAF ? accent : h.m == CLOTH ? mix(accent, float3(.93, .92, .90), int(P[WHO] + .5) == STRICT ? 1. : 0.) : accent;
    float sheen = .7;
    if (h.m == KNIT) { const bool band = h.q.z > .5; const float a = h.q.x * (band ? 17 : 15), y = h.q.y * (band ? 1 : 1); const float rib = band ? .5 + .5 * cos(a * 6.283 / 1.6) : .5 + .5 * cos(a * 3.9 + y * 42); c *= .72 + .36 * rib; if (band && abs(y) < .018) c = mix(c, float3(.95, .93, .88), .92); n = normalize(n + .18 * (rib - .5) * cross(n, float3(0, 1, 0))); }
    if (h.m == SEAT) { const float3 k = float3(P[CLOTHS], P[CLOTHS + 1], P[CLOTHS + 2]); c = k * k * (.3 * k + .7); c *= .80 + .34 * noise(h.q * 46) * noise(h.q * 21 + 3) + .14 * noise(h.q * 90); sheen = .55; } // rough, woven loops
    if (h.m == WOOD) { c = float3(.16, .085, .045) * (.8 + .4 * noise(h.q * float3(60, 8, 60))); sheen = .3; }
    if (h.m == LEAF) { c *= .82 + .35 * smoothstep(.004, .02, abs(h.q.y)) ; sheen = .4; }
    if (h.m == LID || h.m == FELT || h.m == BROW) c *= .86 + .26 * noise(h.q * 90);
    c = light(p, n, -v, c, h.m == LEAF ? .5 : .30, occ, P, sheen) + (h.m == CLOTH || h.m == LEAF ? studio(normalize(r + n * .5)) * .035 : 0); }
  return float4(c, 1); }

kernel void draw(texture2d<float, access::read_write> out [[texture(0)]], constant float *P [[buffer(0)]], constant uint2 &pass [[buffer(1)]], uint2 at [[thread_position_in_grid]]) {
  const float2 size = float2(out.get_width(), out.get_height()); const uint i = pass.x, n = pass.y;
  const float2 j = float2(fract((i + .5) * .7548776662), fract((i + .5) * .5698402910)); float2 xy = (float2(at) + j) / size - .5; xy.y = -xy.y;
  const float3 eye = float3(P[CX], P[CY] + .22, 6.2), to = normalize(float3(P[CX] + xy.x * P[SPAN], P[CY] + xy.y * P[SPAN], 0) - eye);
  float4 c = look(eye, to, P, i); c.rgb = min(c.rgb, 6.); c.rgb = c.rgb * (2.51 * c.rgb * .62 + .03) / (c.rgb * .62 * (2.43 * c.rgb * .62 + .59) + .14) * .62; c = clamp(c, 0., 1.);
  float4 was = i ? out.read(at) : 0; out.write(was + c / float(n), at); }
