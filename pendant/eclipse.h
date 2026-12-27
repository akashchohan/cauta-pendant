// Cauta's own sign, alive: a silver disc with a dark moon in front of it, as on the Mac and the iPhone (core/web/ring.js in Cauta: the same numbers).
// What it does is told by movement: the moon grows while you talk until only a thin ring is left, travels round while Cauta thinks, and stands in
// the middle while Cauta speaks, with a white light around that moves with the voice. Amber only when it needs your yes.
#pragma once
#include "paint.h"

class Eclipse {
public:
  enum Mood { REST, LISTENS, THINKS, SPEAKS, ASKS, SLEEPS, SPINS, GLAD };
  static constexpr float R = .62f, UP = .82f, EDGE = .9f; // the disc in the shares of the sign; where the moon rests, up and to the right; where its light ends
  static constexpr int ROUND = 128;
  struct Pose { float hole = .39f, away = .195f, turn = UP, corona = 0, warm = 0, loud = 0, flash = 0, size = 1; bool swings = false; std::array<float, ROUND + 1> wave = {}, streak = {}; }; // wave: how the voice bends the edge, by its angle; streak: how far the light reaches there

  void wake() { now.hole = .605f; now.away = .012f; fast[0] = fast[1] = 0; now.flash = 1; } // totality, one diamond of light, then the moon moves off
  // look: where the moon turns to. air: how full a breath is, or less than 0. True: it looks different now
  bool go(float passed, Mood mood, float voice, float look, float size, float air = -1) {
    static constexpr struct { float hole, away, corona, speed, spin, warm; } ALL[] = {{.39f, .195f, 0, .4f, 0, 0}, {.5f, .06f, .42f, 1, 0, 0}, {.43f, .155f, .12f, 1, -2.8f, 0}, {.475f, 0, 1, 1, 0, 0}, {.44f, .12f, .5f, .6f, 0, 1}, {.575f, .035f, 0, .2f, 0, 0}, {.45f, .14f, .3f, 1, -11, 0}, {.42f, .165f, .45f, 1, 0, 0}};
    const auto &to = ALL[mood]; const float all = std::clamp(passed, 0.f, 200.f) / 1000; const bool rests = mood == REST || mood == SLEEPS;
    for (float left = all; left > 0; left -= .02f) { const float d = std::min(left, .02f), pull = now.flash > .12f ? 34 : 120, damp = 1.4f * sqrtf(pull), slow = rests ? .010f * sinf(time * 3.3f) : 0; // at rest it breathes a little
      fast[0] += ((to.hole + slow - now.hole) * pull - fast[0] * damp) * d; now.hole += fast[0] * d; fast[1] += ((to.away - slow * 1.4f - now.away) * pull - fast[1] * damp) * d; now.away += fast[1] * d;
      now.flash *= expf(-d * 1.9f); time += d * to.speed; if (to.spin != 0) now.turn += d * to.spin * (1 + .45f * sinf(now.turn - .6f)); else now.turn += near(look - now.turn) * (1 - expf(-d * 6)); }
    const float soon = 1 - expf(-all * 7); now.corona += ((air >= 0 ? .1f + .7f * air : to.corona) - now.corona) * soon; now.warm += (to.warm - now.warm) * soon; now.turn = near(now.turn);
    now.loud += (voice - now.loud) * (1 - expf(-all * (voice > now.loud ? 26 : 9))); now.size = size;
    for (int i = 0; i < 4; i++) band[i] += (now.loud * (.55f + .45f * sinf(time * (3.1f + i * 1.7f) + i * 2)) - band[i]) * (1 - expf(-all * 20));
    if (now.corona < .01f && to.corona == 0 && air < 0) now.corona = 0; if (now.flash < .01f) now.flash = 0; if (now.loud < .01f) now.loud = 0;
    Pose one; one.hole = now.hole; one.away = now.away; one.turn = now.turn; one.corona = now.corona; one.warm = now.warm; one.loud = now.loud; one.flash = now.flash; one.size = size;
    if (mood == LISTENS) one.hole += now.loud * .055f, one.away *= 1 - now.loud * .5f; one.hole = std::clamp(one.hole, .2f, .6f); one.away = std::clamp(one.away, 0.f, .24f); // the moon never leaves the disc by much
    auto fine = [](float x) { return int(lroundf(x)); }; const std::array<int, 8> is = {fine(one.hole * 700), fine(one.away * cosf(one.turn) * 700), fine(one.away * sinf(one.turn) * 700), fine(one.corona * 64), fine(one.warm * 32), fine(one.loud * 64), fine(one.flash * 64), fine(size * 400)};
    one.swings = one.loud > 0; if (is == drawn && one.corona == 0 && !one.swings) return false; drawn = is;
    if (one.swings || one.corona > 0) for (int i = 0; i <= ROUND; i++) { const float a = i * 2 * float(M_PI) / ROUND - float(M_PI);
      const float w = one.swings ? band[0] * sinf(2 * a + time * 2.1f) + .8f * band[1] * sinf(3 * a - time * 2.9f + 1) + .6f * band[2] * sinf(5 * a + time * 3.7f + 2) + .4f * band[3] * sinf(7 * a - time * 4.6f) : 0;
      one.wave[i] = w; one.streak[i] = std::max(0.f, .72f + .28f * sinf(9 * a + time * .7f) * sinf(4 * a - time * .45f) + .8f * w * one.loud); }
    was = shown; shown = one; return true; }
  const Pose &pose() const { return shown; }
  // How far from its middle something may have changed with the last step, for a disc of this radius
  float reach(float r) const { auto one = [](const Pose &p) { return p.size * (p.corona > 0 || p.flash > 0 ? EDGE / R : 1 + .03f * p.swings); }; return r * std::max(one(was), one(shown)) + 2; }

