// What Cauta found: places with a photo, a rating and the way, a thing, a song, and the map. Only the words and the packed pictures;
// face.h shows them, and the board (or the test) unpacks the pictures.
//
// finds   number, tab, kind (places, thing, song, map, way, none), tab, words above, tab, words below, tab, number of the map, tab, what opens
//         (list, or the number of a card), tab, a number that is new whenever it is to open, tab, how one can go there ("*walk 17 min;car 6 min", the star: this
//         is the one on the map; nothing behind the word: it is not known yet); then a line for each card: title, about, rating,
//         how many rated, who says so, how far, open or closed, its sign (food, cup, pin, thing)
// guide   name of the place; then a line for each step: its sign (left, slight-right, ahead, back, round, there ...), tab, what to do. Nothing: it is over
// going   state (on, near, lost, blind, there), tab, number of the next step from 0 on, tab, how far to it, tab, what is left of the whole way,
//         tab, where its owner stands on the newest map and on the one before: its number, x, y from its middle, degrees from up; a semicolon between them
// chart   number of a map, tab, where it comes from: the map its owner moved, what was at x, y there and is in the middle now, how much larger, how much
//         nearer they wanted it (0 0 0 1 0: from nowhere); then for each name on it a tab, x, y from its middle, name. Its picture follows as `pic`, half as large
// pic     number, card (9: the map; from 10 on: the small picture of card 0, 1 ...), piece, pieces, the piece in base64. "0 0 -": there is none
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

