// The pendant as a mouse: c++ -std=c++17 -o /tmp/mouse test/mouse.cpp && /tmp/mouse test/touches.txt
#include <cstdio>
#include <vector>
#include <fstream>
#include <random>
#include "../mouse.h"
#include "../touch.h"
int wrong = 0;
void is(bool fine, const char *what) { if (!fine) { printf("wrong: %s\n", what); wrong++; } }

int main(int count, char **a) {
  { // a turn to the right is one to the right, however it is held; and up is up
    struct { const char *how; float sky[3]; bool over; } HOLDS[] = {{"flat", {0, 0, -1}, false}, {"tilted to the eyes", {.6f, 0, -.8f}, false}, {"upright", {1, 0, 0}, false}, {"rolled to the right", {0, -.7f, -.7f}, false}, {"over, flat", {0, 0, -1}, true}};
    for (int top : {0, 1, 3}) for (auto &hold : HOLDS) { // top: which side of the board is up in its case
      auto feel = [&](Air &air, const float *t, const float *s, float &yaw, float &pitch) { const float k = top == 1 ? 1 : -1; const float a[3] = {top ? k * t[1] : t[0], top ? -k * t[0] : t[1], t[2]}, b[3] = {top ? k * s[1] : s[0], top ? -k * s[0] : s[1], s[2]}; air.feel(a, b, hold.over, yaw, pitch, top); };
      Air air; float yaw = 0, pitch = 0;
      float right[3]; for (int i = 0; i < 3; i++) right[i] = -30 * hold.sky[i]; // from above, clockwise
      feel(air, right, hold.sky, yaw, pitch);
      if (std::fabs(yaw - 30) > .5f || std::fabs(pitch) > .5f) { printf("%s: right is %.1f %.1f\n", hold.how, yaw, pitch); wrong++; }
      const bool upright = std::fabs(hold.sky[0]) > .75f; const float p[3] = {upright ? 0.f : hold.over ? -1.f : 1.f, 0, upright ? 1.f : 0.f}, *g = hold.sky;
      float axis[3] = {p[1] * g[2] - p[2] * g[1], p[2] * g[0] - p[0] * g[2], p[0] * g[1] - p[1] * g[0]}; const float n = std::sqrt(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]);
      float up[3]; for (int i = 0; i < 3; i++) up[i] = 20 * axis[i] / n;
      // the pointing side must rise: its speed is turn x p, and the sky's part of that is above 0
      const float rises = (up[1] * p[2] - up[2] * p[1]) * g[0] + (up[2] * p[0] - up[0] * p[2]) * g[1] + (up[0] * p[1] - up[1] * p[0]) * g[2];
      feel(air, up, hold.sky, yaw, pitch);
      if (rises <= 0 || std::fabs(pitch - 20) > .5f || std::fabs(yaw) > .5f) { printf("%s: up is %.1f %.1f, rises %.1f\n", hold.how, yaw, pitch, rises); wrong++; }
    }
  }
  { // the chip's own error is learnt while it lies there, and a slow hand is not taken for one
    Air air; float yaw = 0, pitch = 0; const float sky[3] = {0, 0, -1};
    for (int i = 0; i < 240; i++) { const float t[3] = {3 + .2f * (i % 3), -5, 4 - .2f * (i % 2)}; air.feel(t, sky, false, yaw, pitch); }
    is(air.rests && std::fabs(yaw) < .5f && std::fabs(pitch) < .5f, "it creeps while it lies still");
    for (int i = 0; i < 240; i++) { const float t[3] = {3, -5, 4 + 6 + 2 * std::sin(i * .4f)}; air.feel(t, sky, false, yaw, pitch); }
    is(!air.rests && yaw > 3.5f, "a slow hand was taken for the chip's error");
    is(Air::gain(.5f, 1) == 0 && Air::gain(5, 1) > 5 && Air::gain(90, 1) > 2 * Air::gain(8, 1) && Air::gain(20, 0) < Air::gain(20, 1) && Air::gain(20, 1) < Air::gain(20, 2), "how far it goes");
  }
  { // nothing is lost when the air is busy, and what was moved before a press comes before it
    Remote remote; std::vector<std::vector<uint8_t>> got; int calls = 0;
    remote.send = [&](int which, const uint8_t *what, size_t size) { if (++calls % 3) return false; got.push_back({uint8_t(which)}); got.back().insert(got.back().end(), what, what + size); return true; };
    remote.move(10.6f, -3.2f); remote.buttons(Remote::LEFT); remote.move(300, 0); for (int i = 0; i < 20; i++) remote.turn();
    remote.buttons(0); remote.click(Remote::RIGHT); remote.wheel(-2.5f); remote.media(Remote::LOUDER); remote.type("Hi!"); for (int i = 0; i < 90; i++) remote.turn();
    const std::vector<std::vector<uint8_t>> want = {{2, 0, 10, 0, 0xFD, 0xFF, 0}, {2, 1, 0, 0, 0, 0, 0}, {2, 1, 300 & 255, 300 >> 8, 0, 0, 0}, {2, 0, 0, 0, 0, 0, 0}, {2, 2, 0, 0, 0, 0, 0}, {2, 0, 0, 0, 0, 0, 0}, {3, 1}, {3, 0},
                                                    {1, 2, 0, 11, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0, 0, 0, 0}, {1, 0, 0, 12, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0, 0, 0, 0}, {1, 2, 0, 30, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0, 0, 0, 0}, {2, 0, 0, 0, 0, 0, 0xFE}};
    is(got == want, "the reports"); is(remote.idle(), "something is left");
    remote.hold(true); remote.move(50, 50); is(remote.idle(), "it moved while it should hold still");
  }
  { // every sign that the pendant's own keyboard has can be typed
    for (char one = 32; one < 127; one++) { uint8_t code = 0, shift = 0; if (!Remote::key(one, code, shift) || code < 4 || code > 56) { printf("no key for %c\n", one); wrong++; } }
    uint8_t code, shift; is(Remote::key('?', code, shift) && code == 56 && shift && Remote::key('\\', code, shift) && code == 49 && Remote::key('\b', code, shift) && code == 42 && Remote::key('@', code, shift) && code == 31 && !Remote::key('\x80', code, shift), "the keys");
  }
  { // the description: every collection is closed, and the sizes are the ones that are sent
    int depth = 0, id = 0, size = 0, count = 0, bits[4] = {};
    for (size_t i = 0; i < sizeof REPORTS;) { const int head = REPORTS[i], many = (head & 3) == 3 ? 4 : head & 3, v = many ? REPORTS[i + 1] : 0; i += 1 + many;
      switch (head & 0xFC) { case 0xA0: depth++; break; case 0xC0: depth--; break; case 0x84: id = v; break; case 0x74: size = v; break; case 0x94: count = v; break; case 0x80: bits[id] += size * count; } }
    is(depth == 0 && bits[1] == 64 && bits[2] == 48 && bits[3] == 8, "the description");
  }
  { // started in a hand that trembles, with the drift of the real chip, and never laid down: the pointer must not run away
    Air air; std::mt19937 dice(3); std::normal_distribution<float> tremble(0, .5f); float yaw = 0, pitch = 0, x = 0, far = 0, wave[3] = {}; const float sky[3] = {.3f, -.1f, -.95f};
    for (int i = 0; i < 125 * 20; i++) {
      float t[3]; const float drift[3] = {-4.3f, -5, 13.2f}; for (int k = 0; k < 3; k++) { wave[k] = wave[k] * .96f + tremble(dice); t[k] = drift[k] + wave[k]; }
      air.feel(t, sky, false, yaw, pitch); if (i > 125) { x += yaw * Air::gain(std::hypot(yaw, pitch), 1) / 125; far = std::max(far, std::fabs(x)); }
    }
    if (far > 60) { printf("wrong: a calm hand moves the pointer by %.0f in 19 s\n", far); wrong++; }
    x = 0; for (int side : {1, -1}) for (int i = 0; i < 125; i++) { float t[3] = {-4.3f, -5, 13.2f}; const float v = side * 40 * std::sin(i * 3.1416f / 125); for (int k = 0; k < 3; k++) t[k] -= v * sky[k]; air.feel(t, sky, false, yaw, pitch); x += yaw * Air::gain(std::hypot(yaw, pitch), 1) / 125; if (side > 0 && i == 124) far = x; }
    if (far < 300 || std::fabs(x) > far * .15f) { printf("wrong: to the right %.0f, and back again %.0f\n", far, x); wrong++; }
  }
  if (count > 1) { // touches of the real glass, as its chip said them: nothing fresh is thrown away, and every stroke is one touch
    std::ifstream in(a[1]); uint32_t at; std::string hex; int fresh = 0, began = 0, jumps = 0; Fingers fingers; Spot spot, last; uint32_t before = 0;
    Remote remote; std::vector<int> clicks; remote.send = [&](int, const uint8_t *what, size_t) { clicks.push_back(what[0]); return true; }; Pad pad(remote); pad.air = false; int presses = 0;
    while (in >> at >> hex) {
      uint8_t raw[15] = {}; for (int i = 0; i < 7; i++) raw[i] = std::stoi(hex.substr(i * 2, 2), nullptr, 16);
      if (before && at - before > 250) for (int i = 0; i < 20; i++) if (fingers.feel(-1, before + i * 6) == Fingers::LIFTED) pad.touch(0, 0, 0, 0, 0, before + i * 6);
      const bool was = fingers.down; const int said = spots(raw, spot); const auto is = fingers.feel(said, at); fresh += said > 0; began += !was && fingers.down;
      if (is == Fingers::TOUCHES) { if (was && std::hypot(spot.x - last.x, spot.y - last.y) > 70) jumps++; last = spot; }
      if (is != Fingers::NOTHING) pad.touch(is == Fingers::TOUCHES ? said : 0, spot.x, spot.y, spot.x2, spot.y2, at);
      remote.turn(); before = at;
    }
    int was = 0; for (int one : clicks) { presses += one && one != was; was = one; }
    printf("real touches: %d fresh places, %d touches, %d jumps, %d clicks\n", fresh, began, jumps, presses); is(fresh >= 175 && began <= 7 && jumps <= 2, "the real touches");
  }
  { // the page: what fingers do
    Remote remote; std::string did; float gx = 0, gy = 0, gw = 0; int was = 0; Pad pad(remote); uint32_t now = 1000;
    remote.send = [&](int which, const uint8_t *w, size_t) { if (which == Remote::MEDIA) { if (w[0]) did += "m" + std::to_string(w[0]) + ";"; } else if (which == Remote::MOUSE) { if (w[0] != was) { was = w[0]; did += "b" + std::to_string(was) + ";"; } gx += int16_t(w[1] | w[2] << 8); gy += int16_t(w[3] | w[4] << 8); gw += int8_t(w[5]); } return true; };
    auto run = [&](int ms) { for (int i = 0; i < ms; i += 8) { now += 8; pad.turn(now); remote.turn(); } };
    auto to = [&](float x, float y) { pad.touch(1, x, y, 0, 0, now); run(16); }; auto up = [&] { pad.touch(0, 0, 0, 0, 0, now); run(80); }; auto tap = [&](float x, float y) { to(x, y); to(x + 2, y - 1); run(40); up(); };
    auto want = [&](const char *what, const std::string &is_, float x0, float x1) { if (did != is_ || gx < x0 || gx > x1) { printf("wrong: %s: %s, %.0f\n", what, did.c_str(), gx); wrong++; } did.clear(); gx = gy = gw = 0; };
    auto wave = [&](float yaw, int ms) { for (int i = 0; i < ms; i += 8) { pad.wave(yaw, 0, .008f, now); run(8); } };
    wave(60, 600); want("nobody holds it: the arm may move", "", 0, 0);
    to(233, 215); wave(30, 500); want("held: the hand to the right", "", 90, 300); wave(-30, 400); want("and to the left as far", "", -300, -120); up(); wave(60, 400); want("let go: it stays", "", 0, 0); run(400);
    to(233, 215); wave(12, 80); up(); want("a tap clicks, and shakes nothing", "b1;b0;", 0, 0); run(60); to(233, 215); wave(12, 60); wave(40, 400); up(); want("tap, then hold: drag", "b1;b0;", 60, 500); run(400);
    tap(233, 215); tap(233, 215); want("twice", "b1;b0;b1;b0;", 0, 0); run(400); to(233, 215); for (int x = 233; x <= 330; x += 6) to(x, 215); wave(30, 300); up(); want("a thumb that slides keeps hold", "", 60, 300); run(400);
    tap(100, 215); want("right", "b2;b0;", 0, 0); run(400); tap(20, 215); want("the hand that holds it touches the edge", "", 0, 0);
    to(380, 300); for (int y = 300; y >= 180; y -= 12) to(380, y); up(); is(gw >= 2 && gw <= 4, "up on the wheel: the page goes up with the finger, 2 to 4 clicks"); run(500); want("the wheel, and nothing after the finger left", "", 0, 0);
    to(420, 180); for (float y = 180; y <= 300; y += 1) to(420, y); is(gw <= -10 && gw >= -17, "slowly down: a calm beat"); { const float was = gw; for (int i = 0; i < 40; i++) to(420, 300); is(gw == was, "a finger that rests rolls nothing"); } up(); want("slowly", "", 0, 0);
    tap(351, 374); tap(115, 374); want("louder, quieter", "m1;m2;", 0, 0); to(351, 374); run(900); up(); is(did.size() > 9, "louder and louder"); did.clear();
    tap(193, 408); is(pad.wish == Pad::KEYBOARD, "the keyboard"); tap(273, 408); is(pad.wish == Pad::AWAY, "away"); tap(233, 62); is(pad.wish == Pad::OTHERWAY, "the other way");
    for (bool air : {true, false}) { // from the rim inwards leads back, and presses nothing
      pad.air = air; for (int side : {-1, 1}) { run(400); pad.wish = 0; for (int in = 0; in <= 120; in += 15) to(233 + side * (210 - in), 215 + in / 6); up(); is(pad.wish == Pad::AWAY, "a swipe from the rim leads back"); want("a swipe from the rim", "", 0, 0); }
      run(400); pad.wish = 0; tap(40, 230); want("a tap near the rim", air ? "b2;b0;" : "b1;b0;", 0, 0); for (int x = 140; x <= 300; x += 8) to(x, 250); up(); is(!pad.wish, "in the middle it is no way back"); did.clear(); gx = gy = 0; }
    run(400); pad.air = false; for (int x = 150; x <= 250; x += 4) to(x, 200); up(); want("slide to the right", "", 90, 330); for (int x = 250; x >= 150; x -= 4) to(x, 200); up(); want("and as far to the left", "", -330, -90);
    run(400); tap(200, 200); want("tap", "b1;b0;", 0, 0); run(400); to(200, 200); run(1500); for (int x = 200; x <= 300; x += 5) to(x, 200); up(); want("a finger that rested presses nothing", "", 90, 330);
    run(400); tap(200, 200); to(200, 200); for (int x = 200; x <= 300; x += 5) to(x, 200); up(); want("tap, then slide: drag", "b1;b0;b1;b0;", 80, 330);
    run(400); tap(200, 200); tap(200, 200); want("twice", "b1;b0;b1;b0;", 0, 0);
    run(400); to(150, 200); to(156, 200); to(162, 200); pad.touch(1, 400, 320, 0, 0, now); run(16); to(404, 320); up(); want("a wrong place is no jump", "", 0, 40);
    run(400); to(200, 200); for (int i = 0; i < 4; i++) { pad.touch(2, 200, 200, 270, 200, now); run(16); } up(); want("two fingers tap", "b2;b0;", 0, 0);
    run(400); to(200, 200); pad.touch(2, 200, 200, 270, 200, now); run(16); up(); want("a second finger for a moment is none", "", 0, 0);
    run(400); to(200, 200); for (int y = 200; y < 300; y += 10) { pad.touch(2, 200, y, 270, y, now); run(16); } to(200, 300); up(); is(gw <= -1 && gw >= -4, "two fingers roll"); want("two fingers roll", "", 0, 0);
    pad.leave(); did.clear(); is(remote.obey("Click.") && remote.obey("Right click"), "spoken orders are taken"); run(200); want("spoken: click, right click", "b1;b0;b2;b0;", 0, 0);
    is(remote.obey(" Scroll down "), "scroll down"); run(800); is(gw == 8, "a spoken scroll is eight clicks"); gw = 0; is(remote.obey("Louder"), "louder"); run(60); want("louder", "m1;", 0, 0);
    is(!remote.obey("Click the red button") && !remote.obey("") && !remote.obey("clicks") && remote.idle(), "a sentence is no order");
    run(400); for (int y = 160; y <= 260; y += 10) to(390, y); up(); is(gw < 0, "the wheel beside the trackpad"); want("the wheel beside the trackpad", "", 0, 0);
    run(400); pad.air = true; to(100, 215); pad.leave(); run(40); want("the page closes while a button is down", "b2;b0;", 0, 0);
  }
  printf("%d wrong\n", wrong); return wrong > 0;
}
