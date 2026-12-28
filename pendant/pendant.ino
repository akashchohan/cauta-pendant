// Cauta's pendant: a Waveshare ESP32-S3-Touch-AMOLED-1.75 as Cauta's face. It thinks nothing itself.
//
//   by cable:  pendant --USB--> a computer (tools/host.py is a small example)
//   outside:   pendant --Bluetooth LE--> an app on a phone. Both speak the same lines: docs/protocol.md
//
// The microphones are open only while a finger is on the screen or the BOOT key is down, or while it records the day. That
// begins only with the button on its page, and a white point shows it as long as it lasts, also when the screen is asleep.
// Only a phone that was paired with the six digits on its screen can talk to it.
#include <BLE.h>
#include <Preferences.h>
#include <SD_MMC.h>
#include <esp_partition.h>
#include <miniz.h>
#include <esp32s3/rom/tjpgd.h>
#include "board.h"
#include "face.h"
#include "touch.h"
#include "days.h"
#include "mouse.h"
#include "apple.h"
#include "nap.h"
#include "mouth.h"

SET_LOOP_TASK_STACK_SIZE(16 * 1024);

static const BLEUUID SERVICE("c4a7b000-6561-7220-8000-436175746121"); // the app looks for these
static const BLEUUID SOUND("c4a7b001-6561-7220-8000-436175746121");   // to the phone: packets of 20 ms
static const BLEUUID STATE("c4a7b002-6561-7220-8000-436175746121");   // to the phone: lines of text
static const BLEUUID ORDERS("c4a7b003-6561-7220-8000-436175746121");  // from the phone: lines of text, in any pieces
static const BLEUUID VOICE("c4a7b004-6561-7220-8000-436175746121");   // from the phone: packets of 20 ms

Screen screen; Glass glass; Motion motion; Battery power; Sound sounds; Face face; Shaker shaker; Preferences kept;
Ring &ring = *new (ps_malloc(sizeof(Ring))) Ring; // 37 KB: only the old face still has it around it, and the quick memory is needed for the card, the radio and the eclipse
Fingers fingers;
struct Felt { uint32_t at; int8_t said; uint8_t is; int16_t x, y; uint8_t raw[7]; };
constexpr int FELTS = 400; Felt *felts = nullptr; int feltAt = 0; // !touches: what the touch chip said lately
struct Hand { uint32_t at; int16_t sky[3], turn[3]; }; constexpr int HANDS = 1200; Hand *hands = nullptr; int handAt = 0; // !hand: the last ten seconds of the mouse in the air
BLEServer server;
BLECharacteristic hears, state, orders, voice, map_, reports[4];
Air air; Remote remote; Pad pad(remote);
SemaphoreHandle_t remotes;                         // one at a time tells the computer something
struct Felt_ { uint32_t at; int8_t fingers; float x, y, x2, y2; };
QueueHandle_t touches; TaskHandle_t feels_ = nullptr; // fingers on their way to loop()
volatile bool padOn = false, padMoves = false;     // the mouse's page is open; its hand moves
volatile uint16_t mac = 0xFFFF;                    // the computer whose mouse this is
String phoneIs, phoneSaid; volatile bool phoneNew = false; volatile uint16_t phoneAsked = 0xFFFF; // the phone with Cauta's app: it is never taken for the computer, and never forgotten for one
String macIs, macWas; std::vector<String> knew_;           // its address; who was known before one was looked for
Songs songs; // what plays on the paired iPhone
Calls calls; // who calls and who writes, as the iPhone tells it
volatile uint32_t callsFrom = 0;
volatile bool macNew = false, again = false; // it was just added; the radio may call out once more
volatile uint32_t macFrom = 0; bool isMouse = false; // it is looked for since then; the radio says that this is a mouse too
volatile uint16_t phone = 0xFFFF;
volatile uint32_t cableAt = 0, airAt = 0, code = 0; // when Cauta last sent a line this way; the digits to show
volatile bool open_ = false, writes = false;        // the microphones go to Cauta; they go to the card
volatile float level = 0;
volatile bool tellNow = false; // something changed that Cauta should hear at once
volatile bool knobOn = false; volatile float knobbed = 0; // the timer's page is held in its middle, and how far the pendant was turned since
volatile uint32_t beep = 0, chime = 0, lost = 0;   // chime: samples of the test sound that are still to come
volatile uint8_t echo = 0;                         // "Hear me": 1 it listens, 2 it plays that. It stays in this memory and is written over
int16_t *echoed = nullptr; constexpr int ECHO = RATE * 3, CHIME = RATE * 6 / 5;
#include <esp_system.h>
#include <freertos/idf_additions.h>
#include <soc/usb_serial_jtag_struct.h>
struct Run { uint32_t magic, seconds; int32_t millivolts, percent; uint8_t dark, power, records, why, on, off; } run = {}; // the last time on the battery, kept where no power is needed
// If the program ever falls, it keeps where: this piece of memory outlives the start after it (not a lost battery). !fall tells it
struct Fall { uint32_t magic, up, at, way[14]; int core, long_; char why[44]; char who[16]; }; RTC_NOINIT_ATTR Fall fall;
void falls(arduino_panic_info_t *is, void *) {
  fall = {}; fall.up = millis() / 1000; fall.at = uint32_t(is->pc); fall.core = is->core; fall.long_ = std::min(is->backtrace_len, 14u); for (int i = 0; i < fall.long_; i++) fall.way[i] = is->backtrace[i];
  if (is->reason) strlcpy(fall.why, is->reason, sizeof fall.why); if (const char *who = pcTaskGetName(nullptr)) strlcpy(fall.who, who, sizeof fall.who); fall.magic = 0xFA11FA11;
}
uint8_t startedBy = 0, powerOn = 0, powerOff = 0; uint32_t aloneUntil = 0; int aloneWas = 0; bool unplugged = false; // unplugged: only pretended, to try the battery's way on the cable
Life life; // what a day without the cable costs, a line for every quarter of an hour
std::string runWords();
bool power_ = true; // a cable is in, whatever is pretended
volatile uint32_t spoken = 0; // the recorder heard a voice then
volatile uint32_t talked_ = 0; // the same while somebody talks to Cauta
uint32_t dayRests = 0; // since then the day pauses, because its owner sleeps
volatile bool inMoment = false, turnFile = false; // a moment its owner wants by itself; it is over, so its file may go to Cauta now
uint32_t napUntil = 0; // !nap: it sleeps although the cable is in, to measure that. The cable is dead meanwhile
volatile bool soundRests = false; volatile int volts = 0; volatile float hush = 0; // of the battery; how quiet the room is
volatile int64_t clockIs = 0;                   // milliseconds of the day's clock (UTC) when millis() was 0. 0: not known yet
int64_t nowUtc() { return clockIs + millis(); }
QueueHandle_t lines, wishes, packets;   // what came in, for loop(); what is wanted from the card; packets on their way to the phone
StreamBufferHandle_t playing, taping; // sound for the loudspeaker; sound for the card
volatile bool cardWanted = false, onlyMoment = false, cardWipe = false; // onlyMoment: the day is not recorded, so it ends with the moment
SemaphoreHandle_t cable;        // one writer at a time
String parts;                   // which chips answered
float lies[3] = {0, 0, -1}; bool touchFine = false, motionFine = false; float held[3] = {}; bool pretend = false;

volatile bool pulled = false; // no power comes in: nobody can be on the cable, however short ago a word came there
bool byCable() { return !pulled && cableAt && millis() - cableAt < 25000; }
volatile uint32_t spokenAir = 0; // pieces of a voice that came by Bluetooth
volatile uint32_t went = 0; // parcels the radio took
volatile int lineStep = 0; // how often they meet, in 1.25 ms
volatile bool pocket = false; // the app on the phone is closed. It sleeps, holds the line, and wakes for a wish
bool byAir() { return phone != 0xFFFF && pocket ? true : phone != 0xFFFF && airAt && millis() - airAt < 40000; }

bool toPhone() { return phone != 0xFFFF && !byCable(); } // even when it was silent for a while: iOS lets the app sleep, and this wakes it

void write(const uint8_t *what, size_t size) { // the whole of it or nothing: a computer that does not read must not stop us
  xSemaphoreTake(cable, portMAX_DELAY);
  if (Serial.availableForWrite() >= int(size)) Serial.write(what, size);
  xSemaphoreGive(cable);
}
// Words and sound for the phone wait in one row, so that none overtakes the other. A line that slept needs a second or two until it is quick
struct Parcel { uint8_t size; bool words; uint8_t what[244]; };
void goes(bool words, const uint8_t *what, size_t size) {
  Parcel one; one.size = min(size, sizeof one.what); one.words = words; memcpy(one.what, what, one.size);
  if (xQueueSend(packets, &one, 0) != pdTRUE) lost = lost + 1;
}
void tell(const std::string &words) { // to Cauta, on the line it answers on
  const std::string line = "> " + words + "\n";
  if (toPhone()) goes(true, (const uint8_t *)line.data(), line.size());
  else write((const uint8_t *)line.data(), line.size());
}

