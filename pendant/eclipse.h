// Cauta's own sign, alive: a silver disc with a dark moon in front of it, as on the Mac and the iPhone (core/web/ring.js in Cauta: the same numbers).
// What it does is told by movement: the moon grows while you talk until only a thin ring is left, travels round while Cauta thinks, and stands in
// the middle while Cauta speaks, with a white light around that moves with the voice. Silver by itself, gold while you or Cauta speak, amber when it needs your yes.
#pragma once
#include "paint.h"
#include <vector>
#ifdef IRAM_ATTR
#define STAYS_QUICK __attribute__((noinline, optimize("O2"), section(".iram1.eclipse"))) // from the flash both cores would wait for its lines while pictures are carried through the big memory: the two share one way
#else
#define STAYS_QUICK
#endif
#define AT_ONCE __attribute__((always_inline)) // otherwise the compiler for the board makes a call of it, for every point

class Eclipse {
public:
  enum Mood { REST, LISTENS, THINKS, SPEAKS, ASKS, SLEEPS, SPINS, GLAD };
  static constexpr float R = .62f, UP = .82f, EDGE = .9f; // the disc in the shares of the sign; where the moon rests, up and to the right; where its light ends
  static constexpr int ROUND = 128; static constexpr float FLARE = .59f, THIN = 11; // thinner than this, every point of the metal is worked out
  struct Pose { float hole = .39f, away = .195f, turn = UP, corona = 0, warm = 0, loud = 0, flash = 0, size = 1; bool swings = false; float bends = 0; const float *wave = nullptr, *streak = nullptr; const uint16_t *metal = nullptr, *light = nullptr; }; // wave: how the voice bends the edge, by its angle, and bends the most of it; streak: how far the light reaches there. warm: 0 silver, 1 gold, 2 amber. metal, light: their colours, ready for the glass

