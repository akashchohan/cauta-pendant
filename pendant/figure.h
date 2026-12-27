// Cauta's figure: a small plush toy whose movements were drawn on a computer (figure/pack.py tells how the file is laid out). They lie beside
// the program and are read from there. Here: which picture comes next, and how it bends when the pendant moves.
#pragma once
#include "paint.h"

// A point of the glass with its colours apart, so that all three are worked out at once; and `much` of it, of 32
inline uint32_t apart(uint16_t p) { p = __builtin_bswap16(p); return (p | uint32_t(p) << 16) & 0x07E0F81Fu; }
inline uint16_t together(uint32_t p) { return __builtin_bswap16(uint16_t(p | p >> 16)); }
inline uint32_t dimmed(uint32_t p, int much) { return p * much >> 5 & 0x07E0F81Fu; }

class Figure {
public:
  enum { REST, LEFT, RIGHT, CURIOUS, HELLO, LISTENS, THINKS, SPEAKS, DIZZY, JOY, GLAD, SITS, SLEEPS, FALLS, RISES, POINTS, SMALL, CLIPS };
  static constexpr int FEET = 388;  // where it stands
  struct Clip { uint16_t first, way, round, kind, beside, none; };
  struct Pose { int frame = -1, lean = 0, tall = 256, right = 0, cut = SIDE; bool operator==(const Pose &o) const { return frame == o.frame && lean == o.lean && tall == o.tall && right == o.right && cut == o.cut; } }; // lean: how far its head is to the right, in points. tall: 256 is as drawn. right: all of it moved aside. cut: below this row nothing is drawn
  struct Part { Rows rows = 0; int x0 = SIDE, x1 = 0; // a part of the glass
    void add(float y0, float y1, int a, int b) { rows |= rows_between(y0, y1); x0 = std::min(x0, a); x1 = std::max(x1, b); }
    Across across() const { return {int16_t(std::max(x0, 0) & ~1), int16_t(std::min(x1 + 1, SIDE) & ~1)}; } };

  // loaded: how much of it has arrived. It can stand and breathe before all of it is there: those pictures come first
  bool open(const void *data, size_t size, size_t loaded) {
    all = nullptr; const uint8_t *in = (const uint8_t *)data; if (!in || size < 12 + 512 || loaded < 12 + 512 || memcmp(in, "FIG2", 4)) return false;
    uint16_t many[2]; memcpy(many, in + 8, 4); if (many[0] != CLIPS || !many[1] || 12 + 512 + many[0] * sizeof(Clip) + many[1] * sizeof(Frame) > std::min(size, loaded)) return false;
    memcpy(colours, in + 12, 512); clips = (const Clip *)(in + 524); frames = (const Frame *)(clips + many[0]); count = many[1];
    for (int i = 0; i < CLIPS; i++) if (!clips[i].round || clips[i].first + clips[i].way + clips[i].round * (1 + clips[i].beside) > count) return false;
    size_t tables = 0; for (int i = 0; i < count; i++) { if (frames[i].rows < 0 || frames[i].at + frames[i].rows * sizeof(Row) > size || frames[i].base >= count) return false; tables = std::max<size_t>(tables, frames[i].at + frames[i].rows * sizeof(Row)); }
    if (loaded < tables) return false;
    const int rests = clips[REST].first + clips[REST].round * (1 + clips[REST].beside);
    for (int i = 0; i < count; i++) if (frames[i].rows > 0) { const Row &last = ((const Row *)(in + frames[i].at))[frames[i].rows - 1]; const size_t end = last.at + last.many; if (end > size || last.x + last.many > SIDE || (i < rests && end > loaded)) return false; }
    all = in; return true; }
  void close() { all = nullptr; }
  bool here() const { return all; }
  const Clip &clip(int one) const { return clips[one]; }
  static uint32_t check(const uint8_t *in, size_t size) { uint32_t c = ~0u; for (size_t i = 0; i < size; i++) { c ^= in[i]; for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xEDB88320 & -(c & 1)); } return ~c; } // as zlib.crc32

  // Where the glass changes from one pose to the next
  Part differs(const Pose &a, const Pose &b) const {
    Part out; if (a == b) return out;
    if (a.frame >= 0 && b.frame >= 0 && a.lean == b.lean && a.tall == b.tall && a.right == b.right && a.cut == b.cut) {
      const int x = frames[a.frame].base, y = frames[b.frame].base;
      if (x >= 0 && x == y) { cover(a, a.frame, out); cover(b, b.frame, out); return out; }
      if (x == b.frame) { cover(a, a.frame, out); return out; }
      if (y == a.frame) { cover(b, b.frame, out); return out; }
    }
    for (const Pose *p : {&a, &b}) for (int f = p->frame; f >= 0; f = frames[f].base) cover(*p, f, out);
    return out; }
  void paint(Canvas &c, const Pose &p) const { if (p.frame >= 0) for (int y = c.from, end = std::min(c.to, p.cut); y < end; y++) {
      const int high = FEET - y, from = p.tall == 256 ? y : FEET - (high * 256 + (high > 0 ? p.tall / 2 : -p.tall / 2)) / p.tall; if (from < 0 || from >= SIDE) continue;
      row(c, p, p.frame, y, from, bend(p.lean, from) + p.right);
      if (const int left = p.cut - y; p.cut < SIDE && left <= SOFT_) { uint16_t *one = c.points + y * c.wide; for (int x = c.left; x < c.right; x++) if (one[x]) one[x] = together(dimmed(apart(one[x]), left * 32 / (SOFT_ + 1))); } } } // it ends softly
  static constexpr int SOFT_ = 34;

