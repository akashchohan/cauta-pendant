// The chips of the Waveshare ESP32-S3-Touch-AMOLED-1.75, without other libraries. Pins and orders were read on 2026-12-24 in
// Waveshare's repository (pin_config.h, docs/HARDWARE_REFERENCE.md, examples), Arduino_GFX (CO5300), SensorLib (CST9217,
// PCF85063), XPowersLib (AXP2101) and esp-bsp (ES8311, ES7210). README.md has the addresses.
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "touch.h"
#include <driver/i2s_std.h>
#include <driver/spi_master.h>
#include <esp_heap_caps.h>
#include <atomic>
#include <functional>
#include "face.h"
#include "link.h"
#include "gauge.h"

constexpr int BUS_DATA = 15, BUS_CLOCK = 14, SCREEN_RESET = 39, SCREEN_BEAT = 13, TOUCH_RESET = 40, TOUCH_SAYS = 11, AMPLIFIER = 46, KEY = 0;
constexpr int CARD_CLOCK = 2, CARD_ORDER = 1, CARD_DATA = 3, CARD_SELECT = 41;
constexpr int SHAKER = 18, SEAT = 17; // free pins of the 8-pin header: the vibration module's input; joined to ground by the chain's holder and by the dock
constexpr uint8_t TOUCH = 0x5A, POWER = 0x34, CLOCK_CHIP = 0x51, MOTION = 0x6B, SPEAKER = 0x18, MICROPHONES = 0x40;

// ---- The bus that everything but the picture and the sound goes over. Only loop() uses it. ----
// One line to six chips, and two tasks that ask them: whoever asks has the line until the answer is read
inline SemaphoreHandle_t line_ = xSemaphoreCreateRecursiveMutex();
struct Alone { Alone() { xSemaphoreTakeRecursive(line_, portMAX_DELAY); } ~Alone() { xSemaphoreGiveRecursive(line_); } };
inline bool put(uint8_t who, uint8_t where, uint8_t what) { Alone alone; Wire.beginTransmission(who); Wire.write(where); Wire.write(what); return Wire.endTransmission() == 0; }
inline int get(uint8_t who, uint8_t where) { Alone alone; Wire.beginTransmission(who); Wire.write(where); return Wire.endTransmission() || Wire.requestFrom(int(who), 1) != 1 ? -1 : Wire.read(); }
inline bool change(uint8_t who, uint8_t where, uint8_t keep, uint8_t set) { Alone alone; const int now = get(who, where); return now >= 0 && put(who, where, (now & keep) | set); }

// ---- The picture: CO5300, four wires at once ----
// Two cores take piece after piece of it (paint.h), each into a free buffer, while the pieces before are on their way.
static volatile uint32_t beatAt = 0; // when the chip last began to put its memory on the glass, line after line
static void IRAM_ATTR beat() { beatAt = micros(); }
class Screen {
  static constexpr int BUFFERS = 4, MOST = SIDE * SLICE;
  using Paint = void (*)(uint16_t *out, const Piece &piece);
  spi_device_handle_t line = nullptr;
  struct Buffer { uint16_t *points = nullptr; spi_transaction_t parts[3] = {}; } buffers[BUFFERS];
  QueueHandle_t free_ = nullptr;      // buffers that nobody uses
  SemaphoreHandle_t sends = nullptr;  // the three orders of a piece stay together
  TaskHandle_t helper = nullptr, asks = nullptr;
  const Face::Work *volatile work = nullptr; volatile bool lends = false;
  std::vector<Piece> whole, edge, some, rest;
  int shines = -1;
  bool lit = true;