  void wake() { now.hole = .605f; now.away = .012f; fast[0] = fast[1] = 0; now.flash = 1; } // totality, one diamond of light, then the moon moves off
  // look: where the moon turns to. air: how full a breath is, or less than 0. True: it looks different now
  bool go(float passed, Mood mood, float voice, float look, float size, float air = -1) {
    static constexpr struct { float hole, away, corona, speed, spin, warm; } ALL[] = {{.39f, .195f, 0, .4f, 0, 0}, {.5f, .06f, .42f, 1, 0, 1}, {.43f, .155f, .12f, 1, -2.8f, 0}, {.475f, 0, 1, 1, 0, 1}, {.44f, .12f, .5f, .6f, 0, 2}, {.575f, .035f, 0, .2f, 0, 0}, {.45f, .14f, .3f, 1, -11, 0}, {.42f, .165f, .45f, 1, 0, 0}};
    const auto &to = ALL[mood]; const float all = std::clamp(passed, 0.f, 200.f) / 1000; const bool rests = mood == REST || mood == SLEEPS;
    for (float left = all; left > 0; left -= .02f) { const float d = std::min(left, .02f), pull = now.flash > .12f ? 34 : 70, damp = 1.9f * sqrtf(pull), slow = rests ? .010f * sinf(time * 3.3f) : 0; // at rest it breathes a little
      fast[0] += ((to.hole + slow - now.hole) * pull - fast[0] * damp) * d; now.hole += fast[0] * d; fast[1] += ((to.away - slow * 1.4f - now.away) * pull - fast[1] * damp) * d; now.away += fast[1] * d;
      now.flash *= expf(-d * 1.9f); const float soft = 1 - expf(-d * 5); speed += (to.speed - speed) * soft; time += d * speed; spin += (to.spin - spin) * soft; hears += ((mood == LISTENS) - hears) * soft; // nothing begins or ends with a jerk
      now.turn += d * spin * (1 + .45f * sinf(now.turn - .6f)); if (to.spin == 0) { grip += (1 - grip) * soft; now.turn += near(look - now.turn) * (1 - expf(-d * 6 * grip)); } else grip = 0; }
    const float soon = 1 - expf(-all * 5), slowly = 1 - expf(-all * 3.5f); now.corona += ((air >= 0 ? .1f + .7f * air : to.corona) - now.corona) * soon; now.warm += (to.warm - now.warm) * slowly; if (fabsf(now.warm - to.warm) < .01f) now.warm = to.warm; now.turn = near(now.turn);
    now.loud += (voice - now.loud) * (1 - expf(-all * (voice > now.loud ? 26 : 9))); now.size = size;
    for (int i = 0; i < 4; i++) band[i] += (now.loud * (.55f + .45f * sinf(time * (3.1f + i * 1.7f) + i * 2)) - band[i]) * (1 - expf(-all * 20));
    if (now.corona < .01f && to.corona == 0 && air < 0) now.corona = 0; if (now.flash < .01f) now.flash = 0; if (now.loud < .01f) now.loud = 0;
    Pose one; one.hole = now.hole; one.away = now.away; one.turn = now.turn; one.corona = now.corona; one.warm = now.warm; one.loud = now.loud; one.flash = now.flash; one.size = size;
    one.hole += hears * now.loud * .055f; one.away *= 1 - hears * now.loud * .5f; one.hole = std::clamp(one.hole, .2f, .6f); one.away = std::clamp(one.away, 0.f, .24f); // the moon never leaves the disc by much
    auto fine = [](float x) { return int(lroundf(x)); }; const std::array<int, 8> is = {fine(one.hole * 700), fine(one.away * cosf(one.turn) * 700), fine(one.away * sinf(one.turn) * 700), fine(one.corona * 64), fine(one.warm * 32), fine(one.loud * 64), fine(one.flash * 64), fine(size * 400)};
    one.swings = one.loud > 0; if (is == drawn && one.corona == 0 && !one.swings) return false; drawn = is;
    if (one.swings || one.corona > 0) for (int i = 0; i <= ROUND; i++) { const float a = i * 2 * float(M_PI) / ROUND - float(M_PI);
      const float w = one.swings ? band[0] * wavy(2 * a + time * 2.1f) + .8f * band[1] * wavy(3 * a - time * 2.9f + 1) + .6f * band[2] * wavy(5 * a + time * 3.7f + 2) + .4f * band[3] * wavy(7 * a - time * 4.6f) : 0;
      wave[i] = w; one.bends = std::max(one.bends, w); streak[i] = std::max(0.f, .72f + .28f * wavy(9 * a + time * .7f) * wavy(4 * a - time * .45f) + .8f * w * one.loud); }
    if (const int tint = int(lroundf(now.warm * 32)); tint != inked) { inked = tint; blend(tint / 32.f, metal, light); }
    one.wave = wave; one.streak = streak; one.metal = metal; one.light = light; was = shown; shown = one; return true; }
  const Pose &pose() const { return shown; }
  // How far from its middle something may have changed with the last step, for a disc of this radius
  float reach(float r) const { auto one = [](const Pose &p) { return p.size * (p.corona > 0 || p.flash > 0 ? EDGE / R : 1 + .03f * p.swings); }; return r * std::max(one(was), one(shown)) + 2; }