// ---- Sound, on a core of its own ----
void sounding(void *) {
  static int16_t both[FRAME * 2], frame[FRAME], play[FRAME];
  Gate &gate = *new (ps_malloc(sizeof(Gate))) Gate; // the quick memory is for the radio and the picture
  Packer packer, day; Voice &voice_ = *new (ps_malloc(sizeof(Voice))) Voice;
  uint32_t marked = 0;
  auto keep = [](const uint8_t *packet) { if (xStreamBufferSpacesAvailable(taping) < size_t(PACKET) || xStreamBufferSend(taping, packet, PACKET, 0) < size_t(PACKET)) lost = lost + 1; };
  uint8_t moment = 0;
  auto stamp = [&](int ago, uint8_t what = 0) {
    uint8_t one[PACKET]; const int64_t at = nowUtc() - ago;
    mark(one, at / 1000, at % 1000, face.board.battery, volts, face.board.charging, what); keep(one); marked = millis();
  };
  bool loud = false;
  int quiet = 0;
  float turn = 0;
  for (;;) {
    if (soundRests && !open_ && !writes && !echo && !beep && !chime && !xStreamBufferBytesAvailable(playing)) { sounds.rest(true); level = 0; delay(Nap::naps() ? 120 : 40); continue; }
    sounds.rest(false);
    size_t got = 0;
    if (i2s_channel_read(sounds.in, both, sizeof both, &got, 200) != ESP_OK) { delay(20); continue; }
    float sum = 0;
    for (int i = 0; i < FRAME; i++) { frame[i] = (both[2 * i] + both[2 * i + 1]) / 2; sum += float(frame[i]) * frame[i]; }
    if (open_ || echo == 1) level = sqrtf(sum / FRAME) / 32768;
    static int heard = 0, most = 0;
    if (echo == 1 && echoed) {
      if (!heard) most = 1;
      for (int i = 0; i < FRAME && heard < ECHO; i++) { echoed[heard++] = frame[i]; most = std::max(most, abs(frame[i])); }
      if (heard >= ECHO) { heard = 0; echo = 2; }
    }
    if (open_) {
      static uint64_t hums = 0; const float now_ = sqrtf(sum / FRAME); if (!writes) voice_.takes(frame); // a voice hums; a table and a sleeve do not
      hums = hums << 1 | (now_ > 60 && voice_.hums() > .74f); if (__builtin_popcountll(hums & ((uint64_t(1) << 50) - 1)) >= 5) talked_ = millis();
      if (toPhone()) { uint8_t packet[PACKET]; packer.pack(frame, packet); goes(false, packet, PACKET); }
      else { static uint8_t piece[PIECE]; framed(frame, piece); write(piece, sizeof piece); }
    }
    if (writes) {
      uint8_t packet[PACKET]; day.pack(frame, packet);
      if (!marked) stamp(0);
      if (moment != inMoment) { moment = inMoment; stamp(0, moment ? MOMENT_BEGINS : MOMENT_ENDS); if (!moment) turnFile = true; }
      voice_.takes(frame); if (cardWanted) gate.add(packet, sqrtf(sum / FRAME), [&] { return voice_.hums(); }, moment, [&](int before) { stamp((before + 1) * 20); }, keep);
      if (!gate.flows && millis() - marked > 60000) stamp(0);
    } else { marked = 0; moment = 0; }
    if (writes && gate.flows) spoken = millis(); hush = std::min(gate.quiet(), 9999.f);

    if (beep) { for (int i = 0; i < FRAME; i++) { play[i] = 5000 * sinf(turn); turn += 2 * float(M_PI) * 660 / RATE; } beep = beep - 1; got = sizeof play; }
    else if (chime) { // four notes that ring out
      static const float NOTES[] = {523.25f, 659.25f, 783.99f, 1046.5f};
      for (int i = 0; i < FRAME; i++) {
        const int at = CHIME - chime; float sum_ = 0;
        for (int n = 0; n < 4; n++) if (const int since = at - n * RATE / 6; since >= 0) sum_ += sinf(2 * float(M_PI) * fmodf(NOTES[n] * since / RATE, 1)) * expf(-since / (RATE * .22f)) * std::min(since / 80.f, 1.f);
        play[i] = int16_t(std::clamp(sum_ * 9000, -30000.f, 30000.f)); if (chime) chime = chime - 1;
      }
      got = sizeof play;
    }
    else if (echo == 2 && echoed) {
      static int told_ = 0; const float louder = std::min(16.f, 24000.f / most);
      for (int i = 0; i < FRAME; i++) play[i] = told_ < ECHO ? int16_t(echoed[told_++] * louder) : 0;
      if (told_ >= ECHO) { told_ = 0; echo = 0; memset(echoed, 0, ECHO * 2); }
      got = sizeof play;
    }
    else got = xStreamBufferReceive(playing, play, sizeof play, 0);
    if (got) {
      sounds.silence(false); // before the amplifier: no click
      if (!loud) { digitalWrite(AMPLIFIER, HIGH); loud = true; }
      quiet = 0;
      memset((uint8_t *)play + got, 0, sizeof play - got);
      static Mouth mouth; mouth.shape(play, FRAME, Mouth::gain(sounds.loud)); sum = 0;
      for (int i = 0; i < FRAME; i++) { both[2 * i] = both[2 * i + 1] = play[i]; sum += float(play[i]) * play[i]; }
      if (!open_) level = sqrtf(sum / FRAME) / 32768;
    } else {
      memset(both, 0, sizeof both);
      if (!open_) level = 0;
      if (loud && ++quiet > 25) { digitalWrite(AMPLIFIER, LOW); loud = false; } // it hums, and it eats battery
      if (Nap::naps() && !loud) { // it only records, in the dark: silence goes out by itself, and three pieces at once wake it less often than one (there is room for six)
        sounds.silence(true); static int pieces = 0; if (++pieces % 3 == 0) delay(38); continue; }
    }
    size_t gone;
    i2s_channel_write(sounds.out, both, sizeof both, &gone, 100);
  }
}

// ---- The card: the day, an hour in each file ----
volatile int cardFree = -1, unsent = 0;
constexpr const char *DAYS = "/Cauta/Days";
constexpr uint32_t HOUR = 3600000;

void answer(const std::string &words) { // a long one: it waits until there is room, and lets talking go first
  const std::string line = "> " + words + "\n";
  for (int tries = 0; tries < 400; tries++) {
    if (open_) { delay(20); continue; }
    if (toPhone()) { if (state.notify(phone, (const uint8_t *)line.data(), line.size())) return; delay(8); continue; }
    if (!byCable()) return;
    if (Serial.availableForWrite() >= int(line.size())) { write((const uint8_t *)line.data(), line.size()); return; }
    delay(2);
  }
}
std::string base64(const uint8_t *in, size_t size) {
  static const char *ALL = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string out; out.reserve(size * 4 / 3 + 4);
  for (size_t i = 0; i < size; i += 3) {
    const uint32_t v = in[i] << 16 | (i + 1 < size ? in[i + 1] << 8 : 0) | (i + 2 < size ? in[i + 2] : 0);
    out += ALL[v >> 18]; out += ALL[v >> 12 & 63]; out += i + 1 < size ? ALL[v >> 6 & 63] : '='; out += i + 2 < size ? ALL[v & 63] : '=';
  }
  return out;
}
bool ends(const String &name, const char *how) { return name.endsWith(how); }