  static void IRAM_ATTR gone(spi_transaction_t *t) { // the last order of a piece is out
    BaseType_t woke = pdFALSE;
    if (t->user) xQueueSendFromISR(((Screen *)((void **)t->user)[0])->free_, &((void **)t->user)[1], &woke);
    if (woke) portYIELD_FROM_ISR();
  }
  void *owners[BUFFERS][2]; // for gone(): this screen, and the buffer
  void order(uint8_t what, std::initializer_list<uint8_t> with = {}) { // only when nothing is on its way
    told[0][0] = told[1][0] = -1; spi_transaction_t t = {};
    t.cmd = 0x02; t.addr = what << 8; t.length = with.size() * 8;
    if (with.size()) t.flags = SPI_TRANS_USE_TXDATA; // an order without a value is refused with it, and the screen never wakes up
    std::copy(with.begin(), with.end(), t.tx_data);
    if (const esp_err_t went = spi_device_polling_transmit(line, &t); went != ESP_OK) refused++, why = went;
  }
  int told[2][2] = {{-1, -1}, {-1, -1}};
  void send(Buffer &one, const Piece &p) {
    const int from[2] = {6 + p.x0, p.y}, to[2] = {6 + p.x1 - 1, p.y + p.rows - 1}; // the glass begins at the seventh column of the chip
    for (int i = 0; i < 2; i++) {
      spi_transaction_t &t = one.parts[i]; t = {};
      t.cmd = 0x02; t.addr = (0x2A + i) << 8; t.length = 32; t.flags = SPI_TRANS_USE_TXDATA;
      t.tx_data[0] = from[i] >> 8; t.tx_data[1] = from[i]; t.tx_data[2] = to[i] >> 8; t.tx_data[3] = to[i];
    }
    spi_transaction_t &t = one.parts[2]; t = {};
    t.cmd = 0x32; t.addr = 0x2C << 8; t.length = (p.x1 - p.x0) * p.rows * 16; t.flags = SPI_TRANS_MODE_QIO; t.tx_buffer = one.points; t.user = owners[&one - buffers];
    xSemaphoreTake(sends, portMAX_DELAY);
    for (int i = 0; i < 3; i++) { if (i < 2 && told[i][0] == from[i] && told[i][1] == to[i]) continue; if (i < 2) told[i][0] = from[i], told[i][1] = to[i]; // the glass keeps its window: only what is new. Each order costs as much as 500 points
      if (const esp_err_t went = spi_device_queue_trans(line, &one.parts[i], portMAX_DELAY); went != ESP_OK) refused++, why = went, told[0][0] = told[1][0] = -1; }
    xSemaphoreGive(sends);
  }
  static constexpr float ROUND = 16667; // us, in which the glass reads its picture once
  float eachs[2] = {.1f, .1f}; // us for one point, as it was last time: in a small part, and in a large one
  static float points(const std::vector<Piece> &all) { float n = 0; for (auto &p : all) n += p.rows * (p.x1 - p.x0); return n; }
  float place() const { return fmodf((micros() - beatAt) / ROUND, 1); }
  void inStep(Race safe) { // begins when writing and reading cannot cross, see race()
    const uint32_t from = micros();
    if (from - beatAt > 100000) return; // no beat: do not wait for it
    if (const float room = safe.to - safe.from; room > .12f) { const float apart = std::clamp(room * .2f, .04f, .1f); safe.from += apart; safe.to -= apart; } // never quite as fast as last time
     else safe.from += room / 2 - .02f, safe.to = safe.from + .04f;
    for (float at; !safe.holds(at = place());) {
      const float rest = fmodf(safe.from - at + 2, 1) * ROUND;
      if (rest > 1500) delay(1); else delayMicroseconds(std::max(1, int(rest)));
    }
    waited = micros() - from;
  }
  void does(const Face::Work &what, bool lend) {
    Buffer *one = nullptr;
    if (lend) xQueueReceive(free_, &one, portMAX_DELAY);
    what(one ? one->points : nullptr);
    if (one) xQueueSend(free_, &one, 0);
  }
  // Pictures that take longer to draw than the glass takes to read are finished in the big memory first (calm()). Then they go out in one piece,
  // in step with the glass, while the next one is being drawn. So nothing is seen half done
  static constexpr int ROOM = SIDE * 320; // points: what a figure or the eclipse needs, also while they roll
  struct Load { std::vector<Piece> all; uint16_t *points = nullptr; bool over = false; } loads[2]; int turn_ = 0; TaskHandle_t feeder = nullptr; SemaphoreHandle_t fed = nullptr; Load *volatile next_ = nullptr; float each_ = .1f;
  static void feeding(void *me) { Screen &s = *(Screen *)me; for (;;) { ulTaskNotifyTake(pdTRUE, portMAX_DELAY); s.feed(*s.next_); xSemaphoreGive(s.fed); } }
  void feed(const Load &l) {
    const float many = points(l.all); inStep(race(l.all, many * each_ / ROUND)); const uint32_t from = micros(); const float at = place(); const uint16_t *points = l.points;
    for (const Piece &p : l.all) { Buffer *one; xQueueReceive(free_, &one, portMAX_DELAY); const int n = p.rows * (p.x1 - p.x0); memcpy(one->points, points, n * 2); points += n; send(*one, p); }
    const float took = micros() - from; crossed = !race(l.all, took / ROUND).holds(at); spent = took; each_ += (std::clamp(took / many, .05f, .3f) - each_) * .5f; }
  Buffer *ours[2] = {}; // two of the four, to draw in while the other two carry the last picture. Whoever sends would take all of them
public:
  void settle() { if (feeder) { xSemaphoreTake(fed, portMAX_DELAY); xSemaphoreGive(fed); for (auto &one : ours) if (one) xQueueSend(free_, &one, 0), one = nullptr; } } // the last picture is out
private:
  static void helping(void *me) {
    Screen &s = *(Screen *)me;
    for (;;) { ulTaskNotifyTake(pdTRUE, portMAX_DELAY); s.does(*s.work, s.lends); xTaskNotifyGive(s.asks); }
  }

public:
  bool begin() {
    pinMode(SCREEN_RESET, OUTPUT); pinMode(SCREEN_BEAT, INPUT);
    digitalWrite(SCREEN_RESET, HIGH); delay(10); digitalWrite(SCREEN_RESET, LOW); delay(200); digitalWrite(SCREEN_RESET, HIGH); delay(200);
    free_ = xQueueCreate(BUFFERS, sizeof(Buffer *)); sends = xSemaphoreCreateMutex();
    for (auto &one : buffers) {
      if (!(one.points = (uint16_t *)heap_caps_malloc(MOST * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL))) return false;
      Buffer *it = &one; owners[it - buffers][0] = this; owners[it - buffers][1] = it; xQueueSend(free_, &it, 0);
    }
    whole = pieces(false, MOST); edge = pieces(true, MOST);
    spi_bus_config_t bus = {};
    bus.sclk_io_num = 38; bus.data0_io_num = 4; bus.data1_io_num = 5; bus.data2_io_num = 6; bus.data3_io_num = 7;
    bus.data4_io_num = bus.data5_io_num = bus.data6_io_num = bus.data7_io_num = -1;
    bus.max_transfer_sz = MOST * 2 + 8; bus.flags = SPICOMMON_BUSFLAG_QUAD;
    if (spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK) return false;
    spi_device_interface_config_t how = {};
    how.command_bits = 8; how.address_bits = 24; how.mode = 0; how.clock_speed_hz = 40 * 1000 * 1000; how.spics_io_num = 12; how.queue_size = 3 * BUFFERS; how.flags = SPI_DEVICE_HALFDUPLEX | SPI_DEVICE_NO_RETURN_RESULT; how.post_cb = gone;
    if (spi_bus_add_device(SPI2_HOST, &how, &line) != ESP_OK) return false;
    asks = xTaskGetCurrentTaskHandle();
    if (xTaskCreatePinnedToCore(helping, "painting", 8192, this, 4, &helper, 0) != pdPASS) return false;
    if (loads[0].points = (uint16_t *)heap_caps_malloc(ROOM * 2, MALLOC_CAP_SPIRAM), loads[1].points = (uint16_t *)heap_caps_malloc(ROOM * 2, MALLOC_CAP_SPIRAM); loads[0].points && loads[1].points && (fed = xSemaphoreCreateBinary())) { xSemaphoreGive(fed); if (xTaskCreatePinnedToCore(feeding, "feeding", 2560, this, 5, &feeder, 0) != pdPASS) feeder = nullptr; } // without it they go out as they are drawn
    order(0x11); delay(120);
    order(0xFE, {0x00}); order(0xC4, {0x80}); order(0x3A, {0x55}); order(0x35, {0x00}); order(0x53, {0x20}); order(0x63, {0xFF});
    order(0x51, {0x00}); order(0x58, {0x00}); order(0x20); order(0x36, {0x00}); order(0x29); delay(10);
    const bool wakes = !refused && beats() > 5;
    attachInterrupt(SCREEN_BEAT, beat, RISING);
    return wakes;
  }
  void share(const Face::Work &what, bool lend = true) { // both cores do it, each with a buffer if it wants one. Only loop() calls this
    if (!helper) return;
    work = &what; lends = lend; xTaskNotifyGive(helper); does(what, lend); ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
  }
  void show(Paint paint, Rows changed = ALL_ROWS, bool ring = true, bool over = false, Across across = {}, bool side = false, bool copied = false) { // paint(out, piece) makes a piece, on either core. over: upside down. side: a quarter turned, see turned()
    if (!helper) return; settle();
    if (changed == ALL_ROWS && !side) return part(paint, whole, true, over);
    if (copied && side && !ring && bands(changed, over, some, across, MOST)) return part(paint, some, true, over, side);
    const size_t first = side ? tiles(edge, changed, ring && changed != ALL_ROWS, over, some, across, MOST) : choose(whole, edge, changed, ring, some, across); rest.assign(some.begin() + first, some.end()); some.resize(first);
    if (first) part(paint, some, true, over, side);
    if (rest.size()) part(paint, rest, false, over, side); // the ring alone moves too little to be seen torn, so it waits for nobody and nobody for it
    else if (!first) crossed = false;
  }
  void calm(Paint paint, Rows changed, bool over, Across across, bool side) { // as show(), for a picture without the ring
    if (!helper) return; if (!feeder) return show(paint, changed, false, over, across, side);
    Load &l = loads[turn_]; turn_ ^= 1; const bool back = over && !side; // the other one may still be on its way, this one is not
    if (side) tiles(edge, changed, false, over, some, across, MOST); else choose(whole, edge, changed, false, some, across); if (some.empty()) return;
    starts.resize(some.size()); int sum = 0; for (size_t n = 0; n < some.size(); n++) { const size_t is = back ? some.size() - 1 - n : n; starts[is] = sum; sum += some[is].rows * (some[is].x1 - some[is].x0); } if (sum > ROOM) return show(paint, changed, false, over, across, side);
    if (!ours[0]) { xSemaphoreTake(fed, portMAX_DELAY); xSemaphoreGive(fed); for (auto &one : ours) xQueueReceive(free_, &one, portMAX_DELAY); }
    std::atomic<size_t> next{0}; const uint32_t began = micros();
    share([&](uint16_t *) { uint16_t *mine = ours[xPortGetCoreID()]->points; for (size_t n; (n = next++) < some.size();) { const Piece &p = some[n]; uint16_t *to = l.points + starts[n]; const int many = p.rows * (p.x1 - p.x0);
      if (side) paint(mine, turned(p, over)), turn(mine, to, p, over); else { paint(mine, p); if (back) std::reverse(mine, mine + many); memcpy(to, mine, many * 2); } } }, false);
    draws = micros() - began; l.all.assign(some.begin(), some.end()); if (back) { std::reverse(l.all.begin(), l.all.end()); for (auto &p : l.all) p = {int16_t(SIDE - p.y - p.rows), p.rows, int16_t(SIDE - p.x1), int16_t(SIDE - p.x0)}; }
    xSemaphoreTake(fed, portMAX_DELAY); next_ = &l; xTaskNotifyGive(feeder); }
  std::vector<int> starts;
  bool (*ready)(uint16_t *out, const Piece &g, bool over) = nullptr; // it may have a piece of the turned glass at once
  void part(Paint paint, const std::vector<Piece> &all, bool timed, bool over, bool side = false) {
    const bool back = over && !side; const float many = points(all); float &each = eachs[many > 25000]; if (timed) inStep(race(all, many * each / ROUND, back));
    const uint32_t from = micros(); const float at = place();
    std::atomic<size_t> next{0};
    share([&](uint16_t *mine) {
      for (size_t n; (n = next++) < all.size();) {
        Buffer *one; xQueueReceive(free_, &one, portMAX_DELAY);
        Piece p = all[back ? all.size() - 1 - n : n]; // always from the top of the glass to its bottom, see inStep()
        if (side) { if (!ready || !ready(one->points, p, over)) { paint(mine, turned(p, over)); turn(mine, one->points, p, over); } } else paint(one->points, p);
        if (back) { std::reverse(one->points, one->points + p.rows * (p.x1 - p.x0)); p = {int16_t(SIDE - p.y - p.rows), p.rows, int16_t(SIDE - p.x1), int16_t(SIDE - p.x0)}; }
        send(*one, p);
      }
    }, side);
    if (timed) { const float took = micros() - from; crossed = !race(all, took / ROUND, back).holds(at); spent = took; each += (std::clamp(took / many, .05f, .3f) - each) * .5f; }
  }
  bool here = true; // the last trial had everything at hand
  uint32_t trial(bool draws, bool sends, Rows changed, bool over, bool side) { // us for one large picture of which only one half of the work is done
    here = true; settle(); bands(changed, over, some, {}, MOST); std::atomic<size_t> next{0}; const uint32_t from = micros();
    share([&](uint16_t *) { for (size_t n; (n = next++) < some.size();) { Buffer *one; xQueueReceive(free_, &one, portMAX_DELAY); if (draws && (!ready || !ready(one->points, some[n], over))) here = false; if (sends) send(*one, some[n]); else xQueueSend(free_, &one, 0); } }, side);
    settle(); return micros() - from; }
  size_t many() const { return some.size(); }
  unsigned spare() const { return uxTaskGetStackHighWaterMark(helper); } // of the helper's stack, in bytes
  bool sun = false; int refused = 0, why = 0; // orders that did not go out
  unsigned spareFeeding() const { return feeder ? uxTaskGetStackHighWaterMark(feeder) : 0; }
  uint32_t draws = 0;       // how long both cores drew the last calm picture
  uint32_t waited = 0;      // for the glass, last time
  uint32_t spent = 0;       // for the part that must not be seen half done
  bool crossed = false;     // the last picture was seen half done
  int beats() const { // pictures the chip itself puts on the glass in a fifth of a second. None: it sleeps, whatever we send
    int n = 0; bool was = digitalRead(SCREEN_BEAT);
    for (const uint32_t from = millis(); millis() - from < 200;) { const bool is = digitalRead(SCREEN_BEAT); n += is && !was; was = is; }
    return n;
  }
  void sleeps(bool yes) { // to try beats()
    settle();
    Buffer *all[BUFFERS];
    for (auto &one : all) xQueueReceive(free_, &one, portMAX_DELAY);
    order(yes ? 0x10 : 0x11); delay(120);
    for (auto &one : all) xQueueSend(free_, &one, 0);
  }
  bool deep = false; // its driver sleeps too, not only the glass
  void deeper() { // after a while in the dark. It keeps its settings; the picture is sent anew after that
    if (deep || lit || !line) return; settle();
    Buffer *all[BUFFERS]; for (auto &one : all) xQueueReceive(free_, &one, portMAX_DELAY);
    order(0x10); deep = true; sleptAt = millis(); for (auto &one : all) xQueueSend(free_, &one, 0); }
  uint32_t sleptAt = 0;
  void counts(bool yes) { if (yes) gpio_intr_enable(gpio_num_t(SCREEN_BEAT)); else gpio_intr_disable(gpio_num_t(SCREEN_BEAT)); } // its 60 beats a second: each one wakes the processor, and only a picture that moves needs them
  void light(int much, bool vivid = false) { // 0 to 255. Vivid: the chip's bright mode, more current, and its strong colours
    if ((much == shines && vivid == sun) || !line) return; settle();
    Buffer *all[BUFFERS];
    for (auto &one : all) xQueueReceive(free_, &one, portMAX_DELAY); // everything is out
    shines = much;
    if (!much && lit) order(0x28);
    if (much && deep) { if (const uint32_t since = millis() - sleptAt; since < 120) delay(120 - since); order(0x11); delay(10); deep = false; }
    if (much && !lit) order(0x29);
    lit = much;
    order(0x51, {uint8_t(much)}); order(0x63, {uint8_t(vivid ? much : 255)}); // each mode has its own strength
    if (vivid != sun) { sun = vivid; order(0x66, {uint8_t(sun ? 2 : 0)}); order(0x58, {uint8_t(sun ? 6 : 0)}); }
    for (auto &one : all) xQueueSend(free_, &one, 0);
  }
};

