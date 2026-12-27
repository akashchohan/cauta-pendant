// How full the battery is, and what a day costs. The power chip's own gauge knows another battery than ours and was far off
// (61 % while the charger was already in its last phase), so this goes by the voltage: slowly, and never up without a cable.
#pragma once
#include <algorithm>
#include <cstdint>

class Gauge {
  float is = -1; uint32_t at = 0;
public:
  static float full(int millivolts) { // of a lithium battery at rest, from the usual curve. Ours was not measured
    static constexpr int V[] = {3300, 3610, 3690, 3710, 3730, 3750, 3770, 3790, 3800, 3820, 3840, 3850, 3870, 3910, 3950, 3980, 4020, 4080, 4110, 4150, 4200}; // 0, 5, 10 ... 100 %
    if (millivolts <= V[0]) return 0;
    for (int i = 1; i <= 20; i++) if (millivolts < V[i]) return 5 * (i - 1 + float(millivolts - V[i - 1]) / (V[i] - V[i - 1]));
    return 100; }
  // charging, done: what the charger says. Under way the voltage is pushed up, in use it is pulled down
  int read(int millivolts, bool charging, bool done, bool cable, uint32_t now) {
    if (millivolts < 2500) { is = -1; return -1; }
    const float aim = done && cable ? 100 : std::min(full(millivolts + (charging ? -70 : cable ? 0 : 25)), charging ? 99.f : 100.f);
    if (is < 0) is = aim;
    else { const float most = std::min<uint32_t>(now - at, 60000) / 20000.f; if (cable ? aim > is : aim < is) is += std::clamp(aim - is, -most, most); } // a percent in 20 seconds at most
    at = now; return int(is + .5f); }
};

// A line for every quarter of an hour without the cable: the last 24 hours, kept without power. `!life` tells them
struct Quarter { uint16_t millivolts; uint8_t percent, lit, talked, recorded; }; // the last three: in units of 5 seconds
struct Life {
  static constexpr int MOST = 96; uint16_t magic = 0x11FF, count = 0; Quarter all[MOST] = {};
  void add(const Quarter &one) { if (count == MOST) { std::copy(all + 1, all + MOST, all); count--; } all[count++] = one; }
};
