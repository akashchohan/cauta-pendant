// The pendant as a mouse and a keyboard for a computer. Here is only the thinking: how a hand's movement becomes one of the
// pointer, and which reports go out. Nothing needs the board: test/mouse.cpp tries it.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <deque>
#include <functional>
#include <string>

// The movement chip's axes: 0 is the top of the glass, 1 its right side, 2 the way into the glass.
// turn: degrees a second around each. held: which of them points to the sky, about 1 long.
class Air {
  float low[3], high[3], sum[3]; int count = 0;

public:
  bool rests = false; // nobody moves it
  float zero[3] = {}; bool known = false, learnt = false; // what the chip says when nothing turns: up to 15 degrees a second. learnt: just now, so that it can be kept
  // yaw: to the right. pitch: up. Both in degrees a second, however it is held: flat like a remote, or upright. over: it stands on its head
  void feel(const float turn[3], const float held[3], bool over, float &yaw, float &pitch, int top = 0) { // top: which side of the board is up, see Face
    if (!count) for (int i = 0; i < 3; i++) { low[i] = 1e9f; high[i] = -1e9f; sum[i] = 0; }
    for (int i = 0; i < 3; i++) { low[i] = std::min(low[i], turn[i]); high[i] = std::max(high[i], turn[i]); sum[i] += turn[i]; }
    if (++count >= 60) { // the chip never says quite 0. A hand always trembles, so what does not change at all is its error
      bool still = true; for (int i = 0; i < 3; i++) still &= high[i] - low[i] < 1.6f && std::fabs(sum[i] / count) < 20;
      // In a hand it never lies quite still. A first guess is better than none, and then it follows slowly while the hand is calm
      bool calm = true; for (int i = 0; i < 3; i++) calm &= high[i] - low[i] < 9 && std::fabs(sum[i] / count) < 25 && (!known || std::fabs(sum[i] / count - zero[i]) < 2);
      if (still || calm) { for (int i = 0; i < 3; i++) zero[i] += (sum[i] / count - zero[i]) * (still || !known ? 1 : .08f); learnt |= still; known = true; }
      rests = still; count = 0;
    }
    float w[3], g[3]; const float long_ = std::max(std::sqrt(held[0] * held[0] + held[1] * held[1] + held[2] * held[2]), .1f);
    for (int i = 0; i < 3; i++) { w[i] = turn[i] - zero[i]; g[i] = held[i] / long_; }
    if (top) for (float *v : {w, g}) { const float a = v[0], s = top == 1 ? 1 : -1; v[0] = -s * v[1]; v[1] = s * a; }
    // where it points: its top, or, held upright, the side away from the eyes
    const bool upright = std::fabs(g[0]) > .75f; const float s = over && !upright ? -1 : 1;
    const float p[3] = {upright ? 0 : s, 0, upright ? 1.f : 0};
    float r[3] = {p[1] * g[2] - p[2] * g[1], p[2] * g[0] - p[0] * g[2], p[0] * g[1] - p[1] * g[0]}; // to the right, level
    const float wide = std::sqrt(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]);
    if (wide < .2f) { r[0] = 0; r[1] = over ? -1 : 1; r[2] = 0; } else for (float &one : r) one /= wide;
    yaw = -(w[0] * g[0] + w[1] * g[1] + w[2] * g[2]); pitch = w[0] * r[0] + w[1] * r[1] + w[2] * r[2];
  }
  // Points for a movement of so many degrees a second: slowly it is fine, quickly it goes far, and a tremble is nothing
  static float gain(float speed, int pace) {
    const float near = std::clamp((speed - .8f) / 2.2f, 0.f, 1.f), fast = std::clamp((speed - 8) / 90, 0.f, 1.f);
    return near * near * (3 - 2 * near) * (11 + 17 * fast * (2 - fast)) * (pace == 0 ? .6f : pace == 2 ? 1.6f : 1);
  }
};

// Everything that goes to the computer. A press or a letter is never lost, however busy the air is; movements are added up.
class Remote {
public:
  enum { KEYS = 1, MOUSE = 2, MEDIA = 3 };
  enum { LOUDER = 1, QUIETER = 2, SILENT = 4, PLAY = 8 };
  static constexpr int LEFT = 1, RIGHT = 2;
  std::function<bool(int which, const uint8_t *what, size_t size)> send = [](int, const uint8_t *, size_t) { return false; };