private:
  struct Frame { int16_t y, rows, base, left, right, none; uint32_t at, none2; };
  struct Row { uint16_t x, many; uint32_t at; };
  const uint8_t *all = nullptr; const Clip *clips = nullptr; const Frame *frames = nullptr; int count = 0; uint16_t colours[256] = {};
  static int bend(int lean, int y) { const int h = std::max(FEET - y, 0); return lean ? (lean * h * h + (lean > 0 ? 43512 : -43512)) / 87025 : 0; } // 295 points above its feet it is all of it
  void cover(const Pose &p, int one, Part &out) const { const Frame &f = frames[one]; if (!f.rows) return;
    const int wide = p.tall == 256 ? 0 : int(125 * abs(256 - p.tall) / float(p.tall)) + 3, lean = bend(p.lean, f.y) + p.right; out.add(FEET - (FEET - f.y) * p.tall / 256.f - 1, FEET - (FEET - f.y - f.rows) * p.tall / 256.f + 1, f.left + std::min(lean, 0) - wide, f.right + std::max(lean, 0) + wide); }
  void row(Canvas &c, const Pose &p, int one, int y, int from, int lean) const {
    const Frame &f = frames[one]; if (f.base >= 0) row(c, p, f.base, y, from, lean);
    if (from < f.y || from >= f.y + f.rows) return;
    const Row &r = ((const Row *)(all + f.at))[from - f.y]; if (!r.many) return; const uint8_t *in = all + r.at; uint16_t *out = c.points + y * c.wide;
    if (p.tall == 256) {
      const int x = r.x + lean, a = std::max(c.left, x), b = std::min(c.right, x + r.many); if (a >= b) return;
      in += a - x; uint16_t *to = out + a, *end = out + b;
      while (to < end && uintptr_t(in) & 3) *to++ = colours[*in++];
      for (; end - to >= 4; to += 4, in += 4) { const uint32_t four = *(const uint32_t *)in; to[0] = colours[four & 255]; to[1] = colours[four >> 8 & 255]; to[2] = colours[four >> 16 & 255]; to[3] = colours[four >> 24]; }
      while (to < end) *to++ = colours[*in++];
      return; }
    const int mid = int(MIDDLE) + lean; const float step = p.tall / 256.f, back = 256.f / p.tall; // lower is wider
    for (int x = std::max(c.left, int(mid + (r.x - MIDDLE) * back) - 1), end = std::min(c.right, int(mid + (r.x + r.many - MIDDLE) * back) + 2); x < end; x++) { const int at = int(lroundf((x - mid) * step + MIDDLE)) - r.x; if (at >= 0 && at < r.many) out[x] = colours[in[at]]; }
  }
};

