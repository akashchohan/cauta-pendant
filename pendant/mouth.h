// What the loudspeaker gets. A loudspeaker as small as this one plays nothing below 200 Hz, it only shakes and rattles there; and
// louder than its chip can play, every peak would be cut off flat. So the lows go, and peaks are turned down for a moment instead.
// Nothing here needs the board.
#pragma once
#include <cmath>
#include <cstdint>

class Mouth {
  static constexpr float BELOW = 200, PEAK = 29000; float x1 = 0, x2 = 0, y1 = 0, y2 = 0, peak = 0;

public:
  static float gain(int percent) { return percent > 75 ? powf(10, (percent - 75) * 1.28f / 20) : 1; } // the chip itself plays 75 as it is. Above that it would cut
  void shape(int16_t *all, int count, float gain) {
    static constexpr float w = 6.2831853f * BELOW / 16000, k = w / 2 * (1 + w * w / 12), n = 1 / (1 + 1.41421356f * k + k * k), a1 = 2 * (k * k - 1) * n, a2 = (1 - 1.41421356f * k + k * k) * n; // Butterworth, of second order
    for (int i = 0; i < count; i++) { const float x = all[i], y = (x - 2 * x1 + x2) * n - a1 * y1 - a2 * y2; x2 = x1; x1 = x; y2 = y1; y1 = y; const float v = y * gain, size = v < 0 ? -v : v;
      peak = size > peak ? size : peak * .99922f; all[i] = int16_t(peak > PEAK ? v * PEAK / peak : v); } } // it comes back within a tenth of a second
};