// ---- The finger: CST9217 ----
class Glass {
  static bool ask(uint8_t a, uint8_t b, uint8_t *answer, int size) {
    Wire.beginTransmission(TOUCH); Wire.write(a); Wire.write(b);
    if (Wire.endTransmission() || Wire.requestFrom(int(TOUCH), size) != size) return false;
    for (int i = 0; i < size; i++) answer[i] = Wire.read();
    return true;
  }

public:
  int chip = 0; bool stale = false; uint8_t last[7] = {}; // last: how its latest answer began
  void reset() { digitalWrite(TOUCH_RESET, LOW); delay(10); digitalWrite(TOUCH_RESET, HIGH); delay(40); }
  bool begin() {
    pinMode(TOUCH_RESET, OUTPUT); pinMode(TOUCH_SAYS, INPUT_PULLUP);
    for (int tries = 0; tries < 3 && !chip; tries++) {
      reset();
      Wire.beginTransmission(TOUCH); Wire.write(0xD1); Wire.write(0x01); Wire.endTransmission(); delay(10);
      uint8_t is[4];
      if (ask(0xD2, 0x04, is, 4)) chip = is[2] | is[3] << 8;
      if (chip != 0x9217 && chip != 0x9220) chip = 0;
    }
    reset(); // back to its usual work
    return chip;
  }
  int read(float &x, float &y, float &x2, float &y2) { // how many fingers are on it: none, one or two. -1: nothing new since the last time
    Alone alone; uint8_t in[15]; Spot to = {x, y, x2, y2};
    if (!ask(0xD0, 0x00, in, sizeof in)) return -1;
    for (int i = 0; i < 7; i++) last[i] = in[i];
    const int said = spots(in, to); stale = said > 0 && to.cut && to.x == x && to.y == y;
    if (said >= 0) { Wire.beginTransmission(TOUCH); Wire.write(0xD0); Wire.write(0x00); Wire.write(0xAB); Wire.endTransmission(); } // seen. Not after a broken answer, or the place behind it would be lost
    x = to.x; y = to.y; x2 = to.x2; y2 = to.y2;
    return said;
  }
};