struct Maps {
  struct Card { std::string title, about, rating, many, source, far, hours, sign; };
  enum View { AROUND, CARDS, WAY, LIST, GUIDE };
  // There is room for a few large photos at a time, and for the small one of every card
  static constexpr int MOST = 8, PHOTOS = 3, MAP = PHOTOS, SMALL_ = MAP + 1, SLOTS = SMALL_ + MOST, PIECE = 900, ROOM = 15300, WHOLE = 18000, LITTLE = 4500, TILE = 88; // bytes in one piece, in a photo, in a map, in a small one; its points
  static constexpr float ROW = 104, TOP = 88, REST = 92; // the list: one row, where it begins, what is below the last row
  int number = 0, map = 0, at = 0, turn = 0; View view = AROUND; bool around = false; // around: the map that is here shows where its owner is, and no way
  std::string kind, name, above, below, problem; std::vector<Card> cards; struct Going { std::string how, time; bool on; }; std::vector<Going> ways; uint32_t asked = 0, cameAt = 0, guideAt = 0; float slid = 0; // name: of the list. slid: how far it is moved
  struct Step { std::string sign, text; }; std::vector<Step> steps; std::string goal, state = "on", ahead, rest; int leg = 0, look = -1; uint32_t lookAt = 0, of = 0; // directions that run. look: the step its owner has swiped to, or -1
  bool guides() const { return !steps.empty(); }
  struct Stand { int map = 0; float x = 0, y = 0, turn = 0; } stands[2]; struct Name { int x, y; std::string is; }; struct Names { int map = 0; std::vector<Name> all; } names[2]; // the map before stays on the glass until the new one is here
  // A map is larger than the glass: so many points it has. The eye is what lies in the middle of the glass, counted from the middle of the map, and how much larger it is shown.
  // free: its owner moved it, so it does not follow them any more
  static constexpr int WIDE = 656, HALF = WIDE / 2, AHEAD = 59; struct Eye { float x = 0, y = 0, k = 1; } eye; bool free = false; uint32_t freeAt = 0; float fastX = 0, fastY = 0;
  struct Came { int from = 0; float x = 0, y = 0, k = 1, nearer = 0; } came, wish; // of the newest map; and what was asked for last
  int laid = 0, before = 0; Came was; // the map the eye looks at, and the one before it, and how it came from there
  void lands() { // a new map lies there: the eye stays on the same place
    if (map == laid) return; Eye to; if (free && came.from) { bool known = came.from == laid; Eye at = eye; if (!known && came.from == before && was.from == before) at = {eye.x / was.k + was.x, eye.y / was.k + was.y, eye.k * was.k}, known = true;
      if (known) to = {(at.x - came.x) * came.k, (at.y - came.y) * came.k, at.k / came.k}; if (!known || (came.from == wish.from && fabsf(came.nearer - wish.nearer) < .006f && fabsf(came.x - wish.x) < .2f && fabsf(came.y - wish.y) < .2f)) to.k = 1; to.k = std::clamp(to.k, .125f, 8.f); }
    else free = false; eye = to; before = laid; laid = map; was = came; }
  void follows() { if (free) return; const Stand *at = stand(laid); if (view != GUIDE || !at) return; eye.x = at->x; eye.y = at->y - AHEAD / eye.k; if (eye.k == 1) { constexpr float most = HALF - 233; eye.x = std::clamp(eye.x, -most, most); eye.y = std::clamp(eye.y, -most, most); } } // the way runs under its owner
  // The first map is kept while its owner moves and zooms, so that the way back to it needs nobody: it only has to be unpacked again
  struct { int map = 0; size_t size = 0; int many = 0; Names names; uint32_t at = 0; } first; uint32_t mapAt = 0; // mapAt: when the newest one was here
  bool returns() { if (!first.map) { if (!laid || laid != map || came.from) return false; eye = {}; return true; } if (laid != first.map || map != first.map) { map = first.map; names[1] = std::move(names[0]); names[0] = first.names; slots[MAP] = {map, 0, first.many, first.many, first.size}; memcpy(store + start(MAP), store + spare(), first.size); mapAt = first.at; } came = {}; eye = laid == map ? Eye{} : eye; return true; }
  void charted(const std::string &words) {
    auto all = cut(words, '\t'); Came from; if (all.size() > 1) sscanf(all[1].c_str(), "%d %f %f %f %f", &from.from, &from.x, &from.y, &from.k, &from.nearer); if (!(from.k > 0)) from = {};
    if (!from.from || view == GUIDE) first = {}; else if (const Slot &one = slots[MAP]; !came.from && one.here() && store) { first = {one.of, one.size, one.many, names[0], mapAt}; memcpy(store + spare(), store + start(MAP), one.size); }
    map = atoi(all[0].c_str()); slots[MAP] = {}; names[1] = std::move(names[0]); names[0] = {map, {}}; came = from; asked = 0;
    for (size_t n = 2; n < all.size() && n <= 13; n++) { int x, y, from = 0; if (sscanf(all[n].c_str(), "%d %d %n", &x, &y, &from) >= 2 && from) names[0].all.push_back({x, y, all[n].substr(from)}); } }
  const Stand *stand(int on) const { for (auto &one : stands) if (on && one.map == on) return &one; return nullptr; }
  int shown() const { return look >= 0 ? look : state == "there" ? int(steps.size()) - 1 : leg; }
  struct Slot { int of = 0, card = 0, many = 0, came = 0; size_t size = 0; bool here() const { return many && came == many; } } slots[SLOTS];
  enum Tile : uint8_t { WAITS, HERE, NEVER }; Tile tiles[MOST] = {}; bool none[MOST] = {}; uint32_t took[SLOTS] = {}; /* ms from the words to each picture, for !glass */ // none: this card has no photo
  uint8_t *store = nullptr;
  static size_t start(int slot) { return slot <= MAP ? size_t(slot) * ROOM : size_t(PHOTOS) * ROOM + WHOLE + size_t(slot - SMALL_) * LITTLE; }
  static size_t most(int slot) { return slot < MAP ? ROOM : slot == MAP ? WHOLE : LITTLE; }
  static size_t spare() { return start(SLOTS) + size_t(MOST) * TILE * TILE * 2; } // the first map, packed
  static size_t room() { return spare() + WHOLE; }
  const uint8_t *data(int slot) const { return store + start(slot); }
  uint16_t *tile(int card) const { return (uint16_t *)(store + start(SLOTS)) + size_t(card) * TILE * TILE; } // unpacked
  int wants() const { return view == CARDS ? at % PHOTOS : view == LIST || (view == GUIDE && look >= 0) ? -1 : MAP; } // the large picture that belongs on the glass now
  int id(int slot) const { return slot >= 0 && slots[slot].here() && (slot != wants() || slot == MAP || slots[slot].card == at) ? (slots[slot].of * 8 + slots[slot].card) * 16 + slot + 1 : 0; } // of a picture that is all here, or 0
  static int slotOf(int id) { return (id - 1) % 16; }
  bool has(int card) const { const Slot &one = slots[card % PHOTOS]; return none[card] || (one.of == number && one.card == card && one.many); }