// All of them, packed, beside the program (figure/pack.py tells how), and a small portrait of each
class Album {
  const uint8_t *all = nullptr; int many = 0, wide = 0;
public:
  struct One { uint32_t at, packed, whole, check; };
  bool open(const void *data, size_t size) {
    all = nullptr; const uint8_t *in = (const uint8_t *)data; if (!in || size < 12 || memcmp(in, "FIGS", 4)) return false; uint16_t two[2]; memcpy(two, in + 8, 4); many = two[0]; wide = two[1];
    if (many < 1 || many > 32 || wide < 8 || wide > 200 || 12 + many * sizeof(One) + many * wide * wide * 2 > size) return false;
    for (int i = 0; i < many; i++) { const One &one = ((const One *)(in + 12))[i]; if (one.at > size || one.packed > size - one.at || one.whole > 6000000) return false; }
    all = in; return true; }
  bool here() const { return all; }
  int count() const { return many; }
  const One &one(int n) const { return ((const One *)(all + 12))[n % many]; }
  const uint8_t *data(int n) const { return all + one(n).at; }
  size_t largest() const { size_t most = 0; for (int i = 0; i < many; i++) most = std::max<size_t>(most, one(i).whole); return most; }
  // The same in any size. 2.2 times as large at 233 + aside, 196 it lies exactly on the head of the figure itself, so the one can become the other
  static constexpr float FULL = 2.2f, HEAD_Y = 196; static float aside(int n) { static constexpr int8_t ALL[] = {-1, 2, -4, 0, -1, 3, -3, -1}; return ALL[n % 8]; }
  void head(Canvas &c, int n, float x, float y, float size, float r) const {
    const uint16_t *in = (const uint16_t *)(all + 12 + many * sizeof(One)) + (n % many) * wide * wide; const float half = wide * size / 2; const int step = int(65536 / size), x0 = std::max({c.left, int(ceilf(x - half)), int(ceilf(x - r))});
    for (int j = std::max({c.from, int(ceilf(y - half)), int(ceilf(y - r))}), end = std::min({c.to, int(y + half), int(y + r)}); j < end; j++) {
      const int much = std::min(32, int((y + half - j) * 32 / (Figure::SOFT_ * size / FULL + 1))); const float d = j + .5f - y, across = sqrtf(std::max(r * r - d * d, 0.f)); const int v = std::clamp(int((d + half) * step) - 32768, 0, (wide - 1) << 16), v0 = v >> 16, dv = v >> 11 & 31; const uint16_t *a = in + v0 * wide, *b = v0 + 1 < wide ? a + wide : a; uint16_t *out = c.points + j * c.wide;
      const int left = int(ceilf(x - half)), from = std::max(x0, int(ceilf(x - across))), to = std::min({c.right, int(x + half), int(x + across)}); int u = int((left + .5f - x + half) * step) - 32768 + (from - left) * step; // the same wherever this piece begins
      for (int i = from; i < to; i++, u += step) { const int u1 = std::clamp(u, 0, (wide - 1) << 16), k = u1 >> 16, du = u1 >> 11 & 31, l = k + 1 < wide ? k + 1 : k; if (!(a[k] | a[l] | b[k] | b[l])) continue;
        const uint32_t up = (apart(a[k]) * (32 - du) + apart(a[l]) * du) >> 5 & 0x07E0F81Fu, low = (apart(b[k]) * (32 - du) + apart(b[l]) * du) >> 5 & 0x07E0F81Fu, p = (up * (32 - dv) + low * dv) >> 5 & 0x07E0F81Fu; out[i] = together(much < 32 ? dimmed(p, much) : p); } } }
  void portrait(Canvas &c, int n, float x, float y, float r) const { // in a circle
    const uint16_t *in = (const uint16_t *)(all + 12 + many * sizeof(One)) + (n % many) * wide * wide; const int x0 = int(x) - wide / 2, y0 = int(y) - wide / 2;
    for (int j = std::max(c.from, y0); j < std::min(c.to, y0 + wide); j++) { const float v = j + .5f - y; if (fabsf(v) >= r) continue; const int half = int(sqrtf(r * r - v * v)); uint16_t *out = c.points + j * c.wide;
      for (int i = std::max({c.left, x0, int(x) - half}), end = std::min({c.right, x0 + wide, int(x) + half}); i < end; i++) if (const uint16_t p = in[(j - y0) * wide + i - x0]) out[i] = p; } }
};

