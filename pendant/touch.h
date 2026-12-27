// When does a finger begin and end? The touch chip has news about 60 to 100 times a second and the board asks more often than that.
// "Nothing new" is no lifted finger, and a finger that trembles for a moment has not left the glass either.
#pragma once
#include <cstdint>

// What the touch chip answered: 15 bytes from its place D000. -1: nothing new, or an answer that broke on the way. 0: no finger.
// 1 or 2: so many fingers, and where. When it is just writing a new place, the first byte is lost and all others come one too
// early; that is still a fresh place, and there are as many of them as of whole ones.
// A lifted finger is said once, whole. After that the chip repeats the old place for up to 50 ms, but only in broken answers: `stale` below.
struct Spot { float x = 0, y = 0, x2 = 0, y2 = 0; bool cut = false; }; // cut: its first byte was lost
inline int spots(const uint8_t *in, Spot &to) {
  auto place = [](const uint8_t *one, float &a, float &b) { // one: without its first byte
    const int x = 465 - (one[0] << 4 | one[2] >> 4), y = 465 - (one[1] << 4 | (one[2] & 15));
    if (x < -20 || y < -20) return false;
    a = x < 0 ? 0 : x; b = y < 0 ? 0 : y; return true;
  };
  to.cut = false;
  if (in[0] == 0xAB || (in[0] == 0xFF && in[1] == 0xFF)) return -1;
  if (in[6] == 0xAB && in[5] <= 2) {
    if (!in[5] || (in[0] & 15) != 6) return 0;
    if (!place(in + 1, to.x, to.y)) return -1;
    return in[5] == 2 && (in[7] & 15) == 6 && place(in + 8, to.x2, to.y2) ? 2 : 1;
  }
  if (in[5] == 0xAB && in[4] == 1 && !in[6]) return to.cut = true, place(in, to.x, to.y) ? 1 : -1;
  return -1;
}

class Fingers {
public:
  static constexpr uint32_t TREMBLE = 30, SILENT = 90; // ms until a reported lift counts, and until silence counts as one
  bool down = false; int count = 0; // count: touches since the start
  enum Is { NOTHING, TOUCHES, LIFTED };
  // said: what the chip answered. -1 nothing new, 0 no finger, 1 or 2 fingers. stale: a broken answer with the very place of the one before.
  // Once a lift was said, that is an echo and no finger. Without this, two quick taps became one
  Is feel(int said, uint32_t now, bool stale = false) {
    if (said > 0) { if (gone_ && stale) said = -1; else gone_ = false; } else if (!said) gone_ = true;
    if (said > 0) { if (!down) count++; down = true; seen = now; lifts = false; return TOUCHES; }
    if (!down) return NOTHING;
    if (said == 0 && !lifts) { lifts = true; gone = now; }
    if ((lifts && now - gone >= TREMBLE) || now - seen >= SILENT) { down = lifts = false; return LIFTED; }
    return NOTHING;
  }
private:
  uint32_t seen = 0, gone = 0; bool lifts = false, gone_ = false;
};