// The host asks: "files"; "part NAME FROM BYTES"; "drop NAME"; "kept NAME" once all of a file is safe there. It then stays on the card
// under another ending, and goes only when the card is nearly full.
void serve(const std::string &wish, const char *busyWith) {
  char name[40]; unsigned from = 0, many = 0;
  if (wish == "files") {
    int left = 0;
    if (File folder = SD_MMC.open(DAYS)) while (File one = folder.openNextFile()) {
      const String is = one.name();
      if (ends(is, ".cau") && !(busyWith && is == busyWith)) { answer("file " + std::string(is.c_str()) + " " + std::to_string(one.size())); left++; }
    }
    unsent = left;
    return answer("files " + std::to_string(left));
  }
  if (sscanf(wish.c_str(), "kept %39s", name) == 1) {
    const String old = String(DAYS) + "/" + name;
    if (!ends(old, ".cau") || strchr(name, '/')) return;
    if (SD_MMC.rename(old, old.substring(0, old.length() - 4) + ".sent") && unsent) unsent = unsent - 1;
    return;
  }
  if (sscanf(wish.c_str(), "drop %39s", name) == 1) { // its owner removed that day
    const String is = String(DAYS) + "/" + name;
    if (!ends(is, ".cau") || strchr(name, '/') || (busyWith && !strcmp(name, busyWith))) return;
    SD_MMC.remove(is); SD_MMC.remove(is.substring(0, is.length() - 4) + ".sent");
    return answer("dropped " + std::string(name));
  }
  if (sscanf(wish.c_str(), "part %39s %u %u", name, &from, &many) != 3 || strchr(name, '/')) return;
  File file = SD_MMC.open(String(DAYS) + "/" + name);
  if (!file || !file.seek(from)) return answer("part " + std::string(name) + " gone");
  constexpr size_t SOME = 3072;
  static uint8_t *some = (uint8_t *)ps_malloc(SOME);
  if (!some) return;
  const size_t most = toPhone() ? 120 : SOME; // a line for the phone has to fit into one packet
  while (many) {
    const size_t got = file.read(some, std::min<size_t>(many, most));
    if (!got) break;
    answer("part " + std::string(name) + " " + std::to_string(from) + " " + base64(some, got));
    from += got; many -= got;
    if (writes && xStreamBufferBytesAvailable(taping) > RATE) break; // the recording goes first. Cauta asks again
  }
}
void makeRoom() { // under 500 MB: the oldest file that Cauta has already goes
  while (cardFree >= 0 && cardFree < 500) {
    String oldest;
    if (File folder = SD_MMC.open(DAYS)) while (File one = folder.openNextFile()) { const String is = one.name(); if (ends(is, ".sent") && (!oldest.length() || is < oldest)) oldest = is; }
    if (!oldest.length() || !SD_MMC.remove(String(DAYS) + "/" + oldest)) return;
    cardFree = int((SD_MMC.totalBytes() - SD_MMC.usedBytes()) >> 20);
  }
}
void cardKeeping(void *) {
  constexpr size_t BLOCK = PACKET * 48; // one second
  uint8_t *block = (uint8_t *)ps_malloc(BLOCK);
  if (!block) vTaskDelete(nullptr);
  bool mounted = false;
  uint32_t looked = 0;
  auto wish = [](const char *busyWith) { std::string *one; if (xQueueReceive(wishes, &one, 0) != pdTRUE) return false; serve(*one, busyWith); delete one; return true; };
  for (;;) {
    if (!mounted && (!looked || cardWipe || millis() - looked > 6000)) {
      const bool wipe = cardWipe; cardWipe = false;
      if (wipe) Serial.println("card: making it FAT32");
      mounted = SD_MMC.begin("/card", true, wipe); // false: a card it cannot read is left alone, never wiped. True only after "!wipe the card"
      looked = millis() | 1;
      if (wipe) Serial.println(mounted ? "card: ready" : "card: could not be made FAT32");
      if (mounted) { SD_MMC.mkdir("/Cauta"); SD_MMC.mkdir(DAYS); }
      cardFree = mounted ? int(min<uint64_t>((SD_MMC.totalBytes() - SD_MMC.usedBytes()) >> 20, 2000000)) : -1;
    }
    if (!mounted || !cardWanted || !clockIs) {
      if (mounted && wish(nullptr)) continue;
      delay(100);
      if (mounted && millis() - looked > 5000) { looked = millis(); if (File root = SD_MMC.open("/Cauta")) root.close(); else { SD_MMC.end(); mounted = false; cardFree = -1; } }
      continue;
    }
    makeRoom();
    char name[40]; const time_t at = nowUtc() / 1000 + face.away(); struct tm t; gmtime_r(&at, &t);
    snprintf(name, sizeof name, "%04d-%02d-%02d_%02d.%02d.%02d.cau", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
    File file = SD_MMC.open(String(DAYS) + "/" + name, FILE_WRITE);
    bool fine = bool(file), owes = false;
    const uint32_t began = millis(); uint32_t saved = began;
    turnFile = false;
    if (!writes) xStreamBufferReset(taping); // otherwise it goes on from the hour before, and nothing is lost between them
    writes = fine;
    while (fine && (cardWanted || xStreamBufferBytesAvailable(taping))) {
      if (!cardWanted) writes = false;
      if (turnFile && onlyMoment) { turnFile = false; cardWanted = false; writes = false; }
      if (cardWanted && (turnFile || millis() - began > (inMoment ? 2 * HOUR : HOUR)) && xStreamBufferBytesAvailable(taping) < PACKET) break;
      const size_t got = xStreamBufferReceive(taping, block, BLOCK, uxQueueMessagesWaiting(wishes) ? 0 : pdMS_TO_TICKS(Nap::naps() ? 1000 : 200)); // a second at once, see setup()
      if (got) { fine = file.write(block, got) == got; owes = true; }
      if (owes && millis() - saved > 10000) { saved = millis(); file.flush(); owes = false; }
      wish(name);
    }
    if (!cardWanted || !fine) writes = false;
    if (file) { file.close(); unsent = unsent + 1; }
    if (!fine) { cardWanted = false; SD_MMC.end(); mounted = false; cardFree = -1; } else cardFree = int((SD_MMC.totalBytes() - SD_MMC.usedBytes()) >> 20);
  }
}

// ---- Bluetooth ----
void arrived(const std::string &line, bool air) { // from both lines: loop() reads it
  if (air) airAt = millis() | 1; else cableAt = millis() | 1;
  if (air && line.rfind("pocket ", 0) == 0) { pocket = line[7] == '1'; tellNow = true; return; } // it listens from now on: what it was told before may be lost, and without that it would send no voice
  auto *one = new std::string(line);
  const bool card = line == "files" || line.rfind("part ", 0) == 0 || line.rfind("kept ", 0) == 0 || line.rfind("drop ", 0) == 0;
  if (xQueueSend(card ? wishes : lines, &one, 0) != pdTRUE) delete one;
  Nap::stir();
}
volatile bool asMic = false; // !mic: a voice made by a computer comes on the cable and is taken for the microphone's, which stays closed
void heard(const int16_t *frame) { xStreamBufferSend(playing, frame, FRAME * 2, 0); }

void sending(void *) {
  static Parcel one;
  for (;;) {
    if (xQueueReceive(packets, &one, portMAX_DELAY) != pdTRUE) continue;
    const uint32_t from = millis(); bool gone = false;
    while (phone != 0xFFFF && !(gone = bool((one.words ? state : hears).notify(phone, one.what, one.size))) && millis() - from < 4000) delay(4); // the radio is full for a moment, or still slow
    if (!gone) lost = lost + 1; else went = went + 1;
  }
}
struct { uint32_t at; char what; int why; } lineLog[12]; volatile int lineLogs = 0; // what was asked of the line, and what came of it, for !glass
void lineSays(char what, int why) { lineLog[lineLogs % 12] = {uint32_t(millis()), what, why}; lineLogs = lineLogs + 1; }
int lineEvent(ble_gap_event *is, void *) {
  if (is->type == BLE_GAP_EVENT_CONNECT) lineSays('C', is->connect.status); else if (is->type == BLE_GAP_EVENT_DISCONNECT) lineSays('D', is->disconnect.reason); else if (is->type == BLE_GAP_EVENT_ENC_CHANGE) lineSays('E', is->enc_change.status); else if (is->type == BLE_GAP_EVENT_REPEAT_PAIRING) lineSays('R', 0);
  if (is->type == BLE_GAP_EVENT_CONN_UPDATE && is->conn_update.conn_handle == mac) lineSays('m', is->conn_update.status);
  if (is->type == BLE_GAP_EVENT_CONN_UPDATE && is->conn_update.conn_handle == phone) { ble_gap_conn_desc about = {}; const int status = is->conn_update.status; if (!ble_gap_conn_find(phone, &about)) lineStep = about.conn_itvl, lineSays(status ? 'X' : 'U', status ? status : about.conn_itvl * 100 + about.conn_latency); }
  return 0;
}
// The phone alone decides how often it meets the pendant (an iPhone: every 30 ms). A slower line saves a little battery, but each
// wish for another speed takes an iPhone up to 10 seconds, two of them collide, and meanwhile the line stands still: questions,
// first words and whole answers were lost. So nothing is asked
// Only the computer that its owner added on the pendant itself is told that this is a mouse and a keyboard. A phone that took it
// for a keyboard would hide its own one
bool isMac(const BLEConnInfo &who) {
  const String one = who.getIdAddress().toString();
  if (phoneIs.length() && one == phoneIs) return false;
  if (macIs.length() && one == macIs) return true;
  return macFrom && std::find(knew_.begin(), knew_.end(), one) == knew_.end();
}
// The Bluetooth library keeps only 8 subscriptions (which news a device wants) for all devices together. A phone and a computer want
// more, and to make room it would throw out the other device, with its key: whoever was paired last had pushed out the first.
// So the pendant makes room itself, and never by forgetting a device
String nameOf(const ble_addr_t &one) { return BTAddress(one.val, static_cast<BTAddress::Type>(one.type)).toString(); }
int worth(const ble_store_value_cccd &one) { // 0: of a stranger. 1: the mouse's news for a phone, which gets none. 2: the phone's, whose app asks anew each time. 3: the computer's
  const String who = nameOf(one.peer_addr); if (macIs.length() && who == macIs) return 3;
  if (isMouse) for (int i = 1; i <= 3; i++) if (reports[i].getHandle() == one.chr_val_handle) return 1;
  return phoneIs.length() && who == phoneIs ? 2 : 0;
}
int makesRoom(ble_store_status_event *is, void *) {
  if (is->event_code != BLE_STORE_EVENT_OVERFLOW) return 0;
  const int kind = is->overflow.obj_type;
  if (kind == BLE_STORE_OBJ_TYPE_CCCD) {
    const auto &wanted = is->overflow.value->cccd; ble_store_value_cccd least = {}; int low = 9;
    for (uint8_t i = 0; i < 40; i++) { ble_store_key_cccd key = {}; key.idx = i; ble_store_value_cccd one = {}; if (ble_store_read_cccd(&key, &one)) break; if (const int is_ = worth(one); is_ < low) low = is_, least = one; }
    if (low < 3 && low <= worth(wanted)) { ble_store_key_cccd key; ble_store_key_from_value_cccd(&key, &least); if (!ble_store_delete_cccd(&key)) { lineSays('O', kind * 10 + low); return 0; } }
  } else if (kind == BLE_STORE_OBJ_TYPE_OUR_SEC || kind == BLE_STORE_OBJ_TYPE_PEER_SEC || kind == BLE_STORE_OBJ_TYPE_PEER_ADDR) { // a third device: neither the phone nor the computer goes for it
    for (auto &one : BLE.getSecurity().getBondedDevices()) if (const String who = one.toString(); who != phoneIs && who != macIs) { lineSays('O', kind * 10); BLE.getSecurity().deleteBond(one); return 0; }
  }
  lineSays('O', kind * 10 + 9); return BLE_HS_ENOMEM; // this one is not kept, but nobody is thrown out
}
void openMouse() {
  BLEService about = server.createService(BLEUUID::from16(0x180A));
  const uint8_t made[7] = {0x02, 0x3A, 0x30, 0x01, 0x80, 0x00, 0x01}; // the maker of the chip
  about.createCharacteristic(BLEUUID::from16(0x2A50), BLEProperty::Read, BLEPermission::ReadOpen).setValue(made, sizeof made);
  BLEService hid = server.createService(BLEUUID::from16(0x1812), 40);
  const uint8_t info[4] = {0x11, 0x01, 33, 0x02}, whole = 1; // the letters lie as on an American keyboard
  hid.createCharacteristic(BLEUUID::from16(0x2A4A), BLEProperty::Read, BLEPermission::ReadOpen).setValue(info, sizeof info);
  map_ = hid.createCharacteristic(BLEUUID::from16(0x2A4B), BLEProperty::Read, BLEPermission::ReadAuthenticated);
  map_.onRead([](BLECharacteristic &me, const BLEConnInfo &who) { const bool fine = isMac(who); me.setValue(REPORTS, fine ? sizeof REPORTS : 0); });
  hid.createCharacteristic(BLEUUID::from16(0x2A4C), BLEProperty::WriteNR, BLEPermission::WriteAuthenticated);
  hid.createCharacteristic(BLEUUID::from16(0x2A4E), BLEProperty::Read | BLEProperty::WriteNR, BLEPermission::ReadWriteOpen).setValue(&whole, 1);
  for (uint8_t i = 1; i <= 3; i++) {
    reports[i] = hid.createCharacteristic(BLEUUID::from16(0x2A4D), BLEProperty::Read | BLEProperty::Notify, BLEPermission::ReadAuthenticated);
    const uint8_t which[2] = {i, 1}; reports[i].createDescriptor(BLEUUID::from16(0x2908), BLEPermission::ReadOpen).setValue(which, 2);
  }
  remote.send = [](int which, const uint8_t *what, size_t size) { return mac != 0xFFFF && reports[which].notify(mac, what, size); };
  isMouse = true;
}
// The computer chooses 7.5 ms by itself, and each meeting wakes the radio. So it is told: quick while the pointer moves, calm else, seldom while the
// pendant sleeps. The phone is never told anything, see above
void rhythm(bool moves, bool sleeps, uint32_t now) {
  static const BLEConnParams each[] = {{96, 120, 4, 600}, {24, 40, 0, 600}, {12, 12, 0, 300}}; static uint32_t asked = 0, looked = 0; static int was = -1; static uint16_t who = 0xFFFF;
  if (mac == 0xFFFF) { who = mac; was = -1; return; }
  if (who != mac) { who = mac; was = -1; asked = now; return; } // it has just come: first it finds its way about
  const int wish = moves ? 2 : sleeps ? 0 : 1; if (wish != 2 && now - asked < 5000) return;
  if (wish == was) { // sometimes it says yes and does nothing: then it is asked again, for the pointer soon
    if (now - looked < 2000) return; looked = now; ble_gap_conn_desc is = {};
    if (ble_gap_conn_find(mac, &is) || (is.conn_itvl >= each[wish].minInterval && is.conn_itvl <= each[wish].maxInterval) || now - asked < (moves ? 4000 : 30000)) return;
  }
  was = wish; asked = looked = now; lineSays('w', wish);
  ble_l2cap_sig_update_params how = {each[wish].minInterval, each[wish].maxInterval, each[wish].latency, each[wish].timeout}; // the way for accessories. The other one a Mac always refuses (0x23)
  if (const int no = ble_l2cap_sig_update(mac, &how, [](uint16_t, int status, void *) { lineSays('l', status); }, nullptr)) lineSays('l', no);
}
void signs();
void openAir() {
  BLE.setPower(9);
  BLE.setMTU(247);
  BLESecurity safe = BLE.getSecurity();
  safe.setIOCapability(BLEIOCapability::DisplayOnly);
  safe.setAuthenticationMode(true, true, true);
  safe.setRandomPassKey();
  safe.regenPassKeyOnConnect(true);
  safe.onPassKeyDisplay([](const BLEConnInfo &, uint32_t digits) { code = digits; });
  safe.onAuthenticationComplete([](const BLEConnInfo &who, bool fine) {
    code = 0; if (!fine) return;
    if (isMouse && isMac(who)) { mac = who.getHandle(); if (macFrom) { macWas = macIs; macIs = who.getIdAddress().toString(); macFrom = 0; macNew = true; } }
    else if (phone == 0xFFFF) phone = who.getHandle();
  });
  server = BLE.createServer();
  server.onConnect([](BLEServer s, const BLEConnInfo &who) { s.setDataLen(who.getHandle(), 251, 2120); if (isMouse && s.getConnectedCount() < 2) again = true; }); // room for the phone and the Mac
  server.onDisconnect([](BLEServer, const BLEConnInfo &who, uint8_t) { code = 0; if (who.getHandle() == phoneAsked) phoneAsked = 0xFFFF; if (who.getHandle() == phone) { phone = 0xFFFF; airAt = 0; pocket = false; } if (who.getHandle() == mac) mac = 0xFFFF; BLE.startAdvertising(); });
  BLEService service = server.createService(SERVICE);
  hears = service.createCharacteristic(SOUND, BLEProperty::Read | BLEProperty::Notify, BLEPermission::ReadAuthenticated);
  state = service.createCharacteristic(STATE, BLEProperty::Read | BLEProperty::Notify, BLEPermission::ReadAuthenticated);
  orders = service.createCharacteristic(ORDERS, BLEProperty::Write | BLEProperty::WriteNR, BLEPermission::WriteAuthenticated);
  voice = service.createCharacteristic(VOICE, BLEProperty::WriteNR, BLEPermission::WriteAuthenticated);
  state.onRead([](BLECharacteristic &me, const BLEConnInfo &who) { phone = who.getHandle(); me.setValue(String("v=1 pendant")); });
  orders.onWrite([](BLECharacteristic &me, const BLEConnInfo &who) {
    static Cutter cut;
    if (!cut.words) cut.words = [](const std::string &line) { arrived(line, true); };
    phone = who.getHandle();
    if (phoneAsked != phone) { phoneAsked = phone; phoneSaid = who.getIdAddress().toString(); phoneNew = true; } // only Cauta's app writes here
    size_t size = 0;
    const uint8_t *in = me.getValue(&size);
    cut.add(in, size);
  });
  voice.onWrite([](BLECharacteristic &me, const BLEConnInfo &) {
    size_t size = 0;
    const uint8_t *in = me.getValue(&size);
    int16_t frame[FRAME];
    if (size == PACKET && Unpacker::unpack(in, frame)) { heard(frame); spokenAir = spokenAir + 1; }
  });
  if (macFrom || macIs.length()) openMouse(); // after the others, so that their places stay the ones the phone knows
  ble_hs_cfg.store_status_cb = makesRoom;
  server.start();
  songs.begin(); calls.stir = [] { Nap::stir(); }; calls.begin(); { static ble_gap_event_listener ear = {}; ble_gap_event_listener_register(&ear, lineEvent, nullptr); }
  // It says that it would like the phone's music. iOS then offers it in its own Bluetooth settings, and comes back to it by itself, also without Cauta's app
  signs(); BLE.getAdvertising().start();
}
void signs() { // what it calls out
  BLEAdvertising sign = BLE.getAdvertising(); BLEAdvertisementData says, more;
  static const uint8_t wantsMusic[18] = {17, 0x15, 0xDC, 0xF8, 0x55, 0xAD, 0x02, 0xC5, 0xF4, 0x8E, 0x3A, 0x43, 0x36, 0x0F, 0x2B, 0x50, 0xD3, 0x89};
  says.setFlags(BLEAdvFlag::GeneralDisc | BLEAdvFlag::BrEdrNotSupported); says.addServiceUUID(SERVICE); if (isMouse) { says.addServiceUUID(BLEUUID::from16(0x1812)); says.setAppearance(0x03C2); }
  if (macFrom) more.setName("Cauta Pendant"); // a computer is looked for: its whole name, there is no room for both
  else { more.addRaw(wantsMusic, sizeof wantsMusic); more.setName("Cauta", false); }
  sign.setAdvertisementData(says); sign.setScanResponseData(more);
  sign.setInterval(200, 400);
}

void reading(void *) { // the cable, all the time, so that no piece of the voice is lost
  Cutter cut;
  cut.words = [](const std::string &line) { arrived(line, false); };
  cut.sound = [](const int16_t *frame) { if (!asMic) return heard(frame); static Packer packer; uint8_t packet[PACKET]; packer.pack(frame, packet); goes(false, packet, PACKET); };
  static uint8_t in[1024];
  for (;;) {
    const int got = Serial.available() ? Serial.read(in, min<int>(Serial.available(), sizeof in)) : 0;
    if (got > 0) cut.add(in, got); else delay(face.board.power ? 4 : Nap::naps() ? 500 : 60);
  }
}

// ---- The fast lane: fingers, hand and mouse. The picture takes up to a tenth of a second, and nothing here waits for it ----
volatile bool slowly = false; // it sleeps on the battery
int edges = 0; uint32_t laneMost = 0; // for !lane: how often the touch chip called, and the longest wait in ms
void cableAgain() { // the computer lost the cable's other end while it slept: it is taken away and joined again
  USB_SERIAL_JTAG.conf0.dp_pullup = 0; USB_SERIAL_JTAG.conf0.pad_pull_override = 1; delay(60); USB_SERIAL_JTAG.conf0.dp_pullup = 1; USB_SERIAL_JTAG.conf0.pad_pull_override = 0;
}
void feeling(void *) {
  float x = 0, y = 0, x2 = 0, y2 = 0; uint32_t touched = 0, moved = 0, sent = 0, before = 0; bool turns = false, was = false; uint32_t at = 0;
  for (;;) {
    const bool rests = !padOn && !fingers.down;
    const bool edge = ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(Nap::naps() && rests ? 200 : rests ? 20 : 4)); const uint32_t now = millis();
    if (!rests && before) laneMost = std::max(laneMost, now - before);
    before = rests ? 0 : now; edges += edge;
    if (was != padOn) { was = padOn; xSemaphoreTake(remotes, portMAX_DELAY); pad.leave(); xSemaphoreGive(remotes); }
    if (touchFine && (edge || now - touched >= (fingers.down ? 14u : slowly ? 200u : 40u))) { // it calls when it has news. Asking in between disturbs it; only now and then, should a call be lost
      touched = now;
      const int said = glass.read(x, y, x2, y2); const Fingers::Is is = fingers.feel(said, now, glass.stale);
      if (felts && (fingers.down || is == Fingers::LIFTED)) { Felt &one = felts[feltAt++ % FELTS]; one = {now, int8_t(said), uint8_t(is | edge << 4), int16_t(x), int16_t(y), {}}; memcpy(one.raw, glass.last, 7); }
      if (is != Fingers::NOTHING) {
        Felt_ one = {now, int8_t(is == Fingers::TOUCHES ? said : 0), x, y, x2, y2};
        face.spot(one.x, one.y); face.spot(one.x2, one.y2);
        if (padOn) { xSemaphoreTake(remotes, portMAX_DELAY); const int held_ = pad.down; pad.touch(one.fingers, one.x, one.y, one.x2, one.y2, now); xSemaphoreGive(remotes); if (pad.down && !held_ && face.choice.buzz) shaker.go(Face::TICK); if (one.fingers) padMoves = true; }
        else { xQueueSend(touches, &one, 0); Nap::stir(); }
      }
    }
    const bool knob = !padOn && knobOn && motionFine, wants = (padOn && pad.air && motionFine) || knob; // knob: the whole pendant is turned, for the timer
    if (wants != turns) { turns = wants; motion.turns(turns); at = micros(); }
    if (turns && micros() - at >= 7500) {
      const float seconds = std::min((micros() - at) / 1e6f, .05f); at = micros(); float turn[3], sky[3], yaw, pitch;
      if (motion.read(sky, turn)) {
        if (knob) { const float by = turn[2] - air.zero[2]; if (fabsf(by) > 4) knobbed = knobbed + by * seconds; for (int i = 0; i < 3; i++) held[i] = i < 2 ? sky[i] : -sky[i]; continue; }
        for (int i = 0; i < 3; i++) lies[i] += (sky[i] - lies[i]) * .12f;
        if (!pretend) held[0] = lies[0], held[1] = lies[1], held[2] = -lies[2]; // so that the picture turns over here, too
        air.feel(turn, lies, face.over, yaw, pitch, face.top);
        if (hands) { Hand &one = hands[handAt++ % HANDS]; one.at = now; for (int i = 0; i < 3; i++) { one.sky[i] = sky[i] * 8192; one.turn[i] = turn[i] * 64; } }
        xSemaphoreTake(remotes, portMAX_DELAY); if (pad.wave(yaw, pitch, seconds, now)) padMoves = true; xSemaphoreGive(remotes);
      }
    }
    if (!turns && motionFine && !pretend && now - moved >= (rests && !face.board.power ? 200u : 40u)) { moved = now; motion.read(held[0], held[1], held[2]); }
    if (now - sent >= 8) { sent = now; xSemaphoreTake(remotes, portMAX_DELAY); pad.turn(now); if (mac != 0xFFFF) remote.turn(); else if (!remote.idle()) remote.drop(); xSemaphoreGive(remotes); }
  }
}