  // The colours: how much of red, green and blue the metal and its light have
  struct Tone { float metal[3], light[3]; };
  static Tone tone(float warm) { static constexpr Tone ALL[] = {{{.985f, .995f, 1.01f}, {1, 1, 1}}, {{1.08f, .87f, .50f}, {1, .80f, .44f}}, {{1.10f, .74f, .36f}, {1, .62f, .26f}}}; const int i = std::clamp(int(warm), 0, 1); const float t = std::clamp(warm - i, 0.f, 1.f); Tone is; for (int k = 0; k < 3; k++) is.metal[k] = ALL[i].metal[k] + (ALL[i + 1].metal[k] - ALL[i].metal[k]) * t, is.light[k] = ALL[i].light[k] + (ALL[i + 1].light[k] - ALL[i].light[k]) * t; return is; }
  static constexpr int INKS = 784; // brightness in 512 steps and half as many beyond, and room for the sixteen turns that neighbours take
  static void blend(float warm, uint16_t *metal, uint16_t *light) { const Tone is = tone(warm); for (int i = 0; i < INKS; i++) for (int k = 0; k < 2; k++) { const float much = (i - 7.5f) / 512, *of = k ? is.light : is.metal; auto step = [&](int n, float one, int most) { return std::clamp(int(much * of[n] * 255 / one + .5f), 0, most); };
    (k ? light : metal)[i] = i < 16 ? 0 : __builtin_bswap16(uint16_t(step(0, 8.226f, 31) << 11 | step(1, 4.048f, 63) << 5 | step(2, 8.226f, 31))); } }
  static void paint(Canvas &c, const Pose &p, float x, float y, float r); // below

private:
  struct Shades { float deep[128]; std::array<float, 2> up[256]; // deep: how much an edge leans, by how far away it is. up: of a lean, its share of the length of one, and how much of it looks at you
    Shades() { for (int i = 0; i < 128; i++) deep[i] = powf(i / 127.f, 1.7f); for (int i = 0; i < 256; i++) { const float l = i / 255.f, z = .55f + sqrtf(1 - l), n = 1 / sqrtf(l + z * z); up[i] = {n, z * n}; } for (int i = 0; i < 130; i++) fall[i] = expf(1 - i / 16.f); blend(0, inks.data(), inks.data() + INKS); }
    std::vector<uint16_t> inks = std::vector<uint16_t>(2 * INKS);
    float fall[130]; AT_ONCE float falls(float x) const { const float at = (1 - x) * 16; if (at >= 128) return 0; const int i = std::max(int(at), 0); return fall[i] + (fall[i + 1] - fall[i]) * (at - i); } }; // e to the x, for x up to 1
  static const Shades &shades() { static const Shades all; return all; }
public: AT_ONCE static float root(float x) { float y = __builtin_bit_cast(float, 0x5F3759DF - (__builtin_bit_cast(uint32_t, x) >> 1)); y *= 1.5f - .5f * x * y * y; return y * (1.5f - .5f * x * y * y); } // 1 / sqrt, near enough: on this chip a root and a division each take as long as twenty multiplications
private:
  AT_ONCE static float angle(float x, float y) { const float a = fabsf(x), b = fabsf(y), z = std::min(a, b), k = z * z, t = z * (1 + k * (.16605f + k * (.0762f + k * .0718f))), u = b > a ? 1.5708f - t : t, v = x < 0 ? 3.14159f - u : u; return y < 0 ? -v : v; } // of a direction whose length is 1
  static float wavy(float x) { x *= 1 / (2 * float(M_PI)); x -= floorf_(x + .5f); const float y = x * (8 - 16 * fabsf(x)); return y + .225f * (y * fabsf(y) - y); } // a sine to a thousandth: eight hundred of them for a picture
  static float floorf_(float x) { const int i = int(x); return i - (x < i); }
  static float near(float a) { return a - 2 * float(M_PI) * roundf(a / (2 * float(M_PI))); }
  struct { float hole = .575f, away = .035f, turn = UP, corona = 0, warm = 0, loud = 0, flash = 0, size = 1; } now; float fast[2] = {}, band[4] = {}, time = 0, speed = .4f, spin = 0, hears = 0, grip = 1, wave[ROUND + 1] = {}, streak[ROUND + 1] = {}; Pose shown, was; std::array<int, 8> drawn = {}; int inked = -1; uint16_t metal[INKS], light[INKS];
};

