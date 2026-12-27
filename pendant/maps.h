// What Cauta found: places with a photo, a rating and the way, a thing, a song, and the map. Only the words and the packed pictures;
// face.h shows them, and the board (or the test) unpacks the pictures.
//
// finds   number, tab, kind (places, thing, song, map, way, none), tab, words above, tab, words below, tab, number of the map; then a line for
//         each card: title, about, rating, how many rated, who says so, how far, open or closed
// pic     number, card (9: the map), piece, pieces, the piece in base64. "0 0 -": this card has no picture
#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

struct Maps {
  struct Card { std::string title, about, rating, many, source, far, hours; };
  enum View { AROUND, CARDS, WAY };
  static constexpr int MOST = 5, MAP = MOST, PIECE = 900, ROOM = 15300, WHOLE = 27000; // bytes in one piece, in a photo, in a map
  int number = 0, map = 0, at = 0; View view = AROUND; bool around = false; // around: the map that is here shows where its owner is, and no way
  std::string kind, above, below, name, problem; std::vector<Card> cards; uint32_t asked = 0;
  struct Slot { int of = 0, many = 0, came = 0; size_t size = 0; bool none = false; bool here() const { return many && came == many; } } slots[MOST + 1];
  uint8_t *store = nullptr;
  const uint8_t *data(int slot) const { return store + slot * ROOM; }
  int wants() const { return view == CARDS ? at : MAP; } // the picture that belongs on the glass now
  int id(int slot) const { return slots[slot].here() ? slots[slot].of * 8 + slot + 1 : 0; } // of a picture that is all here, or 0

  static std::vector<std::string> cut(const std::string &words, char gap) { std::vector<std::string> out; size_t from = 0; for (;;) { const size_t to = words.find(gap, from); out.push_back(words.substr(from, to - from)); if (to == std::string::npos) return out; from = to + 1; } }
  // True: something new came, and wants to be seen
  bool found(const std::string &words) {
    auto lines = cut(words, '\n'); auto head = cut(lines[0], '\t'); head.resize(5); const int number_ = atoi(head[0].c_str()), map_ = atoi(head[4].c_str()); asked = 0;
    if (head[1] == "none") { problem = head[2]; return false; }
    const bool places = number_ != number, moved = map_ != map; problem.clear(); kind = head[1];
    cards.clear(); for (size_t n = 1; n < lines.size() && int(n) <= MOST; n++) { auto one = cut(lines[n], '\t'); one.resize(7); if (!one[0].empty()) cards.push_back({one[0], one[1], one[2], one[3], one[4], one[5], one[6]}); }
    if (places) { number = number_; at = 0; for (int n = 0; n < MOST; n++) slots[n] = {}; }
    at = std::min(at, std::max(int(cards.size()) - 1, 0));
    if (kind == "map" || kind == "way") { above = head[2]; below = head[3]; around = kind == "map"; if (moved) map = map_, slots[MAP] = {}, view = around ? AROUND : WAY; }
    else if (places) view = cards.empty() ? AROUND : CARDS;
    return places || moved; }
  // Which picture is all here now, or whether there is none: else -1
  int piece(const std::string &words) {
    int number_, card, one, many, from = 0; if (sscanf(words.c_str(), "%d %d %d %d %n", &number_, &card, &one, &many, &from) < 4 || !from) return -1;
    const int n = card == 9 ? MAP : card; if (n < 0 || n > MAP || (card != 9 && n >= MOST) || number_ != (n == MAP ? map : number)) return -1; Slot &slot = slots[n];
    if (!many) { slot = {number_}; slot.none = true; return n; }
    if (one == 0) slot = {number_, many}; else if (one != slot.came || many != slot.many || slot.none) return -1; // one is missing: it stays without
    const size_t room = n == MAP ? WHOLE : ROOM, start = size_t(one) * PIECE; if (!store || one >= many || start + PIECE > room) { slot = {}; return -1; }
    uint8_t *to = store + n * ROOM + start; uint32_t bits = 0; int have = 0; size_t size = 0;
    for (size_t i = from; i < words.size() && size < PIECE; i++) { const char c = words[i]; const int v = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1; if (v < 0) continue; bits = bits << 6 | v; if ((have += 6) >= 8) to[size++] = uint8_t(bits >> (have -= 8)); }
    slot.size = start + size; slot.came = one + 1; return slot.here() ? n : -1; }
  static size_t room() { return size_t(MOST) * ROOM + WHOLE; }
};