// ---- Everything together ----
void *roomy(size_t size) { return ps_malloc(size); }
StreamBufferHandle_t stream(size_t size) { return xStreamBufferCreateWithCaps(size, 1, MALLOC_CAP_SPIRAM); }

// Cauta's figures lie packed in their own part of the flash (partitions.csv); flash.sh writes them there. The chosen one is unpacked to the big
// memory, by a helper on the other core. Without them the old faces are on the glass
const uint8_t *drawn = nullptr; uint8_t *unpacked = nullptr; TaskHandle_t unpacker = nullptr; std::atomic<int> wanted{-1}; volatile uint32_t unpackedIn = 0;
void unpacking(void *) {
  auto *how = (tinfl_decompressor *)heap_caps_malloc(sizeof(tinfl_decompressor), MALLOC_CAP_SPIRAM);
  for (int done = -1;;) {
    if (done == wanted) { ulTaskNotifyTake(pdTRUE, portMAX_DELAY); if (done == wanted) continue; }
    const int who = done = wanted; const Album::One one = face.album.one(who); const uint8_t *in = face.album.data(who); size_t from = 0, to = 0; const uint32_t began = millis(); if (!how) continue; tinfl_init(how);
    while (wanted == who) {
      size_t takes = std::min<size_t>(one.packed - from, 8192), gives = one.whole - to; const bool more = from + takes < one.packed;
      const tinfl_status is = tinfl_decompress(how, in + from, &takes, unpacked, unpacked + to, &gives, TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_COMPUTE_ADLER32 | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF | (more ? TINFL_FLAG_HAS_MORE_INPUT : 0));
      from += takes; to += gives; if (is < TINFL_STATUS_DONE) break; // broken: it stays away
      if (wanted == who && (is == TINFL_STATUS_DONE ? to == one.whole : to < one.whole)) face.coming = uint32_t(who) << 24 | uint32_t(to);
      if (is == TINFL_STATUS_DONE) { unpackedIn = millis() - began; break; }
      vTaskDelay(1);
    } } }
void figures() {
  const esp_partition_t *is = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "figures"); const void *at = nullptr; esp_partition_mmap_handle_t handle;
  if (!is || esp_partition_mmap(is, 0, is->size, ESP_PARTITION_MMAP_DATA, &at, &handle) != ESP_OK || !face.useAlbum(at, is->size)) return;
  drawn = (const uint8_t *)at; unpacked = (uint8_t *)heap_caps_malloc(face.album.largest(), MALLOC_CAP_SPIRAM);
  if (!unpacked || xTaskCreatePinnedToCoreWithCaps(unpacking, "unpacking", 4096, nullptr, 2, &unpacker, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) != pdPASS) { face.useAlbum(nullptr, 0); return; }
  face.shelf = unpacked; face.bring = [](int who) { wanted = who; xTaskNotifyGive(unpacker); }; }

// The photo or the map that the face wants to show: unpacked by the decoder in the chip's own ROM, on the other core
TaskHandle_t looker = nullptr; volatile uint32_t lookedIn = 0;
struct Reads { const uint8_t *in; size_t left; const Face::Put *put; };
bool jpeg(const uint8_t *in, size_t size, const Face::Put &put) {
  static uint8_t *pool = (uint8_t *)heap_caps_malloc(4096, MALLOC_CAP_SPIRAM); static JDEC *is = (JDEC *)heap_caps_malloc(sizeof(JDEC), MALLOC_CAP_SPIRAM); if (!pool || !is) return false; Reads reads = {in, size, &put};
  const auto more = [](JDEC *of, BYTE *to, UINT many) -> UINT { auto *r = (Reads *)of->device; many = std::min<size_t>(many, r->left); if (to) memcpy(to, r->in, many); r->in += many; r->left -= many; return many; };
  if (jd_prepare(is, more, pool, 4096, &reads) != JDR_OK || is->width > 480 || is->height > 480) return false;
  return jd_decomp(is, [](JDEC *of, void *rgb, JRECT *at) -> UINT { return (*((Reads *)of->device)->put)(at->left, at->top, at->right - at->left + 1, at->bottom - at->top + 1, (const uint8_t *)rgb); }, 0) == JDR_OK; }
void looking(void *) { for (;;) { ulTaskNotifyTake(pdTRUE, portMAX_DELAY); const uint32_t began = millis(); face.unpack(); lookedIn = millis() - began; } }

