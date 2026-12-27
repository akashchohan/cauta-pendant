// What Cauta found: places with a photo, a rating and the way, a thing, a song, and the map. Only the words and the packed pictures;
// face.h shows them, and the board (or the test) unpacks the pictures.
//
// finds   number, tab, kind (places, thing, song, map, way, none), tab, words above, tab, words below, tab, number of the map, tab, what opens
//         (list, or the number of a card), tab, a number that is new whenever it is to open; then a line for each card: title, about, rating,
//         how many rated, who says so, how far, open or closed, its sign (food, cup, pin, thing), whose picture it is when it is only an example
// pic     number, card (9: the map; from 10 on: the small picture of card 0, 1 ...), piece, pieces, the piece in base64. "0 0 -": there is none
#pragma once
#include <atomic>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

struct Maps {
  struct Card { std::string title, about, rating, many, source, far, hours, sign, example; };
  enum View { AROUND, CARDS, WAY, LIST };
  // There is room for a few large photos at a time, and for the small one of every card
  static constexpr int MOST = 8, PHOTOS = 4, MAP = PHOTOS, SMALL_ = MAP + 1, SLOTS = SMALL_ + MOST, PIECE = 900, ROOM = 15300, WHOLE = 27000, LITTLE = 3600, TILE = 60; // bytes in one piece, in a photo, in a map, in a small one; its points
  static constexpr float ROW = 78, TOP = 88, REST = 92; // the list: one row, where it begins, what is below the last row
  int number = 0, map = 0, at = 0, turn = 0; View view = AROUND; bool around = false; // around: the map that is here shows where its owner is, and no way
  std::string kind, name, above, below, problem; std::vector<Card> cards; uint32_t asked = 0, cameAt = 0; float slid = 0; // name: of the list. slid: how far it is moved
  struct Slot { int of = 0, card = 0, many = 0, came = 0; size_t size = 0; bool here() const { return many && came == many; } } slots[SLOTS];
  enum Tile : uint8_t { WAITS, HERE, NEVER }; Tile tiles[MOST] = {}; bool none[MOST] = {}; uint32_t took[SLOTS] = {}; /* ms from the words to each picture, for !glass */ // none: this card has no photo
  uint8_t *store = nullptr;
  static size_t start(int slot) { return slot <= MAP ? size_t(slot) * ROOM : size_t(PHOTOS) * ROOM + WHOLE + size_t(slot - SMALL_) * LITTLE; }
  static size_t most(int slot) { return slot < MAP ? ROOM : slot == MAP ? WHOLE : LITTLE; }
  static size_t room() { return start(SLOTS) + size_t(MOST) * TILE * TILE * 2; }
  const uint8_t *data(int slot) const { return store + start(slot); }
  uint16_t *tile(int card) const { return (uint16_t *)(store + start(SLOTS)) + size_t(card) * TILE * TILE; } // unpacked
  int wants() const { return view == CARDS ? at % PHOTOS : view == LIST ? -1 : MAP; } // the large picture that belongs on the glass now
  int id(int slot) const { return slot >= 0 && slots[slot].here() && (slot != wants() || slot == MAP || slots[slot].card == at) ? (slots[slot].of * 8 + slots[slot].card) * 16 + slot + 1 : 0; } // of a picture that is all here, or 0
  static int slotOf(int id) { return (id - 1) % 16; }
  bool has(int card) const { const Slot &one = slots[card % PHOTOS]; return none[card] || (one.of == number && one.card == card && one.many); }

  static std::vector<std::string> cut(const std::string &words, char gap) { std::vector<std::string> out; size_t from = 0; for (;;) { const size_t to = words.find(gap, from); out.push_back(words.substr(from, to - from)); if (to == std::string::npos) return out; from = to + 1; } }
  // True: something new came, and wants to be seen
  bool found(const std::string &words) {
    auto lines = cut(words, '\n'); auto head = cut(lines[0], '\t'); head.resize(7); const int number_ = atoi(head[0].c_str()), map_ = atoi(head[4].c_str()), turn_ = atoi(head[6].c_str()); asked = 0;
    if (head[1] == "none") { problem = head[2]; return false; }
    const bool fresh = number_ != number, moved = map_ != map, opens = turn_ != turn; problem.clear(); kind = head[1]; turn = turn_;
    cards.clear(); for (size_t n = 1; n < lines.size() && int(n) <= MOST; n++) { auto one = cut(lines[n], '\t'); one.resize(9); if (!one[0].empty()) cards.push_back({one[0], one[1], one[2], one[3], one[4], one[5], one[6], one[7], one[8]}); }
    if (fresh) { number = number_; at = 0; slid = 0; for (int n = 0; n < SLOTS; n++) if (n != MAP) slots[n] = {}; for (int n = 0; n < MOST; n++) tiles[n] = WAITS, none[n] = false; for (auto &one : took) one = 0; }
    at = std::min(at, std::max(int(cards.size()) - 1, 0));
    if (kind == "map" || kind == "way") { above = head[2]; below = head[3]; around = kind == "map"; if (moved) map = map_, slots[MAP] = {}, view = around ? AROUND : WAY; }
    else { name = head[2]; if (fresh || opens) { const int one = atoi(head[5].c_str()); view = cards.empty() ? AROUND : cards.size() > 1 && (head[5] == "list" || (!one && kind == "places")) ? LIST : CARDS; at = std::clamp(one - 1, 0, std::max(int(cards.size()) - 1, 0)); } }
    return fresh || moved || opens; }
  static int slotIn(int card) { return card == 9 ? MAP : card >= 0 && card < MOST ? card % PHOTOS : card >= 10 && card < 10 + MOST ? SMALL_ + card - 10 : -1; }
  // Which picture is all here now, or whether there is none: else -1
  int piece(const std::string &words) {
    int number_, card, one, many, from = 0; if (sscanf(words.c_str(), "%d %d %d %d %n", &number_, &card, &one, &many, &from) < 4 || !from) return -1;
    const int n = slotIn(card); if (n < 0 || number_ != (n == MAP ? map : number)) return -1; Slot &slot = slots[n]; const int whose = n == MAP ? 0 : card % 10;
    if (!many) { if (n > MAP) tiles[whose] = NEVER; else if (n < MAP) none[whose] = true; return n; }
    if (one == 0) slot = {number_, whose, many}; else if (one != slot.came || many != slot.many || whose != slot.card) return -1; // one is missing: it stays without
    const size_t begin = size_t(one) * PIECE; if (!store || one >= many || one < 0 || begin + PIECE > most(n)) { slot = {}; return -1; }
    uint8_t *to = store + start(n) + begin; uint32_t bits = 0; int have = 0; size_t size = 0;
    for (size_t i = from; i < words.size() && size < PIECE; i++) { const char c = words[i]; const int v = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1; if (v < 0) continue; bits = bits << 6 | v; if ((have += 6) >= 8) to[size++] = uint8_t(bits >> (have -= 8)); }
    slot.size = begin + size; slot.came = one + 1; return slot.here() ? n : -1; }
};