// ---- How it is held: QMI8658, only what it feels of the earth's pull. Seen from the front its X points to the top of the glass
// and its Y to the right (Waveshare's own rolling ball, examples/factory/components/Gravitysphere), so its Z points into the board. ----
class Motion {
public:
  bool begin() { return get(MOTION, 0x00) == 0x05 && put(MOTION, 0x02, 0x40) && put(MOTION, 0x03, 0x17) && put(MOTION, 0x06, 0x07) && put(MOTION, 0x08, 0x01); } // up to 4 g, 62 times a second, calmed
  bool read(float &up, float &right, float &front) { // 1: this side points to the sky
    Alone alone; Wire.beginTransmission(MOTION); Wire.write(0x35);
    if (Wire.endTransmission() || Wire.requestFrom(int(MOTION), 6) != 6) return false;
    int16_t of[3]; for (auto &one : of) { const int low = Wire.read(); one = int16_t(low | Wire.read() << 8); }
    up = of[0] / 8192.f; right = of[1] / 8192.f; front = -of[2] / 8192.f;
    return true;
  }
  void turns(bool on) { // how it turns, for the mouse: up to 512 degrees a second, 224 times a second, calmed. It takes ten times the current, so only then
    if (on) { put(MOTION, 0x03, 0x15); put(MOTION, 0x04, 0x55); put(MOTION, 0x06, 0x77); put(MOTION, 0x08, 0x03); }
    else { put(MOTION, 0x08, 0x01); put(MOTION, 0x03, 0x17); put(MOTION, 0x06, 0x07); }
  }
  bool read(float held[3], float turn[3]) { // the chip's own axes: up, right, and into the glass
    Alone alone; Wire.beginTransmission(MOTION); Wire.write(0x35);
    if (Wire.endTransmission() || Wire.requestFrom(int(MOTION), 12) != 12) return false;
    for (int i = 0; i < 6; i++) { const int low = Wire.read(); const int16_t one = int16_t(low | Wire.read() << 8); if (i < 3) held[i] = one / 8192.f; else turn[i - 3] = one / 64.f; }
    return true;
  }
};