void setup() {
  heap_caps_malloc_extmem_enable(200); // what is not tiny and does not ask for quick memory goes to the big one: the radio and the picture need the quick one
  Serial.setRxBufferSize(16384); Serial.setTxBufferSize(8192);
  Serial.begin(115200);
  Serial.setTxTimeoutMs(0);
  cable = xSemaphoreCreateMutex(); remotes = xSemaphoreCreateMutex(); touches = xQueueCreate(64, sizeof(Felt_));
  lines = xQueueCreate(64, sizeof(std::string *)); packets = xQueueCreateWithCaps(300, sizeof(Parcel), MALLOC_CAP_SPIRAM); /* six seconds */ wishes = xQueueCreate(16, sizeof(std::string *));
  playing = stream(RATE * 2 * 6); taping = stream(RATE * 2 * 4); xStreamBufferSetTriggerLevel(taping, PACKET * 48); // 6 and 4 seconds, at the least: packed it lasts longer
  figures(); face.keepIn(roomy); face.gives = roomy; face.jpeg = jpeg;
  if (xTaskCreatePinnedToCoreWithCaps(looking, "looking", 6144, nullptr, 2, &looker, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) == pdPASS) face.unpacks = [] { xTaskNotifyGive(looker); };
  if (!face.ready() || !playing || !taping) for (;;) { Serial.println("v=1 pendant parts=no-memory"); delay(2000); } // PSRAM is off or missing
  ring.begin(roomy);

  kept.begin("cauta");
  set_arduino_panic_handler(falls, nullptr); startedBy = esp_reset_reason(); if (startedBy == ESP_RST_POWERON) fall.magic = 0; Wire.begin(BUS_DATA, BUS_CLOCK, 400000); powerOn = get(POWER, 0x20); powerOff = get(POWER, 0x21);
  if (kept.getBytes("run", &run, sizeof run) != sizeof run || run.magic != 0xBA77) run = {};
  if (run.magic && !run.why) { run.why = startedBy | 0x80; run.on = powerOn; run.off = powerOff; kept.putBytes("run", &run, sizeof run); } // that run ended with this start
  face.board.weak = run.magic && run.why == 0x81 && !run.power && run.seconds < 60 && run.millivolts > 3700; // it had all its voltage, and then nothing: a plug, a wire, or the battery's own protection
  if (kept.getBytes("life", &life, sizeof life) != sizeof life || life.magic != 0x11FF || life.count > Life::MOST) life = {};
  echoed = (int16_t *)heap_caps_calloc(ECHO, 2, MALLOC_CAP_SPIRAM);
  face.choice.light = kept.getInt("light", 200); face.choice.sun = kept.getBool("vivid", true); face.choice.loud = kept.getInt("loud", 70); face.choice.stay = kept.getInt("stay", 60);
  face.choice.air = kept.getBool("air", true); face.choice.pace = kept.getInt("pace", 1); face.choice.buzz = kept.getBool("buzz", true); face.choice.soul = constrain(kept.getInt("soul", 0), 0, SOULS - 1);
  phoneIs = kept.getString("phone", ""); macIs = kept.getString("mac", ""); if (kept.getBool("find", false)) { kept.remove("find"); macFrom = millis() | 1; face.show("mouse"); }
  if (kept.getBytes("zero", air.zero, sizeof air.zero) == sizeof air.zero) air.known = true;
  face.types = [](const std::string &words) { xSemaphoreTake(remotes, portMAX_DELAY); remote.type(words); xSemaphoreGive(remotes); };
  face.obeys = [](const std::string &words) { xSemaphoreTake(remotes, portMAX_DELAY); const bool was = mac != 0xFFFF && remote.obey(words); xSemaphoreGive(remotes); return was; };
  shaker.begin(); pinMode(SEAT, INPUT_PULLUP); face.shake = [](int how) { shaker.go(how); };
  face.callMac = [] { callsFrom = millis() | 1; again = true; };
  face.findMac = [] { kept.putBool("find", true); delay(100); ESP.restart(); }; // the radio learns to be a mouse only when it starts
  face.sings = [](int one) { return songs.press(one); }; face.picksUp = [](uint32_t id, bool yes) { return calls.act(id, yes); }; face.choice.tells = kept.getBool("tells", true);
  face.stand(kept.getInt("top", 1)); /* the USB port up, as in the newest case */ face.turnsItself = kept.getBool("turns", true); face.topped = [](int one) { kept.putInt("top", one); };
  face.louder = [] { sounds.volume(face.choice.loud * 82 / 100); }; // at most 9 dB more than the chip plays by itself: more would sound pressed
  face.sound = [](int what) { if (what == 1) chime = CHIME; else if (!echo && echoed && !open_) echo = 1; };
  face.say = tell;
  face.hush = [] { xStreamBufferReset(playing); };
  face.chosen = [] {
    kept.putBool("air", face.choice.air); kept.putInt("pace", face.choice.pace); kept.putBool("buzz", face.choice.buzz); kept.putBool("tells", face.choice.tells);
    static int soul = -1; if (soul != face.choice.soul) { soul = face.choice.soul; kept.putInt("soul", soul); tellNow = true; } // Cauta hears at once who it is now
    static int was = -1;
    kept.putInt("light", face.choice.light); kept.putBool("vivid", face.choice.sun); kept.putInt("loud", face.choice.loud); kept.putInt("stay", face.choice.stay);
    if (was != face.speaks()) { was = face.speaks(); tell(was ? "voice on" : "voice off"); }
  };
  face.record = [](bool on) {
    if (on && (cardFree < 0 || !clockIs)) return false;
    kept.putBool("day", on); // when the board starts again in the middle of the day, it goes on
    cardWanted = on; onlyMoment = false;
    if (!on) inMoment = face.moment = false;
    return on;
  };
  face.keep = [](bool on) {
    if (on && (cardFree < 0 || !clockIs)) return false;
    if (on && !cardWanted) { onlyMoment = true; cardWanted = true; }
    inMoment = on;
    return on;
  };

  pinMode(KEY, INPUT_PULLUP); pinMode(CARD_SELECT, OUTPUT); digitalWrite(CARD_SELECT, HIGH);
  Wire.begin(BUS_DATA, BUS_CLOCK, 400000); Wire.setTimeOut(50);
  auto note = [](const char *name, bool fine) { if (fine) parts += (parts.length() ? "," : "") + String(name); return fine; };
  note("power", power.begin());
  note("screen", screen.begin()); screen.ready = [](uint16_t *out, const Piece &g, bool over) { return ring.dark() && face.slidesBy(out, g, over); };
  face.share = [](const Face::Work &work) { screen.share(work); };
  note("touch", touchFine = glass.begin());
  felts = (Felt *)heap_caps_calloc(FELTS, sizeof(Felt), MALLOC_CAP_SPIRAM);
  hands = (Hand *)heap_caps_calloc(HANDS, sizeof(Hand), MALLOC_CAP_SPIRAM);
  note("motion", motionFine = motion.begin());
  if (motionFine) { // does it lie still? Then this is what it says when nothing turns
    motion.turns(true); delay(80); float sky[3], turn[3], a, b; for (int i = 0; i < 60; i++) { if (motion.read(sky, turn)) { if (!i) air.feel(turn, sky, false, a, b), std::copy(sky, sky + 3, lies); else air.feel(turn, sky, false, a, b); } delay(5); }
    motion.turns(false);
  }
  note("clock", get(CLOCK_CHIP, 0x00) >= 0);
  const bool sound = sounds.begin();
  note("microphones", sounds.ears); note("speaker", sounds.mouth); face.louder();
  if (const int64_t utc = clockRead()) face.setClock(utc, kept.getInt("away", 0), millis());
  if (face.time(millis())) clockIs = (face.time(millis()) - face.away()) * 1000 - millis();
  if (kept.getBool("day", false) && clockIs) { cardWanted = face.recording = true; face.recordedFrom = millis(); }
  SD_MMC.setPins(CARD_CLOCK, CARD_ORDER, CARD_DATA);
  if (sound || sounds.in) xTaskCreatePinnedToCore(sounding, "sounding", 6144, nullptr, 12, nullptr, 0);
  // These three never write to the flash, so they may keep their notes in the big memory: the radio with a phone and a Mac, and the card, need the quick one
  xTaskCreatePinnedToCoreWithCaps(reading, "reading", 6144, nullptr, 8, nullptr, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  xTaskCreatePinnedToCoreWithCaps(cardKeeping, "card", 6144, nullptr, 3, nullptr, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  xTaskCreatePinnedToCoreWithCaps(sending, "sending", 4096, nullptr, 9, nullptr, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  xTaskCreatePinnedToCore(feeling, "feeling", 6144, nullptr, 7, &feels_, 1); // on the core of loop(), but it goes first: a picture may wait, a finger may not
  Nap::begin(feels_, TOUCH_SAYS, KEY); Nap::speed(240, false);
  BLE.begin("Cauta Pendant");
  if (macFrom) for (auto &one : BLE.getSecurity().getBondedDevices()) knew_.push_back(one.toString()); // nobody is forgotten before another one is really there
  if (macIs.length() && !macFrom) { bool has = false; for (auto &one : BLE.getSecurity().getBondedDevices()) has |= one.toString() == macIs; if (!has) { macIs = ""; kept.remove("mac"); } } // without its key it would be called for ever
  openAir();
  face.wake(millis());
}

bool watched = false; // !watch: every picture tells what it cost
std::vector<std::pair<uint32_t, std::string>> laters; // orders that wait: 25 seconds after the last word on the cable it uses Bluetooth, and can be tried that way
void own(const std::string &order) { // from try_board.py: to try the board
  if (order.rfind("!later ", 0) == 0) { const size_t gap = order.find(' ', 7); if (gap != std::string::npos && laters.size() < 40) laters.push_back({millis() + atof(order.c_str() + 7) * 1000, order.substr(gap + 1)}); return; }
  if (order == "!tone") beep = 50;
  else if (order.rfind("!shake ", 0) == 0) shaker.go(atoi(order.c_str() + 7));
  else if (order == "!seat") { char words[60]; snprintf(words, sizeof words, "seat joined=%d place=%d\n", digitalRead(SEAT) == LOW, face.place); write((const uint8_t *)words, strlen(words)); }
  else if (order == "!unplug") unplugged = true;
  else if (order == "!plug") unplugged = false;
  else if (order == "!load") { // can the battery carry the board? For a second and a half the cable gives only 100 mA, and the battery has to help. begin() sets it back, also after a fall
    const int most = get(POWER, 0x16), least = get(POWER, 0x15), light = face.choice.light; std::string all = "load was=" + std::to_string(most) + "/" + std::to_string(least);
    auto look = [&](const char *when, int n) { all += std::string(" ") + when; int low = 9999; for (int i = 0; i < n; i++) { delay(20); low = min(low, power.millivolts()); if (i % 10 == 9) { all += "," + std::to_string(low) + "/" + std::to_string(get(POWER, 0x01) >> 5 & 3); low = 9999; } } };
    look("cable", 20); screen.light(255, true); screen.show([](uint16_t *out, const Piece &p) { memset(out, 255, p.rows * (p.x1 - p.x0) * 2); }, ALL_ROWS); look("white", 30); // /1: it charges, /2: the battery gives
    put(POWER, 0x16, most & 0xF8); put(POWER, 0x15, least | 0x0F); look("held", 60); shaker.go(Face::CALL); look("motor", 20); put(POWER, 0x15, least); put(POWER, 0x16, most); screen.light(light); face.fresh = true; look("cable", 20); all += "\n"; write((const uint8_t *)all.data(), all.size()); }
  else if (order.rfind("!alone ", 0) == 0) { aloneUntil = millis() + constrain(atoi(order.c_str() + 7), 1, 120) * 1000 | 1; aloneWas = get(POWER, 0x16) << 8 | get(POWER, 0x15); unplugged = true; put(POWER, 0x16, aloneWas >> 8 & 0xF8); put(POWER, 0x15, aloneWas | 0x0F); } // as if the cable was pulled out: the battery carries it for so many seconds
  else if (order == "!life") { char words[80]; for (int i = 0; i < life.count; i++) { const Quarter &one = life.all[i]; snprintf(words, sizeof words, "life %d %dmV %d%% lit=%ds talked=%ds recorded=%ds\n", i, one.millivolts, one.percent, one.lit * 5, one.talked * 5, one.recorded * 5); write((const uint8_t *)words, strlen(words)); } }
  else if (order == "!run") { const std::string words = runWords() + "\n"; write((const uint8_t *)words.data(), words.size()); }
  else if (order == "!chime") chime = CHIME;
  else if (order == "!echo") face.sound(2);
  else if (order == "!listen") { cableAt = millis() | 1; open_ = true; }
  else if (order == "!fall") { char words[360]; int n = fall.magic != 0xFA11FA11 ? snprintf(words, sizeof words, "fall none") : snprintf(words, sizeof words, "fall after=%lus core=%d in=%s why=%s at=%08lx way=", (unsigned long)fall.up, fall.core, fall.who, fall.why, (unsigned long)fall.at);
    if (fall.magic == 0xFA11FA11) for (int i = 0; i < fall.long_; i++) n += snprintf(words + n, sizeof words - n, "%08lx ", (unsigned long)fall.way[i]); snprintf(words + n, sizeof words - n, "\n"); write((const uint8_t *)words, strlen(words)); }
  else if (order == "!slumber") face.slumber.hurry(millis()); // as if nobody had moved or spoken for half an hour
  else if (order == "!quiet") open_ = false;
  else if (order == "!files") { auto *one = new std::string("files"); cableAt = millis() | 1; if (xQueueSend(wishes, &one, 0) != pdTRUE) delete one; }
  else if (order == "!wipe the card") cardWipe = cardFree < 0; // only one it cannot read. The owner has to say so first
  else if (order == "!room") { // what is kept, by worth (see worth()), and whether room is made without throwing out a device: ten subscriptions of a device that does not exist
    auto many = [] { std::string says; int n[4] = {}; for (uint8_t i = 0; i < 40; i++) { ble_store_key_cccd key = {}; key.idx = i; ble_store_value_cccd one = {}; if (ble_store_read_cccd(&key, &one)) break; n[worth(one)]++; } for (int one : n) says += std::to_string(one) + " "; return says + "bonds " + std::to_string(BLE.getSecurity().getBondedDevices().size()); };
    std::string says = "room before " + many(); ble_store_value_cccd one = {}; one.peer_addr.type = 1; memset(one.peer_addr.val, 0xC5, 6); int fine = 0; for (int i = 0; i < 10; i++) { one.chr_val_handle = 900 + i; one.flags = 1; fine += !ble_store_write_cccd(&one); }
    says += ", full " + many() + ", written " + std::to_string(fine); ble_store_util_delete_peer(&one.peer_addr); says += ", after " + many() + "\n"; write((const uint8_t *)says.data(), says.size()); }
  else if (order == "!mac") face.findMac();
  else if (order == "!mic 1" || order == "!mic 0") { asMic = order[5] == '1'; face.take(asMic ? "mood listening" : "mood thinking", millis()); tell(asMic ? "talk 1" : "talk 0"); }
  else if (order.rfind("!say ", 0) == 0) { face.take("mood thinking", millis()); tell(order.substr(1)); } // as if a finger had asked it
  else if (order == "!no mac") { macIs = ""; kept.remove("mac"); delay(200); ESP.restart(); }
  else if (order.rfind("!type ", 0) == 0) face.types(order.substr(6));
  else if (order.rfind("!glide ", 0) == 0) { float x_ = 0, y_ = 0; sscanf(order.c_str() + 7, "%f %f", &x_, &y_); xSemaphoreTake(remotes, portMAX_DELAY); remote.move(x_, y_); xSemaphoreGive(remotes); }
  else if (order == "!turns") { float h[3] = {}, t[3] = {}, yaw = 0, pitch = 0; char words[160]; motion.turns(true); delay(150); for (int i = 0; i < 130; i++) { motion.read(h, t); air.feel(t, h, false, yaw, pitch); delay(5); }
    snprintf(words, sizeof words, "turns held=%.2f,%.2f,%.2f turn=%.2f,%.2f,%.2f right=%.2f up=%.2f rests=%d\n", h[0], h[1], h[2], t[0], t[1], t[2], yaw, pitch, air.rests); write((const uint8_t *)words, strlen(words)); if (!face.mousing) motion.turns(false); }
  else if (order == "!forget") { kept.remove("mac"); BLE.getSecurity().deleteAllBonds(); delay(300); ESP.restart(); }
  else if (order.rfind("!show ", 0) == 0) { face.show(order.substr(6).c_str()); face.wake(millis()); }
  else if (order == "!speed") { // how long the parts of one picture take, in microseconds
    { // what moves on Home, as it is drawn there: made and sent, only sent, and the slowest of twenty
      const Rows rows = rows_between(80, 396); const Across across = {74, 392}; uint32_t both = 0, most = 0, sent = 0; for (int i = 0; i < 20; i++) { uint32_t from = micros(); screen.show([](uint16_t *out, const Piece &p) { face.paint(ring, out, p.y, p.rows, p.x0, p.x1); }, rows, false, face.flips(), across, face.side()); from = micros() - from - screen.waited; both += from; most = max(most, from); }
      for (int i = 0; i < 20; i++) { const uint32_t from = micros(); screen.show([](uint16_t *, const Piece &) {}, rows, false, face.flips(), across, face.side()); sent += micros() - from - screen.waited; }
      char all[120]; snprintf(all, sizeof all, "speed moving=%lu most=%lu send=%lu who=%s side=%d stack=%u\n", (unsigned long)both / 20, (unsigned long)most, (unsigned long)sent / 20, ALL_SOULS[face.choice.soul].key, face.side(), screen.spare()); write((const uint8_t *)all, strlen(all)); }
    if (face.onMap()) { char all[120]; const bool was = face.mapMoves(true); const uint32_t d = screen.trial(true, false, ALL_ROWS, face.flips(), true), w = screen.trial(false, true, ALL_ROWS, face.flips(), true), b = screen.trial(true, true, ALL_ROWS, face.flips(), true); face.mapMoves(was);
      snprintf(all, sizeof all, "speed map drawn=%lu sent=%lu both=%lu pieces=%u copied=%d\n", (unsigned long)d, (unsigned long)w, (unsigned long)b, unsigned(screen.many()), screen.here); write((const uint8_t *)all, strlen(all)); return; }
    char words_[80]; uint16_t *strip = (uint16_t *)heap_caps_malloc(SIDE * 10 * 2, MALLOC_CAP_INTERNAL); if (!strip) return;
    auto time = [](auto what) { const uint32_t from = micros(); what(); return (unsigned long)(micros() - from); };
    auto all = [](auto what) { for (int y = 0; y < SIDE; y += 10) what(y, min(10, SIDE - y)); };
    const unsigned long lay = time([] { ring.lay(.1, .3f, .7f, 0); }), whole = time([&] { all([&](int y, int rows) { face.paint(ring, strip, y, rows); }); }), threads = time([&] { all([&](int y, int rows) { ring.add(strip, y, rows); }); }),
      together = time([] { screen.show([](uint16_t *out, const Piece &p) { face.paint(ring, out, p.y, p.rows, p.x0, p.x1); }); }), send = time([] { screen.show([](uint16_t *, const Piece &) {}); }),
      edge = time([] { screen.show([](uint16_t *out, const Piece &p) { face.paint(ring, out, p.y, p.rows, p.x0, p.x1); }, 0); }), edges = time([] { screen.show([](uint16_t *, const Piece &) {}, 0); });
    snprintf(words_, sizeof words_, "speed stack=%u,%u least memory=%u\n", screen.spare(), screen.spareFeeding(), unsigned(ESP.getMinFreeHeap())); write((const uint8_t *)words_, strlen(words_));
    ring.none(); const unsigned long sheet = time([&] { all([&](int y, int rows) { face.paint(ring, strip, y, rows); }); });
    char words[160]; snprintf(words, sizeof words, "speed whole=%lu sheet=%lu ring=%lu send=%lu together=%lu edge=%lu edges=%lu lay=%lu cpu=%lu\n", whole, sheet, threads, send, together, edge, edges, lay, (unsigned long)getCpuFrequencyMhz()); write((const uint8_t *)words, strlen(words)); free(strip);
    for (const char *name : {"home", "timer", "moods", "today", "light", "music", "record", "claude", "settings", "maps", "apps"}) { face.show(name); const unsigned long page = time([] { face.draw(ring, millis()); }); snprintf(words, sizeof words, "speed %s=%lu lit=%d\n", name, page, face.lit()); write((const uint8_t *)words, strlen(words)); }
  }
  else if (order == "!air") { // the line to the phone, without holding anything up as !glass does
    char words[220]; snprintf(words, sizeof words, "air shows %s | pocket=%d hears=%u link=%s spoken=%lu step=%d waits=%u lost=%lu went=%lu free=%d heard=%u |", face.over_().substr(0, 40).c_str(), pocket, unsigned(state.getSubscribedCount()), byCable() ? "cable" : byAir() ? "air" : "none", (unsigned long)spokenAir, lineStep, unsigned(uxQueueMessagesWaiting(packets)), (unsigned long)lost, (unsigned long)went, os_msys_num_free(), unsigned(face.heardSoFar()));
    std::string all = words; for (int i = max(0, lineLogs - 6); i < lineLogs; i++) { const auto &one = lineLog[i % 12]; snprintf(words, sizeof words, " %.1f%c%d", one.at / 1000.f, one.what, one.why); all += words; } snprintf(words, sizeof words, " now %.1f\n", millis() / 1000.f); all += words; write((const uint8_t *)all.data(), all.size()); }
  else if (order == "!glass") {
    { const std::string is = "glass shows " + face.over_() + "\n"; write((const uint8_t *)is.data(), is.size()); } // what the chips of the screen and of the power say
    auto line = [](const std::string &words) { const std::string all = "glass " + words + "\n"; write((const uint8_t *)all.c_str(), all.size()); };
    char words[220];
    snprintf(words, sizeof words, "refused=%d why=%d bright=%d vivid=%d deep=%d sound=%d,%d,%d pocket=%d hears=%u air=%ld waited %lu us", screen.refused, screen.why, face.brightness(millis()), screen.sun, screen.deep, !sounds.rested, sounds.ears, sounds.mouth, pocket, unsigned(state.getSubscribedCount()), airAt ? long(millis() - airAt) : -1L, (unsigned long)screen.waited); line(words);
    snprintf(words, sizeof words, "held up=%.2f right=%.2f front=%.2f %s", held[0], held[1], held[2], face.held().c_str()); line(words);
    snprintf(words, sizeof words, "iphone paired=%d music=%d calls=%d song=%u loud=%d", phone != 0xFFFF, songs.where(), calls.where(), unsigned(face.phoneSong.size()), face.phoneLoud); line(words);
    snprintf(words, sizeof words, "radio mouse=%d mac=%d known=%d looks=%d connected=%u bonds=%u calls=%d", isMouse, mac != 0xFFFF, macIs.length() > 0, macFrom > 0, unsigned(server.getConnectedCount()), unsigned(BLE.getSecurity().getBondedDevices().size()), BLE.getAdvertising().isAdvertising()); line(words);
    snprintf(words, sizeof words, "memory inside=%u biggest=%u least=%u outside=%u", unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)), unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)), unsigned(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)), unsigned(heap_caps_get_free_size(MALLOC_CAP_SPIRAM))); line(words);
    { const auto is = face.peek(); snprintf(words, sizeof words, "maps view=%d card=%d of %u picture=%d unpacked in %lu ms, came", is.maps.view, is.maps.at, unsigned(is.maps.cards.size()), is.pictured, (unsigned long)lookedIn); std::string all = words; for (auto &one : is.maps.slots) { snprintf(words, sizeof words, " %d/%d", one.came, one.many); all += words; } int rated = 0; for (auto &one : is.maps.cards) rated += !one.rating.empty(); snprintf(words, sizeof words, ", rated %d, wants %d has %d now %d in %d", rated, is.wanted, is.done, is.going, is.sheet); line(all + words); all = "photos after ms"; for (int n = 0; n < Maps::SLOTS; n++) { snprintf(words, sizeof words, " %lu", (unsigned long)is.maps.took[n]); all += words; } all += ", small ones"; for (auto one : is.maps.tiles) all += one == Maps::HERE ? " here" : one == Maps::NEVER ? " never" : " waits"; line(all); }
    { std::string all = "line"; for (int i = max(0, lineLogs - 12); i < lineLogs; i++) { const auto &one = lineLog[i % 12]; snprintf(words, sizeof words, " %.1f%c%d", one.at / 1000.f, one.what, one.why); all += words; } line(all); }
    const int awake = screen.beats(); screen.sleeps(true); const int asleep = screen.beats(); screen.sleeps(false);
    snprintf(words, sizeof words, "beats=%d asleep=%d again=%d", awake, asleep, screen.beats()); line(words);
    std::string all = "power"; for (int r : {0x00, 0x01, 0x10, 0x20, 0x21, 0x22, 0x80, 0x82, 0x83, 0x84, 0x85, 0x86, 0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A}) { snprintf(words, sizeof words, " %02x=%02x", r, get(POWER, r) & 255); all += words; }
    line(all);
  }
  else if (order == "!lane") { char words[120]; snprintf(words, sizeof words, "lane longest=%lu calls=%d touches=%d zero=%.1f,%.1f,%.1f pad=%d\n", (unsigned long)laneMost, edges, fingers.count, air.zero[0], air.zero[1], air.zero[2], int(padOn)); laneMost = 0; write((const uint8_t *)words, strlen(words)); }
  else if (order == "!mouse") { face.show("mouse"); face.wake(millis()); face.mac = 3; face.mousing = true; face.fresh = true; }
  else if (order.rfind("!clicks ", 0) == 0) { int much = 1, many = 1, apart = 50; sscanf(order.c_str() + 8, "%d %d %d", &much, &many, &apart); for (int i = 0; i < many; i++) { xSemaphoreTake(remotes, portMAX_DELAY); remote.wheel(much); xSemaphoreGive(remotes); delay(apart); } } // the wheel itself, to see what the computer makes of it
  else if (order.rfind("!roll ", 0) == 0) { // "!roll 100 320": two fingers (in the air: one on the wheel) slide 100 points in 320 ms
    float far = 0; int ms = 320; sscanf(order.c_str() + 6, "%f %d", &far, &ms); const int steps = std::max(2, ms / 16); const float x = pad.air ? 386 : 200, y = MIDDLE - 20 - far / 2;
    for (int i = 0; i <= steps; i++) { xSemaphoreTake(remotes, portMAX_DELAY); pad.touch(pad.air ? 1 : 2, x, y + far * i / steps, x + 70, y + far * i / steps, millis()); xSemaphoreGive(remotes); delay(16); }
    xSemaphoreTake(remotes, portMAX_DELAY); pad.touch(0, 0, 0, 0, 0, millis()); xSemaphoreGive(remotes);
  }
  else if (order == "!leave") face.leave();
  else if (order.rfind("!press ", 0) == 0) { // "!press 233 215 600": a finger lies there on the mouse's page for 600 ms. What it takes hold of (see Pad), and whether the hand moves the pointer then
    float x = 0, y = 0; int ms = 300; sscanf(order.c_str() + 7, "%f %f %d", &x, &y, &ms); int held_ = 0, moves = 0; const uint32_t from = millis();
    while (millis() - from < uint32_t(ms)) { xSemaphoreTake(remotes, portMAX_DELAY); pad.touch(1, x, y, 0, 0, millis()); if (const int one = pad.zone) held_ = one; xSemaphoreGive(remotes); delay(16); }
    xSemaphoreTake(remotes, portMAX_DELAY); moves = pad.wave(20, 0, .008f, millis()); pad.touch(0, 0, 0, 0, 0, millis()); const int after = pad.wave(20, 0, .008f, millis()); xSemaphoreGive(remotes);
    char words[80]; snprintf(words, sizeof words, "press zone=%d moves=%d after=%d open=%d over=%d wish=%d\n", held_, moves, after, int(padOn), int(face.over), int(pad.wish)); write((const uint8_t *)words, strlen(words)); }
  else if (order.rfind("!nap ", 0) == 0) { napUntil = (millis() + 1000 * constrain(atoi(order.c_str() + 5), 30, 600)) | 1; unplugged = true; if (!face.asleep(millis())) face.sleepNow(millis()); Nap::slept = Nap::many = Nap::byPin = Nap::longs = Nap::missed = Nap::during = Nap::refused = Nap::byTouch = Nap::byKey = 0; for (auto &one : Nap::why) one = 0; }
  else if (order == "!naps") { // how much of the last time it slept, why it woke, and how often phone and computer meet it (in ms; how many meetings it may miss)
    ble_gap_conn_desc a = {}, b = {}; ble_gap_conn_find(phone, &a); ble_gap_conn_find(mac, &b); char words[320]; int n = snprintf(words, sizeof words, "naps can=%d now=%d slept=%lums of %lums many=%lu missed=%lu refused=%lu/%lu/%lu long=%lu pin=%lu cpu=%lu phone=%.1f/%d mac=%.1f/%d why", Nap::can(), Nap::naps(), (unsigned long)(Nap::slept / 1000), (unsigned long)Nap::during, (unsigned long)Nap::many, (unsigned long)Nap::missed, (unsigned long)Nap::refused, (unsigned long)Nap::byTouch, (unsigned long)Nap::byKey, (unsigned long)Nap::longs, (unsigned long)Nap::byPin, (unsigned long)getCpuFrequencyMhz(), a.conn_itvl * 1.25f, a.conn_latency, b.conn_itvl * 1.25f, b.conn_latency);
    for (int i = 0; i < 16; i++) if (Nap::why[i]) n += snprintf(words + n, sizeof words - n, " %d:%lu", i, (unsigned long)Nap::why[i]);
    snprintf(words + n, sizeof words - n, "\n"); write((const uint8_t *)words, strlen(words)); }
  else if (order == "!hand") for (int i = std::max(0, handAt - HANDS); i < handAt; i++) { const Hand &one = hands[i % HANDS]; char words[96]; snprintf(words, sizeof words, "hand %lu %d,%d,%d %d,%d,%d\n", (unsigned long)one.at, one.sky[0], one.sky[1], one.sky[2], one.turn[0], one.turn[1], one.turn[2]); write((const uint8_t *)words, strlen(words)); if (i % 40 == 0) delay(20); }
  else if (order == "!touches") for (int i = std::max(0, feltAt - FELTS); i < feltAt; i++) {
    const Felt &one = felts[i % FELTS]; char words[96];
    snprintf(words, sizeof words, "felt %lu said=%d is=%d %d,%d %02x%02x%02x%02x%02x%02x%02x\n", (unsigned long)one.at, one.said, one.is, one.x, one.y, one.raw[0], one.raw[1], one.raw[2], one.raw[3], one.raw[4], one.raw[5], one.raw[6]);
    write((const uint8_t *)words, strlen(words));
  }
  else if (order == "!figure") { // are its pictures here, what does it do, and how quickly are they read
    char words[160]; snprintf(words, sizeof words, "figure album=%d here=%d %s unpacked=%lu ms\n", face.album.here(), face.figure.here(), face.acts().c_str(), (unsigned long)unpackedIn); write((const uint8_t *)words, strlen(words)); }
  else if (order.rfind("!soul ", 0) == 0) { face.choice.soul = constrain(atoi(order.c_str() + 6), 0, SOULS - 1); face.fresh = true; } // only shown, not kept
  else if (order == "!watch") watched = !watched;
  else if (order.rfind("!tilt ", 0) == 0) pretend = sscanf(order.c_str() + 6, "%f %f %f", &held[0], &held[1], &held[2]) == 3; // "!tilt off": the chip again
  else if (order.rfind("!top", 0) == 0) { const std::string how = order.size() > 5 ? order.substr(5) : ""; if (how == "auto" || how == "fixed") kept.putBool("turns", face.turnsItself = how == "auto"); else if (how.size()) face.stand(atoi(how.c_str())); char words[80]; snprintf(words, sizeof words, "top=%d %s\n", face.top, face.turnsItself ? "auto" : "fixed"); write((const uint8_t *)words, strlen(words)); }
  else if (order == "!up") face.touch(0, 0, false, millis());
  else if (order.rfind("!fingers ", 0) == 0) { float x = 0, y = 0, x2 = 0, y2 = 0; sscanf(order.c_str() + 9, "%f %f %f %f", &x, &y, &x2, &y2); face.deaf = true; if (!face.pinches(x, y, x2, y2, millis())) face.touch(x, y, true, millis()); }
  else if (order.rfind("!finger ", 0) == 0) { float x = 0, y = 0; sscanf(order.c_str() + 8, "%f %f", &x, &y); face.deaf = true; face.touch(x, y, true, millis()); } // deaf until a real finger or the key comes
  else if (order.rfind("!light ", 0) == 0) { face.choice.light = constrain(atoi(order.c_str() + 7), 10, 255); kept.putInt("light", face.choice.light); }
  else if (order.rfind("!volume ", 0) == 0) sounds.volume(constrain(atoi(order.c_str() + 8), 0, 85));
}

