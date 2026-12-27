// While its owner sleeps, the recorded day pauses: nobody spoke and nothing moved it for half an hour, on the battery. Then the microphones
// are closed and the white point is gone. A finger, the key, the cable, walking about with it or wearing it upright goes on with the day; turning
// over in bed does not. Nothing here begins a recording that its owner did not begin. test/slumber.cpp tries whole nights.
#pragma once
#include <cstdint>

class Slumber {
  static constexpr uint32_t PATIENCE = 30 * 60000;
  static constexpr int STAYS = 6, WAKES = 9, UP = 2; // so many of the last 16 seconds with movement: somebody is awake; it is taken along; it hangs on somebody who sits or stands
  uint32_t last = 0, second = 0, seconds = 0;      // the last sign of its owner; a bit for each second in which it moved

public:
  static constexpr float MOVES = .06f;             // in g, between two looks at the movement chip
  bool sleeps = false;
  void sign(uint32_t now) { last = now; }          // a voice: it cannot be heard while it sleeps
  void wakes(uint32_t now) { last = now; sleeps = false; seconds = 0; }
  void moved(bool yes, bool hangs, uint32_t now) {
    if (const uint32_t past = (now - second) / 1000) { seconds = past > 31 ? 0 : seconds << past; second += past * 1000; }
    if (yes) seconds |= 1;
    const int many = __builtin_popcount(seconds & 0xFFFF);
    if (many >= (hangs ? UP : sleeps ? WAKES : STAYS)) { last = now; sleeps = false; }
  }
  bool look(bool may, uint32_t now) { // may: it records the day, on the battery, and no moment of its own
    if (!may) wakes(now); else if (int32_t(now - last) > int32_t(PATIENCE)) sleeps = true;
    return sleeps;
  }
  void hurry(uint32_t now) { last = now - PATIENCE + 4000; } // for a test: in 4 seconds
};