// ---- Battery and charging: AXP2101. The rails for the other chips are on by themselves and are never touched here. ----
class Battery {
public:
  bool there = false;
  bool begin() {
    there = get(POWER, 0x03) == 0x4A;
    if (!there) return false;
    change(POWER, 0x50, 0xF0, 0x10); change(POWER, 0x30, ~0x02, 0x01); // no heat sensor in this battery; measure its voltage
    change(POWER, 0x68, 0xFF, 0x01);                                   // look whether there is one
    change(POWER, 0x61, 0xF0, 2); change(POWER, 0x62, 0xE0, 10); change(POWER, 0x63, 0xF0, 1); change(POWER, 0x64, 0xF8, 3); // 50, 400 and 25 mA, and never more than 4.2 V
    if (!(get(POWER, 0x16) & 7)) change(POWER, 0x16, 0xF8, 1), change(POWER, 0x15, 0xF0, 6); // the test of the battery (!load) ended in a fall: 500 mA from the cable again
    put(POWER, 0x49, 0xFF);
    change(POWER, 0x41, 0xFF, 0x08); // it notes a short press of the PWR key
    return true;
  }
  Gauge gauge;
  int percent() { return gauge.read(millivolts(), charging(), (get(POWER, 0x01) & 7) == 4, cable(), millis()); }
  int millivolts() { return there && (get(POWER, 0x00) & 0x08) ? (get(POWER, 0x34) & 0x3F) << 8 | get(POWER, 0x35) : 0; }
  bool charging() { return there && get(POWER, 0x01) >> 5 == 1; }
  bool cable() { return !there || (get(POWER, 0x00) & 0x20); }
  bool pressed() {
    if (!there || !(get(POWER, 0x49) & 0x08)) return false;
    put(POWER, 0x49, 0x08);
    return true;
  }
};

