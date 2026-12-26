// The picture of Cauta's own computer. It comes as a JPEG in pieces between the other lines:
//   eye number wide high piece pieces base64
// First a small one (a third as wide), and when the desktop is still, or was brought near, the sharp one.
// Whole pictures are unpacked in a task of their own into the big memory. loop() takes over the newest one with ready().
#pragma once
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_jpeg_dec.h>
#include <mbedtls/base64.h>
#include <atomic>
#include <string>

class Eyes {
  static constexpr size_t MOST = 240000; // bytes of one JPEG
  static constexpr int WIDE = 1056, HIGH_ = 672, SMALL_HIGH = 224;
  uint8_t *coming = nullptr, *whole = nullptr;
  size_t size = 0, wholeSize = 0;
  int number = -1, next = 0;
  std::atomic<bool> busy{false}, waits{false}; // a picture is being unpacked; one waits for loop()
  struct Shot { uint16_t *big = nullptr, *small = nullptr; int high = 0; bool sharp = false; } shots[2];
  int back = 0;
  TaskHandle_t task = nullptr;

  bool unpack(Shot &to) {
    jpeg_dec_config_t how = {}; how.output_type = JPEG_PIXEL_FORMAT_RGB565_BE; how.rotate = JPEG_ROTATE_0D;
    jpeg_dec_handle_t one = nullptr; jpeg_dec_io_t io = {}; jpeg_dec_header_info_t is = {};
    if (jpeg_dec_open(&how, &one) != JPEG_ERR_OK) return false;
    io.inbuf = whole; io.inbuf_len = wholeSize; io.outbuf = (uint8_t *)(to.sharp ? to.big : to.small);
    int needs = 0;
    const bool fine = jpeg_dec_parse_header(one, &io, &is) == JPEG_ERR_OK && is.width == (to.sharp ? WIDE : WIDE / 3) && is.height <= (to.sharp ? HIGH_ : SMALL_HIGH) && jpeg_dec_get_outbuf_len(one, &needs) == JPEG_ERR_OK && needs <= (to.sharp ? WIDE * HIGH_ : WIDE / 3 * SMALL_HIGH) * 2 && jpeg_dec_process(one, &io) == JPEG_ERR_OK;
    jpeg_dec_close(one);
    return fine;
  }
  static void shrink(const Shot &s) { // three by three points become one
    for (int y = 0; y < s.high / 3; y++) {
      const uint16_t *in = s.big + size_t(y) * 3 * WIDE; uint16_t *out = s.small + size_t(y) * (WIDE / 3);
      for (int x = 0; x < WIDE / 3; x++) {
        uint32_t r = 0, g = 0, b = 0;
        for (int k = 0; k < 9; k++) { const uint16_t p = __builtin_bswap16(in[k / 3 * WIDE + x * 3 + k % 3]); r += p >> 11; g += p >> 5 & 63; b += p & 31; }
        out[x] = __builtin_bswap16(uint16_t(((r + 4) / 9) << 11 | ((g + 4) / 9) << 5 | ((b + 4) / 9)));
      }
      if (y % 8 == 7) delay(1); // the finger comes first
    }
  }
  static void working(void *me) {
    Eyes &e = *(Eyes *)me;
    for (;;) {
      ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
      while (e.waits) delay(5); // loop() has not taken the last one yet, and still shows the other
      Shot &to = e.shots[e.back];
      const uint32_t from = millis();
      if (e.unpack(to)) { if (to.sharp) shrink(to); e.took = millis() - from; e.waits = true; } else e.failed++;
      e.busy = false;
    }
  }

public:
  uint32_t took = 0; int failed = 0, came = 0, broken = 0;
  std::string about() const { char out[120]; snprintf(out, sizeof out, "task=%d came=%d broken=%d failed=%d took=%lu busy=%d waits=%d size=%u", task != nullptr, came, broken, failed, (unsigned long)took, int(busy), int(waits), unsigned(wholeSize)); return out; }
  bool begin() {
    coming = (uint8_t *)ps_malloc(MOST); whole = (uint8_t *)ps_malloc(MOST);
    for (auto &one : shots) { one.big = (uint16_t *)heap_caps_aligned_alloc(16, WIDE * HIGH_ * 2, MALLOC_CAP_SPIRAM); one.small = (uint16_t *)heap_caps_aligned_alloc(16, WIDE / 3 * SMALL_HIGH * 2, MALLOC_CAP_SPIRAM); if (!one.big || !one.small) return false; }
    return coming && whole && xTaskCreatePinnedToCoreWithCaps(working, "eyes", 8192, this, 1, &task, 0, MALLOC_CAP_SPIRAM) == pdPASS;
  }
  void take(const std::string &line) { // from the task that reads the cable
    int id, wide, high, piece, pieces, at = 0;
    if (!task || sscanf(line.c_str(), "eye %d %d %d %d %d %n", &id, &wide, &high, &piece, &pieces, &at) < 5 || !at) return;
    if (!piece) { number = id; next = 0; size = 0; }
    if (id != number || piece != next || (wide != WIDE && wide != WIDE / 3) || high > (wide == WIDE ? HIGH_ : SMALL_HIGH)) { number = -1; broken++; return; } // a piece is missing: wait for the next picture
    size_t got = 0;
    if (mbedtls_base64_decode(coming + size, MOST - size, &got, (const uint8_t *)line.data() + at, line.size() - at)) { number = -1; broken++; return; }
    size += got; next++;
    if (next < pieces) return;
    number = -1; came++;
    if (busy) return; // still at the one before: this one is left out
    std::swap(coming, whole); wholeSize = size; shots[back].sharp = wide == WIDE; shots[back].high = wide == WIDE ? high : high * 3; busy = true;
    xTaskNotifyGive(task);
  }
  bool works() const { return busy; }
  template <class Show> void ready(Show show) { // loop(): is there a new one?
    if (!waits) return;
    const Shot &one = shots[back];
    show(one.sharp ? one.big : nullptr, one.small, WIDE, one.high);
    back ^= 1; waits = false;
  }
};