  static void paint(Canvas &c, const Pose &p, float x, float y, float r) {
    r *= p.size; const float unit = r / R, most = p.corona > 0 || p.flash > 0 ? EDGE * unit : r + (p.swings ? .032f * unit : 0) + 1; if (r < 2 || y + most < c.from || y - most >= c.to || x + most < c.left || x - most >= c.right) return;
    const Shades &s = shades(); const float mx = p.away * cosf(p.turn) * unit, my = p.away * sinf(p.turn) * unit, bx = r * cosf(p.turn), by = r * sinf(p.turn), hole = p.hole * unit, lit = 1 + .18f * p.loud, down = -(13 - 5 * p.loud) / unit, strong = p.corona * (.34f + .9f * p.loud), within = p.corona * .1f;
    const bool glows = p.corona > 0 || p.flash > 0, round = glows || p.swings; const float metal[3] = {255 * (.985f + .115f * p.warm), 255 * (.995f - .155f * p.warm), 255 * (1.01f - .49f * p.warm)}, light[3] = {255, 255 * (1 - .28f * p.warm), 255 * (1 - .64f * p.warm)};
    struct Node { float d1, d2, thin, u1, u2, v1, v2, k, halo, spark; };
    auto node = [&](float a, float b) { // everything that changes softly is worked out only for the corners of squares of 4 x 4 points. a, b: from the middle, b upwards
      Node n; const float far = std::max(far_off(a, b), .01f), fx = a - mx, fy = b - my, to = std::max(far_off(fx, fy), .01f), e = 1 / far, o = 1 / to, ex = a * e, ey = b * e, nx = fx * o, ny = fy * o; float wave = 0, streak = 0;
      if (round) { const float at = (angle_of(a, b) + float(M_PI)) * (ROUND / (2 * float(M_PI))); const int i = std::clamp(int(at), 0, ROUND - 1); const float t = std::clamp(at - i, 0.f, 1.f); wave = p.wave[i] + (p.wave[i + 1] - p.wave[i]) * t; streak = p.streak[i] + (p.streak[i + 1] - p.streak[i]) * t; }
      n.d1 = r + .016f * unit * wave - far; n.d2 = to - hole - .012f * unit * wave; n.thin = 255 / std::max(n.d1 + n.d2, 1.f);
      n.u1 = ex * -.493f + ey * .717f; n.u2 = nx * -.493f + ny * .717f; n.v1 = ex * .775f - ey * .533f; n.v2 = nx * .775f - ny * .533f; n.k = ex * nx + ey * ny; n.halo = n.spark = 0;
      if (glows) { const float end = 1 - std::clamp((far / unit - .72f) / (EDGE - .72f), 0.f, 1.f), soft = end * end * (3 - 2 * end);
        if (p.corona > 0) n.halo = n.d1 < 0 || (n.d2 > 0 && n.d1 < n.d2) ? strong * streak * s.falls(down * std::max(-n.d1, -6.f)) * soft : within * s.falls(22 / unit * std::min(n.d2, 6.f));
        if (p.flash > 0) { const float d = ((a - bx) * (a - bx) + (b - by) * (b - by)) / (unit * unit); if (d < .5f) n.spark = p.flash * (s.falls(-d * 160) * 1.5f + s.falls(-d * 14) * .5f) * soft, n.halo += n.spark; } }
      return n; };
    static constexpr uint8_t TURN[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}}; // neighbours take turns, so no steps are seen
    auto whole = [](float x, float one) { return int(x / one * 256 + .5f); }; const int m[3] = {whole(metal[0], 8.226f), whole(metal[1], 4.048f), whole(metal[2], 8.226f)}, l[3] = {whole(light[0], 8.226f), whole(light[1], 4.048f), whole(light[2], 8.226f)}; const bool one_ = !glows;
    const int top = std::max(c.from, int(ceilf(y - most))), low = std::min(c.to, int(floorf(y + most)) + 1);
    for (int band = top & ~3; band < low; band += 4) {
      const float b0 = y - band, b1 = b0 - 4, nearest = b0 > 0 && b1 < 0 ? 0 : std::min(fabsf(b0), fabsf(b1)), half = sqrtf(std::max(most * most - nearest * nearest, 0.f)); const int x0 = std::max(c.left, int(ceilf(x - half))), x1 = std::min(c.right, int(floorf(x + half)) + 1); if (x0 >= x1) continue;
      int at = x0 & ~3; Node n0 = node(at - x, b0), n1 = node(at - x, b1);
      while (at < x1) {
        if (const float in = std::max(n0.d2, n1.d2) + 34; in < -8 && p.flash == 0) { at += (int(-in) - 4) & ~3; if (at >= x1) break; n0 = node(at - x, b0); n1 = node(at - x, b1); } // the moon itself is black
        const Node a0 = n0, a1 = n1; n0 = node(at + 4 - x, b0); n1 = node(at + 4 - x, b1); const int left = at; at += 4;
        const float g1 = std::max(std::max(a0.d1, a1.d1), std::max(n0.d1, n1.d1)), g2 = std::max(std::max(a0.d2, a1.d2), std::max(n0.d2, n1.d2)); const bool bare = g1 < -2 || g2 < -2; if (bare && a0.halo + a1.halo + n0.halo + n1.halo < .004f) continue;
        const bool full = !bare && std::min(std::min(a0.d1, a1.d1), std::min(n0.d1, n1.d1)) > 1.5f && std::min(std::min(a0.d2, a1.d2), std::min(n0.d2, n1.d2)) > 1.5f;
        const int from = std::max(left, x0) - left, to = std::min(at, x1) - left;
        for (int row = std::max(band, top), end = std::min(band + 4, low); row < end; row++) {
          const float v = (row - band) * .25f; uint16_t *out = c.points + row * c.wide + left; const uint8_t *turn = TURN[row & 3];
          struct Run { float at, by; }; auto run = [v](float p0, float p1, float q0, float q1) { const float p_ = p0 + (p1 - p0) * v, q_ = q0 + (q1 - q0) * v; return Run{p_, (q_ - p_) * .25f}; };
          const Run halo = glows ? run(a0.halo, a1.halo, n0.halo, n1.halo) : Run{0, 0}, spark = p.flash > 0 ? run(a0.spark, a1.spark, n0.spark, n1.spark) : Run{0, 0};
          if (bare) { for (int i = from; i < to; i++) { const float shine = halo.at + halo.by * i; if (shine < .002f) continue; const int q = int(std::min(shine, 2.f) * 4096), d = (turn[i] * 2 + 1) << 15; const uint32_t w = std::min((q * l[0] + d) >> 20, 31) << 11 | std::min((q * l[1] + d) >> 20, 63) << 5 | std::min((q * l[2] + d) >> 20, 31); if (w) out[i] = __builtin_bswap16(uint16_t(w)); } continue; }
          const Run d1 = run(a0.d1, a1.d1, n0.d1, n1.d1), d2 = run(a0.d2, a1.d2, n0.d2, n1.d2), thin = run(a0.thin, a1.thin, n0.thin, n1.thin), k = run(a0.k, a1.k, n0.k, n1.k), u1 = run(a0.u1, a1.u1, n0.u1, n1.u1), u2 = run(a0.u2, a1.u2, n0.u2, n1.u2), v1 = run(a0.v1, a1.v1, n0.v1, n1.v1), v2 = run(a0.v2, a1.v2, n0.v2, n1.v2);
          for (int i = from; i < to; i++) { const float e1 = d1.at + d1.by * i, in = full ? 1 : std::clamp(e1 + .5f, 0.f, 1.f) * std::clamp(d2.at + d2.by * i + .5f, 0.f, 1.f); float grey = 0;
            if (in > 0) { const int t = std::clamp(int(e1 * (thin.at + thin.by * i)), 0, 255); const float a = s.deep[255 - t], e = s.deep[t]; const auto &up = s.up[std::clamp(int((a * a + e * e - 2 * a * e * (k.at + k.by * i)) * 511), 0, 511)];
              const float one = (a * (u1.at + u1.by * i) - e * (u2.at + u2.by * i)) * up[0], two = (a * (v1.at + v1.by * i) - e * (v2.at + v2.by * i)) * up[0] + .339f * up[1];
              const float key = std::clamp((one + .493f * up[1] + .25f) * .8f, 0.f, 1.f), rim = std::clamp((two - .35f) * 1.5385f, 0.f, 1.f); grey = .24f + .66f * key * key * (3 - 2 * key) + .2f * rim * rim * (3 - 2 * rim);
              if (float h = one * .5787f + .864f * up[1]; h > .7f) { h *= h; h *= h; h *= h; grey += .3f * h * h * h; } grey *= lit * in; }
            const float shine = one_ ? 0 : (halo.at + halo.by * i) * (1 - in) + (spark.at + spark.by * i) * in; if (in <= 0 && shine < .002f) continue;
            const int q = int(std::min(grey, 2.f) * 4096), w = int(std::min(shine, 2.f) * 4096), d = (turn[i] * 2 + 1) << 15;
            const uint32_t all = std::min((q * m[0] + w * l[0] + d) >> 20, 31) << 11 | std::min((q * m[1] + w * l[1] + d) >> 20, 63) << 5 | std::min((q * m[2] + w * l[2] + d) >> 20, 31); if (all || in >= 1) out[i] = __builtin_bswap16(uint16_t(all)); } } } } }

private:
  struct Shades { float deep[256]; std::array<float, 2> up[512]; // deep: how much an edge leans, by how far away it is. up: of a lean, its share of the length of one, and how much of it looks at you
    Shades() { for (int i = 0; i < 256; i++) deep[i] = powf(i / 255.f, 1.7f); for (int i = 0; i < 512; i++) { const float l = i / 511.f, z = .55f + sqrtf(1 - l), n = 1 / sqrtf(l + z * z); up[i] = {n, z * n}; } for (int i = 0; i < 130; i++) fall[i] = expf(1 - i / 16.f); }
    float fall[130]; float falls(float x) const { const float at = (1 - x) * 16; if (at >= 128) return 0; const int i = std::max(int(at), 0); return fall[i] + (fall[i + 1] - fall[i]) * (at - i); } }; // e to the x, for x up to 1
  static const Shades &shades() { static const Shades all; return all; }
  static float near(float a) { return a - 2 * float(M_PI) * roundf(a / (2 * float(M_PI))); }
  struct { float hole = .575f, away = .035f, turn = UP, corona = 0, warm = 0, loud = 0, flash = 0, size = 1; } now; float fast[2] = {}, band[4] = {}, time = 0; Pose shown, was; std::array<int, 8> drawn = {};
};
