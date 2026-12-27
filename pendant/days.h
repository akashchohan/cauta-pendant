// All-day recording. Only what is said goes to the card: packets of 20 ms (see sound.h) with marks between them, all of the
// same size, so that a file which ends in the middle is still good. Nothing here needs the board: test/day.cpp tries it.
// How a file is made stands in docs/protocol.md.
#pragma once
#include <algorithm>
#include "sound.h"

constexpr uint8_t A_MARK = 0xFF; // stands where a packet of sound has its step, which is never above 88

constexpr uint8_t MOMENT_BEGINS = 1, MOMENT_ENDS = 2;

// When it is, and how the battery is: before every stretch of speech, and once a minute in silence. what: a moment that its
// owner wants by itself begins or ends here.
inline void mark(uint8_t *out, uint32_t utc, uint16_t ms, int battery, int millivolts, bool charging, uint8_t what = 0) {
  memset(out, 0, PACKET);
  memcpy(out, &utc, 4); out[4] = A_MARK; memcpy(out + 5, &ms, 2);
  out[7] = battery < 0 ? 255 : battery; out[8] = millivolts; out[9] = millivolts >> 8; out[10] = charging; out[11] = what;
}

// Is it a voice? A voice hums: its sound repeats itself 80 to 380 times a second. A fan, the wind and a street do not.
class Voice {
  static constexpr int LONG = 160, STEP = 80; // the last 40 ms, at 4,000 samples a second
  float last[LONG] = {}, calm = 0;

public:
  void takes(const int16_t *frame) { // every one
    memmove(last, last + STEP, (LONG - STEP) * sizeof(float));
    for (int i = 0; i < STEP; i++) { float sum = 0; for (int k = 0; k < FRAME / STEP; k++) sum += frame[i * (FRAME / STEP) + k]; sum /= FRAME / STEP; calm += (sum - calm) * .1f; last[LONG - STEP + i] = sum - calm; }
  }
  float hums() const { // 0 to 1. Much to count, so it is only asked when it is not quiet
    float best = 0, before = 0; bool falls = false;
    for (int lag = 8; lag <= 50; lag++) { // the first top after a valley; a sound that only rumbles has none
      float ab = 0, a = 1, b = 1; for (int i = lag; i < LONG; i++) { ab += last[i] * last[i - lag]; a += last[i] * last[i]; b += last[i - lag] * last[i - lag]; }
      const float like = ab / sqrtf(a * b); if (like < before && before < .5f) falls = true; if (falls || like < .3f) { falls = true; best = std::max(best, like); } before = like;
    }
    return best;
  }
};

// Lets speech through, with the half second before it, so that no word loses its beginning. A sound opens it when it hums
// like a voice, or when it is much louder than the room. How quiet the room is, it learns from the quietest moment of the last
// 20 to 40 seconds: people pause, fans do not.
class Gate {
  static constexpr int KEPT = 75, LEAD = 24, ROUND = 1000, HANGS = 100, ENOUGH = 5; // 1.5 s, 0.5 s, 20 s, 2 s; so many humming packets of 20 ms in the last second
  uint8_t kept[KEPT][PACKET];
  int have = 0, first = 0, count = 0, left = 0, over = 0, much = 0; uint64_t hummed = 0, sounds = 0; // a bit for each packet of the last second
  float smooth = -1, least = 1e9f, before = 1e9f;

public:
  bool flows = false;
  float quiet() const { return std::min(least, before); }
  // hums(): see Voice, asked only when there is a sound. all: a moment, in which silence counts too. starts(n): speech begins now, and n packets from before come first. send(packet): one to keep
  template <class Hums, class Starts, class Send> void add(const uint8_t *packet, float loud, Hums hums, bool all, Starts starts, Send send) {
    smooth = smooth < 0 ? loud : smooth + (loud - smooth) * .3f;
    least = std::min(least, smooth);
    if (++count >= ROUND) { count = 0; before = least; least = smooth; }
    const float line = std::max(quiet() * 1.7f, 35.f);
    over = loud > line ? over + 1 : 0;
    much = loud > std::max(quiet() * 10, 1500.f) ? much + 1 : 0;
    hummed = (hummed << 1 | (over && hums() > .74f)) & ((uint64_t(1) << 50) - 1);
    sounds = (sounds << 1 | (over > 0)) & ((uint64_t(1) << 50) - 1);
    const bool voice = __builtin_popcountll(hummed) >= ENOUGH; // one packet alone is a click
    if (all || much >= 4 || (voice && over)) left = HANGS; else if (left) left--;
    if (!flows && left) {
      for (const int want = LEAD + (sounds ? 63 - __builtin_clzll(sounds) : 0); have > want; have--) first = (first + 1) % KEPT; // it began when the sound did, not when it was known for a voice
      starts(have);
      for (; have; have--, first = (first + 1) % KEPT) send(kept[first]);
    }
    flows = left > 0;
    if (flows) { send(packet); return; }
    if (have == KEPT) { first = (first + 1) % KEPT; have--; }
    memcpy(kept[(first + have) % KEPT], packet, PACKET); have++;
  }
};