// ---- The vibration motor, on a small board of its own with a transistor. It takes far more than a pin of the chip can give ----
class Shaker {
  esp_timer_handle_t clock = nullptr; const uint8_t *volatile next = nullptr; bool on = false;
  static void step(void *me) { // from one part to the next: on, off, on ... in ms, 0 ends it
    Shaker &s = *(Shaker *)me; const uint8_t ms = s.next ? *s.next : 0;
    s.on = ms && !s.on; digitalWrite(SHAKER, s.on); if (!ms) { s.next = nullptr; return; }
    s.next = s.next + 1; esp_timer_start_once(s.clock, ms * 1000);
  }
public:
  void begin() { pinMode(SHAKER, OUTPUT); digitalWrite(SHAKER, LOW); const esp_timer_create_args_t how = {.callback = step, .arg = this, .dispatch_method = ESP_TIMER_TASK, .name = "shaker", .skip_unhandled_events = true}; esp_timer_create(&how, &clock); }
  void go(int how) { // how: Face::TICK and so on. A small motor needs about 25 ms until one feels it
    static const uint8_t WAYS[4][6] = {{28, 0}, {45, 0}, {35, 70, 35, 0}, {120, 90, 120, 0}};
    if (!clock || (next && how == Face::TICK)) return; // a longer one is not cut short by a tick
    esp_timer_stop(clock); on = false; next = WAYS[how & 3]; step(this);
  }
};

