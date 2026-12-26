// Drawing with soft edges into a picture of 466 x 466 points, 16 bits each. Nothing here needs the board.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "letters.h"

constexpr int SIDE = 466, MIDDLE = SIDE / 2;
using Colour = uint32_t; // 0xRRGGBB
constexpr Colour INK = 0xEEF3F0, SOFT = 0x93A09A, MINT = 0x5FE3A1, LIME = 0xB4F27A, TEAL = 0x12A08C, AMBER = 0xF0B46A, RED = 0xF07A6A, GLASS = 0x9FE8C8;

// 16 bits a point, with its two bytes the other way round: so the screen wants them, and so they lie in memory everywhere here
inline uint16_t packed(Colour c) { return __builtin_bswap16((c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x001F)); }
inline Colour mix(Colour a, Colour b, float t) {
  const int k = int(std::clamp(t, 0.f, 1.f) * 256);
  auto part = [&](int s) { const int x = a >> s & 255, y = b >> s & 255; return Colour(x + ((y - x) * k >> 8)) << s; };
  return part(16) | part(8) | part(0);
}

inline float far_off(float x, float y) { return sqrtf(x * x + y * y); } // the board does this much faster than hypotf

inline float angle_of(float x, float y) { // atan2f, within a quarter of a degree and many times as fast
  const float a = fabsf(x), b = fabsf(y), z = std::min(a, b) / std::max(std::max(a, b), 1e-6f), t = z * (.7854f + .273f * (1 - z)), u = b > a ? 1.5708f - t : t, v = x < 0 ? 3.14159f - u : u;
  return y < 0 ? -v : v;
}

inline uint32_t next_letter(const char *&at) { // UTF-8
  const uint8_t first = *at++;
  if (first < 0x80) return first;
  int more = first >= 0xF0 ? 3 : first >= 0xE0 ? 2 : first >= 0xC0 ? 1 : 0;
  uint32_t code = more == 3 ? first & 7 : more == 2 ? first & 15 : first & 31;
  while (more-- > 0 && (*at & 0xC0) == 0x80) code = code << 6 | (*at++ & 63);
  return code;
}
inline const Letter *find(const Letters &set, uint32_t code) {
  if (const uint32_t n = code - set.all[0].code; n < uint32_t(set.count) && set.all[n].code == code) return set.all + n; // the usual ones lie one after the other
  const Letter *end = set.all + set.count, *it = std::lower_bound(set.all, end, code, [](const Letter &l, uint32_t c) { return l.code < c; });
  if (it != end && it->code == code) return it;
  switch (code) { // the nearest one we have
    case 0x2010: case 0x2011: case 0x2212: return find(set, '-');
    case 0xA0: case 0x202F: case 0x2009: return find(set, ' ');
    case 0x2032: return find(set, '\'');
  }
  return nullptr; // a picture sign, or a script it cannot write: left out
}
inline float width_of(const Letters &set, const char *words, const char *end = nullptr) {
  int sum = 0;
  while (*words && (!end || words < end)) if (const Letter *l = find(set, next_letter(words))) sum += l->wide;
  return sum / 16.f;
}
inline std::vector<std::string> lines_of(const Letters &set, const std::string &words, float width) {
  std::vector<std::string> out;
  std::string line;
  auto close = [&] { while (!line.empty() && line.back() == ' ') line.pop_back(); out.push_back(line); line.clear(); };
  for (size_t at = 0; at < words.size();) {
    if (words[at] == '\n') { close(); at++; continue; }
    size_t end = words.find_first_of(" \n", at);
    if (end == std::string::npos) end = words.size();
    std::string word = words.substr(at, end - at);
    if (!line.empty() && width_of(set, (line + word).c_str()) > width) close();
    while (width_of(set, word.c_str()) > width) { // a web address: cut it
      size_t fits = word.size();
      while (fits > 1 && (width_of(set, word.substr(0, fits).c_str()) > width || (fits < word.size() && (word[fits] & 0xC0) == 0x80))) fits--;
      line = word.substr(0, fits); close(); word = word.substr(fits);
    }
    line += word;
    at = end;
    if (at < words.size() && words[at] == ' ') { if (!line.empty()) line += ' '; at++; }
  }
  if (!line.empty()) close();
  return out;
}
inline std::string shortened(const Letters &set, std::string words, float width) {
  std::replace(words.begin(), words.end(), '\n', ' ');
  if (width_of(set, words.c_str()) <= width) return words;
  while (!words.empty() && width_of(set, (words + "…").c_str()) > width) {
    do words.pop_back(); while (!words.empty() && (words.back() & 0xC0) == 0x80);
    if (!words.empty() && uint8_t(words.back()) >= 0xC0) words.pop_back();
  }
  while (!words.empty() && words.back() == ' ') words.pop_back();
  return words + "…";
}