  void move(float x, float y) { if (!holds) { dx += x; dy += y; } }
  void wheel(float y) { dw += y; }
  void buttons(int now) { if (now != wanted) { settle(); wanted = now; queue.push_back({MOUSE, {uint8_t(now), 0, 0, 0, 0, 0}, 6}); } }
  void click(int one) { buttons(one); buttons(0); }
  void media(int one) { queue.push_back({MEDIA, {uint8_t(one)}, 1}); queue.push_back({MEDIA, {0}, 1}); }
  void type(const std::string &words) {
    for (const char one : words) {
      uint8_t code, shift; if (queue.size() > 1200 || !key(one, code, shift)) continue;
      queue.push_back({KEYS, {shift, 0, code}, 8}); queue.push_back({KEYS, {}, 8});
    }
  }
  // A spoken order for the computer, and nothing else: whoever dictates a sentence with "click" in it still gets the word
  bool obey(const std::string &words) {
    std::string is; for (const char one : words) { if (one >= 'A' && one <= 'Z') is += char(one + 32); else if ((one >= 'a' && one <= 'z') || (one == ' ' && !is.empty() && is.back() != ' ')) is += one; }
    while (!is.empty() && is.back() == ' ') is.pop_back();
    struct Order { const char *words; char does; uint8_t a, b; }; // c: a button. d: twice. k: a key with cmd (8), shift (2). w: the wheel. m: sound
    static constexpr Order ALL[] = {{"click", 'c', LEFT, 0}, {"tap", 'c', LEFT, 0}, {"right click", 'c', RIGHT, 0}, {"double click", 'd', LEFT, 0}, {"open", 'd', LEFT, 0}, {"scroll down", 'w', 1, 0}, {"scroll up", 'w', 0, 0},
      {"enter", 'k', 40, 0}, {"return", 'k', 40, 0}, {"send", 'k', 40, 0}, {"escape", 'k', 41, 0}, {"delete", 'k', 42, 0}, {"next field", 'k', 43, 0}, {"copy", 'k', 6, 8}, {"paste", 'k', 25, 8}, {"cut", 'k', 27, 8}, {"undo", 'k', 29, 8}, {"redo", 'k', 29, 10},
      {"select all", 'k', 4, 8}, {"save", 'k', 22, 8}, {"new tab", 'k', 23, 8}, {"close tab", 'k', 26, 8}, {"close window", 'k', 26, 8}, {"next window", 'k', 53, 8}, {"switch app", 'k', 43, 8}, {"search", 'k', 44, 8}, {"spotlight", 'k', 44, 8},
      {"louder", 'm', LOUDER, 0}, {"volume up", 'm', LOUDER, 0}, {"quieter", 'm', QUIETER, 0}, {"volume down", 'm', QUIETER, 0}, {"mute", 'm', SILENT, 0}, {"play", 'm', PLAY, 0}, {"pause", 'm', PLAY, 0}};
    for (auto &one : ALL) if (is == one.words) {
      if (one.does == 'c') click(one.a); else if (one.does == 'd') click(one.a), click(one.a); else if (one.does == 'w') rolls = one.a ? 8 : -8; else if (one.does == 'm') media(one.a);
      else { queue.push_back({KEYS, {one.b, 0, one.a}, 8}); queue.push_back({KEYS, {}, 8}); }
      return true;
    }
    return false;
  }
  void hold(bool yes) { holds = yes; if (yes) dx = dy = 0; }
  bool idle() const { return queue.empty() && std::fabs(dx) < 1 && std::fabs(dy) < 1 && std::fabs(dw) < 1 && !rolls; }
  void drop() { queue.clear(); dx = dy = dw = 0; rolls = 0; wanted = 0; holds = false; } // the computer is gone
  void turn() { // about every 8 ms
    if (rolls && ++beats >= 8) { beats = 0; const int one = rolls > 0 ? 1 : -1; dw += one; rolls -= one; } // a spoken scroll, at a pace a Mac takes for a real one
    if (!queue.empty()) { const Report &one = queue.front(); if (send(one.which, one.what, one.size)) queue.pop_front(); return; }
    const int x = whole(dx, 2000), y = whole(dy, 2000), w = whole(dw, 100);
    if (!x && !y && !w) return;
    const uint8_t out[6] = {uint8_t(wanted), uint8_t(x), uint8_t(x >> 8), uint8_t(y), uint8_t(y >> 8), uint8_t(w)};
    if (send(MOUSE, out, sizeof out)) { dx -= x; dy -= y; dw -= w; }
  }
  // Where a letter is on an American keyboard
  static bool key(char one, uint8_t &code, uint8_t &shift) {
    static const char PLAIN[] = "\n\x1b\b\t -=[]\\\0;'`,./", ABOVE[] = "\0\0\0\0\0_+{}|\0:\"~<>?", TOP[] = "!@#$%^&*()";
    shift = 0;
    if (one >= 'a' && one <= 'z') { code = 4 + one - 'a'; return true; }
    if (one >= 'A' && one <= 'Z') { code = 4 + one - 'A'; shift = 2; return true; }
    if (one >= '1' && one <= '9') { code = 30 + one - '1'; return true; }
    if (one == '0') { code = 39; return true; }
    if (!one) return false;
    for (int i = 0; i < 10; i++) if (TOP[i] == one) { code = 30 + i; shift = 2; return true; }
    for (int i = 0; i < 17; i++) { if (PLAIN[i] == one) { code = 40 + i; return true; } if (ABOVE[i] == one) { code = 40 + i; shift = 2; return true; } }
    return false;
  }

private:
  struct Report { int which; uint8_t what[8]; size_t size; };
  std::deque<Report> queue;
  float dx = 0, dy = 0, dw = 0; int wanted = 0, rolls = 0, beats = 0; bool holds = false;
  static int whole(float x, int most) { return std::clamp(int(x), -most, most); }
  void settle() { // what was moved before a press arrives before it
    const int x = whole(dx, 2000), y = whole(dy, 2000); if (!x && !y) return;
    queue.push_back({MOUSE, {uint8_t(wanted), uint8_t(x), uint8_t(x >> 8), uint8_t(y), uint8_t(y >> 8), 0}, 6}); dx -= x; dy -= y;
  }
};

