// The day's recorder on this Mac: "day in.pcm out.cau [from to]" sends 16,000 samples a second through the gate, as the board does.
// from, to: seconds of a moment. Prints how much it kept.
#include <cstdio>
#include <cstdlib>
#include "../link.h"
#include "../days.h"
int main(int count, char **a) {
  FILE *in = fopen(a[1], "rb"), *out = fopen(a[2], "wb"); int16_t f[FRAME]; uint8_t p[PACKET]; Packer packer; static Gate gate; Voice voice;
  long n = 0, kept = 0, runs = 0; int64_t marked = -1; const int64_t began = 1766770000000;
  const long from = count > 4 ? atoi(a[3]) * 50 : -1, to = count > 4 ? atoi(a[4]) * 50 : -1;
  auto stamp = [&](int ago, uint8_t what = 0) { uint8_t one[PACKET]; const int64_t at = began + n * 20 - ago; mark(one, at / 1000, at % 1000, 87, 4012, false, what); fwrite(one, 1, PACKET, out); marked = n; };
  for (; fread(f, 2, FRAME, in) == FRAME; n++) {
    float sum = 0; for (int16_t s : f) sum += float(s) * s;
    packer.pack(f, p); voice.takes(f);
    if (marked < 0) stamp(0);
    if (n == from) stamp(0, MOMENT_BEGINS);
    if (n == to) stamp(0, MOMENT_ENDS);
    gate.add(p, sqrtf(sum / FRAME), [&] { return voice.hums(); }, n >= from && n < to, [&](int before) { stamp((before + 1) * 20); runs++; }, [&](const uint8_t *one) { fwrite(one, 1, PACKET, out); kept++; });
    if (!gate.flows && n - marked > 3000) stamp(0);
  }
  printf("%ld %ld %ld\n", n, kept, runs);
}