// A colour, ready to be laid over a point. alpha: 0 to 256
struct Ink {
  uint32_t rb, g; uint16_t full;
  Ink(Colour c = 0) : rb(c & 0xFF00FF), g(c & 0x00FF00), full(packed(c)) {}
  inline __attribute__((always_inline)) void on(uint16_t &p, uint32_t alpha) const { // red and blue go through one multiplication
    if (alpha >= 256) { p = full; return; }
    uint32_t a = rb * alpha + 0x800080, b = g * alpha + 0x8000;
    if (const uint32_t raw = p) {
      const uint32_t was = (raw >> 8 | raw << 8) & 0xFFFF, k = 256 - alpha;
      a += ((was << 8 & 0xF80000) | (was << 3 & 0xF8)) * k; b += (was << 5 & 0xFC00) * k;
    }
    const uint32_t v = (a >> 16 & 0xF800) | (b >> 13 & 0x07E0) | (a >> 11 & 0x001F);
    p = uint16_t(v >> 8 | v << 8);
  }
};

struct Canvas {
  uint16_t *points;
  int from = 0, to = SIDE;                // rows that may be painted
  int fadeTop = 0, fadeBottom = 0;        // and over how many of them words come and go,
  int top = 0, bottom = SIDE;             // below the one and above the other
  float shift = 0;                        // everything moves sideways by this, while pages slide
  int left = 0, right = SIDE, wide = SIDE; // the columns there are, and how far one row is from the next