// The page of the mouse: what fingers and hand do to the pointer. It runs in the fast lane of the board (see feeling() in
// pendant.ino) and never waits for the picture; the picture asks it how it looks.
class Pad {
public:
  static constexpr float MIDDLE = 233;
  enum { NOTHING, LEFTKEY, RIGHTKEY, WHEEL, FLAT, TOOL, WAY, EDGE, GRIP }; // GRIP: while the thumb lies there, the hand moves the pointer; let go, and the arm may rest. EDGE: begun at the rim. Inwards it leads back; else it is what lies there. FLAT: the trackpad. TOOL: one of the four below. WAY: air or trackpad
  enum { NOWISH, KEYBOARD, AWAY, OTHERWAY };
  Remote &remote; bool air = true; int pace = 1;
  volatile uint8_t zone = NOTHING, tool = 0, down = 0, wish = NOWISH; // down: 1 the left button, 2 the right one. wish: for the slow lane
  explicit Pad(Remote &r) : remote(r) {}
  void leave() { if (down) remote.buttons(0); down = 0; zone = NOTHING; on = false; two = 0; freeze = 0; tapped = 0; rollSpeed = 0; }
  int looks() const { return zone | tool << 4 | down << 8; }

  void touch(int fingers, float x, float y, float x2, float y2, uint32_t now) { // fingers: 0 when the last one left
    if (!fingers) { rollSpeed = 0; if (on) up(now); return; }
    if (!on) { begin(x, y, now); }
    if (zone == FLAT && fingers == 2 && !down) { // two roll the wheel; two that only touch are the right button
      const float mid = (y + y2) / 2; if (!two) { rolled = 0; } else { const float dy = mid - midY; if (std::fabs(dy) < 60) { rolled += std::fabs(dy); if (rolled > 10) rolls(dy, now); } }
      two++; midY = mid; lx = x; ly = y; return;
    }
    if (two) return; // one of the two was lifted first
    const float dx = x - lx, dy = y - ly; const uint32_t passed = std::max<uint32_t>(now - at, 1);
    if (std::hypot(dx, dy) > 70 && passed < 25) { lx = x; ly = y; at = now; return; } // no finger is that fast: it is another one, or an error
    strayed = std::max(strayed, float(std::hypot(x - x0, y - y0)));
    if (zone == EDGE) {
      const float in = x0 < MIDDLE ? x - x0 : x0 - x, along = std::fabs(y - y0);
      if (in > 50 && in > along * 1.3f) { zone = NOTHING; wish = AWAY; }
      else if (along > 14 && along > in) { if (x0 > MIDDLE) zone = WHEEL, rolledAt = now; else if (!air) zone = FLAT, runs = true; } // along the rim: the wheel on the right, the trackpad on the left
    }
    else if (zone == WHEEL) rolls(dy, now);
    else if (zone == FLAT) {
      if (strayed < 6) return; // a finger that only lies there trembles
      if (!runs) { runs = true; if (again) { down = 1; remote.buttons(1); } } // it had tapped just before: it takes hold
      else { const float speed = std::hypot(dx, dy) / passed, k = (1 + std::min(speed * 1.1f, 2.2f)) * (pace == 0 ? .6f : pace == 2 ? 1.6f : 1); remote.move(dx * k, dy * k); }
    }
    lx = x; ly = y; at = now;
  }
  // The wheel. A Mac hardly looks at the size of a click, only at how soon the next one comes: over 150 ms apart it moves
  // a tenth of a line, 100 ms apart about 2 lines, 50 ms apart 14 and more (measured). So the finger's speed becomes a beat.
  static float beat(float speed) { // points of the glass in a second -> ms between two clicks
    static constexpr float AT[5][2] = {{40, 145}, {110, 114}, {300, 93}, {600, 75}, {1100, 62}};
    if (speed <= AT[0][0]) return AT[0][1];
    for (int i = 1; i < 5; i++) if (speed < AT[i][0]) return AT[i - 1][1] + (AT[i][1] - AT[i - 1][1]) * (speed - AT[i - 1][0]) / (AT[i][0] - AT[i - 1][0]);
    return AT[4][1];
  }
  void rolls(float dy, uint32_t now) { // the page follows the finger, as on the Mac's own trackpad
    const float seconds = std::clamp(int32_t(now - rolledAt), int32_t(8), int32_t(60)) / 1000.f; rolledAt = now;
    rollSpeed += (dy / seconds - rollSpeed) * .4f;
  }
  void turn(uint32_t now) {
    if (now - rolledAt > 70) rollSpeed = 0; // the finger rests, or is gone
    else if (std::fabs(rollSpeed) > 15 && now - clicked >= beat(std::fabs(rollSpeed)) * (pace == 0 ? 1.12f : pace == 2 ? .85f : 1)) { clicked = now; remote.wheel(rollSpeed > 0 ? -1 : 1); } // now and then: a finger that stays on louder or quieter
    if (on && zone == TOOL && (tool == 0 || tool == 3) && now - since > 450 && now - repeated > 130) { repeated = now; lets = false; remote.media(tool ? Remote::LOUDER : Remote::QUIETER); }
  }
  // The hand: degrees a second to the right and up, and for how long. True: it really moves
  bool wave(float yaw, float pitch, float seconds, uint32_t now) {
    if (zone != GRIP) return false;
    const float speed = std::hypot(yaw, pitch), gain = Air::gain(speed, pace), dx = yaw * gain * seconds, dy = -pitch * gain * seconds;
    if (freeze) { // a finger that presses shakes the hand: a click stays where it was aimed
      fx += dx; fy += dy;
      if (std::hypot(fx, fy) < 24 && (down || int32_t(now - freeze) < 0)) return false;
      freeze = 0; return speed > 7;
    }
    remote.move(dx, dy); return speed > 7;
  }

private:
  bool on = false, runs = false, again = false, lets = false; int two = 0;
  float x0 = 0, y0 = 0, lx = 0, ly = 0, midY = 0, strayed = 0, rolled = 0, rollSpeed = 0, fx = 0, fy = 0; uint32_t rolledAt = 0, clicked = 0, since = 0, at = 0, tapped = 0, repeated = 0, freeze = 0;
  void holdStill(uint32_t until) { freeze = until | 1; fx = fy = 0; }
  void begin(float x, float y, uint32_t now) {
    on = true; runs = lets = false; two = 0; x0 = lx = x; y0 = ly = y; since = at = now; strayed = 0; zone = NOTHING;
    again = tapped && now - tapped < 300; tapped = 0;
    static constexpr float TX[4] = {MIDDLE - 118, MIDDLE - 40, MIDDLE + 40, MIDDLE + 118}, TY[4] = {374, 408, 408, 374};
    for (int i = 0; i < 4; i++) if (std::hypot(x - TX[i], y - TY[i]) < 37) { zone = TOOL; tool = i; lets = true; return; }
    if (y < 90) { if (std::fabs(x - MIDDLE) < 90) zone = WAY; }
    else if (y > 336) {}
    else if (std::fabs(x - MIDDLE) > 165 && std::hypot(x - MIDDLE, y - MIDDLE) > 178) zone = EDGE;
    else if (x > (air ? 338 : 360)) zone = WHEEL;
    else if (!air) zone = FLAT;
    else if (x < 128) { zone = RIGHTKEY; down = 2; remote.buttons(down); }
    else { zone = GRIP; holdStill(now + 150); if (again) { down = 1; remote.buttons(down); } } // it had tapped just before: it takes hold of what is there
  }
  void up(uint32_t now) {
    const bool quick = now - since < 280; const int was = zone; on = false; zone = NOTHING;
    if (down) { down = 0; remote.buttons(0); freeze = 0; if (was == GRIP && quick) tapped = now | 1; return; }
    if (was == GRIP) { freeze = 0; if (quick && strayed < 14) { remote.click(Remote::LEFT); tapped = now | 1; } return; }
    if (two) { if (two > 1 && quick && rolled <= 10) remote.click(Remote::RIGHT); two = 0; return; }
    if (was == EDGE && air && quick && strayed < 9 && std::hypot(x0 - MIDDLE, y0 - MIDDLE) < 208) { if (x0 < MIDDLE) remote.click(Remote::RIGHT); return; } // further out it is the hand that holds it
    if ((was == FLAT || (was == EDGE && !air)) && quick && strayed < 9) { remote.click(Remote::LEFT); tapped = now | 1; }
    else if (was == WAY && strayed < 30) wish = OTHERWAY;
    else if (was == TOOL && lets && strayed < 40) { if (tool == 1) wish = KEYBOARD; else if (tool == 2) wish = AWAY; else remote.media(tool ? Remote::LOUDER : Remote::QUIETER); }
  }
};