// ---- The clock that goes on without power: PCF85063 ----
inline int64_t clockRead() {
  uint8_t b[7];
  Alone alone; Wire.beginTransmission(CLOCK_CHIP); Wire.write(0x04);
  if (Wire.endTransmission() || Wire.requestFrom(int(CLOCK_CHIP), 7) != 7) return 0;
  for (auto &one : b) one = Wire.read();
  if (b[0] & 0x80) return 0; // it had stopped
  auto dec = [](uint8_t v) { return (v >> 4) * 10 + (v & 15); };
  struct tm t = {};
  t.tm_sec = dec(b[0] & 0x7F); t.tm_min = dec(b[1] & 0x7F); t.tm_hour = dec(b[2] & 0x3F); t.tm_mday = dec(b[3] & 0x3F); t.tm_mon = dec(b[5] & 0x1F) - 1; t.tm_year = 100 + dec(b[6]);
  return mktime(&t); // the board has no time zone: this is UTC
}
inline void clockWrite(int64_t utc) {
  const time_t at = utc; struct tm t; gmtime_r(&at, &t);
  auto bcd = [](int v) { return uint8_t(v / 10 << 4 | v % 10); };
  change(CLOCK_CHIP, 0x00, ~0x22, 0); // it runs, with 24 hours
  Alone alone; Wire.beginTransmission(CLOCK_CHIP); Wire.write(0x04);
  for (int v : {t.tm_sec, t.tm_min, t.tm_hour, t.tm_mday, t.tm_wday, t.tm_mon + 1, t.tm_year % 100}) Wire.write(bcd(v));
  Wire.endTransmission();
}