  void clear() { memset(points + from * SIDE, 0, (to - from) * SIDE * 2); }
  uint32_t dim(int y) const { // where words come and go: how much of them is left in this row. 256 is all
    uint32_t much = 256;
    if (fadeTop && y < top + fadeTop) much = std::max(0, y - top) * 256 / fadeTop;
    if (fadeBottom && y >= bottom - fadeBottom) much = much * std::max(0, bottom - 1 - y) / fadeBottom;
    return much;
  }
  // Anything whose distance to its edge is known: inside is below 0
  template <class Far> void shape(float x0, float y0, float x1, float y1, Colour c, float alpha, Far far) {
    const int a = std::max(left, int(floorf(x0 + shift)) - 1), b = std::min(right - 1, int(ceilf(x1 + shift)) + 1);
    const Ink ink(c);
    if (a <= b) for (int y = std::max(from, int(floorf(y0)) - 1); y <= std::min(to - 1, int(ceilf(y1)) + 1); y++)
      {
        uint16_t *row = points + y * wide; const float much = alpha * dim(y);
        for (int x = a; x <= b; x++) {
          const float in = .5f - far(x - shift, float(y));
          if (in > 0) ink.on(row[x], uint32_t(std::min(in, 1.f) * much));
        }
      }
  }
  void disc(float x, float y, float r, Colour c, float alpha = 1) { shape(x - r, y - r, x + r, y + r, c, alpha, [=](float a, float b) { return far_off(a - x, b - y) - r; }); }
  void ring(float x, float y, float r, float half, Colour c, float alpha = 1) { shape(x - r - half, y - r - half, x + r + half, y + r + half, c, alpha, [=](float a, float b) { return fabsf(far_off(a - x, b - y) - r) - half; }); }
  void line(float x0, float y0, float x1, float y1, float half, Colour c, float alpha = 1) {
    const float dx = x1 - x0, dy = y1 - y0, long2 = std::max(dx * dx + dy * dy, 1e-6f);
    shape(std::min(x0, x1) - half, std::min(y0, y1) - half, std::max(x0, x1) + half, std::max(y0, y1) + half, c, alpha, [=](float a, float b) {
      const float t = std::clamp(((a - x0) * dx + (b - y0) * dy) / long2, 0.f, 1.f);
      return far_off(a - x0 - t * dx, b - y0 - t * dy) - half;
    });
  }
  // A part of a circle with round ends. Degrees, 0 is up, clockwise
  void arc(float x, float y, float r, float half, float begin, float end, Colour c, float alpha = 1) {
    if (end <= begin) return;
    const float mid = (begin + end) / 2 * float(M_PI) / 180, wide = (end - begin) / 2 * float(M_PI) / 180, sm = sinf(mid), cm = -cosf(mid), sw = sinf(wide), cw = cosf(wide);
    float x0 = 1e6, y0 = 1e6, x1 = -1e6, y1 = -1e6; // only where it is
    for (int i = 0; i <= 36; i++) {
      const float at = (begin + (end - begin) * i / 36) * float(M_PI) / 180, px = x + r * sinf(at), py = y - r * cosf(at);
      x0 = std::min(x0, px); x1 = std::max(x1, px); y0 = std::min(y0, py); y1 = std::max(y1, py);
    }
    shape(x0 - half - 1, y0 - half - 1, x1 + half + 1, y1 + half + 1, c, alpha, [=](float a, float b) {
      const float px = a - x, py = b - y, along = px * sm + py * cm, side = fabsf(px * cm - py * sm);
      const bool within = wide >= float(M_PI) || side * cw <= along * sw || (wide > float(M_PI) / 2 && !(side * cw < along * sw) && atan2f(side, along) <= wide);
      return within ? fabsf(far_off(px, py) - r) - half : far_off(side - r * sw, along - r * cw) - half;
    });
  }
  static float box(float x, float y, float cx, float cy, float w, float h, float r) {
    const float dx = fabsf(x - cx) - w / 2 + r, dy = fabsf(y - cy) - h / 2 + r;
    return dx <= 0 || dy <= 0 ? std::max(dx, dy) - r : far_off(dx, dy) - r;
  }
  void block(float cx, float cy, float w, float h, float r, Colour c, float alpha = 1) { shape(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2, c, alpha, [=](float a, float b) { return box(a, b, cx, cy, w, h, r); }); }
  // A pane of glass: barely there, and brighter along its upper edge
  void glass(float cx, float cy, float w, float h, float r, Colour c = GLASS, float much = 1) {
    block(cx, cy, w, h, r, c, .10f * much);
    const int a = std::max(this->left, int(cx - w / 2 + shift) - 1), b = std::min(this->right - 1, int(cx + w / 2 + shift) + 1);
    if (a > b) return;
    const Ink ink(c);
    for (int y = std::max(from, int(cy - h / 2) - 1); y <= std::min(to - 1, int(cy + h / 2) + 1); y++) {
      uint16_t *row = points + y * wide;
      const float high = (.42f - .34f * (y - cy + h / 2) / h) * much * dim(y);
      const bool sides = fabsf(y - cy) < h / 2 - 3; const int left = int(cx - w / 2 + shift + r) + 2, right = int(cx + w / 2 + shift - r) - 2; // between them there is only the upper and the lower edge
      for (int x = a; x <= b; x++) {
        if (sides && x >= left && x < right) x = right;
        const float in = 1.1f - fabsf(box(x - shift, y, cx, cy, w, h, r) + .6f);
        if (in > 0) ink.on(row[x], uint32_t(std::min(in, 1.f) * high));
      }
    }
  }
  // A picture that is ready, w points wide in memory, with round corners. Its part from (px, py) on, shown at (x, y)
  void picture(const uint16_t *in, int stride, int high, int px, int py, int x, int y, int w, int h, int r = 0) {
    for (int row = std::max({from, y, y - py}); row < std::min({to, y + h, y - py + high}); row++) {
      const float down = r - std::min(row - y, y + h - 1 - row) - .5f; // in a corner: how far in it begins
      const int in_ = r && down > 0 ? int(r - sqrtf(r * r - down * down) + .5f) : 0;
      const int a = std::max({left, x + in_, x - px}), b = std::min({right, x + w - in_, x - px + stride});
      if (a < b) memcpy(points + row * wide + a, in + size_t(row - y + py) * stride + a - x + px, (b - a) * 2);
    }
  }
  void blown(const uint16_t *in, int stride, int high, int px, int py) { // the same three times as large, from (px, py) on: soft, until the sharp one is here
    for (int row = std::max(from, -py); row < std::min(to, high * 3 - py); row++)
      for (int x = std::max(left, -px), end = std::min(right, stride * 3 - px); x < end; x++) points[row * wide + x] = in[(row + py) / 3 * stride + (x + px) / 3];
  }
  // The same in any size: 1 is as it is. fine: mixed from four points, for a picture that stands still
  void scaled(const uint16_t *in, int stride, int high, float px, float py, float size, bool fine) {
    const int32_t step = int32_t(65536 / size), x0 = int32_t(px / size * 65536), y0 = int32_t(py / size * 65536), most = (stride - 1) << 16, low = (high - 1) << 16;
    auto wide_ = [](uint16_t p) { const uint32_t v = __builtin_bswap16(p); return (v | v << 16) & 0x07E0F81F; };
    for (int row = from; row < to; row++) {
      const int64_t y = int64_t(row) * step + y0;
      if (y < 0 || y > low) continue;
      const uint16_t *one = in + size_t(y >> 16) * stride, *two = (y >> 16) + 1 < high ? one + stride : one; const uint32_t down = uint32_t(y) >> 11 & 31;
      int a = left, b = right; // only where it is
      while (a < b && int64_t(a) * step + x0 < 0) a++;
      while (a < b && int64_t(b - 1) * step + x0 > most) b--;
      uint32_t x = uint32_t(int64_t(a) * step + x0); uint16_t *to_ = points + row * wide + a;
      if (!fine) { for (; a < b; a++, x += step) *to_++ = one[x >> 16]; continue; }
      for (; a < b; a++, x += step) {
        const uint32_t n = x >> 16, over = x >> 11 & 31, m = int(n) + 1 < stride ? n + 1 : n;
        auto mixed = [](uint32_t p, uint32_t q, uint32_t k) { return (p + ((q - p) * k >> 5)) & 0x07E0F81F; };
        const uint32_t v = mixed(mixed(wide_(one[n]), wide_(one[m]), over), mixed(wide_(two[n]), wide_(two[m]), over), down);
        *to_++ = __builtin_bswap16(uint16_t(v | v >> 16));
      }
    }
  }
  // One eye of light: a soft body, brighter above, with a glow around it. bend: 0 a pill, 1 a smile
  void eye(float x, float y, float w, float h, float bend, Colour above, Colour below, float much = 1) {
    constexpr float GLOW = 22, SEEN = 14.5f; // further out the glow is weaker than the darkest shade of the glass
    const float r = std::min(w, h) / 2, sag = bend * w * .34f, y0 = y - h / 2 - sag - SEEN, y1 = y + h / 2 + sag + SEEN;
    Ink inks[16]; for (int i = 0; i < 16; i++) inks[i] = Ink(mix(above, below, i / 15.f));
    const int a = std::max(left, int(x - w / 2 - SEEN)), b = std::min(right - 1, int(x + w / 2 + SEEN));
    for (int row = std::max(from, int(y0)); row <= std::min(to - 1, int(y1)); row++) {
      uint16_t *line = points + row * wide; const Ink &ink = inks[std::clamp(int((row - y + h / 2) / h * 15), 0, 15)];
      if (bend == 0) { // straight: only its edge and the glow need thought, the inside is one colour
        const float qy = std::max(fabsf(row - y) - (h / 2 - r), 0.f), reach = r + SEEN, flat = w / 2 - r;
        if (qy >= reach) continue;
        const float out = flat + sqrtf(reach * reach - qy * qy), in = qy < r - 1 ? flat + sqrtf((r - 1) * (r - 1) - qy * qy) : -1;
        const int first = std::max(a, int(ceilf(x - out))), last = std::min(b, int(x + out)), in0 = in < 0 ? last + 1 : std::max(first, int(ceilf(x - in))), in1 = in < 0 ? last : std::min(last, int(x + in));
        auto edge = [&](int col) {
          const float qx = std::max(fabsf(col - x) - flat, 0.f), far = (qy > 0 ? sqrtf(qx * qx + qy * qy) : qx) - r;
          if (far >= SEEN) return;
          const float glow = 1 - std::max(far, 0.f) / GLOW, light = far < .5f ? std::min(.5f - far, 1.f) : 0;
          ink.on(line[col], uint32_t(256 * much * std::max(light, .34f * glow * glow * glow)));
        };
        for (int col = first; col < std::min(in0, last + 1); col++) edge(col);
        for (int col = in0; col <= in1; col++) ink.on(line[col], uint32_t(256 * much));
        for (int col = std::max(in1 + 1, in0); col <= last; col++) edge(col);
        continue;
      }
      for (int col = a; col <= b; col++) {
        const float u = (col - x) * 2 / w, far = box(col, row + sag * (1 - std::min(u * u, 1.6f)), x, y, w, h, r);
        if (far >= SEEN) continue;
        const float glow = 1 - std::max(far, 0.f) / GLOW, light = far < .5f ? std::min(.5f - far, 1.f) : 0;
        ink.on(line[col], uint32_t(256 * much * std::max(light, .34f * glow * glow * glow)));
      }
    }
  }
  float words(const Letters &set, float x, float base, const std::string &text, Colour c, float alpha = 1) { // base: the line they stand on
    float at = x + shift;
    if (!sees(base - set.size * 1.5f, base + set.size)) return x + width_of(set, text.c_str());
    const Ink ink(c);
    uint32_t alphas[16]; uint16_t alone[16]; // for the sixteen shades of a letter; and what they look like on black
    for (int i = 0; i < 16; i++) alphas[i] = uint32_t(i * 17.07f * alpha), alone[i] = 0, ink.on(alone[i], alphas[i]);
    for (const char *p = text.c_str(); *p;) {
      const Letter *l = find(set, next_letter(p));
      if (!l) continue;
      if (at > SIDE) break;
      const int x0 = int(lroundf(at)) + l->left, y0 = int(lroundf(base)) - l->top, a = std::max(0, left - x0), b = std::min<int>(l->w, right - x0);
      if (a < b) for (int y = std::max(0, from - y0), last = std::min<int>(l->h, to - y0); y < last; y++) {
        const uint32_t much = dim(y0 + y);
        uint16_t *row = points + (y0 + y) * wide + x0;
        for (int w = a, n = y * l->w + a; w < b; w++, n++) {
          const uint32_t two = set.shades[l->at + n / 2];
          if (!two) { if (!(n & 1)) w++, n++; continue; }
          const uint32_t shade = n & 1 ? two >> 4 : two & 15;
          if (!shade) continue;
          if (much == 256 && !row[w]) row[w] = alone[shade]; else ink.on(row[w], alphas[shade] * much >> 8);
        }
      }
      at += l->wide / 16.f;
    }
    return at - shift;
  }
  bool sees(float y0, float y1) const { return y1 >= from && y0 < to; }
  // The same for words that may be too long. They are only measured where they are seen: a page is drawn in 47 strips
  void brief(const Letters &set, float x, float base, const std::string &text, float width, Colour c, float alpha = 1) { if (sees(base - set.size * 1.5f, base + set.size)) words(set, x, base, shortened(set, text, width), c, alpha); }
  void centredBrief(const Letters &set, float base, const std::string &text, float width, Colour c, float alpha = 1, float x = MIDDLE) { if (sees(base - set.size * 1.5f, base + set.size)) centred(set, base, shortened(set, text, width), c, alpha, x); }
  void centred(const Letters &set, float base, const std::string &text, Colour c, float alpha = 1, float x = MIDDLE) { if (sees(base - set.size * 1.5f, base + set.size)) words(set, x - width_of(set, text.c_str()) / 2, base, text, c, alpha); }
};

