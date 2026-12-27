// The iPhone's own music, for any player on it: what plays, louder, quieter, next. iOS offers this to every paired device
// (Apple Media Service), so neither Cauta nor its app has to run. The phone called us; here we ask it something in return.
#pragma once
#include <atomic>
#include <cstring>
#include <host/ble_gap.h>
#include <host/ble_gatt.h>
#include <host/ble_hs.h>
#include <os/os_mbuf.h>
#include <string>

class Songs {
  static constexpr uint16_t NONE = 0xFFFF;
  static constexpr ble_uuid128_t SERVICE_ = BLE_UUID128_INIT(0xDC, 0xF8, 0x55, 0xAD, 0x02, 0xC5, 0xF4, 0x8E, 0x3A, 0x43, 0x36, 0x0F, 0x2B, 0x50, 0xD3, 0x89),
    COMMAND = BLE_UUID128_INIT(0xC2, 0x51, 0xCA, 0xF7, 0x56, 0x0E, 0xDF, 0xB8, 0x8A, 0x4A, 0xB1, 0x57, 0xD8, 0x81, 0x3C, 0x9B),
    UPDATE = BLE_UUID128_INIT(0x02, 0xC1, 0x96, 0xBA, 0x92, 0xBB, 0x0C, 0x9A, 0x1F, 0x41, 0x8D, 0x80, 0xCE, 0xAB, 0x7C, 0x2F);
  std::atomic<uint16_t> who{NONE}; uint16_t first = 0, last = 0, command = 0, update = 0, listens = 0;
  std::atomic<int> step{0}; // 0 nothing, 1 to be asked, 2 asking, 3 it answers, 4 it has none
  uint32_t at = 0; int tries = 0; ble_gap_event_listener ear = {}; SemaphoreHandle_t lock = nullptr;
  std::string title, artist; bool plays = false; float loud = -1; std::atomic<bool> fresh{false};

  void failed() { step = ++tries < 6 ? 1 : 4; at = millis(); } // perhaps it was not ready yet: again in a moment
  static int service(uint16_t, const ble_gatt_error *how, const ble_gatt_svc *is, void *me_) {
    auto *me = (Songs *)me_;
    if (how->status == 0) { me->first = is->start_handle; me->last = is->end_handle; }
    else if (how->status != BLE_HS_EDONE || !me->first || ble_gattc_disc_all_chrs(me->who, me->first, me->last, parts, me)) me->failed();
    return 0; }
  static int parts(uint16_t, const ble_gatt_error *how, const ble_gatt_chr *is, void *me_) {
    auto *me = (Songs *)me_;
    if (how->status == 0) { if (!ble_uuid_cmp(&is->uuid.u, &COMMAND.u)) me->command = is->val_handle; if (!ble_uuid_cmp(&is->uuid.u, &UPDATE.u)) me->update = is->val_handle; }
    else if (how->status != BLE_HS_EDONE || !me->command || !me->update || ble_gattc_disc_all_dscs(me->who, me->update, me->last, places, me)) me->failed();
    return 0; }
  static int places(uint16_t, const ble_gatt_error *how, uint16_t of, const ble_gatt_dsc *is, void *me_) {
    auto *me = (Songs *)me_; static const uint8_t yes[2] = {1, 0};
    if (how->status == 0) { if (!me->listens && ble_uuid_u16(&is->uuid.u) == 0x2902) me->listens = is->handle; } // the first one behind it is its own
    else if (how->status != BLE_HS_EDONE || !me->listens || ble_gattc_write_flat(me->who, me->listens, yes, 2, heard, me)) me->failed();
    return 0; }
  static int heard(uint16_t, const ble_gatt_error *how, ble_gatt_attr *, void *me_) {
    auto *me = (Songs *)me_; static const uint8_t player[] = {0, 1, 2}; // whether it plays, and how loud
    if (how->status || ble_gattc_write_flat(me->who, me->update, player, sizeof player, asked, me)) me->failed();
    return 0; }
  static int asked(uint16_t, const ble_gatt_error *how, ble_gatt_attr *, void *me_) {
    auto *me = (Songs *)me_; static const uint8_t track[] = {2, 0, 2}; // artist and title
    if (how->status || ble_gattc_write_flat(me->who, me->update, track, sizeof track, done, me)) me->failed();
    return 0; }
  static int done(uint16_t, const ble_gatt_error *how, ble_gatt_attr *, void *me_) { auto *me = (Songs *)me_; if (how->status) me->failed(); else { me->step = 3; me->tries = 0; me->fresh = true; } return 0; }
  static int event(ble_gap_event *is, void *me_) {
    auto *me = (Songs *)me_;
    if (is->type != BLE_GAP_EVENT_NOTIFY_RX || is->notify_rx.conn_handle != me->who || is->notify_rx.attr_handle != me->update || !me->update) return 0;
    char in[200]; uint16_t size = 0; if (ble_hs_mbuf_to_flat(is->notify_rx.om, in, sizeof in, &size) || size < 3) return 0;
    std::string words(in + 3, size - 3); for (char &c : words) if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    if (in[2] & 1) words += "…";
    xSemaphoreTake(me->lock, portMAX_DELAY);
    if (in[0] == 0 && in[1] == 1) me->plays = words[0] == '1'; else if (in[0] == 0 && in[1] == 2) me->loud = words.empty() ? -1 : atof(words.c_str());
    else if (in[0] == 2 && in[1] == 0) me->artist = words; else if (in[0] == 2 && in[1] == 2) me->title = words;
    xSemaphoreGive(me->lock); me->fresh = true;
    return 0; }

public:
  enum { PLAY = 0, PAUSE, TOGGLE, NEXT, PREVIOUS, LOUDER, QUIETER };
  void begin() { lock = xSemaphoreCreateMutex(); ble_gap_event_listener_register(&ear, event, this); }
  void turn(uint16_t phone, uint32_t now) { // from loop(): phone is the paired iPhone, or NONE
    if (phone != who) { who = phone; first = last = command = update = listens = 0; tries = 0; at = now; step = phone == NONE ? 0 : 1; xSemaphoreTake(lock, portMAX_DELAY); title.clear(); artist.clear(); plays = false; loud = -1; xSemaphoreGive(lock); fresh = true; }
    if (step != 1 || now - at < (tries ? 4000u : 1500u)) return;
    step = 2; first = last = command = update = listens = 0; if (ble_gattc_disc_svc_by_uuid(who, &SERVICE_.u, service, this)) failed(); }
  bool here() const { return step == 3; }
  int where() const { return step; }
  bool press(int one) { const uint8_t is = one; return here() && !ble_gattc_write_flat(who, command, &is, 1, nullptr, nullptr); }
  bool news(std::string &out, int &much) { // the same words as Cauta's `music`
    if (!fresh.exchange(false)) return false;
    xSemaphoreTake(lock, portMAX_DELAY); out = std::string(plays ? "1" : "0") + "\t" + title + "\t" + artist; much = loud < 0 ? -1 : int(loud * 100 + .5f); xSemaphoreGive(lock); return true; }
};