STAYS_QUICK void Eclipse::paint(Canvas &c, const Pose &p, float x, float y, float r) {
    r *= p.size; const float unit = r / R, most = p.corona > 0 || p.flash > 0 ? EDGE * unit : r + (p.swings ? .032f * unit : 0) + 1; if (r < 2 || y + most < c.from || y - most >= c.to || x + most < c.left || x - most >= c.right) return;
    const Shades &s = shades(); const float mx = p.away * cosf(p.turn) * unit, my = p.away * sinf(p.turn) * unit, bx = r * cosf(p.turn), by = r * sinf(p.turn), hole = p.hole * unit, lit = 1 + .18f * p.loud, per = 1 / unit, down = -(13 - 5 * p.loud) * per, strong = p.corona * (.34f + .9f * p.loud), within = p.corona * .1f;
    const bool glows = p.corona > 0 || p.flash > 0, round = glows || p.swings; const Tone has = tone(p.warm); const uint16_t *const inkM = p.metal ? p.metal : s.inks.data(), *const inkL = p.light ? p.light : s.inks.data() + INKS;
    struct Node { float d1, d2, thin, u1, u2, v1, v2, k, halo, spark; int grey, light, flare; }; // how bright the metal, the light around it and the diamond upon it are there, 131072 is all
    // How bright the metal is, by how far it is away from both its edges and by how these lean
    auto metal_ = [=, &s](int t, float k, float u1, float u2, float v1, float v2) AT_ONCE {
      const float a = s.deep[127 - t], e = s.deep[t]; const auto &up = s.up[std::clamp(int((a * a + e * e - 2 * a * e * k) * 255), 0, 255)]; const float one = (a * u1 - e * u2) * up[0], two = (a * v1 - e * v2) * up[0] + .339f * up[1];
      const float key = std::clamp((one + .493f * up[1] + .25f) * .8f, 0.f, 1.f), rim = std::clamp((two - .35f) * 1.5385f, 0.f, 1.f); float grey = .24f + .66f * key * key * (3 - 2 * key) + .2f * rim * rim * (3 - 2 * rim);
      if (float h = one * .5787f + .864f * up[1]; h > .7f) { h *= h; h *= h; h *= h; grey += .3f * h * h * h; } return grey * lit; };
    const float FAR_ = r + .016f * unit * p.bends + 4, far8 = FAR_ * FAR_, far4 = (FAR_ + 11.4f) * (FAR_ + 11.4f); // beyond this from the middle: squares of 8 x 8, further down
    auto beyond = [=](int left, int band) AT_ONCE { const float a = left - x, b = band - y, h = a > 0 ? a : a < -8 ? a + 8 : 0, v = b > 0 ? b : b < -8 ? b + 8 : 0; return h * h + v * v > far8; };
    auto node = [=, &s, &p](float a, float b) AT_ONCE { // everything that changes softly is worked out only for the corners of squares of 4 x 4 points. a, b: from the middle, b upwards
      Node n; const float fx = a - mx, fy = b - my, aa = a * a + b * b + 1e-4f, ff = fx * fx + fy * fy + 1e-4f; if (aa > far4) { n.d1 = -99; n.d2 = 99; n.halo = n.spark = 0; n.light = n.flare = n.grey = 0; return n; } const float e = root(aa), o = root(ff), far = aa * e, to = ff * o, ex = a * e, ey = b * e, nx = fx * o, ny = fy * o; float wave = 0, streak = 0;
      if (round) { const float at = (angle(ex, ey) + float(M_PI)) * (ROUND / (2 * float(M_PI))); const int i = std::clamp(int(at), 0, ROUND - 1); const float t = at - i; wave = p.wave[i] + (p.wave[i + 1] - p.wave[i]) * t; streak = p.streak[i] + (p.streak[i + 1] - p.streak[i]) * t; }
      n.d1 = r + .016f * unit * wave - far; n.d2 = to - hole - .012f * unit * wave; const float wide = std::max(n.d1 + n.d2, 1.f), w_ = root(wide); n.thin = 127 * w_ * w_;
      n.halo = n.spark = 0;
      if (glows) { const float end = 1 - std::clamp((far * per - .72f) * (1 / (EDGE - .72f)), 0.f, 1.f), soft = end * end * (3 - 2 * end);
        if (p.corona > 0) n.halo = n.d1 < 0 || (n.d2 > 0 && n.d1 < n.d2) ? strong * streak * s.falls(down * std::max(-n.d1, -6.f)) * soft : within * s.falls(22 * per * std::min(n.d2, 6.f));
        if (p.flash > 0) { const float d = ((a - bx) * (a - bx) + (b - by) * (b - by)) * per * per; if (d < FLARE * FLARE) n.spark = std::max(p.flash * (s.falls(-d * 160) * 1.5f + s.falls(-d * 14) * .5f) * soft - .004f, 0.f), n.halo += n.spark; } }
      if (n.d1 > -8 && n.d2 > -8) { n.u1 = ex * -.493f + ey * .717f; n.u2 = nx * -.493f + ny * .717f; n.v1 = ex * .775f - ey * .533f; n.v2 = nx * .775f - ny * .533f; n.k = ex * nx + ey * ny; n.grey = int(metal_(std::clamp(int(n.d1 * n.thin), 0, 127), n.k, n.u1, n.u2, n.v1, n.v2) * 131072); }
      else n.u1 = n.u2 = n.v1 = n.v2 = n.k = 0, n.grey = 0; // no metal near
      n.flare = int(std::min(n.spark, 1.5f) * 131072); n.light = int(std::min(n.halo, 1.5f) * 131072); return n; };
    static constexpr uint8_t TURN[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}}; // neighbours take turns, so no steps are seen
    auto whole = [](float x, float one) { return int(x / one * 256 + .5f); }; const int m[3] = {whole(255 * has.metal[0], 8.226f), whole(255 * has.metal[1], 4.048f), whole(255 * has.metal[2], 8.226f)}, l[3] = {whole(255 * has.light[0], 8.226f), whole(255 * has.light[1], 4.048f), whole(255 * has.light[2], 8.226f)}; const bool one_ = !glows;
    auto point = [](int q0, int q1, int q2) AT_ONCE { return __builtin_bswap16(uint16_t(std::min(q0 >> 21, 31) << 11 | std::min(q1 >> 21, 63) << 5 | std::min(q2 >> 21, 31))); };
    if (glows) { // the light far out
      auto shine = [=, &s, &p](float a, float b) AT_ONCE { const float aa = a * a + b * b, e = root(aa), far = aa * e, end = 1 - std::clamp((far * per - .72f) * (1 / (EDGE - .72f)), 0.f, 1.f); if (end <= 0) return 0; const float at = (angle(a * e, b * e) + float(M_PI)) * (ROUND / (2 * float(M_PI))); const int i = std::clamp(int(at), 0, ROUND - 1); const float t = std::clamp(at - i, 0.f, 1.f), soft = end * end * (3 - 2 * end); float much = 0;
        if (p.corona > 0) much = strong * (p.streak[i] + (p.streak[i + 1] - p.streak[i]) * t) * s.falls(down * std::max(far - r - .016f * unit * (p.wave[i] + (p.wave[i + 1] - p.wave[i]) * t), -6.f)) * soft;
        if (p.flash > 0) { const float d = ((a - bx) * (a - bx) + (b - by) * (b - by)) * per * per; if (d < FLARE * FLARE) much += std::max(p.flash * (s.falls(-d * 160) * 1.5f + s.falls(-d * 14) * .5f) * soft - .004f, 0.f); }
        return int(std::min(much, 1.5f) * 131072); };
      const int first = std::max(c.from, int(ceilf(y - most))), last = std::min(c.to, int(floorf(y + most)) + 1);
      for (int band = first & ~7; band < last; band += 8) { const float b0 = y - band, b1 = b0 - 8, nearest = b0 > 0 && b1 < 0 ? 0 : std::min(fabsf(b0), fabsf(b1)), half = sqrtf(std::max(most * most - nearest * nearest, 0.f)); const int x0 = std::max(c.left, int(ceilf(x - half))), x1 = std::min(c.right, int(floorf(x + half)) + 1), row0 = std::max(band, first), end = std::min(band + 8, last); int had = 1 << 30, p1 = 0, q1 = 0;
        for (int left = x0 & ~7; left < x1; left += 8) { if (!beyond(left, band)) { if (left < x) left = std::max(left, (int(2 * x) - left - 24) & ~7); continue; }
          const int p0 = had == left ? p1 : shine(left - x, b0), q0 = had == left ? q1 : shine(left - x, b1); p1 = shine(left + 8 - x, b0); q1 = shine(left + 8 - x, b1); had = left + 8; if (p0 + p1 + q0 + q1 < 2048) continue;
          const int from = std::max(left, x0) - left, to = std::min(left + 8, x1) - left;
          for (int row = row0; row < end; row++) { const int v = row - band, h0 = p0 * 8 + (q0 - p0) * v, h1 = p1 * 8 + (q1 - p1) * v, by = (h1 - h0) >> 3; int h = h0 + by * from; uint16_t *out = c.points + row * c.wide + left; const uint8_t *turn = TURN[row & 3];
            for (int i = from; i < to; i++, h += by) if (const int q = h >> 11; q > 2) out[i] = inkL[std::min(q, INKS - 16) + turn[i & 3]]; } } } }
    const int top = std::max(c.from, int(ceilf(y - most))), low = std::min(c.to, int(floorf(y + most)) + 1); constexpr int MANY = 6; Node side[2][MANY + 1];
    for (int part = top & ~3; part < low; part += 4 * MANY) { // a few rows of squares at a time, column by column: so each corner is worked out once
      const int many = std::min(MANY, (low - part + 3) / 4); const float b0 = y - part, b1 = b0 - 4 * many, nearest = b0 > 0 && b1 < 0 ? 0 : std::min(fabsf(b0), fabsf(b1)), half = sqrtf(std::max(most * most - nearest * nearest, 0.f)); const int x0 = std::max(c.left, int(ceilf(x - half))), x1 = std::min(c.right, int(floorf(x + half)) + 1); if (x0 >= x1) continue;
      const bool dark = p.flash == 0 || std::max(b1 - by, by - b0) > FLARE * unit; // no light falls upon the moon in these rows
      Node *before = side[0], *next = side[1]; auto column = [&](Node *to, int at) STAYS_QUICK { for (int i = 0; i <= many; i++) to[i] = node(at - x, b0 - 4 * i); };
      int at = x0 & ~3; column(next, at);
      while (at < x1) {
        if (dark) { float in = -1e6; for (int i = 0; i <= many; i++) in = std::max(in, next[i].d2); in += p.corona > 0 ? 24 : 6; if (in < -8) { at += (int(-in) - 4) & ~3; if (at >= x1) break; column(next, at); } } // the moon itself is black
        std::swap(before, next); column(next, at + 4); const int left = at; at += 4; const int from = std::max(left, x0) - left, to = std::min(at, x1) - left;
        for (int j = 0; j < many; j++) { const Node &a0 = before[j], &a1 = before[j + 1], &n0 = next[j], &n1 = next[j + 1]; const int band = part + 4 * j;
          const float g1 = std::max(std::max(a0.d1, a1.d1), std::max(n0.d1, n1.d1)), g2 = std::max(std::max(a0.d2, a1.d2), std::max(n0.d2, n1.d2)); const bool bare = g1 < -2 || g2 < -2; if (bare && ((g1 < 0 && beyond(left & ~7, band & ~7)) || a0.halo + a1.halo + n0.halo + n1.halo < .004f)) continue;
          const bool full = !bare && std::min(std::min(a0.d1, a1.d1), std::min(n0.d1, n1.d1)) > 1.5f && std::min(std::min(a0.d2, a1.d2), std::min(n0.d2, n1.d2)) > 1.5f, flares = a0.flare | a1.flare | n0.flare | n1.flare, thick = std::max(std::max(a0.thin, a1.thin), std::max(n0.thin, n1.thin)) < 127 / THIN, soft = full && thick && !flares;
          const int row0 = std::max(band, top), end = std::min(band + 4, low);
          if (bare || soft) { // light alone, or metal so thick that its corners are enough
            const int p0 = soft ? a0.grey : a0.light, p1 = soft ? a1.grey : a1.light, q0 = soft ? n0.grey : n0.light, q1 = soft ? n1.grey : n1.light; const uint16_t *k = soft ? inkM : inkL;
            for (int row = row0; row < end; row++) { const int v = row - band, h0 = p0 * 4 + (p1 - p0) * v, h1 = q0 * 4 + (q1 - q0) * v; uint16_t *out = c.points + row * c.wide + left; const uint8_t *turn = TURN[row & 3];
              for (int i = from; i < to; i++) { const int q = (h0 * 4 + (h1 - h0) * i) >> 12; if (q > 2) out[i] = k[std::min(q, INKS - 16) + turn[i]]; } }
            continue; }
          if (thick) { // an edge: how much of a point the metal covers, and its light from the corners
            for (int row = row0; row < end; row++) { const int v = row - band; const float w = v * .25f; uint16_t *out = c.points + row * c.wide + left; const uint8_t *turn = TURN[row & 3];
              auto line = [w](float p0, float p1) AT_ONCE { return p0 + (p1 - p0) * w; }; const float e0 = line(a0.d1, a1.d1), e1 = (line(n0.d1, n1.d1) - e0) * .25f, f0 = line(a0.d2, a1.d2), f1 = (line(n0.d2, n1.d2) - f0) * .25f;
              const int g0 = a0.grey * 4 + (a1.grey - a0.grey) * v, g1 = n0.grey * 4 + (n1.grey - n0.grey) * v, h0 = a0.light * 4 + (a1.light - a0.light) * v, h1 = n0.light * 4 + (n1.light - n0.light) * v, s0 = a0.flare * 4 + (a1.flare - a0.flare) * v, s1 = n0.flare * 4 + (n1.flare - n0.flare) * v;
              for (int i = from; i < to; i++) { const int in = std::clamp(int((e0 + e1 * i) * 256) + 128, 0, 256) * std::clamp(int((f0 + f1 * i) * 256) + 128, 0, 256) >> 8, g = (g0 * 4 + (g1 - g0) * i) >> 8, h = (h0 * 4 + (h1 - h0) * i) >> 8; if (!flares) { if (in >= 256) { out[i] = inkM[std::min(g >> 4, INKS - 16) + turn[i]]; continue; } if (in <= 0) { if (h > 32) out[i] = inkL[std::min(h >> 4, INKS - 16) + turn[i]]; continue; } }
                const int q = g * in >> 8, glow = h * (256 - in) >> 8, z = !flares ? glow : std::clamp(glow + (((s0 * 4 + (s1 - s0) * i) >> 8) * in >> 8), 0, std::max(12288 - q, 0)), d = (turn[i] * 2 + 1) << 16;
                if (const uint16_t all = point(q * m[0] + z * l[0] + d, q * m[1] + z * l[1] + d, q * m[2] + z * l[2] + d); all || in >= 256) out[i] = all; } }
            continue; }
          struct Run { float at, by; };
          for (int row = row0; row < end; row++) {
            const float v = (row - band) * .25f; uint16_t *out = c.points + row * c.wide + left; const uint8_t *turn = TURN[row & 3];
            auto run = [v](float p0, float p1, float q0, float q1) AT_ONCE { const float p_ = p0 + (p1 - p0) * v, q_ = q0 + (q1 - q0) * v; return Run{p_, (q_ - p_) * .25f}; };
            const Run halo = glows ? run(a0.halo, a1.halo, n0.halo, n1.halo) : Run{0, 0}, spark = p.flash > 0 ? run(a0.spark, a1.spark, n0.spark, n1.spark) : Run{0, 0};
            const Run d1 = run(a0.d1, a1.d1, n0.d1, n1.d1), d2 = run(a0.d2, a1.d2, n0.d2, n1.d2), thin = run(a0.thin, a1.thin, n0.thin, n1.thin), k = run(a0.k, a1.k, n0.k, n1.k), u1 = run(a0.u1, a1.u1, n0.u1, n1.u1), u2 = run(a0.u2, a1.u2, n0.u2, n1.u2), v1 = run(a0.v1, a1.v1, n0.v1, n1.v1), v2 = run(a0.v2, a1.v2, n0.v2, n1.v2);
            for (int i = from; i < to; i++) { const float e1 = d1.at + d1.by * i, in = full ? 1 : std::clamp(e1 + .5f, 0.f, 1.f) * std::clamp(d2.at + d2.by * i + .5f, 0.f, 1.f);
              const float grey = in > 0 ? in * metal_(std::clamp(int(e1 * (thin.at + thin.by * i)), 0, 127), k.at + k.by * i, u1.at + u1.by * i, u2.at + u2.by * i, v1.at + v1.by * i, v2.at + v2.by * i) : 0;
              const float shine = one_ ? 0 : (halo.at + halo.by * i) * (1 - in) + (spark.at + spark.by * i) * in; if (in <= 0 && shine < .002f) continue;
              const int q = int(std::min(grey, 1.7f) * 8192), w = int(std::min(shine, 1.7f) * 8192), d = (turn[i] * 2 + 1) << 16; if (const uint16_t all = point(q * m[0] + w * l[0] + d, q * m[1] + w * l[1] + d, q * m[2] + w * l[2] + d); all || in >= 1) out[i] = all; } } } } } }