// The dial of the light, from lower left over the top to lower right: a dark track, and colours up to `end`. The angle and the
// edge of each of its points are worked out once.
class Dial {
  static constexpr int FINE = 1024;
  uint32_t *all = nullptr; // column (9 bits), angle (10), how much of the point it covers (9, 256 is all)
  uint32_t row[SIDE + 1] = {};
  Ink colours[128];
  float r, half; Colour one;

public:
  template <class Give> void begin(Give give, float radius, float thick, Colour from, Colour to) {
    r = radius; half = thick; one = from;
    for (int i = 0; i < 128; i++) colours[i] = Ink(mix(from, to, i / 127.f));
    const size_t need = size_t(2 * float(M_PI) * r * (2 * half + 2) * .8f) + 2000;
    all = (uint32_t *)give(need * sizeof(uint32_t));
    uint32_t count = 0;
    for (int y = 0; y < SIDE; y++) {
      row[y] = count;
      for (int x = 0; x < SIDE; x++) {
        const float dx = x - MIDDLE, dy = y - MIDDLE, edge = std::min(1.f, half + .5f - fabsf(far_off(dx, dy) - r));
        if (edge <= 0) continue;
        const float angle = atan2f(dx, -dy) * 180 / float(M_PI);
        if (fabsf(angle) <= 135 && count < need) all[count++] = uint32_t(x) << 19 | uint32_t((angle + 135) / 270 * (FINE - 1)) << 9 | uint32_t(edge * 256);
      }
    }
    row[SIDE] = count;
  }
  void draw(Canvas &c, float end) const {
    const uint32_t until = end <= -135 ? 0 : uint32_t((std::min(end, 135.f) + 135) / 270 * (FINE - 1)) + 1;
    const Ink dark(GLASS);
    for (int y = c.from; y < c.to; y++) {
      uint16_t *to = c.points + y * c.wide;
      for (const uint32_t *p = all + row[y], *last = all + row[y + 1]; p < last; p++) {
        const uint32_t one = *p, at = one >> 9 & 1023, edge = one & 511; const int x = one >> 19;
        if (x < c.left || x >= c.right) continue;
        if (at < until) colours[at >> 3].on(to[x], edge); else dark.on(to[x], edge * 36 >> 8);
      }
    }
    auto cap = [&](float at, Colour colour, float alpha) { // round ends: only the half beyond the end
      const float s = sinf(at * float(M_PI) / 180), k = -cosf(at * float(M_PI) / 180), x = MIDDLE + r * s, y = MIDDLE + r * k, side = at < 0 ? 1 : -1, h = half;
      c.shape(x - h, y - h, x + h, y + h, colour, alpha, [=](float a, float b) { return std::max(far_off(a - x, b - y) - h, ((a - x) * -k + (b - y) * s) * side); });
    };
    cap(135, GLASS, .14f); cap(-135, end > -135 ? one : GLASS, end > -135 ? 1 : .14f);
  }
};