// Which picture comes next. It always goes through its resting pose, quickly back and then into what it wants, so nothing ever jumps.
// To its chair it walks; from there it comes when it is wanted, sleeps, or falls off when it is shaken
class Actor {
  static constexpr float STEP = 1000 / 30.f;
  int now_ = Figure::REST, blink = -1, next = 40, mouth = 0; float at = 0, phase = 0, due = 0; bool back = false; uint32_t dice = 7;
public:
  int plays() const { return now_; }
  int laps = 0;  // rounds of this movement so far
  int frame(const Figure &f) const {
    const auto &c = f.clip(now_);
    if (now_ == Figure::REST) { const int one = level(c); return !blink_() ? c.first + one : c.first + c.round + one * c.beside + blink_() - 1; }
    if (at < c.way) return c.first + int(at);
    const int one = turn(c), beside = now_ == Figure::SPEAKS ? mouth : c.beside == 1 && blink_() ? 1 : 0; return beside && c.beside ? c.first + c.way + c.round + one * c.beside + std::min<int>(beside, c.beside) - 1 : c.first + c.way + one; }
  bool seated(const Figure &f) const { return now_ == Figure::SLEEPS || now_ == Figure::FALLS || now_ == Figure::RISES || (now_ == Figure::SITS && at >= f.clip(now_).way - 3); }
  void go(const Figure &f, float passed, int wish, float loud) {
    for (due = std::min(due + passed, 4 * STEP); due >= STEP - 1; due -= STEP) step(f, wish, loud); }
private:
  int blink_() const { return blink < 0 ? 0 : blink == 0 || blink == 3 ? 1 : 2; }
  int level(const Figure::Clip &c) const { return std::clamp(int(lroundf((sinf(phase) + 1) / 2 * (c.round - 1))), 0, c.round - 1); }
  int turn(const Figure::Clip &c) const { const int n = c.round, r = int(at) - c.way; if (c.kind == 1 || n < 2) return std::clamp(r % n, 0, n - 1); const int two = r % (2 * n - 2); return two < n ? two : 2 * n - 2 - two; } // there and back
  static float pace(int one) { return one == Figure::SLEEPS ? .10f : one == Figure::SITS ? .12f : one == Figure::LISTENS ? .22f : one == Figure::GLAD ? .2f : one == Figure::THINKS ? .15f : one == Figure::SPEAKS ? .25f : one == Figure::HELLO || one == Figure::DIZZY || one == Figure::JOY || one == Figure::FALLS ? .5f : 1; }
  static float into(int one) { return one == Figure::SITS ? .32f : one == Figure::SLEEPS ? .12f : one == Figure::FALLS ? .6f : .8f; } // pictures a step on the way there
  void step(const Figure &f, int wish, float loud) {
    dice = dice * 1664525u + 1013904223u;
    if (blink >= 0) { if (++blink > 3) blink = -1, next = 50 + (dice >> 20) % 90; } else if (--next <= 0) blink = 0;
    const int open = std::clamp(int(loud * 5.2f), 0, 4); mouth += open > mouth ? std::min(open - mouth, 2) : open < mouth ? -1 : 0;
    if (now_ == Figure::SITS && wish == Figure::DIZZY && seated(f)) { now_ = Figure::FALLS; at = laps = 0; return; }
    if (now_ == Figure::SLEEPS && wish != Figure::SLEEPS) { now_ = wish == Figure::DIZZY ? Figure::FALLS : Figure::SITS; at = wish == Figure::DIZZY ? 0 : f.clip(Figure::SITS).way; laps = 0; return; }
    const auto &c = f.clip(now_);
    if (now_ == Figure::FALLS) { at += at < c.way ? into(now_) : pace(now_); if (at >= c.way + c.round) { at -= c.round; if (++laps && wish != Figure::DIZZY) { now_ = Figure::RISES; at = 0; } } return; }
    if (now_ == Figure::RISES) { at += .4f; if (at >= c.round) { now_ = Figure::SITS; at = f.clip(Figure::SITS).way - 4; } return; } // it stands before its chair, and goes on from there
    if (now_ == Figure::SITS && wish == Figure::SLEEPS) { if (at < c.way) at += into(now_); else now_ = Figure::SLEEPS, at = 0; return; }
    if (wish == Figure::SLEEPS && now_ != Figure::SLEEPS) wish = Figure::SITS;
    if (now_ == Figure::REST) {
      if (wish == Figure::REST) { phase += .055f; return; }
      const float mid = sinf(phase); if (fabsf(mid) > .16f) { phase += (cosf(phase) * mid > 0 ? -1 : 1) * .30f; return; } // first its breath, for a moment nobody sees
      now_ = wish; at = 0; back = false; laps = 0; phase = 0; return; }
    if (at < c.way) { // on its way there, or back
      back = wish != now_; at += back ? (now_ == Figure::SITS ? -.9f : -1.6f) : into(now_); if (at < 0) { now_ = Figure::REST; at = 0; back = false; phase = 0; } return; }
    const int round = c.kind == 1 ? c.round : std::max(2 * c.round - 2, 1);
    if (wish == now_) { at += pace(now_); if (at >= c.way + round) at -= round, laps++; return; }
    const int r = int(at) - c.way; if (r < 2 || round - r < 2) at = c.way - 1; else at += r * 2 > round ? 1 : -1; // the shorter way to where the round began
    if (at < 0) { now_ = Figure::REST; at = 0; phase = 0; } }
};