// What the computer reads first: a keyboard, a mouse with a wheel, and the keys for sound
constexpr uint8_t REPORTS[] = {
    0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, 0x85, 0x01, 0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x08, 0x81, 0x02, // shift and the like
    0x95, 0x01, 0x75, 0x08, 0x81, 0x01, 0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x25, 0x65, 0x05, 0x07, 0x19, 0x00, 0x29, 0x65, 0x81, 0x00, 0xC0,       // six keys at once
    0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, 0x02, 0x09, 0x01, 0xA1, 0x00, 0x05, 0x09, 0x19, 0x01, 0x29, 0x03, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x03, 0x81, 0x02, 0x75, 0x05, 0x95, 0x01, 0x81, 0x01, // three buttons
    0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x16, 0x01, 0x80, 0x26, 0xFF, 0x7F, 0x75, 0x10, 0x95, 0x02, 0x81, 0x06,                                     // x and y, 16 bits each
    0x09, 0x38, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x01, 0x81, 0x06, 0xC0, 0xC0,                                                             // the wheel
    0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01, 0x85, 0x03, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01, 0x95, 0x04, 0x09, 0xE9, 0x09, 0xEA, 0x09, 0xE2, 0x09, 0xCD, 0x81, 0x02, 0x75, 0x04, 0x95, 0x01, 0x81, 0x01, 0xC0}; // louder, quieter, silent, play