// Cauta's ring of three woven threads of light, along the edge of the screen. Where each point lies is worked out once,
// row by row, so that it can be added to a few rows at a time while they are on their way to the screen.
class Ring {
  static constexpr int STEPS = 1024, REACH = 19 * 16, FINE = 2048, BELOW = 816 - REACH, ROOM = 1408; // the tables are so wide that no point can miss them
  static constexpr int RADIUS = 216;
  uint32_t *all = nullptr;    // column (9 bits), angle (10), distance from the middle in sixteenths (13)
  uint32_t row[SIDE] = {};     // where each row begins in it
  uint32_t half[SIDE] = {};    // and where its right half begins
  int16_t leftmost[SIDE] = {}, rightmost[SIDE] = {}, lefts[SIDE] = {}, rights[SIDE] = {}; // the first column of both, and how many points; each half is without a gap
  mutable uint16_t *kept = nullptr; // what the ring gives to each point, from the last time it was worked out
  int every = 1; uint32_t count = 0; bool blank = true; // only every so many rows are worked out anew, in turns
  uint32_t lit[3][ROOM] = {}; // the colour of a thread beside its middle: red, green and blue with 10 bits each, so that three can be added at once
  struct Spoke { int16_t from[3]; uint16_t light; } spokes[STEPS]; // where the three threads begin at this angle, and how bright they are
  int16_t wave[FINE];         // a sine, 16384 is 1
  uint8_t shine[3][REACH];    // how bright a thread is at this distance from its middle
  Colour tint[3] = {1, 1, 1};
  bool on = false;
  int sine(uint32_t turn) const { return wave[turn >> 21]; } // the whole circle is 2^32, so it goes round by itself

public:
  static constexpr int INNER = 184, SEAM = MIDDLE + 1; // SEAM: an even column, between the left and the right half
  static constexpr size_t need() { return size_t(3.15f * (233.5f * 233.5f - INNER * INNER)) + 4000; }
  template <class Give> void begin(Give give) { // give: memory for so many bytes
    all = (uint32_t *)give(need() * sizeof(uint32_t));
    uint32_t count = 0;
    for (int y = 0; y < SIDE; y++) for (int side = 0; side < 2; side++) {
      bool any = false;
      for (int x = side ? SEAM : 0; x < (side ? SIDE : SEAM); x++) {
        const float dx = x - MIDDLE + .5f, dy = y - MIDDLE + .5f, far = far_off(dx, dy);
        if (far < INNER || far > 233.5f || count >= need() - 1) continue;
        if (!any) { any = true; if ((count ^ x) & 1) count++; (side ? half : row)[y] = count; (side ? rightmost : leftmost)[y] = x; } // even columns at even places: so two go at once
        all[count++] = uint32_t(x) << 23 | (uint32_t(lroundf((atan2f(dy, dx) / (2 * float(M_PI)) + 1) * STEPS)) % STEPS) << 13 | uint32_t(far * 16);
        (side ? rights : lefts)[y]++;
      }
    }
    kept = (uint16_t *)give(need() * sizeof(uint16_t));
    for (int i = 0; i < FINE; i++) wave[i] = int16_t(lroundf(16384 * sinf(i * 2 * float(M_PI) / FINE)));
    const float wide[3] = {3.1f, 2.5f, 1.1f}, glow[3] = {.30f, .26f, .10f};
    for (int n = 0; n < 3; n++) for (int i = 0; i < REACH; i++) {
      const float d = i / 16.f, body = std::clamp(wide[n] + .5f - d, 0.f, 1.f), halo = glow[n] * expf(-std::max(0.f, d - wide[n]) / (n == 2 ? 2.f : 5.5f));
      shine[n][i] = uint8_t(255 * std::max(body, halo) * (i >= REACH - 96 ? (REACH - i) / 96.f : 1.f));
    }
  }
  void none() { on = false; blank = true; }
  bool rests() const { return !on || !every; } // it is where it was in the last picture
  // How it lies in the next picture. turn: how far it has moved (1 is once around), deep: how far the threads swing (0 to 1),
  // strong: how bright, sweep: 0 even light, 1 a light that runs around. inTurns: work out only every so many rows, when it moves so
  // little that nobody sees the others wait for a moment. 0: none, it stands still
  void lay(double turn, float deep, float strong, float sweep, Colour one = MINT, Colour two = LIME, int inTurns = 1, Colour three = 0xFFFFFF) {
    on = true; every = blank ? 1 : inTurns; blank = false; count++;
    const Colour now[3] = {one, two, three};
    for (int n = 0; n < 3; n++) if (now[n] != tint[n]) {
      tint[n] = now[n]; every = 1;
      for (int i = 1; i < 2 * REACH; i++) { const int s = shine[n][abs(i - REACH)]; lit[n][BELOW + i] = uint32_t(s * (tint[n] >> 16 & 255) >> 8) << 20 | uint32_t(s * (tint[n] >> 8 & 255) >> 8) << 10 | uint32_t(s * (tint[n] & 255) >> 8); }
    }
    auto part = [](double of) { return uint32_t(int64_t((of - floor(of)) * 4294967296.)); };
    constexpr double TURN = 1 / (2 * M_PI);
    const uint32_t quarter = 1u << 30, phase[3] = {0, part(1.9 * TURN), part(3.9 * TURN)}, moved[3] = {part(turn), part(-turn), part(turn)}, slow = part(turn * .6), run = part(-turn * 1.7) + quarter, lean = part(.8 * TURN) + quarter;
    const int swing = int(16 * (13 * std::min(deep, 1.2f) + 2.5f)), bright = int(256 * strong), sweeps = int(256 * sweep);
    for (int a = 0; a < STEPS; a++) {
      const uint32_t at = uint32_t(a) << 22;
      Spoke &s = spokes[a];
      for (int n = 0; n < 3; n++) {
        const int wide = (9830 + (6554 * (sine(at - phase[n] + slow + quarter) >> 2) >> 12)) >> 2; // .6 + .4 of a cosine, 4096 is 1
        s.from[n] = int16_t(16 * RADIUS + ((swing * (sine(3 * at + phase[n] + moved[n]) >> 2) >> 12) * wide >> 12) - REACH - BELOW);
      }
      const int calm = 200 + (56 * (sine(at + lean) >> 6) >> 8), r = 128 + (sine(at + run) >> 7), runs = 41 + (243 * (r * r >> 8) >> 8) * r / 256; // 256 is 1
      s.light = uint16_t(bright * ((calm * (256 - sweeps) + sweeps * runs) >> 8) >> 8);
    }
  }
  // Add it to a part of the picture: these rows, from column x0 to before x1. out is only this part
  void add(uint16_t *out, int y, int rows, int x0 = 0, int x1 = SIDE) const {
    if (!on) return;
    const int wide = x1 - x0;
    out -= x0;
    for (int end = y + rows; y < end; y++, out += wide) {
      const bool anew = every == 1 || (every && (y + count) % every == 0);
      if (x0 < SEAM) { if (anew) work(row[y], lefts[y]); lay_on(out + leftmost[y], kept + row[y], lefts[y]); }
      if (x1 > SEAM) { if (anew) work(half[y], rights[y]); lay_on(out + rightmost[y], kept + half[y], rights[y]); }
    }
  }

private:
  void work(uint32_t begin, int size) const {
    uint16_t *to = kept + begin;
    for (const uint32_t *p = all + begin, *last = p + size; p < last; p++) {
      const uint32_t one = *p; const Spoke &s = spokes[one >> 13 & 1023];
      const int far = one & 8191;
      const uint32_t sum = lit[0][far - s.from[0]] + lit[1][far - s.from[1]] + lit[2][far - s.from[2]];
      if (!sum) { *to++ = 0; continue; }
      const uint32_t much = s.light;
      uint32_t red = (sum >> 20) * much >> 8, green = (sum >> 10 & 1023) * much >> 8, blue = (sum & 1023) * much >> 8;
      if ((red | green | blue) > 255) { red = std::min<uint32_t>(red, 255); green = std::min<uint32_t>(green, 255); blue = std::min<uint32_t>(blue, 255); }
      *to++ = __builtin_bswap16(uint16_t((red & 0xF8) << 8 | (green & 0xFC) << 3 | blue >> 3));
    }
  }
  static inline void over(uint16_t *dot, uint32_t add) {
    const uint32_t a = __builtin_bswap16(*dot), b = __builtin_bswap16(add), red = (a >> 11) + (b >> 11), green = (a >> 5 & 63) + (b >> 5 & 63), blue = (a & 31) + (b & 31);
    *dot = __builtin_bswap16(uint16_t(std::min<uint32_t>(red, 31) << 11 | std::min<uint32_t>(green, 63) << 5 | std::min<uint32_t>(blue, 31)));
  }
  static void lay_on(uint16_t *dot, const uint16_t *light, int count) {
    typedef uint32_t __attribute__((may_alias)) Two;
    if (count && uintptr_t(light) & 2) { over(dot++, *light++); count--; }
    for (; count > 1; count -= 2, light += 2, dot += 2) {
      const uint32_t add = *(const Two *)light;
      if (!add) continue;
      if (!*(Two *)dot) { *(Two *)dot = add; continue; }
      over(dot, light[0]); over(dot + 1, light[1]);
    }
    if (count) over(dot, *light);
  }
};