std::string runWords() { // how long it lives, why it started, and how its last time on the battery went
  char words[220]; snprintf(words, sizeof words, "run up=%lu started=%d on=%02x off=%02x", (unsigned long)(millis() / 1000), startedBy, powerOn, powerOff); std::string all = words;
  if (run.magic) { snprintf(words, sizeof words, " battery=%lus,%dmV,%d%% dark=%d pretended=%d recording=%d ended=%02x,%02x,%02x", (unsigned long)run.seconds, (int)run.millivolts, (int)run.percent, run.dark, run.power, run.records, run.why, run.on, run.off); all += words; }
  return all;
}

void loop() {
  static bool ranTold = false;
  if (!ranTold && (byCable() || byAir()) && millis() > 6000 && face.board.power) { ranTold = true; tell(runWords()); }
  static uint32_t told = 0, looked = 0, drew = 0;
  static bool keyWas = false, slow = false;
  const uint32_t now = millis();

  for (size_t i = 0; i < laters.size();) if (int32_t(now - laters[i].first) >= 0) { const std::string one = laters[i].second; laters.erase(laters.begin() + i); own(one); } else i++;
  std::string *line;
  while (xQueueReceive(lines, &line, 0) == pdTRUE) {
    if ((*line)[0] == '!') own(*line);
    else if (*line == "hush") face.hush();
    else {
      face.take(*line, now);
      static bool set = false;
      if (!set && line->rfind("clock ", 0) == 0) { set = true; clockWrite(atoll(line->c_str() + 6)); if (kept.getInt("away", 0) != face.away()) kept.putInt("away", face.away()); }
      if (line->rfind("clock ", 0) == 0) clockIs = atoll(line->c_str() + 6) * 1000 - int64_t(now);
    }
    delete line;
  }

  for (Felt_ one; xQueueReceive(touches, &one, 0) == pdTRUE;) { // felt in the fast lane, also while the last picture was made
    const uint32_t then = int32_t(one.at - now) > 0 ? now : one.at;
    if (one.fingers) face.deaf = false;
    if (one.fingers != 2 || !face.pinches(one.x, one.y, one.x2, one.y2, then)) face.touch(one.x, one.y, one.fingers, then);
  }
  if (const uint32_t at = talked_) face.voiceCame = at;
  const bool key = digitalRead(KEY) == LOW;
  if (key != keyWas) { keyWas = key; if (key) face.deaf = false; face.key(key, now); delay(15); }

  { // on its chain, on its dock, or in the hand. Nothing joined to that pin: always in the hand, and nothing happens
    static bool was = false; static uint32_t since = 0; const bool sits = digitalRead(SEAT) == LOW;
    if (sits != was) { was = sits; since = now; } // the pins bounce when they meet
    else if (now - since > 200) face.placed(!sits ? 0 : face.board.power ? 2 : face.place ? face.place : 1, now);
  }
  knobOn = face.twists(); if (const float by = knobbed) { knobbed = 0; face.twist(by, now); }
  static uint32_t felt = 0;
  if ((motionFine || pretend) && now - felt >= (slow ? 200 : 40)) { felt = now; face.tilt(held[0], held[1], held[2], now); }

  { // the mouse. Its fingers and its hand are felt in the fast lane; here it opens and closes, and gets its looks
    static uint32_t kept_ = 0;
    pad.air = face.choice.air; pad.pace = face.choice.pace;
    padOn = face.mousing && !face.typing && !face.talking && !face.asleep(now) && !face.covered() && face.plain(now);
    rhythm(face.mousing && !face.asleep(now), Nap::naps(), now);
    face.pressed_ = padOn ? pad.looks() : 0;
    if (padMoves) { padMoves = false; face.wake(now); }
    if (const int wish = pad.wish) { pad.wish = 0; if (wish == Pad::KEYBOARD) face.keysForMac(); else if (wish == Pad::AWAY) face.backFromMouse(now); else { face.choice.air = !face.choice.air; face.chosen(); } face.fresh = true; }
    if (air.learnt && now - kept_ > 60000) { air.learnt = false; float old[3] = {}; kept.getBytes("zero", old, sizeof old); if (fabsf(old[0] - air.zero[0]) + fabsf(old[1] - air.zero[1]) + fabsf(old[2] - air.zero[2]) > .5f) kept.putBytes("zero", air.zero, sizeof air.zero); kept_ = now; }
    { // it calls out: often while it is used or somebody waits for it, once a second while it sleeps on the battery
      static bool rare = false; const bool wish = slow && !(callsFrom && now - callsFrom < 30000) && !macFrom;
      if (rare != wish) { rare = wish; again = true; }
      if (again) { again = false; auto sign = BLE.getAdvertising(); if (sign.isAdvertising()) sign.stop(); static bool looked = macFrom; if (looked != (macFrom != 0)) { looked = macFrom != 0; signs(); } sign.setInterval(rare ? 1000 : callsFrom && now - callsFrom < 30000 ? 40 : 200, rare ? 1200 : callsFrom && now - callsFrom < 30000 ? 60 : 400); if (server.getConnectedCount() < (isMouse ? 2u : 1u)) BLE.startAdvertising(); } }
    if (phoneNew) { phoneNew = false; if (phoneIs != phoneSaid) { phoneIs = phoneSaid; kept.putString("phone", phoneIs); } if (macIs.length() && macIs == phoneIs) { macIs = macWas = ""; kept.remove("mac"); mac = 0xFFFF; macNew = false; macFrom = millis() | 1; again = true; } } // the phone was quicker than the computer: the search goes on
    { static int had = -1; static uint32_t counted = 0; if (now - counted > 2000) { counted = now; const int many = BLE.getSecurity().getBondedDevices().size(); if (many != had) { had = many; lineSays('B', many); } } } // how many it knows, for !air
    if (macNew) { macNew = false; kept.putString("mac", macIs); if (macWas.length() && macWas != macIs && macWas != phoneIs) for (auto &one : BLE.getSecurity().getBondedDevices()) if (one.toString() == macWas) BLE.getSecurity().deleteBond(one); face.wake(now); }
    if (macFrom && now - macFrom > 180000) { macFrom = 0; again = true; }
    face.mac = macFrom ? 1 : !macIs.length() ? 0 : mac == 0xFFFF ? 2 : 3;
  }

  if (now - looked > 250) {
    looked = now;
    if (power.pressed()) face.sleepNow(now);
    static int turn = 0; power_ = power.cable();
    if (const bool in = power_ && !unplugged; in == pulled) { pulled = !in; face.board.power = in; if (pulled) tellNow = true; } // the phone hears at once that it is needed now
    if (turn++ % 8 == 0) {
      face.board.battery = power.percent(); face.board.charging = power.charging(); face.board.power = power_ && !unplugged; face.board.card = cardFree; face.board.unsent = unsent; volts = power.millivolts();
      if (face.moment && !cardWanted) { inMoment = face.moment = false; face.fresh = true; }
      if (face.recording && !cardWanted && !dayRests) { kept.putBool("day", false); face.recording = false; face.fresh = true; } // the card was full or pulled out
    }
    face.board.cable = byCable(); face.board.air = byAir(); if (const bool is = pocket && phone != 0xFFFF; is != face.board.pocket) { face.board.pocket = is; face.fresh = true; }
  }
  { // while its owner sleeps, the day pauses: see slumber.h
    static uint32_t heard_ = 0; if (heard_ != spoken) { heard_ = spoken; face.slumber.sign(now); }
    if (const bool sleeps = face.slumber.look(face.recording && !face.moment && !face.board.power, now); sleeps != (dayRests != 0)) {
      if (sleeps) cardWanted = false, dayRests = now | 1;
      else { if (face.recording) { face.recordedFrom += now - dayRests; if (cardFree >= 0) cardWanted = true; } dayRests = 0; }
      face.fresh = tellNow = true; } }
  if (aloneUntil && int32_t(now - aloneUntil) >= 0) { aloneUntil = 0; unplugged = false; put(POWER, 0x15, aloneWas & 255); put(POWER, 0x16, aloneWas >> 8); }
  { // on the battery it writes down now and then how it is, so that after a sudden end somebody can tell why
    static uint32_t since = 0, wrote = 0;
    if (face.board.power) { if (since && run.magic) { run.why = 0xFF; run.seconds = (now - since) / 1000; kept.putBytes("run", &run, sizeof run); ranTold = false; } since = 0; } // 0xFF: it ran on until the cable came
    else {
      if (!since) { since = now | 1; wrote = 0; }
      const uint32_t runs = now - since; if (runs > 60000 && !unplugged) face.board.weak = false; // it carries again
      if (!wrote || now - wrote > (runs < 15000 ? 900 : runs < 180000 ? 5000 : 60000)) { wrote = now | 1; run = {0xBA77, runs / 1000, volts, face.board.battery, uint8_t(face.asleep(now)), uint8_t(unplugged), uint8_t(face.recording), 0, 0, 0}; kept.putBytes("run", &run, sizeof run); }
    }
  }
  if (!face.board.power && !unplugged && face.board.battery >= 0) {
    static uint32_t from = 0, step = 0; static float lit = 0, talked = 0, recorded = 0; if (!from || now - step > 2000) from = now | 1, lit = talked = recorded = 0; // it has just come off the cable
    const float passed = (now - step) / 5000.f; if (from != (now | 1)) lit += face.asleep(now) ? 0 : passed, talked += open_ || level > .002f ? passed : 0, recorded += face.records() ? passed : 0; step = now;
    if (int32_t(now - from) > 900000) { life.add({uint16_t(volts), uint8_t(face.board.battery), uint8_t(lit), uint8_t(talked), uint8_t(recorded)}); kept.putBytes("life", &life, sizeof life); from = now | 1; lit = talked = recorded = 0; }
  }
  face.board.echo = echo;
  if (face.board.code != code) { face.board.code = code; face.wake(now); face.fresh = true; }
  face.board.loud = std::max(float(level), face.mouthing(now));

  { // the app sleeps in a pocket: a finger wakes it, and it stays awake as long as something goes on
    static uint32_t called = 0, still = 0;
    if (pocket && toPhone()) { if ((face.touched() || face.keyed()) && (!called || now - called > 15000)) { called = now | 1; tell("wake"); } if (face.busy() && now - still > 4000) { still = now; tell("here"); } } }
  const bool wants = face.talking && !face.memo;
  static bool wanted = false;
  if (wants != wanted) { wanted = wants; open_ = wants; }

  static uint32_t frames = 0, spent = 0;
  static uint32_t before = 0; const uint32_t began = micros();
  if (face.draw(ring, now)) {
    const uint32_t from = micros();
    auto paint = [](uint16_t *out, const Piece &p) { face.paint(ring, out, p.y, p.rows, p.x0, p.x1); };
    if (face.changed && !face.ringMoved && face.calm()) screen.calm(paint, face.changed, face.flips(), face.across, face.side());
    else screen.show(paint, face.changed, face.ringMoved, face.flips(), face.across, face.side(), face.copies());
    spent = micros() - from; drew = max<uint32_t>(drew, millis() - now); frames++;
    if (watched) { char words[260]; snprintf(words, sizeof words, "picture rows=%d ring=%d compose=%lu show=%lu since=%lu waited=%lu torn=%d part=%lu draws=%lu\n", __builtin_popcountll(face.changed), face.ringMoved, (unsigned long)(from - began), (unsigned long)spent, (unsigned long)(began - before), (unsigned long)(face.changed ? screen.waited : 0), face.changed && screen.crossed, (unsigned long)(face.changed ? screen.spent : 0), (unsigned long)screen.draws); write((const uint8_t *)words, strlen(words)); }
    before = began;
  }
  if (screen.deep && face.brightness(now)) face.anew(), face.fresh = true;
  screen.light(face.brightness(now), face.vivid(now));
  songs.turn(phone, now); { std::string words; int much; if (songs.news(words, much)) face.phoneSings(songs.here(), words, much, now); }
  calls.turn(phone, songs.where() >= 3, now); { static uint32_t had = 0; uint32_t count; Notices::Notice rings, wrote; face.byPhone = calls.here(); if (calls.news(rings, wrote, count)) { face.callComes(rings.uid, rings.name, rings.yes, rings.no, now); if (count != had) { had = count; if (wrote.group.empty()) face.wrote(Notices::whatsapp(wrote) ? "whatsapp" : "text", "", wrote.name, wrote.words, now); } } }

  static uint16_t knew = 0xFFFF;
  static uint32_t toldAir = 0; if (knew != phone) { knew = phone; toldAir = now - 700000; } // a phone that has just come hears at once how it is
  const bool airDue = phone != 0xFFFF && (tellNow || now - toldAir > (pocket ? 600000 : 20000)); // each line has its own time: a computer waits only some seconds for the first words
  if (tellNow || (airDue && state.getSubscribedCount()) || now - told > (slow ? 60000 : 5000)) {
    told = now; tellNow = false;
    char words[280];
    snprintf(words, sizeof words, "v=1 pendant battery=%d volt=%.2f charging=%d power=%d card=%d voice=%d link=%s parts=%s touches=%d picture=%lu/%lu frames=%lu lost=%lu memory=%u rec=%d left=%d quiet=%d manner=%s\n", face.board.battery, power.millivolts() / 1000.f, face.board.charging, face.board.power, int(cardFree),
             face.speaks(), byCable() ? "cable" : byAir() ? "air" : "none", parts.c_str(), fingers.count, (unsigned long)drew, (unsigned long)spent / 1000, (unsigned long)frames, (unsigned long)lost, unsigned(ESP.getFreeHeap() / 1024), face.records(), int(unsent), int(hush), ALL_SOULS[face.choice.soul].key);
    drew = 0; // the slowest picture since the last line
    write((const uint8_t *)words, strlen(words));
    if (airDue && state.getSubscribedCount()) { // short: it has to fit into one packet, or its end is lost. Before the phone listens it is not said, and stays due
      toldAir = now; snprintf(words, sizeof words, "v=1 pendant battery=%d charging=%d voice=%d link=%s manner=%s card=%d rec=%d left=%d parts=%s\n", face.board.battery, face.board.charging, face.speaks(), byCable() ? "cable" : "air", ALL_SOULS[face.choice.soul].key, int(cardFree), face.records(), int(unsent), parts.c_str());
      state.notify(phone, (const uint8_t *)words, strlen(words)); }
  }
  const bool rests = face.asleep(now) && !face.board.power && !open_ && !inMoment; // it can record like this too
  static uint32_t darkFrom = 0; static uint32_t restsFrom = 0; if (!rests) restsFrom = now; if (!rests || face.brightness(now)) darkFrom = now; // while it records, the white point stays on the glass
  if (now - darkFrom > 20000 && !screen.deep) screen.deeper();
  soundRests = rests && now - restsFrom > 3000;
  const bool naps = rests && soundRests && (face.records() ? writes : screen.deep && sounds.rested && !writes) && !macFrom && (!power_ || napUntil);
  if (static bool napped = false; rests != slow || naps != napped) { slow = rests; slowly = rests; if (naps != napped) screen.counts(!naps); napped = naps; Nap::speed(rests ? 80 : 240, naps); }
  if (napUntil && int32_t(now - napUntil) >= 0) { napUntil = 0; unplugged = false; Nap::speed(240, false); slow = false; cableAgain(); }
  Nap::wait(naps ? 200 : rests ? 40 : 1);
}