  static std::vector<std::string> cut(const std::string &words, char gap) { std::vector<std::string> out; size_t from = 0; for (;;) { const size_t to = words.find(gap, from); out.push_back(words.substr(from, to - from)); if (to == std::string::npos) return out; from = to + 1; } }
  // True: something new came, and wants to be seen
  bool found(const std::string &words) {
    auto lines = cut(words, '\n'); auto head = cut(lines[0], '\t'); head.resize(8); const int number_ = atoi(head[0].c_str()), map_ = atoi(head[4].c_str()), turn_ = atoi(head[6].c_str()); asked = 0;
    if (head[1] == "none") { problem = head[2]; return false; }
    const bool fresh = number_ != number, moved = map_ != map, opens = turn_ != turn; problem.clear(); kind = head[1]; turn = turn_;
    cards.clear(); for (size_t n = 1; n < lines.size() && int(n) <= MOST; n++) { auto one = cut(lines[n], '\t'); one.resize(8); if (!one[0].empty()) cards.push_back({one[0], one[1], one[2], one[3], one[4], one[5], one[6], one[7]}); }
    if (fresh) { number = number_; at = 0; slid = 0; for (int n = 0; n < SLOTS; n++) if (n != MAP) slots[n] = {}; for (int n = 0; n < MOST; n++) tiles[n] = WAITS, none[n] = false; for (auto &one : took) one = 0; }
    at = std::min(at, std::max(int(cards.size()) - 1, 0));
    if (kind == "way") { ways.clear(); for (auto &one : cut(head[7], ';')) if (!one.empty()) { const bool on = one[0] == '*'; const size_t gap = one.find(' '); ways.push_back({one.substr(on, gap == std::string::npos ? gap : gap - on), gap == std::string::npos ? "" : one.substr(gap + 1), on}); } if (ways.size() > 3) ways.resize(3); }
    if (kind == "map" || kind == "way") { above = head[2]; below = head[3]; around = kind == "map"; if (moved) map = map_, slots[MAP] = {}, view = around ? AROUND : WAY; }
    else { name = head[2]; if (fresh || opens) { const int one = atoi(head[5].c_str()); view = cards.empty() ? AROUND : cards.size() > 1 && (head[5] == "list" || (!one && kind == "places")) ? LIST : CARDS; at = std::clamp(one - 1, 0, std::max(int(cards.size()) - 1, 0)); } }
    return fresh || moved || opens; }
  bool guided(const std::string &words) { // true: they run now
    auto lines = cut(words, '\n'); goal = cut(lines[0], '\t')[0]; steps.clear(); leg = 0; look = -1; state = "on"; ahead = rest = ""; asked = 0; problem.clear();
    for (size_t n = 1; n < lines.size() && n <= 60; n++) { auto one = cut(lines[n], '\t'); one.resize(2); if (!one[1].empty() && one[1].back() == '.') one[1].pop_back(); if (!one[1].empty()) steps.push_back({one[0], one[1]}); }
    if (view == GUIDE && !guides()) view = cards.empty() ? AROUND : CARDS; else if (guides()) view = GUIDE;
    return guides(); }
  bool goes(const std::string &words) { // true: something its owner should notice
    auto one = cut(words, '\t'); one.resize(5); if (view != WAY) asked = 0; for (auto &all : stands) all = {}; { auto two = cut(one[4], ';'); for (size_t n = 0; n < two.size() && n < 2; n++) { Stand is; if (sscanf(two[n].c_str(), "%d %f %f %f", &is.map, &is.x, &is.y, &is.turn) == 4) stands[n] = is; } } if (!guides()) return false; const std::string was = state; const int before = leg;
    state = one[0]; leg = std::clamp(atoi(one[1].c_str()), 0, int(steps.size()) - 1); ahead = one[2]; rest = one[3]; if (leg != before) look = -1;
    return state != was ? state == "near" || state == "lost" || state == "there" : state == "near" && leg != before; }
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