// The parts in which a picture goes to the screen, each with at most `most` points. The glass is round: what lies outside is
// never sent. edge: only where the ring is, for when nothing else has changed. The chip wants even beginnings and sizes.
struct Piece { int16_t y, rows, x0, x1; };
using Rows = uint64_t; // a bit for every ten rows
constexpr int SLICE = 10, SLICES = (SIDE + SLICE - 1) / SLICE;
constexpr Rows ALL_ROWS = (Rows(1) << SLICES) - 1;
inline Rows rows_between(float y0, float y1) { // both included
  const int a = std::clamp(int(y0), 0, SIDE - 1) / SLICE, b = std::clamp(int(ceilf(y1)), 0, SIDE - 1) / SLICE;
  return a > b ? 0 : (ALL_ROWS >> (SLICES - 1 - b + a)) << a;
}
inline Rows rows_of(const Piece &p) { return rows_between(p.y, p.y + p.rows - 1); }
inline std::vector<Piece> pieces(bool edge, int most) {
  auto chord = [](float radius, int y) { const float dy = y - MIDDLE + .5f; return radius > fabsf(dy) ? sqrtf(radius * radius - dy * dy) : 0.f; };
  std::vector<Piece> out;
  for (int side = edge ? -1 : 0; side <= 1; side += 2) { // left and right of the middle, or both in one
    Piece now = {}; int used = 0;
    for (int y = 0; y < SIDE; y += 2) {
      const int far = int(std::max(chord(234.5f, y), chord(234.5f, y + 1))) + 1, hole = edge ? std::max(0, int(std::min(chord(Ring::INNER, y), chord(Ring::INNER, y + 1))) - 2) : 0;
      const int x0 = std::max(0, side > 0 ? std::max(MIDDLE + hole, Ring::SEAM) : MIDDLE - far) & ~1, x1 = std::min(SIDE, ((side < 0 ? MIDDLE - hole : MIDDLE + far) + 1) & ~1);
      const Piece more = now.rows ? Piece{now.y, int16_t(now.rows + 2), std::min<int16_t>(now.x0, x0), std::max<int16_t>(now.x1, x1)} : Piece{int16_t(y), 2, int16_t(x0), int16_t(x1)};
      const int area = more.rows * (more.x1 - more.x0), need = used + 2 * (x1 - x0);
      if (now.rows && (area > most || area > need * 5 / 4)) { out.push_back(now); now = {int16_t(y), 2, int16_t(x0), int16_t(x1)}; used = 2 * (x1 - x0); }
      else { now = more; used = need; }
    }
    out.push_back(now);
  }
  return out;
}
// What has to go out when only some rows have changed: those, and everywhere else the ring, if it moved
inline void choose(const std::vector<Piece> &whole, const std::vector<Piece> &edge, Rows changed, bool ring, std::vector<Piece> &out) {
  bool there[SIDE] = {};
  out.clear();
  for (auto &p : whole) if (rows_of(p) & changed) { out.push_back(p); std::fill(there + p.y, there + p.y + p.rows, true); }
  if (ring) for (auto &p : edge) if (std::find(there + p.y, there + p.y + p.rows, false) != there + p.y + p.rows) out.push_back(p);
}
