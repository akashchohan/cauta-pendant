// What the iPhone tells every accessory it trusts (Apple Notification Center Service): who calls, and who has written. The packets
// are taken apart here, without the board; apple.h asks and answers. Layout: Apple's specification of ANCS.
#pragma once
#include <cstdint>
#include <string>

class Notices {
public:
  enum { CALL = 1, SOCIAL = 4 }; // the kinds that count here
  struct Notice { uint32_t uid = 0; int kind = 0; bool yes = false, no = false; std::string app, name, group, words; };
  Notice ringing;  // the call that comes in now. uid is not 0 as long as it rings
  Notice arrived;  // the newest message, and how many there were
  uint32_t many = 0;

  // A packet of the Notification Source. True: ask() for the words of `wants`
  uint32_t wants = 0; Notice asked;
  bool source(const uint8_t *in, size_t size) {
    if (size < 8) return false; const int event = in[0], flags = in[1], kind = in[2]; const uint32_t uid = number(in + 4);
    if (event == 2) { if (ringing.uid == uid) ringing = {}; if (asked.uid == uid) asked = {}; return false; } // it has stopped
    if (event != 0 || (kind != CALL && (kind != SOCIAL || flags & 5))) return false; // changed only; or silent, or from before we came
    if (kind == SOCIAL && (ringing.uid || asked.kind == CALL)) return false; // a call goes first
    asked = {uid, kind, bool(flags & 8), bool(flags & 16)}; wants = uid; rest.clear(); return true; }
  size_t ask(uint8_t *out) const { // app, name, what stands below it (of a group: its name), words: with the most bytes that we want
    const uint8_t all[] = {0, uint8_t(asked.uid), uint8_t(asked.uid >> 8), uint8_t(asked.uid >> 16), uint8_t(asked.uid >> 24), 0, 1, 64, 0, 2, 48, 0, 3, 200, 0}; for (size_t i = 0; i < sizeof all; i++) out[i] = all[i]; return sizeof all; }
  static size_t act(uint32_t uid, bool yes, uint8_t *out) { const uint8_t all[] = {2, uint8_t(uid), uint8_t(uid >> 8), uint8_t(uid >> 16), uint8_t(uid >> 24), uint8_t(yes ? 0 : 1)}; for (size_t i = 0; i < sizeof all; i++) out[i] = all[i]; return sizeof all; }
  // A piece of the Data Source: the answer may come in several. True: something new is known
  bool data(const uint8_t *in, size_t size) {
    if (!asked.uid || (rest.empty() && size && in[0] != 0)) return false; rest.append((const char *)in, size); const uint8_t *all = (const uint8_t *)rest.data();
    if (rest.size() < 5) return false; if (all[0] != 0 || number(all + 1) != asked.uid) { rest.clear(); return false; }
    size_t at = 5; std::string part[4]; for (int n = 0; n < 4; n++) { if (rest.size() < at + 3) return false; const size_t long_ = all[at + 1] | all[at + 2] << 8; if (long_ > 1024) { rest.clear(); asked = {}; return false; } if (rest.size() < at + 3 + long_) return false; part[n] = rest.substr(at + 3, long_); at += 3 + long_; }
    rest.clear(); Notice one = asked; asked = {}; one.app = part[0]; one.name = plain(part[1]); one.group = plain(part[2]); one.words = plain(part[3]);
    if (one.kind == CALL) { ringing = one; return true; }
    if (!whatsapp(one) && one.app != "com.apple.MobileSMS") return false;
    arrived = one; many++; return true; }
  static bool whatsapp(const Notice &one) { return one.app.rfind("net.whatsapp.WhatsApp", 0) == 0; }
  void gone() { ringing = asked = {}; rest.clear(); } // the phone has left: its numbers mean nothing any more

private:
  std::string rest;
  static uint32_t number(const uint8_t *in) { return in[0] | in[1] << 8 | in[2] << 16 | uint32_t(in[3]) << 24; }
  static std::string plain(std::string words) { // one line, without the invisible signs that iOS puts around names, and without half a letter at the end
    std::string out; for (size_t i = 0; i < words.size(); i++) { const uint8_t c = words[i]; if (c == 0xE2 && i + 2 < words.size() && (uint8_t(words[i + 1]) == 0x80 || uint8_t(words[i + 1]) == 0x81) && ((uint8_t(words[i + 1]) == 0x80 && ((uint8_t(words[i + 2]) >= 0x8B && uint8_t(words[i + 2]) <= 0x8F) || (uint8_t(words[i + 2]) >= 0xAA && uint8_t(words[i + 2]) <= 0xAE))) || (uint8_t(words[i + 1]) == 0x81 && uint8_t(words[i + 2]) >= 0xA0 && uint8_t(words[i + 2]) <= 0xAF))) { i += 2; continue; } out += c < 32 ? ' ' : char(c); }
    size_t from = out.size(); while (from && (uint8_t(out[from - 1]) & 0xC0) == 0x80) from--; if (from) { const uint8_t c = out[from - 1]; const size_t has = out.size() - from + 1, needs = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1; if (has < needs) out.resize(from - 1); }
    return out; }
};
