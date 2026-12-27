// The owner's chats: who wrote, what stands in the chat that is open, and what waits to be said. Only words and places, no
// drawing and no board. Cauta sends them; a person has a short number there and never a telephone number.
#pragma once
#include <string>
#include <vector>
#include "paint.h"

struct Texts {
  static constexpr float ROW = 68, WIDE = 262, STEP = 27, PAD = 11, GAP = 7; // of the list, and of a bubble
  struct Person { std::string id, name, last, time; int unread = 0; bool group = false; };
  struct Bubble { bool mine = false, waits = false; std::string who, time; std::vector<std::string> lines; float y = 0, wide = 0, tall = 0; }; // who, time: only where they are shown. y: its upper edge
  std::string state, open, name; // state: ok, away (the bridge does not run), link (it wants to be linked), or nothing yet
  std::vector<Person> people; std::vector<Bubble> said; std::vector<std::string> quick; float tall = 0; bool came = false, group = false; // came: the words of the open chat are here

  static std::vector<std::string> cut(const std::string &words, char at) { std::vector<std::string> out; size_t from = 0; while (true) { const size_t to = words.find(at, from); out.push_back(words.substr(from, to - from)); if (to == std::string::npos) return out; from = to + 1; } }
    void list(const std::string &words) { // its state, then a line for each chat: id, name, last words, time, unread, whether it is a group
    const auto lines = cut(words, '\n'); state = lines[0]; people.clear();
    for (size_t i = 1; i < lines.size() && people.size() < 20; i++) if (auto part = cut(lines[i], '\t'); part.size() >= 6 && !part[0].empty()) people.push_back({part[0], part[1], part[2], part[3], atoi(part[4].c_str()), part[5] == "1"}); }
  bool chat(const std::string &words) { // id, name, group; then for each message: mine, who, time, words. False: another one is open
    const auto lines = cut(words, '\n'), head = cut(lines[0], '\t'); if (open.empty() || head[0] != open) return false;
    if (head.size() > 1 && !head[1].empty()) name = head[1]; group = head.size() > 2 && head[2] == "1"; said.clear(); came = true; std::string who, time;
    for (size_t i = 1; i < lines.size() && said.size() < 40; i++) { const auto part = cut(lines[i], '\t'); if (part.size() < 4) continue; Bubble one; one.mine = part[0] == "1"; const std::string by = one.mine ? "" : part[1];
      if (part[2] != time) one.time = time = part[2], who = "\n"; if (group && by != who && !one.mine) one.who = by; who = by; one.lines = lines_of(SMALL, part[3], WIDE); said.push_back(one); }
    lay(); return true; }
  void lay() { float y = 8; for (auto &one : said) { if (!one.time.empty()) y += 34; one.y = y; one.wide = one.who.empty() ? 0 : std::min(width_of(SMALL, one.who.c_str()), WIDE); for (auto &line : one.lines) one.wide = std::max(one.wide, width_of(SMALL, line.c_str())); one.wide += 2 * PAD + 6; one.tall = 2 * PAD - 2 + STEP * (one.lines.size() + !one.who.empty()); y += one.tall + GAP; } tall = y + 6; }
  void enter(const std::string &id, const std::string &who, bool crowd = false) { open = id; name = who; group = crowd; said.clear(); came = false; tall = 0; for (auto &one : people) if (one.id == id) one.unread = 0; }
  void mine(const std::string &words) { Bubble one; one.mine = one.waits = true; one.lines = lines_of(SMALL, words, WIDE); said.push_back(one); lay(); } // it is on its way
  const Person *find_(const std::string &who) const { for (auto &one : people) if (one.name == who) return &one; return nullptr; }
  static std::string letter(const std::string &name) { const char *at = name.c_str(); while (*at) { const char *from = at; const uint32_t c = next_letter(at); if (c > ' ' && find(SMALL, c) && c != '+' && c != '(') return c >= 'a' && c <= 'z' ? std::string(1, char(c - 32)) : std::string(from, at - from); } return "#"; }
  static int shade(const std::string &name) { uint32_t n = 2166136261u; for (uint8_t c : name) n = (n ^ c) * 16777619u; return (n ^ n >> 15) >> 4 & 0xFFFF; }
};
