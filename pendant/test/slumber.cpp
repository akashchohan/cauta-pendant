// Nights and days for slumber.h, five looks a second as on the board
#include <cstdio>
#include <cstdlib>
#include "../slumber.h"
static int wrong = 0;
static void is(bool fine, const char *what) { if (!fine) { printf("slumber: %s\n", what); wrong++; } }
int main() {
  srand(1); uint32_t now = 0xFFFFFFFFu - 3 * 3600000u; Slumber s; s.wakes(now); // the clock of the board begins anew in the middle of it
  auto runs = [&](int secs, auto moves, bool may = true, bool hangs = false) { int slept = 0; for (int i = 0; i < secs * 5; i++) { now += 200; s.moved(moves(i / 5), hangs, now); slept += s.look(may, now); } return slept / 5; };
  const auto still = [](int) { return false; }; const auto walks = [](int) { return rand() % 3 == 0; };
  const auto turns = [](int at) { return at % 1500 < 4; }; const auto sits = [](int at) { return at % 600 < 8 && rand() % 2; };
  is(runs(3600, walks) == 0, "it pauses while somebody walks"); is(runs(4 * 3600, sits) == 0, "it pauses while somebody sits and moves a little");
  s.sign(now); runs(1750, still); is(!s.sleeps, "it pauses too early"); runs(100, still); is(s.sleeps, "it does not pause after half an hour");
  is(runs(6 * 3600, turns) > 6 * 3600 - 5, "turning over in bed wakes it"); runs(20, walks); is(!s.sleeps, "getting up does not wake it");
  is(runs(7 * 3600, turns) > 6 * 3600, "it never pauses for somebody who turns over in bed");
  runs(20, [](int at) { return at % 8 == 0; }, true, true); is(!s.sleeps, "somebody who sits up and moves a little is still asleep for it");
  is(runs(3 * 3600, [](int at) { return at % 900 < 3; }, true, true) == 0, "it pauses on somebody who sits quietly"); is(runs(8 * 3600, still, true, true) > 7 * 3600, "on a hook it never pauses");
  s.wakes(now); is(!s.look(true, now), "a finger does not wake it");
  for (int i = 0; i < 12; i++) { runs(1500, still); s.sign(now); } is(!s.sleeps, "it pauses although somebody speaks now and then");
  is(runs(8 * 3600, still, false) == 0, "it pauses on the cable"); runs(5, still); is(!s.sleeps, "off the cable it pauses at once");
  s.hurry(now); runs(3, still); is(!s.sleeps, "too quick in the test"); runs(3, still); is(s.sleeps, "!slumber does nothing");
  if (!wrong) printf("slumber: two nights and three days as they should be\n"); return wrong;
}