// ---- Two microphones (ES7210) and the loudspeaker plug (ES8311), 16,000 values a second ----
class Sound {
public:
  i2s_chan_handle_t out = nullptr, in = nullptr;
  bool ears = false, mouth = false;
  bool begin() {
    pinMode(AMPLIFIER, OUTPUT); digitalWrite(AMPLIFIER, LOW);
    i2s_chan_config_t plan = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    plan.dma_desc_num = 6; plan.dma_frame_num = FRAME; plan.auto_clear = true;
    if (i2s_new_channel(&plan, &out, &in) != ESP_OK) return false;
    i2s_std_config_t how = {
      .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(RATE), // with 256 beats a value for the chips
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
      .gpio_cfg = {.mclk = GPIO_NUM_42, .bclk = GPIO_NUM_9, .ws = GPIO_NUM_45, .dout = GPIO_NUM_8, .din = GPIO_NUM_10, .invert_flags = {}},
    };
    how.clk_cfg.clk_src = I2S_CLK_SRC_XTAL; // the crystal: then the chip may be slow while it records, see ../library/build.sh
    if (i2s_channel_init_std_mode(out, &how) != ESP_OK || i2s_channel_init_std_mode(in, &how) != ESP_OK) return false;
    i2s_channel_enable(out); i2s_channel_enable(in);
    delay(20);
    wakes(); if (mouth) volume(60);
    return ears && mouth;
  }
  void wakes() {
    ears = get(MICROPHONES, 0x3D) == 0x72;
    if (ears) {
      const uint8_t orders[][2] = {{0x00, 0xFF}, {0x00, 0x32}, {0x09, 0x30}, {0x0A, 0x30}, {0x23, 0x2A}, {0x22, 0x0A}, {0x21, 0x2A}, {0x20, 0x0A}, {0x11, 0x60}, {0x12, 0x00},
        {0x40, 0xC3}, {0x41, 0x70}, {0x42, 0x70}, {0x43, 0x1A}, {0x44, 0x1A}, {0x45, 0x10}, {0x46, 0x10}, {0x47, 0x08}, {0x48, 0x08}, {0x49, 0x08}, {0x4A, 0x08}, // both microphones 30 dB louder
        {0x07, 0x20}, {0x02, 0xC1}, {0x04, 0x01}, {0x05, 0x00}, {0x06, 0x04}, {0x4B, 0x0F}, {0x4C, 0x0F}, {0x00, 0x71}, {0x00, 0x41}};
      for (auto &one : orders) ears = put(MICROPHONES, one[0], one[1]) && ears;
    }
    mouthWakes();
  }
  void mouthWakes() {
    silent = false; mouth = get(SPEAKER, 0xFD) == 0x83;
    if (mouth) {
      put(SPEAKER, 0x00, 0x1F); delay(20);
      const uint8_t orders[][2] = {{0x00, 0x00}, {0x00, 0x80}, {0x01, 0x3F}, {0x02, 0x00}, {0x03, 0x10}, {0x04, 0x10}, {0x05, 0x00}, {0x06, 0x03}, {0x07, 0x00}, {0x08, 0xFF},
        {0x09, 0x0C}, {0x0A, 0x0C}, {0x0D, 0x01}, {0x0E, 0x02}, {0x12, 0x00}, {0x13, 0x10}, {0x1C, 0x6A}, {0x37, 0x08}, {0x31, 0x00}};
      for (auto &one : orders) mouth = put(SPEAKER, one[0], one[1]) && mouth;
    }
  }
  bool silent = false; // the loudspeaker's chip alone sleeps, while it only records
  void silence(bool yes) { // the task that plays calls this, nobody else
    if (yes == silent || rested || !mouth) return;
    if (yes) { digitalWrite(AMPLIFIER, LOW); mouthRests(); silent = true; } else { mouthWakes(); volume(loud); } }
  void mouthRests() { for (auto &one : {std::array<uint8_t, 2>{0x0E, 0xFF}, {0x12, 0x02}, {0x0D, 0xFA}}) put(SPEAKER, one[0], one[1]); }
  bool rested = false; int loud = 60;
  void rest(bool yes) { // both chips and their beat stand still while it sleeps. The task that reads them calls this, nobody else
    if (yes == rested || !in || !out) return; rested = yes;
    if (yes) { digitalWrite(AMPLIFIER, LOW);
      if (ears) for (auto &one : {std::array<uint8_t, 2>{0x47, 0xFF}, {0x48, 0xFF}, {0x49, 0xFF}, {0x4A, 0xFF}, {0x4B, 0xFF}, {0x4C, 0xFF}, {0x40, 0xC0}, {0x01, 0x7F}, {0x06, 0x07}}) put(MICROPHONES, one[0], one[1]);
      if (mouth) mouthRests();
      i2s_channel_disable(in); i2s_channel_disable(out); return; }
    i2s_channel_enable(out); i2s_channel_enable(in); delay(5); wakes(); volume(loud); }
  void volume(int percent) { loud = percent; put(SPEAKER, 0x32, percent ? std::min(percent, 75) * 256 / 100 - 1 : 0); } // more than 75 is made louder by Mouth, which never cuts a peak
};
