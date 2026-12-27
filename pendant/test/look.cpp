// Every screen as a picture, on the Mac:  look FOLDER
// PART=screens, asis, anew, monkey1 (or any number) or bench does only that part, so ../../test.sh can run them side by side; without it, all of them
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <zlib.h>
#include "../face.h"
#include "../touch.h"
#include "../gauge.h"
#include "../notices.h"
alignas(4) static uint16_t points[SIDE * SIDE];
static void flipped(uint16_t *points, int count) { for (int i = 0; i < count; i++) points[i] = __builtin_bswap16(points[i]); } // for a file: the screen wants the two bytes the other way round
static void save(const std::string &name) {
  FILE *f = fopen((name + ".ppm").c_str(), "wb");
  fprintf(f, "P6 %d %d 255\n", SIDE, SIDE);
  for (int i = 0; i < SIDE * SIDE; i++) {
    const int x = i % SIDE - MIDDLE, y = i / SIDE - MIDDLE; const uint16_t p = x * x + y * y > 233 * 233 ? 0x2124 : points[i];
    const uint8_t c[3] = {uint8_t(p >> 8 & 0xF8), uint8_t(p >> 3 & 0xFC), uint8_t(p << 3)}; fwrite(c, 1, 3, f);
  }
  fclose(f);
}
static uint16_t glass[SIDE * SIDE]; // what the screen shows when it only gets the parts that changed
static int wrong = 0;
static const char *FOUND = "finds 8\tplaces\tRamen near Alexanderplatz\t\t0\t\t0\\nCocoro Ramen\tRamen, japanese\t4.6\t1,204\tGoogle\t450 m\topen now\tfood\t\\nThe house with a rather long name\tRamen\t4.2\t\tTripadvisor\t1.1 km\t\tfood\t\\nMarubi\tNoodles\t\t\t\t1.3 km\t\tfood\t\\nTakumi Nine\tRamen\t4.4\t812\tGoogle\t1.6 km\tclosed now\tfood\t\\nCorner cup\tCoffee shop\t\t\t\t1.8 km\t\tcup\t\\nThe last one\tSushi\t\t\t\t2.4 km\t\tpin\t";
static void found(Face &f) { // what the board's chip unpacks is made up here, or read from the folder FINDS: a file with the points for each letter
  f.gives = malloc; f.jpeg = [](const uint8_t *in, size_t size, const Face::Put &put) {
    static uint8_t rgb[SIDE * SIDE * 3]; const char what = size ? char(in[size / 2]) : 0; if (isupper(what)) { static uint8_t tile[60 * 60 * 3]; const char *at = getenv("FINDS"); FILE *one = at ? fopen((std::string(at) + "/" + what + "-small.rgb").c_str(), "rb") : nullptr; if (one) { if (fread(tile, 3, 3600, one) != 3600) puts("short"); fclose(one); } else for (int i = 0; i < 3600; i++) tile[i * 3] = uint8_t(60 + what * 3 % 120), tile[i * 3 + 1] = uint8_t(i / 60 * 3), tile[i * 3 + 2] = uint8_t(i % 60 * 4); uint8_t part[16 * 16 * 3]; for (int y = 0; y < 60; y += 16) for (int x = 0; x < 60; x += 16) { const int w = std::min(16, 60 - x), h = std::min(16, 60 - y); for (int b = 0; b < h; b++) memcpy(part + b * w * 3, tile + ((y + b) * 60 + x) * 3, w * 3); if (!put(x, y, w, h, part)) return false; } return true; }
    if (!islower(what)) return false; const int high = what == 'm' || what == 'w' ? SIDE : 290; const char *folder = getenv("FINDS"); FILE *file = folder ? fopen((std::string(folder) + "/" + what + ".rgb").c_str(), "rb") : nullptr;
    if (file) { if (fread(rgb, 3, SIDE * high, file) != size_t(SIDE * high)) puts("short"); fclose(file); } else for (int i = 0; i < SIDE * high; i++) { const int x = i % SIDE, y = i / SIDE; const float left = high == SIDE ? .3f : std::min(1.f, (290 - y) / 90.f); rgb[i * 3] = uint8_t((20 + x / 4 + what) * left); rgb[i * 3 + 1] = uint8_t((90 + y / 4) * left); rgb[i * 3 + 2] = uint8_t((200 - x / 4) * left); }
    uint8_t part[16 * 16 * 3]; for (int y = 0; y < high; y += 16) for (int x = 0; x < SIDE; x += 16) { const int w = std::min(16, SIDE - x), h = std::min(16, high - y); for (int b = 0; b < h; b++) memcpy(part + b * w * 3, rgb + ((y + b) * SIDE + x) * 3, w * 3); if (!put(x, y, w, h, part)) return false; }
    return true; }; }
static void sent(const Ring &ring, const Face &f, bool all) {
  alignas(4) static uint16_t part[SIDE * 10], full[SIDE * SIDE];
  static const std::vector<Piece> whole = pieces(false, SIDE * SLICE), edge = pieces(true, SIDE * SLICE);
  static std::vector<Piece> some;
  choose(whole, edge, all ? ALL_ROWS : f.changed, f.ringMoved, some, all ? Across{} : f.across);
  for (const Piece &p : some) {
    if (p.y % 2 || p.rows % 2 || p.x0 % 2 || p.x1 % 2 || p.rows * (p.x1 - p.x0) > SIDE * 10) wrong++;
    f.paint(ring, part, p.y, p.rows, p.x0, p.x1);
    for (int y = 0; y < p.rows; y++) memcpy(glass + (p.y + y) * SIDE + p.x0, part + y * (p.x1 - p.x0), (p.x1 - p.x0) * 2);
  }
  f.paint(ring, full, 0, SIDE);
  for (int i = 0; i < SIDE * SIDE; i++) { const float x = i % SIDE - MIDDLE + .5f, y = i / SIDE - MIDDLE + .5f; if (x * x + y * y < 233.5f * 233.5f && glass[i] != full[i]) wrong++; }
  static uint16_t aside[2][SIDE * SIDE]; alignas(4) static uint16_t other[SIDE * 10]; // the same on a glass that hangs a quarter turned, either way
  for (int over = 0; over < 2; over++) {
    tiles(edge, all ? ALL_ROWS : f.changed, f.ringMoved, over, some, all ? Across{} : f.across, SIDE * 10);
    for (const Piece &p : some) {
      if (p.y % 2 || p.rows % 2 || p.x0 % 2 || p.x1 % 2 || p.rows <= 0 || p.x1 <= p.x0 || p.x0 < 0 || p.x1 > SIDE || p.y < 0 || p.y + p.rows > SIDE || p.rows * (p.x1 - p.x0) > SIDE * 10) { wrong++; continue; }
      const Piece q = turned(p, over); f.paint(ring, part, q.y, q.rows, q.x0, q.x1); turn(part, other, p, over);
      for (int y = 0; y < p.rows; y++) memcpy(aside[over] + (p.y + y) * SIDE + p.x0, other + y * (p.x1 - p.x0), (p.x1 - p.x0) * 2);
    }
    for (int i = 0; i < SIDE * SIDE; i++) { const int gx = i % SIDE, gy = i / SIDE; const float x = gx - MIDDLE + .5f, y = gy - MIDDLE + .5f; if (x * x + y * y >= 233.5f * 233.5f) continue;
      const int px = over ? gy : SIDE - 1 - gy, py = over ? SIDE - 1 - gx : gx; if (aside[over][i] != full[py * SIDE + px]) wrong++; }
  }
}
static std::vector<uint8_t> movements; // the album of figures, if FIGURE names it: the board reads it from beside the program
static const std::vector<uint8_t> &unpacked(const Album &album, int n) { static std::map<int, std::vector<uint8_t>> all; auto &one = all[n]; if (one.empty()) { const auto &is = album.one(n); one.resize(is.whole); uLongf size = is.whole; if (uncompress(one.data(), &size, album.data(n), is.packed) != Z_OK || size != is.whole || crc32(0, one.data(), size) != is.check) one.assign(1, 0); } return one; }
static void dress(Face &f) { if (f.useAlbum(movements.data(), movements.size())) f.bring = [&f](int n) { const auto &one = unpacked(f.album, n); f.shelf = one.data(); f.coming = uint32_t(n) << 24 | uint32_t(one.size()); }; }
int main(int, char **argv) {
  std::string part = getenv("PART") ? getenv("PART") : "";
  if (const char *name = getenv("FIGURE")) if (*name) if (FILE *f = fopen(name, "rb")) { fseek(f, 0, SEEK_END); movements.resize(ftell(f)); rewind(f); if (fread(movements.data(), 1, movements.size(), f) != movements.size()) movements.clear(); fclose(f); 
    if (movements.empty()) { printf("no figures in %s\n", name); return 1; } Album all; if (!all.open(movements.data(), movements.size()) || all.count() != FIGURES) { printf("the album of figures is broken\n"); return 1; } if (all.open(movements.data(), movements.size() / 2)) { printf("half an album is taken for a whole one\n"); return 1; } all.open(movements.data(), movements.size());
    if (part == "screens") for (int n = 0; n < FIGURES; n++) { const auto &one = unpacked(all, n); Figure t; if (!t.open(one.data(), one.size(), one.size()) || t.open(one.data(), one.size() / 2, one.size() / 2)) { printf("figure %d is broken\n", n); return 1; } size_t least = 0; for (size_t k = 65536; k < one.size(); k += 65536) if (t.open(one.data(), one.size(), k)) { least = k; break; } if (!least || least > 900000) { printf("figure %d stands only after %zu bytes\n", n, least); return 1; } } }
  const std::string to = std::string(argv[1]) + "/"; auto wants = [&](const char *one) { return part.empty() || part == one; };
  static Ring ring; ring.begin(malloc);
  auto paint = [&](const Face &f) { for (int y = 0; y < SIDE; y += 20) f.paint(ring, points + y * SIDE, y, std::min(20, SIDE - y)); flipped(points, SIDE * SIDE); }; // in strips, like the board
  uint32_t now = 1000;
  auto face = [&](std::initializer_list<const char *> lines) {
    Face f; dress(f); f.keepIn(malloc); f.board.battery = 80; f.board.card = 29000; f.board.cable = true;
    for (auto line : {"clock 1766591040\t0", "mood rest", "weather 9\tCloudy", "today 18:00\tCall the workshop about the hinge\\n19:30\tDinner\\n21:00\tCharge the glasses", "light 1\t62\tBedroom", "music 1\tA slow morning\tSomebody", "devices iPhone\t82\t0\t\\nGlasses\t58\t0\t\\nMac\t\t0\thelps\\nRaspberry Pi\t\t0\t51 °C"}) f.take(line, now);
    for (auto line : lines) f.take(line, now);
    f.wake(now); f.show("home");
    return f;
  };
  auto shot = [&](auto &&f, const char *name) { // the face itself: a copy would share its memory
     f.fresh = true; for (int i = 0; i < 40; i++) if (f.draw(ring, now += 33)) paint(f); f.fresh = true; f.draw(ring, now); paint(f); save(to + name); };
  if (part.rfind("monkey", 0) == 0) { // a finger and news that know nothing: whatever comes, what is on the glass is what should be there
    uint32_t dice = atoi(part.c_str() + 6); auto roll = [&](int n) { dice = dice * 1664525 + 1013904223; return int((dice >> 8) % n); }; Face f = face({}); found(f); long said = 0, longest = 0; std::map<std::string, int> kinds; f.say = [&](const std::string &w) { said++; if (w.size() > 400) longest++; kinds[w.substr(0, w.find(' '))]++; }; f.keep = [](bool on) { return on; }; f.record = [](bool on) { return on; };
    const char *LINES[] = {"later 12", "later ", "later 0", "note Call the workshop", "note ", "note A longer message that needs more than one line, and then some", "today 14:14\tCall\t21\\n14:15\tWater the plants\t22\\nMon 08:00\tDinner\t23", "today 18:00\tCall", "today ", "today \t\t\\n\\n\t", "today 99:99\tOdd\t7", "ideas Plan tomorrow\\nPlay", "ideas ", "mood thinking", "mood speaking", "mood listening", "mood done", "mood rest", "answer One.\\nTwo.\\nThree.", "answer ", "ask 7\tDelete?\ta", "ask ", "lamps Room\t1\t62\t#ffd9a0\\nDesk\t1\t40\t#a028ff\\nShelf\t0\t10\t#14ff78", "light 1\t62\tWarm\t#ffb866", "music 1\tSong\tSomebody", "chats Pendant\tBash\tworking\tc1", "chat c1\tPendant\tdone\tReady.", "weather 9\tCloudy", "zz", "later"};
    int bad = 0, first = -1; const int MOST = 12000; static Ring mine; mine.begin(malloc); bool begun = false; memset(glass, 0, sizeof glass);
    for (int i = 0; i < MOST; i++) { now += 8 + roll(30); if (!roll(1500)) now += roll(700000); if (!roll(30)) f.take(LINES[roll(sizeof LINES / sizeof *LINES)], now); if (!roll(60)) { char c[40]; snprintf(c, sizeof c, "clock %d\t0", 1790000000 + int(now / 1000)); f.take(c, now); }
      static float x = 233, y = 233; static bool down = false; if (down) { x += roll(41) - 20; y += roll(41) - 20; if (!roll(12)) down = false; f.touch(x, y, down, now); } else if (!roll(7)) { down = true; x = roll(466); y = roll(466); f.touch(x, y, true, now); }
      if (!roll(300)) { f.key(true, now); now += roll(900); f.key(false, now); } if (!roll(500)) f.sleepNow(now); if (!roll(400)) f.tilt((roll(200) - 100) / 60.f, (roll(200) - 100) / 60.f, (roll(200) - 100) / 60.f, now); if (!roll(700)) f.board.power = !f.board.power; if (!roll(900)) f.board.pocket = !f.board.pocket;
      if (!roll(250)) { static const char *P[] = {"home", "today", "timer", "maps", "moods", "settings", "light", "music", "claude", "record", "apps", "mouse", "messages"}; f.show(P[roll(13)]); }
      if (!roll(150)) { f.take(LINES[0], now); f.take(LINES[roll(2) ? 3 : 5], now); } if (!roll(150)) { f.show("today"); f.take(LINES[6], now); f.take(LINES[11], now); }
      if (!roll(120)) { static const char *T[] = {"texts ok\\n1\tAnna\tSee you at 3\t14:20\t2\t0\\n2\tBook club\tBen: Who has it?\t13:02\t0\t1\\n3\tCarla\t\tMon\t0\t0\\n4\tDan\tYes\tMon\t0\t0\\n5\tEve\tNo\tSun\t0\t0\\n6\tFinn\tOh\tSun\t1\t0", "texts away", "texts link", "texts ", "text 1\tAnna\t0\\n0\tAnna\t14:01\tHello there\\n1\t\t14:02\tHi\\n0\tAnna\t14:20\tSee you at 3, at the usual place, and please bring the charger with you\\n0\tAnna\t14:20\tOk?\\n1\t\t14:21\tYes, of course. I shall be there a bit earlier\\n0\tAnna\t14:25\tGood", "text 2\tBook club\t1\\n0\tBen\t13:02\tWho has it?\\n0\tCarla\t13:02\tMe", "text ", "text 9", "unread 3", "unread 0", "quick Yes\\nNo\\nOn my way\\nCall you later\\nThanks\\nOk\\nSee you", "quick ", "arrived 1\tAnna", "arrived \t", "arrived"}; const int n = roll(15); f.take(T[n], now); if (n < 6) f.show("messages"); }
      if (!roll(140)) { static const char *W[] = {FOUND, "finds 9\tmap\tHere\t\t5\t1\t3", "finds 8\tway\tTurn left\t850 m\t6\t1\t4\\nOne\tRamen\t\t\t\t1 km\t\tfood\t", "finds 0\tnone\tNo answer", "finds 11\tthing\t\t\t6\t1\t5\\nA tree\tGreen\t\t\tWikipedia\t\t\t\t", "pic 8 0 0 1 YWFhYWFhYWFhYWFh", "pic 8 1 0 1 YmJiYmJiYmJi", "pic 8 2 0 0 -", "pic 5 9 0 1 bW1tbW1tbW1t", "pic 6 9 0 2 d3d3", "pic 6 9 1 2 d3d3d3d3", "pic 11 0 0 1 dHR0dHR0", "pic 8 0 0 1 AAAA", "pic 8 10 0 1 QUFBQUFBQUFB", "pic 8 12 0 0 -", "pic 8 15 0 1 QkJCQkJCQkJC", "pic 8 5 0 1 YmJiYmJiYmJi"}; f.take(W[roll(17)], now); if (!roll(2)) f.take(W[5 + roll(12)], now); }
      if (!roll(500)) f.callComes(roll(3), "Anna", roll(2), roll(2), now); if (!roll(400)) f.wrote(roll(2) ? "whatsapp" : "com.apple.MobileSMS", "", roll(2) ? "Anna" : "", "Are you there?", now);
      if (!down && !roll(12)) { static const int B[][2] = {{145,340},{321,340},{233,212},{233,270},{233,328},{233,233},{60,233},{410,233},{233,412},{233,342}}; const auto &b = B[roll(10)]; for (int k = roll(3) ? 1 : 2; k; k--) { f.touch(b[0], b[1], true, now += 90); f.touch(b[0], b[1], false, now += 60); } }
      if (f.draw(mine, now)) { const int before = wrong; sent(mine, f, !begun); begun = true; if (wrong != before) { bad++; if (first < 0) { first = i; printf("step %d: %d points, %s\n", i, wrong - before, f.over_().c_str()); } } } }
    printf("by chance %s: %d steps, %ld wishes, %ld too long, %d pictures wrong\n", part.c_str() + 6, MOST, said, longest, bad); for (auto need : {"later", "done", "seen", "light", "text", "find"}) if (!kinds[need]) { printf("it never came to: %s\n", need); bad++; } return bad || longest; }
  if (part.empty() || part == "sways") { // in a hand that moves, while it wakes, listens, thinks and speaks, and while the next one rolls in: only what changed is sent, and nothing old stays on the glass
    static Ring mine; mine.begin(malloc); int bad = 0, drew = 0; memset(glass, 0, sizeof glass); bool begun = false;
    for (int who : {ECLIPSE, 1, 2}) { Face f = face({}); f.choice.soul = who; f.show("home"); float x = 0;
      for (int i = 0; i < 700; i++) { now += 12 + i % 23; f.board.loud = .05f + .05f * sinf(i * .21f); if (i % 3 == 0) f.tilt(-.9f + .1f * sinf(i * .05f), .5f * sinf(i * .11f), .4f * cosf(i * .07f), now);
        if (i % 130 == 60) f.take(i < 130 ? "mood listening" : i < 260 ? "mood thinking" : i < 390 ? "mood speaking" : "mood rest", now);
        if (i > 420) { const int at = (i - 420) % 56; if (i == 421 || i == 424) f.touch(233, 233, true, now); else if (i == 423 || i == 426) f.touch(233, 233, false, now); else if (i > 440) { if (at < 14) x = 330 - at * 14, f.touch(x, 233, true, now); else if (at == 14) f.touch(x, 233, false, now); } }
        if (f.draw(mine, now)) { drew++; const int before = wrong; sent(mine, f, !begun); begun = true; if (wrong != before && !bad++) printf("%s, step %d: %d points wrong\n", ALL_SOULS[who].key, i, wrong - before); } } }
    printf("in a moving hand: %d pictures, %d wrong\n", drew, bad); if (part == "sways") return bad > 0; }
  if (wants("screens")) {
    { // writing never crosses the line that the glass reads: whatever part goes out, whenever it may begin
      const std::vector<Piece> whole = pieces(false, SIDE * SLICE), edge = pieces(true, SIDE * SLICE); std::vector<Piece> some; int seen = 0, none = 0;
      for (int k = 0; k < 400; k++) {
        const int a = rand() % 400, b = rand() % 400; some.resize(choose(whole, edge, rows_between(a, a + 20 + rand() % 60) | rows_between(b, b + 30), k & 2, some, k & 4 ? Across{60, 406} : Across{}));
        const bool side = k % 3 == 2; if (side) some.resize(tiles(edge, k % 9 == 2 ? ALL_ROWS : rows_between(a, a + 20 + rand() % 60) | rows_between(b, b + 30), true, k & 1, some, k & 4 ? Across{60, 406} : Across{}, SIDE * SLICE));
        const bool over = !side && k & 1; float all = 0; for (auto &p : some) all += p.rows * (p.x1 - p.x0);
        const float took = all * .1f / 16667 * (1 + (k % 5) * .1f); const Race safe = race(some, took, over); if (safe.to <= safe.from) { none++; continue; }
        for (float at = safe.from + 1e-3f; at < safe.to - 1e-3f; at += .02f) { float sent = 0; int lap = 99;
          for (size_t n = 0; n < some.size(); n++) { const Piece &p = some[over ? some.size() - 1 - n : n]; const float more = p.rows * (p.x1 - p.x0); const int y = over ? SIDE - p.y - p.rows : p.y;
            for (int i = 0; i <= p.rows; i++) { const int is = int(floorf(at + (sent + more * i / p.rows) / all * took - float(y + i) / SIDE)); if (lap == 99) lap = is; if (is != lap) seen++; }
            sent += more; } } }
      if (seen || none > 40) { printf("the glass shows a picture half written: %d times, no room %d\n", seen, none); wrong++; }
    }
  shot(face({}), "01-home");
  { Face f = face({}); f.show("apps"); shot(f, "24-menu"); // all icons, and what the finger is on
    for (int n : {1, 3, 5, 8}) { f.touch(0, 0, false, now += 20); f.show("apps"); f.draw(ring, now += 500); const float a = (n - 1) * 2 * float(M_PI) / 11; f.touch(MIDDLE + 170 * sinf(a), MIDDLE - 170 * cosf(a), true, now += 20); for (int i = 0; i < 25; i++) if (f.draw(ring, now += 34)) paint(f); f.fresh = true; f.draw(ring, now += 34); paint(f); save(to + "24-on-" + char('0' + n)); }
    if (!movements.empty()) { f.touch(0, 0, false, now += 20); f.show("apps"); std::map<int, int> seen; for (int i = 0; i < 400; i++) { f.draw(ring, now += 34); seen[f.stands()]++; } if (seen.size() < 8) { printf("in the menu it does not look around: %zu pictures\n", seen.size()); wrong++; } }
    f.touch(0, 0, false, now += 20); f.show("apps"); f.draw(ring, now += 500); f.touch(MIDDLE, MIDDLE, true, now += 20); f.touch(MIDDLE, MIDDLE, false, now += 60); f.draw(ring, now += 34); if (f.apps || f.where()) { printf("a tap on Cauta does not lead home\n"); wrong++; } }
  if (!movements.empty()) { // it goes from one thing to the next without a jump, and answers at once
    Face f = face({}); for (int i = 0; i < 60; i++) if (f.draw(ring, now += 34)) paint(f);
    f.take("mood listening", now); int n = 0; while (f.acts().find("plays=5") == std::string::npos && n < 60) { f.draw(ring, now += 34); n++; } if (n > 12) { printf("it needs %d pictures to listen\n", n); wrong++; }
    f.take("mood rest", now); for (n = 0; f.acts().find("plays=5") != std::string::npos && n < 60; n++) f.draw(ring, now += 34); if (n > 12) { printf("it needs %d pictures to rest\n", n); wrong++; }
    int most = 0; for (int i = 0; i < 40; i++) { f.tilt(.3f, i & 1 ? 1.1f : -1.1f, .6f, now); if (f.draw(ring, now += 34)) paint(f); most = std::max(most, abs(atoi(f.acts().c_str() + f.acts().find("lean=") + 5))); } if (most < 2 || most > 40) { printf("shaken it leans by %d points\n", most); wrong++; } }
  { // it never comes over a page or the menu: not after a while, not when it hangs, not with an answer that comes late
    Face f = face({}); f.board.power = true; auto wait = [&](int ms, float up) { for (int i = 0; i < ms; i += 100) { f.take("clock 1790000000\t0", now); f.tilt(up, .1f, up > .5f ? .1f : .98f, now); f.draw(ring, now += 100); if (f.seen()) return false; } return true; };
    for (auto name : {"apps", "today", "light", "music", "claude", "timer", "moods", "settings", "record", "messages", "mouse"}) for (float up : {.1f, .98f}) { if (up > .5f && std::string(name) == "mouse") continue; f.wake(now); f.show(name); f.draw(ring, now += 20); if (!wait(70000, up)) { printf("it comes over %s, %s\n", name, up > .5f ? "hanging" : "lying"); wrong++; } }
  }
  { Face f = face({}); f.board.power = true; f.draw(ring, now += 20); f.take("mood listening", now); f.take("heard Hello", now); f.take("mood thinking", now); f.draw(ring, now += 20); f.touch(300, 233, true, now += 300); for (int i = 0; i < 9; i++) f.touch(300 - i * 20, 233, true, now += 16); f.touch(140, 233, false, now += 16); f.draw(ring, now += 20);
    f.show("today"); for (auto line : {"answer Late.", "mood answering", "mood speaking", "mood done"}) { f.take(line, now); f.draw(ring, now += 40); if (f.seen() || !f.plain(now)) { printf("a talk that was left comes back over a page: %s\n", line); wrong++; } } }
  if (!movements.empty()) for (int n = 0; n < FIGURES; n++) { // each has its chair: it sits down when nothing happens, comes when it is wanted, falls off when it is shaken, and sleeps there
    Face f = face({}); f.board.power = true; f.choice.soul = n; auto plays = [&] { return atoi(f.acts().c_str() + f.acts().find("plays=") + 6); }; auto until = [&](int want, int most) { int i = 0; while (plays() != want && i++ < most) { f.take("clock 1790000000\t0", now); f.tilt(.1f, 0, 1, now); if (f.draw(ring, now += 34) && i % 4 == 0) paint(f); } return i; };
    auto must = [&](int want, int most, const char *what) { const int is = until(want, most); if (is >= most) { printf("%d %s: %s\n", n, what, f.acts().c_str()); wrong++; } }; const std::string to_ = to + "27-" + std::to_string(n);
    f.draw(ring, now += 34); f.draw(ring, now += 34); must(Figure::REST, 200, "does not stand"); if (f.acts().find("whole=1") == std::string::npos) { printf("%d is not there\n", n); wrong++; } must(Figure::SITS, 700, "does not sit down"); for (int i = 0; i < 600; i++) { f.take("clock 1790000000\t0", now); if (f.draw(ring, now += 34) && i % 4 == 0) paint(f); if (plays() != Figure::SITS) { printf("%d gets up although nothing happened\n", n); wrong++; break; } } save(to_ + "-sits");
    for (int i = 0; i < 14; i++) f.tilt(i & 1 ? 1.9f : -1.9f, i & 1 ? 1.6f : -1.6f, .3f, now += 40), f.draw(ring, now); must(Figure::FALLS, 12, "does not fall"); for (int i = 0; i < 12; i++) if (f.draw(ring, now += 34)) paint(f); save(to_ + "-falls"); must(Figure::REST, 300, "does not get up"); must(Figure::SITS, 700, "does not go back"); for (int i = 0; i < 70; i++) f.draw(ring, now += 34);
    f.take("mood listening", now); must(Figure::LISTENS, 45, "does not come when it is wanted"); f.take("mood rest", now); must(Figure::SLEEPS, 9000, "does not sleep"); f.touch(233, 200, true, now += 34); f.touch(233, 200, false, now += 34); f.show("home"); must(Figure::REST, 60, "does not wake up"); }
  if (!movements.empty()) { // Cauta's own sign: every part that is drawn anew must fit, in every mood, and at rest it is quiet
    Face f = face({}); f.choice.soul = ECLIPSE; f.show("home"); auto plays = [&](const char *name, int many, float loud_, std::initializer_list<const char *> lines) { for (auto line : lines) f.take(line, now); int drawn = 0; for (int i = 0; i < many; i++) { f.board.loud = loud_ * (1 + sinf(i * .4f)); f.take("clock 1790000000\t0", now); f.tilt(.98f, .1f * sinf(i / 9.f) * (loud_ > 0), .1f, now); if (f.draw(ring, now += 34)) drawn++, sent(ring, f, i == 0); } shot(f, (std::string("33-") + name).c_str()); return drawn; };
    plays("wakes", 3, 0, {}); plays("rests", 120, 0, {}); plays("listens", 60, .05f, {"mood listening", "heard What do we do tonight"}); plays("thinks", 60, 0, {"mood thinking"}); plays("speaks", 60, .06f, {"answer Well, listen.", "mood speaking"}); plays("again", 60, 0, {"mood rest"}); plays("asks", 50, 0, {"ask 3\tSend it?\tDraft"}); f.take("ask ", now);
    if (wrong) printf("the eclipse: %d points wrong\n", wrong); Face g = face({}); g.choice.soul = ECLIPSE; g.show("apps"); for (int i = 0; i < 90; i++) if (g.draw(ring, now += 34)) sent(ring, g, i == 0); shot(g, "33-menu"); g.show("moods"); g.draw(ring, now += 34); shot(g, "33-moods"); g.show("maps"); for (int i = 0; i < 90; i++) if (g.draw(ring, now += 34)) sent(ring, g, i == 0); shot(g, "33-breathes"); }
  for (auto name : {"today", "light", "music", "record", "timer", "moods"}) { Face f = face({}); f.show(name); shot(f, (std::string("02-") + name).c_str()); }
  { // Messages: the list, a chat, an answer typed, spoken or ready made, and what comes while it lies there
    const char *LIST = "texts ok\\n1\tAnna\tSee you at three then\t14:20\t2\t0\\n2\tBook club\tBen: Who has the book now?\t13:02\t5\t1\\n3\tCarla\tYou: Thank you so much\t11:40\t0\t0\\n4\tDaniel Hoffmann\t[photo]\tFri\t0\t0\\n5\tEve\tIt works again\tFri\t0\t0\\n6\tFinn\tYou: Good night\tThu\t0\t0";
    const char *CHAT = "text 1\tAnna\t0\\n0\tAnna\t13:05\tAre we still on for today?\\n1\t\t13:05\tYes! Shall we take the train or the bus?\\n0\tAnna\t14:20\tThe train, it is much faster\\n0\tAnna\t14:20\tSee you at three then";
    Face f = face({"quick On my way\\nYes\\nNo, sorry\\nCall you later\\nThank you"}); std::string said; f.say = [&](const std::string &w) { if (w.compare(0, 4, "eyes")) said += w + ";"; }; f.draw(ring, now += 20); std::string picked; f.picksUp = [&](uint32_t id, bool yes) { picked += std::to_string(id) + (yes ? "+" : "-"); return true; };
    auto tap = [&](float x, float y) { f.touch(x, y, true, now += 500); f.draw(ring, now += 20); f.touch(x, y, false, now += 60); f.draw(ring, now += 20); };
    auto drag = [&](float x0, float y0, float x1, float y1) { now += 500; for (int i = 0; i <= 10; i++) { f.touch(x0 + (x1 - x0) * i / 10, y0 + (y1 - y0) * i / 10, true, now += 16); f.draw(ring, now); } f.touch(x1, y1, false, now += 16); for (int i = 0; i < 60; i++) f.draw(ring, now += 34); };
    auto want = [&](const char *what, const std::string &is, const std::string &must) { if (is != must) { printf("messages, %s: '%s', not '%s'\n", what, is.c_str(), must.c_str()); wrong++; } }; auto num = [](float v) { return std::to_string(int(v)); };
    f.show("messages"); f.draw(ring, now += 20); shot(f, "28-waits"); f.take("texts link", now); shot(f, "28-link"); f.take(LIST, now); shot(f, "28-list"); f.take("unread 2", now);
    drag(233, 330, 233, 180); if (f.peek().scroll < 60) { printf("the list does not move: %.0f\n", f.peek().scroll); wrong++; } if (f.where() != 11) { printf("moving the list leaves it\n"); wrong++; } shot(f, "28-list-moved"); drag(233, 180, 233, 330); drag(233, 180, 233, 330); want("back at the top", num(f.peek().scroll), "0");
    said.clear(); tap(233, 120); want("a row opens", said, "text open 1;"); f.take(CHAT, now); shot(f, "28-chat"); f.take("text 2\tBook club\t1\\n0\tBen\t13:02\tNot this one", now); want("another one's words stay out", num(f.peek().texts.said.size()), "4");
    said.clear(); tap(351, 374); want("the keyboard", f.held().find("typing") == std::string::npos ? "no" : "yes", "yes"); shot(f, "28-type"); f.take("typed I am on my way and I bring the charger with me", now); shot(f, "28-typed"); tap(336, 361); f.draw(ring, now += 20); if (said.find("text say 1 I am on my way and I bring the charger with me;") == std::string::npos) { printf("it is not sent: %s\n", said.c_str()); wrong++; }
    want("it is there at once", num(f.peek().texts.said.size()), "5"); if (f.typing) tap(233, 50); f.draw(ring, now += 20); shot(f, "28-sent");
    said.clear(); tap(273, 408); shot(f, "28-quick"); tap(233, 126); want("a ready answer does not go by itself", said, ""); want("it is in the field", f.peek().typed, "On my way"); tap(336, 361); if (said.find("text say 1 On my way;") == std::string::npos) { printf("a ready answer is not sent: %s\n", said.c_str()); wrong++; } if (f.typing) tap(233, 50);
    said.clear(); f.touch(233, 230, true, now += 500); for (int i = 0; i < 60; i++) f.draw(ring, now += 16); want("holding speaks", f.talking && f.typing ? "yes" : "no", "yes"); f.touch(233, 230, false, now += 20); f.take("typed Hello", now); if (said.find("talk type") == std::string::npos || said.find("text say") != std::string::npos) { printf("spoken words: %s\n", said.c_str()); wrong++; } want("they wait", f.peek().typed, "Hello"); shot(f, "28-spoken"); tap(233, 50);
    now += 3000; said.clear(); drag(330, 230, 130, 230); want("a swipe goes back to the list", said, "text list;"); want("still messages", num(f.where()), "11"); drag(330, 230, 130, 230); if (f.where() == 11 && !f.apps) { printf("a second swipe does not leave\n"); wrong++; }
    f.show("messages"); f.take(LIST, now); f.draw(ring, now += 20); tap(233, 200); want("the second row", f.peek().texts.open, "2"); f.take("text 2\tBook club\t1\\n0\tBen\t12:58\tWho has the book now?\\n0\tCarla\t13:01\tI think Eve took it last time\\n0\tBen\t13:02\tEve?", now); shot(f, "28-group");
    f.show("home"); f.draw(ring, now += 20); f.take("unread 3", now); shot(f, "28-home"); f.show("apps"); shot(f, "28-menu"); f.show("home"); f.draw(ring, now += 20);
    said.clear(); f.take("arrived 1\tAnna", now); shot(f, "28-arrived"); want("a card", f.peek().mail.at ? "yes" : "no", "yes"); tap(321, 340); want("read it", said, "text open 1;"); want("in its chat", f.peek().texts.open, "1"); said.clear(); f.sleepNow(now); for (int i = 0; i < 5; i++) f.draw(ring, now += 40); want("in the dark nobody reads", said, "text close;"); said.clear(); f.wake(now); f.draw(ring, now += 40); if (f.where() == 11) want("and now again", said, "text open 1;"); else { f.show("messages"); f.draw(ring, now += 20); tap(233, 120); }
    f.take("arrived 1\tAnna", now); want("not over its own chat", f.peek().mail.at ? "yes" : "no", "no"); f.show("light"); f.draw(ring, now += 20); f.take("arrived 3\tCarla", now); want("not over a page in use", f.peek().mail.at ? "yes" : "no", "no"); f.show("home"); f.draw(ring, now += 20); f.wrote("com.apple.MobileSMS", "", "Carla", "Your parcel is here", now); want("a text", f.peek().mail.name, "Carla"); for (int i = 0; i < 300; i++) f.draw(ring, now += 40); want("it goes by itself", f.peek().mail.at ? "yes" : "no", "no");
    f.wrote("com.apple.MobileSMS", "", "Carla", "Your parcel is here", now); tap(321, 340); shot(f, "28-sms"); drag(330, 230, 130, 230); f.show("home"); f.draw(ring, now += 20); f.choice.tells = false; f.take("arrived 3\tCarla", now); want("switched off", f.peek().mail.at ? "yes" : "no", "no"); f.choice.tells = true;
    f.show("light"); f.draw(ring, now += 20); f.callComes(7, "Anna", true, true, now); shot(f, "28-call"); tap(233, 180); want("beside the buttons nothing", picked, ""); tap(320, 340); want("answered", picked, "7+"); want("the card is gone", f.peek().call.id ? "yes" : "no", "no"); f.callComes(8, "Anna", true, true, now); f.draw(ring, now += 20); tap(146, 340); want("declined", picked, "7+8-"); f.callComes(9, "Anna", true, true, now); f.callComes(0, "", 0, 0, now); want("it stopped ringing", f.peek().call.id ? "yes" : "no", "no");
    f.callComes(10, "Anna", false, true, now); f.draw(ring, now += 20); tap(320, 340); want("what the phone does not offer", picked, "7+8-"); f.callComes(0, "", 0, 0, now); }
  { // a key that is stuck, and a finger that forgot itself: the microphones close once, and stay closed until it is lifted
    for (int how : {0, 1, 2}) { Face f = face({}); std::string said; f.say = [&](const std::string &w) { if (w.rfind("talk", 0) == 0) said += w + ";"; }; f.draw(ring, now += 20);
      const uint32_t from = now; uint32_t shut = 0; if (how == 2) f.touch(MIDDLE, 200, true, now); else f.key(true, now);
      while (now - from < 200000) { if (how == 1 && now - from < 30000) f.voiceCame = now; if (how == 2) f.touch(MIDDLE, 200, true, now); f.draw(ring, now += 34); if (!f.talking && !said.empty() && said != "talk 1;" && !shut) shut = now - from; }
      const uint32_t least = how == 0 ? 12000 : how == 1 ? 41000 : 60000; if (said != "talk 1;talk 0;" || f.talking || shut < least || shut > least + 2000) { printf("stuck %d: %s after %u ms\n", how, said.c_str(), shut); wrong++; }
      if (how == 2) f.touch(MIDDLE, 200, false, now += 20); else f.key(false, now += 20); f.take("mood rest", now); f.draw(ring, now += 9000); said.clear(); f.key(true, now += 900); for (int i = 0; i < 20; i++) f.draw(ring, now += 34); if (said != "talk 1;") { printf("after it was stuck the key does nothing: %s\n", said.c_str()); wrong++; } } }
  { // the voice comes out of the earphones: the mouth moves, and the words are not put on the glass as if nobody could hear them
    for (bool there : {true, false}) { Face f = face({}); f.choice.loud = 0; if (there) f.take("elsewhere 1", now); f.draw(ring, now += 20); f.take("mood answering", now); f.take("answer Nine degrees. Take a coat.", now); f.take("saying Nine degrees.", now); f.take("mood speaking", now); float most = 0; for (int i = 0; i < 90; i++) { f.board.loud = f.mouthing(now); most = std::max(most, f.board.loud); f.draw(ring, now += 34); }
      if ((most > .03f) != there || f.voiced() != there) { printf("earphones %d: mouth %.3f, speaks %d\n", there, most, f.voiced()); wrong++; } } }
  { // what the iPhone says, in its own packets
    Notices n; auto want = [&](const char *what, bool is) { if (!is) { printf("notices: %s\n", what); wrong++; } }; auto from = [&](int event, int flags, int kind, int uid) { const uint8_t in[8] = {uint8_t(event), uint8_t(flags), uint8_t(kind), 1, uint8_t(uid), 0, 0, 1}; return n.source(in, 8); };
    auto answer = [&](int uid, std::vector<std::string> words, size_t piece) { std::string all = std::string("\0", 1) + char(uid) + std::string("\0\0\1", 3); int id[] = {0, 1, 2, 3}; words.insert(words.begin() + 2, words[0] == "net.whatsapp.WhatsApp" ? "" : "Below"); for (int i = 0; i < 4; i++) { all += char(id[i]); all += char(words[i].size() & 255); all += char(words[i].size() >> 8); all += words[i]; } bool is = false; for (size_t at = 0; at < all.size(); at += piece) is |= n.data((const uint8_t *)all.data() + at, std::min(piece, all.size() - at)); return is; };
    want("a call", from(0, 24, 1, 5)); uint8_t out[32]; want("what is asked", n.ask(out) == 15 && out[0] == 0 && out[1] == 5 && out[4] == 1); want("in pieces", answer(5, {"com.apple.mobilephone", "\xE2\x81\xA8" "Anna\xE2\x81\xA9", ""}, 7)); want("its name", n.ringing.name == "Anna" && n.ringing.uid == 0x01000005 && n.ringing.yes && n.ringing.no);
    want("a message waits for the call", !from(0, 0, 4, 6)); want("answer it", Notices::act(n.ringing.uid, true, out) == 6 && out[0] == 2 && out[5] == 0); want("gone", !from(2, 0, 1, 5) && !n.ringing.uid); want("silent", !from(0, 1, 4, 7)); want("from before", !from(0, 4, 4, 7)); want("changed", !from(1, 0, 4, 7));
    want("a message", from(0, 0, 4, 8) && answer(8, {"net.whatsapp.WhatsApp", "Anna", "Half a letter \xC3"}, 200) && n.arrived.words == "Half a letter " && n.arrived.group.empty() && Notices::whatsapp(n.arrived)); want("another app", from(0, 0, 4, 9) && !answer(9, {"com.example.game", "Play", "Now"}, 20) && n.many == 1); want("a wrong number", from(0, 0, 4, 10) && !answer(11, {"net.whatsapp.WhatsApp", "A", "B"}, 200)); want("too short", !n.source(out, 3)); }
  { // the keyboard
    Face f = face({"chat c1\tPendant\tdone\tReady."}); std::string said; f.say = [&](const std::string &w) { said += w + ";"; }; f.show("claude"); f.draw(ring, now += 20);
    auto tap = [&](float x, float y) { f.touch(x, y, true, now += 500); f.draw(ring, now += 20); f.touch(x, y, false, now += 60); f.draw(ring, now += 20); };
    tap(277, 366); if (f.held().find("typing") == std::string::npos) { printf("no keyboard\n"); wrong++; } shot(f, "16-keyboard");
    said.clear(); tap(64, 302); shot(f, "16-shift"); tap(233 - 1.5f * 42.5f, 184); // shift, then the fourth key
    tap(233 - 4.5f * 42.5f, 184); tap(402, 302); tap(233 + 1.5f * 42.5f, 184); tap(224, 361); tap(118, 361); shot(f, "16-signs"); tap(233 - 4.5f * 42.5f, 184); tap(224, 361);
    f.touch(233, 184, true, now += 400); f.draw(ring, now += 20); f.touch(233 - 2 * 44, 243, true, now += 60); shot(f, "16-pressed"); f.touch(233 - 2 * 44, 243, false, now += 40);
    f.touch(233, 113, true, now += 400); for (int i = 0; i < 40; i++) f.draw(ring, now += 16); const bool speaks = f.talking; shot(f, "16-speaks"); f.touch(233, 113, false, now += 20); f.take("typed in Delhi", now); shot(f, "16-typed");
    tap(336, 361);
    if (!speaks || said != "talk type;talk 0;claude say c1 Ru 1 d in Delhi;") { printf("typing failed: %d %s\n", speaks, said.c_str()); wrong++; } }
  { // fingers on the keyboard: the chip has news every 12 ms, the board asks every 6, some news is lost, a lift trembles
    Face f = face({"chat c1\tPendant\tdone\tReady."}); f.show("claude"); f.draw(ring, now += 20);
    auto tap = [&](float x, float y) { f.touch(x, y, true, now += 500); f.touch(x, y, false, now += 60); f.draw(ring, now += 20); };
    tap(277, 366); std::string sent; f.say = [&](const std::string &w) { if (w.compare(0, 4, "eyes")) sent += w; };
    Fingers fingers; std::string want;
    for (int n = 0; n < 200; n++) {
      const bool twice = n % 5 == 4; // some letters are really typed twice, quickly
      for (int times = 0; times <= twice; times++) {
        const int hold = 60 + n * 37 % 400; now += times ? 90 : 160;
        for (int t = 0; t < hold + 90; t += 6) {
          now += 6; const bool on = t < hold && !(t > hold - 24 && t < hold - 12); // just before the end it is off for a moment
          const int said = t % 12 || (n * 7 + t) % 60 == 0 ? -1 : t < hold || t < hold + 24 ? on : -1; const float x = 233 + 1.5f * 42.5f;
          const auto is = fingers.feel(said, now);
          if (is == Fingers::TOUCHES) f.touch(x, 184, true, now); else if (is == Fingers::LIFTED) f.touch(x, 184, false, now);
        }
        want += 'u';
      }
    }
    tap(336, 361); const std::string got = sent.substr(std::min<size_t>(14, sent.size()));
    if (got != want) { printf("typed %zu letters, wanted %zu\n", got.size(), want.size()); wrong++; } else printf("%zu letters typed, none twice\n", got.size()); }
  { // how it is held
    Face f = face({}); std::string said; f.board.power = false; f.choice.stay = 20; f.wake(now); f.say = [&](const std::string &w) { if (w.compare(0, 4, "eyes")) said += w + ";"; };
    auto hold = [&](float up, float right, float front, int ms) { for (int i = 0; i < ms; i += 40) { f.tilt(up, right, front, now += 40); f.draw(ring, now); } };
    auto is = [&](const char *want, const char *when) { if (f.held() != want) { printf("%s: it is '%s', not '%s'\n", when, f.held().c_str(), want); wrong++; } };
    hold(0, 0, 1, 1000); is("", "lying"); hold(.98f, .1f, .1f, 1000); is("hangs ", "just hung up"); hold(.98f, .1f, .1f, 25000); is("hangs faces ", "hanging");
    if (f.brightness(now)) { printf("it shines while nobody needs it\n"); wrong++; }
    hold(.1f, 0, .98f, 800); is("over ", "lifted flat"); if (!f.brightness(now)) { printf("lifting does not wake it\n"); wrong++; } hold(-.6f, 0, .75f, 1000); is("over ", "lifted to the face");
    hold(.98f, 0, .1f, 1500); is("hangs ", "let go"); f.board.power = true; f.wake(now); hold(.98f, 0, .1f, 25000); is("hangs faces ", "hanging on the cable");
    f.touch(233, 222, true, now += 20); f.touch(233, 222, false, now += 60); hold(.98f, 0, .1f, 200); is("hangs ", "touched"); if (!said.empty()) { printf("a touch on the eyes pressed something: %s\n", said.c_str()); wrong++; }
    { // hung with another side up it turns its picture, after a while, and only then
      Face h = face({}); int told = -1, n = 0; h.topped = [&](int one) { told = one; n++; }; auto hold = [&](float up, float right, float front, int ms) { for (int i = 0; i < ms; i += 40) { h.tilt(up, right, front, now += 40); h.draw(ring, now); } };
      auto must = [&](int top, const char *held, const char *what) { if (h.top != top || h.held() != held) { printf("%s: top %d, %s\n", what, h.top, h.held().c_str()); wrong++; } };
      hold(.98f, 0, .1f, 7000); must(0, "hangs faces ", "hung as always"); hold(0, -.98f, .1f, 3000); if (h.top) { printf("it turns too early\n"); wrong++; } hold(.98f, 0, .1f, 1000); hold(0, -.98f, .1f, 3000); if (h.top) { printf("it adds up what is not one\n"); wrong++; }
      hold(0, -.98f, .1f, 9000); must(1, "side hangs faces ", "the USB port up"); if (told != 1 || n != 1) { printf("it does not keep that\n"); wrong++; } h.take("clock 1790000000\t0", now); shot(h, "22-side");
      for (auto &at : {std::array<float, 4>{0, 232, 233, 0}, {232, 0, 465, 232}, {465, 232, 232, 465}, {100, 30, 435, 100}}) { float x = at[0], y = at[1]; h.spot(x, y); if (fabsf(x - at[2]) > 1 || fabsf(y - at[3]) > 1) { printf("a finger at %.0f %.0f lands at %.0f %.0f\n", at[0], at[1], x, y); wrong++; } }
      hold(0, .6f, .75f, 1000); must(1, "side over ", "lifted to the face"); { float x = 0, y = 232; h.spot(x, y); if (fabsf(x - 232) > 1 || y < 464) { printf("over, a finger at the top lands at %.0f %.0f\n", x, y); wrong++; } }
      hold(0, -.98f, .1f, 4000); must(1, "side hangs faces ", "let go again"); hold(0, 0, 1, 20000); if (h.top != 1) { printf("flat it forgets\n"); wrong++; }
      hold(0, .98f, .1f, 9000); must(3, "side3 hangs faces ", "the other side up"); if (!h.flips()) { printf("that one is not flipped\n"); wrong++; } h.turnsItself = false; hold(.98f, 0, .1f, 9000); if (h.top != 3) { printf("told to stay, it turns\n"); wrong++; } h.turnsItself = true; hold(.98f, 0, .1f, 9000); must(0, "hangs faces ", "back to the first case"); }
    Face g = face({}); g.board.power = true; for (int i = 0; i < 2000; i++) g.tilt(.5f * sinf(i / 9.f) * .4f - .2f, .1f, .95f, now += 40); if (g.held() != "") { printf("on the desk it became: %s\n", g.held().c_str()); wrong++; }
    hold(.98f, 0, .1f, 25000); f.take("ask 12\tDelete 3 files?\tDraft.pages", now); shot(f, "17-asks"); f.take("ask ", now); f.take("mood listening", now); f.board.loud = .05f; shot(f, "17-listens"); f.board.loud = 0; f.take("mood thinking", now); shot(f, "17-thinks");
    f.take("answer Something private", now); f.take("mood speaking", now); f.board.loud = .03f; shot(f, "17-speaks"); f.board.loud = 0; f.take("mood done", now); shot(f, "17-done"); f.take("mood rest", now); shot(f, "17-rest"); now += 2600 - now % 2600 + 1200; for (int i = 0; i < 60; i++) f.draw(ring, now += 33); shot(f, "17-looks"); }
  { Face g = face({}); now += 40000; g.touch(233, 440, true, now); g.touch(233, 440, false, now += 50); shot(g, "01-gap"); }
  { // on the desk: left alone on its first page it is company, a touch brings the page back and presses nothing, and what it has to say is shown in words
    Face f = face({}); std::string said; f.board.power = true; f.show("home"); f.wake(now); f.say = [&](const std::string &w) { if (w.compare(0, 4, "eyes")) said += w + ";"; };
    auto wait = [&](int ms) { for (int i = 0; i < ms; i += 500) { f.take("mood rest", now); f.draw(ring, now += 500); } };
    f.draw(ring, now += 20); if ((f.held() == "company ")) { printf("no page to begin with\n"); wrong++; }
    wait(22000); if (!(f.held() == "company ")) { printf("no company on the desk\n"); wrong++; } shot(f, "19-desk");
    f.touch(233, 292, true, now += 20); f.draw(ring, now += 20); f.touch(233, 292, false, now += 60); f.draw(ring, now += 20); if ((f.held() == "company ") || !said.empty()) { printf("a touch on the face: %s\n", said.c_str()); wrong++; }
    wait(22000); f.take("ask 3\tSend it?\tDraft", now); f.draw(ring, now += 20); if ((f.held() == "company ")) { printf("the face hides a question on the desk\n"); wrong++; } f.take("ask ", now);
    wait(300000); shot(f, "19-sleepy"); f.touch(233, 233, true, now += 20); f.touch(233, 233, false, now += 60); f.show("light"); f.draw(ring, now += 20); if ((f.held() == "company ")) { printf("it covers a page that was chosen\n"); wrong++; } }
  { // hand, chain and dock; what shakes; the head while there are no words yet
    Face f = face({}); std::string did, shook; f.say = [&](const std::string &w) { if (w.rfind("eyes", 0)) did += w + ";"; }; f.types = [&](const std::string &w) { did += "[" + w + "]"; }; f.obeys = [&](const std::string &w) { return w == "click"; }; f.shake = [&](int n) { shook += std::to_string(n); };
    auto turn = [&](int ms = 20) { f.take("clock 1790000000\t0", now); f.draw(ring, now += ms); }; auto is = [&](const char *want, const char *when) { if (f.held() != want) { printf("%s: it is '%s', not '%s'\n", when, f.held().c_str(), want); wrong++; } };
    f.mac = 3; turn(); f.placed(1, now); turn(); is("", "put on the chain"); f.placed(0, now += 500); turn(); is("mouse ", "taken off the chain, with its Mac here");
    f.take("typed click", now); f.take("typed click it", now); if (did != "[click it ]") { printf("spoken orders: %s\n", did.c_str()); wrong++; } did.clear();
    f.placed(2, now += 500); turn(); is("", "put on the dock"); for (int i = 0; i < 60; i++) { f.tilt(-.94f, 0, .34f, now); turn(40); } is("over company ", "on the dock, which stands on its head"); f.placed(0, now += 500); turn(); is("over ", "taken off the dock it is no mouse"); for (int i = 0; i < 20; i++) { f.tilt(0, 0, 1, now); turn(40); }
    f.mac = 0; f.placed(1, now += 500); f.placed(0, now += 500); turn(); is("", "off the chain, without a Mac");
    shook.clear(); f.take("ask 5\tSend it?\t", now); f.take("ask ", now); if (shook != "3") { printf("a question shakes %s\n", shook.c_str()); wrong++; } f.choice.buzz = false; f.take("note Hello", now); f.take("note ", now); if (shook != "3") { printf("it shakes although it is off\n"); wrong++; }
    f.take("mood listening", now); f.take("heard ", now); turn(400); f.board.loud = .05f; shot(f, "22-listens"); f.take("mood thinking", now); f.board.loud = 0; shot(f, "22-thinks"); f.take("doing Looks at your reminders", now); shot(f, "22-doing"); }
  { // the light under a finger
    Face f = face({}); f.show("music"); f.draw(ring, now += 20); paint(f); f.touch(233, 272, true, now += 20); f.draw(ring, now += 20); paint(f); save(to + "23-touched"); if ((!f.changed && movements.empty()) || f.changed == ALL_ROWS) { printf("a touch draws nothing, or everything\n"); wrong++; } f.touch(233, 272, false, now += 60); }
  { // moving about: a tap on it opens the icons, a tap opens one, and a swipe in any direction leads one step back: page, icons, Home. A finger that moves opens nothing
    Face f = face({}); std::string said; f.say = [&](const std::string &w) { said += w + ";"; }; f.board.power = false;
    auto down = [&](float x, float y) { f.touch(x, y, true, now += 16); f.draw(ring, now); }; auto up = [&](float x, float y) { f.touch(x, y, false, now += 16); f.draw(ring, now); now += 400; f.draw(ring, now); };
    auto is = [&](bool icons, const char *name, const char *when) { Face g = face({}); g.show(name); if (f.apps != icons || f.where() != g.where()) { printf("%s: icons %d, page %d\n", when, f.apps, f.where()); wrong++; } };
    const float R = movements.empty() ? 148 : 176; auto on = [&](int n) { return std::array<float, 2>{MIDDLE + R * sinf((n - 1) * 2 * float(M_PI) / 11), MIDDLE - R * cosf((n - 1) * 2 * float(M_PI) / 11)}; }; auto go = [&](int n) { down(on(n)[0], on(n)[1]); }; auto end = [&](int n) { up(on(n)[0], on(n)[1]); };
    auto swipe = [&](float x0, float y0, float x1, float y1) { for (int i = 0; i <= 10; i++) down(x0 + (x1 - x0) * i / 10, y0 + (y1 - y0) * i / 10); up(x1, y1); };
    f.show("home"); f.draw(ring, now += 20); swipe(233, 330, 233, 200); is(true, "home", "a swipe up"); shot(f, "24-apps");
    for (int n = 1; n < 11; n++) for (int to = 1; to < 11; to++) if (n != to) { f.show("apps"); f.draw(ring, now += 20); swipe(on(n)[0], on(n)[1], on(to)[0], on(to)[1]); is(false, "home", "a finger that swipes over the icons"); }
    static const char *ALL[] = {"home", "mouse", "claude", "today", "music", "light", "timer", "maps", "record", "settings", "moods", "messages"}; const float WAYS[8][4] = {{13, 209, 403, 162}, {14, 201, 455, 249}, {40, 230, 330, 233}, {440, 233, 60, 240}, {233, 40, 233, 400}, {233, 420, 240, 90}, {70, 233, 300, 233}, {330, 226, 200, 226}}; // the first two are its owner's own
    for (int n = 1; n < 11; n++) for (auto &w : WAYS) {
      if (n == 9 && fabsf(w[0] - w[2]) > 100 && (fabsf(w[1] - 126) < 30 || fabsf(w[1] - 190) < 30)) continue; // along a bar it pulls
      f.show("apps"); f.draw(ring, now += 20); go(n); end(n); is(false, ALL[n], "a tap on an icon"); said.clear(); swipe(w[0], w[1], w[2], w[3]); is(true, ALL[n], (std::string("a swipe on ") + ALL[n]).c_str()); swipe(w[0], w[1], w[2], w[3]); is(false, "home", (std::string("a second swipe on ") + ALL[n]).c_str()); if (!said.empty()) { printf("a swipe on %s did: %s\n", ALL[n], said.c_str()); wrong++; } }
    f.show("music"); f.draw(ring, now += 20); down(233, 414); up(233, 414); is(true, "music", "the small circle"); shot(f, "24-from-music"); down(233, 240); up(233, 240); is(false, "home", "the middle"); down(233, 300); up(233, 300); is(true, "home", "a tap on it");
    f.show("music"); for (int i = 0; i < 6; i++) down(20 + i * 30, 230); f.touch(170, 230, false, now += 100); f.draw(ring, now); for (int i = 6; i < 14; i++) down(20 + i * 30, 230); up(410, 230); is(true, "music", "a swipe that was lost for a moment");
    f.show("apps"); go(9); now += 700; f.draw(ring, now); end(9); is(false, "settings", "a slow finger"); f.show("apps"); f.draw(ring, now += 20); down(233, 233); now += 900; f.draw(ring, now); up(233, 233);
    for (int n = 1; n < 11; n++) { f.show(ALL[n]); f.draw(ring, now += 20); down(233, 233); for (int i = 0; i < 90; i++) f.draw(ring, now += 16); up(233, 233); } if (said.find("talk") != std::string::npos) { printf("it listens although nobody holds it: %s\n", said.c_str()); wrong++; }
    f.show("home"); f.draw(ring, now += 20); said.clear(); down(40, 233); for (int i = 0; i < 90; i++) f.draw(ring, now += 16); up(40, 233); if (said.find("talk") != std::string::npos) { printf("a finger at the edge talks\n"); wrong++; }
    for (int n = 1; n < 11; n++) { f.show(ALL[n]); f.draw(ring, now += 20); f.key(true, now += 900); f.draw(ring, now += 80); f.key(false, now); is(false, "home", "the side key"); } said.clear();
    f.show("home"); f.take("note Something came.", now); f.draw(ring, now += 20); down(300, 200); up(300, 200); is(false, "home", "a touch on a message"); if (f.over_().find("note") != std::string::npos || said != "seen;") { printf("a message stays: %s\n", said.c_str()); wrong++; } said.clear();
    f.take("ask claude:1\tClaude asks: Bash?\tls", now); f.draw(ring, now += 20); swipe(13, 209, 403, 162); if (f.over_().find("question") != std::string::npos || !said.empty()) { printf("a question is not put aside: %s\n", said.c_str()); wrong++; }
    f.take("mood thinking", now); f.draw(ring, now += 20); f.take("mood rest", now); f.draw(ring, now += 20); shot(f, "24-nothing-heard"); if (f.over_().find("note") != std::string::npos) { printf("nothing heard makes a message\n"); wrong++; } }
  { // the brightness is what was chosen, on the battery too, in strong colours for as long as it is awake; shortly before the dark it is a little less
    for (bool power : {false, true}) { Face f = face({}); f.board.power = power; f.choice.stay = 20; f.choice.light = 200; f.wake(now); const int some = f.brightness(now), early = f.brightness(now + (power ? 500000 : 10000)), later = f.brightness(now + (power ? 700000 : 16000)), dark = f.brightness(now + 1000000);
      if (some != 200 || early != 200 || later != 150 || dark != (power ? 110 : 0) || !f.vivid(now) || !f.vivid(now + (power ? 700000 : 16000)) || f.vivid(now + 1000000)) { printf("the brightness is %d, %d, %d and %d (cable %d)\n", some, early, later, dark, power); wrong++; }
      f.show("settings"); f.draw(ring, now += 20); if (power) shot(f, "17-vivid"); f.touch(MIDDLE + 84, 252, true, now += 400); f.touch(MIDDLE + 84, 252, false, now += 60); if (f.choice.light != 200 || f.vivid(now)) { printf("the switch for strong colours does not switch, or pulls the bar\n"); wrong++; } } }
  { // two quick taps, as the real chip says them: after a lift it repeats the old place in broken answers for up to 50 ms
    if (!movements.empty()) for (int gap : {45, 80, 120, 180, 260}) {
      Face f = face({"clock 1790000000\t0"}); f.show("home"); for (int i = 0; i < 100; i++) f.draw(ring, now += 34);
      Fingers fingers; Spot at; int touches = 0; auto say_ = [&](std::initializer_list<int> raw) { uint8_t in[15] = {}; int i = 0; for (int one : raw) in[i++] = one; const float x = at.x, y = at.y; const int said = spots(in, at); const auto is = fingers.feel(said, now, said > 0 && at.cut && at.x == x && at.y == y); touches += is == Fingers::LIFTED; if (is != Fingers::NOTHING) f.touch(at.x, at.y, is == Fingers::TOUCHES, now); };
      for (int n = 0; n < 2; n++) {
        for (int i = 0; i < 6; i++) { now += 11; say_({0x06, 0x0E + n, 0x0E, 0x01, 0, 1, 0xAB}); }
        const uint32_t from = now; now += 10; say_({0x00, 0x0E + n, 0x0E, 0x01, 0, 1, 0xAB});
        for (int i = 0; i < 3 && now + 14 - from < uint32_t(gap); i++) { now += 14; say_({0x0E + n, 0x0E, 0x01, 0, 1, 0xAB, 0}); }
        while (now + 6 - from < uint32_t(gap)) { now += 6; say_({0xAB}); f.draw(ring, now); }
      }
      for (int i = 0; i < 8; i++) { now += 14; say_({0xAB}); f.draw(ring, now); }
      if (touches != 2 || !f.choosing) { printf("two taps %d ms apart: %d touches, choosing %d\n", gap, touches, f.choosing); wrong++; } } }
  { // the wheel in the menu: round the middle it chooses, lifted it opens; a swipe, also a crooked one, leads home
    Face f = face({"clock 1790000000\t0"}); f.show("apps"); for (int i = 0; i < 100; i++) f.draw(ring, now += 34);
    auto round_ = [&](float cx, float cy, float r, float from, float to, int steps, bool lift = true) { for (int i = 0; i <= steps; i++) { const float a = (from + (to - from) * i / steps) * float(M_PI) / 180; f.touch(cx + r * sinf(a), cy - r * cosf(a), true, now += 12); f.draw(ring, now); } if (lift) f.touch(0, 0, false, now += 12); f.draw(ring, now += 16); };
    for (int want = 1; want <= 11; want++) for (float r : {60.f, 110.f, 170.f}) { f.show("apps"); f.draw(ring, now += 500); const float end = (want - 1) * 360 / 11.f; round_(MIDDLE, MIDDLE, r, end - 300, end, 60, false); if (f.points() != want) { printf("the wheel stands on %d, not on %d (%.0f wide)\n", f.points(), want, r); wrong++; } if (want == 4 && r == 110) shot(f, "24-wheel"); f.touch(0, 0, false, now += 12); f.draw(ring, now += 16); if (f.apps || f.where() != want) { printf("the wheel opened %d, not %d\n", f.where(), want); wrong++; } }
    f.show("apps"); f.draw(ring, now += 500); round_(MIDDLE, MIDDLE, 90, 200, -120, 60, false); if (f.points() != 8) { printf("turned to the left it stands on %d\n", f.points()); wrong++; } f.touch(0, 0, false, now += 12);
    int home = 0, all = 0; for (int way = 0; way < 360; way += 15) for (int bow : {0, 25, -25, 40}) { f.show("apps"); f.draw(ring, now += 700); float x = MIDDLE - 90 * cosf(way * .01745f), y = MIDDLE - 90 * sinf(way * .01745f); for (int i = 0; i < 12; i++) { const float a = (way + bow * (i / 11.f - .5f)) * .01745f; f.touch(x, y, true, now += 12); x += 17 * cosf(a) + (i * 7 % 3 - 1); y += 17 * sinf(a) + (i * 5 % 3 - 1); } f.touch(0, 0, false, now += 12); f.draw(ring, now += 16); all++; home += !f.apps && f.where() == 0; } if (home != all) { printf("%d of %d swipes lead home from the menu\n", home, all); wrong++; } else printf("%d swipes in the menu lead home, 28 turns of the wheel choose\n", all); }
  { // the phone's app sleeps: the pendant is not lost. Without anybody, what is said is kept for later
    Face f = face({}); std::string said; bool kept_ = false, may = true; f.say = [&](const std::string &w) { said += w + ";"; }; f.keep = [&](bool on) { if (on && !may) return false; kept_ = on; return on; }; f.board.power = false; auto press = [&](uint32_t) { f.key(true, now += 700); for (int i = 0; i < 40; i++) f.draw(ring, now += 20); }; f.wake(now); now += 60000; f.wake(now);
    if (f.linked(now)) { printf("it thinks that somebody is there\n"); wrong++; } f.board.pocket = true; if (!f.linked(now)) { printf("a sleeping app counts as lost\n"); wrong++; }
    press(now); if (said != "talk 1;" || f.memo) { printf("it does not talk to a sleeping app\n"); wrong++; } f.key(false, now += 900); f.take("mood rest", now); said.clear(); f.board.pocket = false; now += 60000; f.wake(now);
    press(now); f.draw(ring, now += 20); shot(f, "03-kept"); if (!f.memo || !kept_ || !f.moment) { printf("nothing is kept\n"); wrong++; } f.key(false, now += 2000); if (f.memo || kept_ || f.moment || f.talking || !said.empty()) { printf("it goes on keeping: %s\n", said.c_str()); wrong++; }
    may = false; press(now += 5000); if (f.talking || kept_) { printf("it listens to nobody\n"); wrong++; } }
  { // the Mac: known, but not here. It is called first; only when it does not answer it can be paired again
    Face f = face({}); int calls = 0, finds = 0; f.callMac = [&] { calls++; }; f.findMac = [&] { finds++; }; f.mac = 2; f.show("mouse"); f.draw(ring, now += 20); auto tap = [&] { f.touch(MIDDLE, 253, true, now += 500); f.draw(ring, now += 20); f.touch(MIDDLE, 253, false, now += 60); f.draw(ring, now += 20); };
    tap(); tap(); if (calls != 1 || finds) { printf("the Mac is called %d times and forgotten %d times\n", calls, finds); wrong++; } shot(f, "21-calls"); now += 21000; f.draw(ring, now); f.draw(ring, now += 40); shot(f, "21-lost"); tap(); if (finds != 1) { printf("it cannot be paired again\n"); wrong++; } f.mac = 1; f.draw(ring, now += 40); shot(f, "21-pairs"); }
  { // the music of the paired iPhone: its buttons go there and nowhere else; without it they go to Cauta
    Face f = face({}); std::string said; f.say = [&](const std::string &w) { said += w + ";"; }; std::vector<int> pressed; bool takes = true; f.sings = [&](int n) { if (takes) pressed.push_back(n); return takes; };
    auto tap = [&](float x, float y) { f.touch(x, y, true, now += 500); f.draw(ring, now += 20); f.touch(x, y, false, now += 60); f.draw(ring, now += 20); }; auto all = [&] { pressed.clear(); said.clear(); tap(233, 270); tap(340, 270); tap(120, 270); tap(300, 350); tap(160, 350); };
    f.show("music"); f.draw(ring, now += 20); all(); if (!pressed.empty() || said != "music toggle;music next;music previous;music louder;music quieter;") { printf("without an iPhone the buttons say: %s\n", said.c_str()); wrong++; }
    f.phoneSings(true, "1\tA song of the evening\tSomebody", 40, now); f.draw(ring, now += 20); shot(f, "02-iphone"); all(); if (pressed != std::vector<int>{2, 3, 4, 5, 6} || !said.empty()) { printf("the iPhone's buttons say: %s\n", said.c_str()); wrong++; }
    f.phoneSings(true, "1\tA song of the evening\tSomebody", 46, now); f.draw(ring, now += 20); shot(f, "02-iphone-louder"); takes = false; all(); if (said.empty()) { printf("a button that the iPhone refuses does nothing\n"); wrong++; } f.phoneSings(false, "", -1, now); f.draw(ring, now += 20); }
  if (!movements.empty()) { // tapped twice it can be changed by a swipe to the side; stroked it is happy; neither opens the icons
    Face f = face({}); int kept = 0; f.chosen = [&] { kept++; }; f.choice.soul = 1; auto wait = [&](int ms) { for (int i = 0; i < ms; i += 34) { f.take("clock 1790000000\t0", now); if (f.draw(ring, now += 34)) paint(f); } };
    auto tap = [&](int rest) { f.touch(233, 230, true, now += 16); f.draw(ring, now += 50); f.touch(233, 230, false, now += 20); wait(rest); }; auto swipe = [&](float a, float b) { for (int i = 0; i <= 8; i++) f.touch(a + (b - a) * i / 8, 233, true, now += 16), f.draw(ring, now); f.touch(b, 233, false, now += 16); f.draw(ring, now); wait(300); };
    f.show("home"); wait(4000); tap(60); tap(500); if (f.apps || !f.choosing) { printf("two taps do not let choose\n"); wrong++; } shot(f, "30-choose");
    swipe(330, 140); if (f.choice.soul != 2 || f.apps || kept != 1) { printf("a swipe brings %d\n", f.choice.soul); wrong++; } wait(1500); shot(f, "30-next"); swipe(140, 330); swipe(140, 330); if (f.choice.soul != 0) { printf("back it brings %d\n", f.choice.soul); wrong++; } swipe(140, 330); if (f.choice.soul != SOULS - 1) { printf("round it brings %d\n", f.choice.soul); wrong++; }
    tap(500); if (f.choosing || f.apps) { printf("a tap does not end the choosing\n"); wrong++; } tap(60); tap(8000); if (f.choosing) { printf("the choosing never ends\n"); wrong++; } tap(500); if (!f.apps) { printf("one tap does not open the icons\n"); wrong++; }
    f.choice.soul = 1; f.show("home"); wait(2500); for (int i = 0; i < 90; i++) { f.touch(233 + 60 * sinf(i / 6.f), 230, true, now += 16); f.draw(ring, now); } if (f.acts().find("plays=" + std::to_string(Figure::JOY)) == std::string::npos) { printf("stroked it is not happy: %s\n", f.acts().c_str()); wrong++; } shot(f, "30-stroked"); f.touch(233, 230, false, now += 16); wait(500); if (f.apps) { printf("stroking opens the icons\n"); wrong++; } }
  { // a reminder stays until it was seen, can be put off, and rings here when Cauta is away; the rows of today are done or moved
    Face f = face({}); std::string said; f.say = [&](const std::string &w) { said += w + ";"; }; auto wait = [&](int ms) { for (int i = 0; i < ms; i += 50) { if (f.draw(ring, now += 50)) paint(f); } }; auto tap = [&](float x, float y) { f.touch(x, y, true, now += 500); f.draw(ring, now += 20); f.touch(x, y, false, now += 60); f.draw(ring, now += 20); };
    auto live = [&](std::initializer_list<const char *> lines) { for (auto one : lines) f.take(one, now); }; auto is = [&](const char *what, bool good) { if (!good) { printf("%s (it said: %s)\n", what, said.c_str()); wrong++; } said.clear(); };
    live({"clock 1790000000\t0", "later 12", "note Call the workshop"}); wait(300); shot(f, "32-reminder"); for (int i = 0; i < 20; i++) wait(1000), live({"clock 1790000000\t0"}); is("a reminder goes away by itself", f.note_() == "Call the workshop" && said.empty());
    tap(233, 200); is("a touch beside the buttons ends a reminder", f.note_() != "" && said.empty()); live({"clock 1790000000\t0"}); tap(150, 340); is("a reminder cannot be put off", f.note_().empty() && said == "later 12 10;seen;"); shot(f, "32-later");
    live({"later 13", "note Water the plants"}); wait(200); tap(316, 340); is("a reminder cannot be ended", f.note_().empty() && said == "seen;"); live({"later ", "note Only a word"}); wait(200); tap(233, 200); is("a plain message needs more than a touch", f.note_().empty() && said == "seen;");
    live({"later 14", "note Asleep"}); f.sleepNow(now); wait(100); tap(316, 340); is("the touch that wakes it ends a reminder", f.note_() == "Asleep" && said.empty()); tap(316, 340); is("then it cannot be ended", f.note_().empty());
    f.show("today"); live({"later ", "note ", "today 18:00\tCall the workshop\t21\\n19:30\tDinner\t22", "ideas Plan tomorrow\\nPlay my music", "weather 9\tCloudy"}); wait(200); shot(f, "32-today"); tap(233, 270); shot(f, "32-row"); is("a row does not open", said.empty()); tap(316, 340); is("a row is not done", said == "done 22;" && f.day_() == "18:00\tCall the workshop\t21"); wait(200); shot(f, "32-less"); tap(233, 270); is("the idea is not said", said == "say Plan tomorrow;");
    f.show("today"); wait(100); tap(233, 212); tap(150, 340); is("a row is not moved", said == "move 21 60;" && f.day_().empty()); f.show("today"); live({"today 18:00\tCall the workshop\t21"}); wait(100); tap(233, 212); tap(316, 340); wait(300); is("the last one is not cheered", said == "done 21;" && f.where() == 0);
    { Face g = face({}); std::string told; g.say = [&](const std::string &w) { told += w + ";"; }; now += 1000; g.take("clock 1790000000\t0", now); g.take("today 14:14\tCall the workshop\t21", now); auto go = [&](int ms) { for (int i = 0; i < ms; i += 100) if (g.draw(ring, now += 100)) paint(g); }; g.show("home"); go(4000); shot(g, "32-glance");
      go(29000); go(40000); if (g.note_() != "Call the workshop") { printf("without Cauta no reminder rings: %s\n", g.note_().c_str()); wrong++; } auto press = [&](float x) { for (int i = 0; i < 2; i++) { g.touch(x, 340, true, now += 500); g.draw(ring, now += 20); g.touch(x, 340, false, now += 60); g.draw(ring, now += 20); if (g.note_().empty()) break; } };
      press(150); if (!g.note_().empty() || told != "seen;") { printf("without Cauta it is not put off here: %s\n", told.c_str()); wrong++; } go(500000); if (!g.note_().empty()) { printf("it is back too early\n"); wrong++; } go(110000); if (g.note_().empty()) { printf("put off without Cauta it never comes back\n"); wrong++; } press(316);
      told.clear(); g.take("clock 1790000700\t0", now); g.take("later 21", now); g.take("note Call the workshop", now); if (!g.note_().empty() || told != "seen;") { printf("what rang here rings again when Cauta is back: %s\n", told.c_str()); wrong++; } } }
  { // the timer: one tap is 25 minutes of work, and after that it offers a rest
    Face f = face({}); auto go = [&](int ms, int by = 100) { for (int i = 0; i < ms; i += by) { if (f.draw(ring, now += by)) paint(f); } }; auto tap = [&](float x, float y) { f.touch(x, y, true, now += 500); f.draw(ring, now += 20); f.touch(x, y, false, now += 60); f.draw(ring, now += 20); };
    f.show("timer"); go(300); shot(f, "33-timer"); tap(233, 233); if (f.seconds(now) < 1495 || f.seconds(now) > 1500) { printf("one tap sets %d seconds\n", f.seconds(now)); wrong++; } go(1500500, 500); if (!f.ringing()) { printf("25 minutes do not end\n"); wrong++; } tap(233, 233); go(300); shot(f, "33-rest"); tap(233, 233); if (f.seconds(now) < 295 || f.seconds(now) > 300) { printf("the rest lasts %d seconds\n", f.seconds(now)); wrong++; } go(300500, 500); tap(233, 233); f.show("timer"); tap(233, 233); if (f.seconds(now) < 1400) { printf("after a rest comes %d\n", f.seconds(now)); wrong++; }
    tap(233, 340); }
  { // what was found: it comes over whatever is there, one card at a time, and one step back leads to the map, the icons and Home
    Face f = face({}); std::string told; int calls = 0; found(f); f.say = [&](const std::string &w) { if (w.rfind("find ", 0) == 0 || w.rfind("talk 1", 0) == 0) told += w + ";"; }; f.hush = [&] { calls++; };
    auto go = [&](int ms, int by = 34) { for (int i = 0; i < ms; i += by) { f.heardFrom = now; if (f.draw(ring, now += by)) paint(f); } }; auto tap = [&](float x, float y) { now += 500; go(40); f.touch(x, y, true, now += 20); go(40); f.touch(x, y, false, now += 40); go(100); };
    auto swipe = [&](float dx, float dy) { now += 500; go(40); for (int i = 0; i <= 8; i++) { f.touch(233 + dx * (i - 4) / 8, 210 + dy * (i - 4) / 8, true, now += 16); go(17, 17); } f.touch(233 + dx / 2, 210 + dy / 2, false, now += 16); go(120); };
    auto must = [&](bool good, const char *what) { if (good) return; printf("maps: %s (%s, view %d, card %d, told %s)\n", what, f.over_().c_str(), f.peek().maps.view, f.peek().maps.at, told.c_str()); wrong++; };
    auto all = [&](int number, int card, char what, int many = 3) { std::string raw(size_t(many) * Maps::PIECE - 7, what); static const char *B = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; for (int n = 0; n < many; n++) { const std::string one = raw.substr(size_t(n) * Maps::PIECE, Maps::PIECE); std::string out; for (size_t i = 0; i < one.size(); i += 3) { uint32_t v = 0; for (int k = 0; k < 3; k++) v = v << 8 | (i + k < one.size() ? uint8_t(one[i + k]) : 0); for (int k = 0; k < 4; k++) out += i + k > one.size() ? '=' : B[v >> (18 - 6 * k) & 63]; } char head[60]; snprintf(head, sizeof head, "pic %d %d %d %d ", number, card, n, many); f.take(head + out, now); } };
    f.show("apps"); go(100); tap(MIDDLE + 176 * sinf(6 * 2 * float(M_PI) / 11), MIDDLE - 176 * cosf(6 * 2 * float(M_PI) / 11)); if (movements.empty()) f.show("maps"), go(100); must(told == "find map;", "it asks where its owner is"); shot(f, "34-asks"); told.clear();
    f.take("finds 7\tmap\tAlexanderplatz\t\t41", now); all(41, 9, 'm'); go(200); must(f.peek().pictured && f.where() == 7, "the map is there"); shot(f, "34-map");
    tap(122, 346); must(told == "find near food;", "food nearby"); told.clear(); tap(344, 346); must(told == "find map in;", "nearer"); told.clear();
    f.show("home"); go(100); f.take("mood thinking", now); go(100); f.take(FOUND, now); go(100); f.take("answer Cocoro is the nearest one.", now); f.take("mood speaking", now); go(200); must(f.where() == 7 && f.peek().maps.view == Maps::LIST && !calls, "the list comes while it speaks, and it speaks on"); shot(f, "34-waits");
    for (int n = 0; n < 5; n++) { all(8, 10 + n, char('A' + n), 2); go(40); } f.take("pic 8 15 0 0 -", now); go(200); must(f.peek().maps.tiles[0] == Maps::HERE && f.peek().maps.tiles[4] == Maps::HERE && f.peek().maps.tiles[5] == Maps::NEVER, "every row has its small photo"); shot(f, "34-list"); told.clear();
    f.take("mood done", now); go(50); auto drag = [&](float dy) { now += 500; go(40); for (int i = 0; i <= 12; i++) { f.touch(233, 260 + dy * i / 12, true, now += 16); go(17, 17); } go(120); f.touch(233, 260 + dy, false, now += 16); go(300); };
    drag(-150); must(f.peek().maps.view == Maps::LIST && f.peek().maps.slid > 100, "the list slides"); shot(f, "34-slides"); { static uint16_t was[SIDE * SIDE]; static Ring no; no.none(); auto sheet = [&] { go(400); for (int y = 0; y < SIDE; y += 20) f.paint(no, points + y * SIDE, y, std::min(20, SIDE - y)); }; sheet(); memcpy(was, points, sizeof was); const int top = f.top; f.top = top ^ 1; f.anew(); sheet(); must(!memcmp(was, points, sizeof was), "the same list, lying the other way in the memory");
      int quick = 0; f.touch(233, 300, true, now += 20); for (int i = 0; i < 40; i++) { f.touch(233, 300 + (i < 20 ? -1 : 1) * (i % 20) * 7, true, now += 16); f.draw(ring, now); // while the finger moves it, the short way gives the same
        for (const bool over : {false, true}) for (const Piece g : {Piece{100, 12, 80, 466}, Piece{250, 12, 90, 300}, Piece{300, 10, 200, 466}, Piece{60, 12, 0, 386}, Piece{180, 12, 40, 300}}) { static uint16_t a[SIDE * 12], b[SIDE * 12], in[SIDE * 12]; if (!f.slidesBy(a, g, over)) continue; quick++; const Piece p = turned(g, over); f.paint(no, in, p.y, p.rows, p.x0, p.x1); turn(in, b, g, over); must(!memcmp(a, b, size_t(g.rows) * (g.x1 - g.x0) * 2), "a piece of the list the short way"); } }
      f.touch(233, 300, false, now += 200); must(quick > 150, "the short way is taken"); go(400); f.top = top; f.anew(); go(100); } drag(400); go(900); must(f.peek().maps.slid == 0 && f.peek().maps.view == Maps::LIST && told.empty(), "and back"); 
    tap(233, Maps::TOP + 40); must(f.peek().maps.view == Maps::CARDS && f.peek().maps.at == 0 && told == "find see 0 1;", "a tap opens one"); shot(f, "34-soft"); told.clear();
    all(8, 0, 'a'); go(200); must(f.peek().pictured, "the photo is there"); shot(f, "34-card"); swipe(-200, 0); must(f.peek().maps.at == 1 && told == "find see 1 1;" && !f.peek().pictured, "the next card"); all(8, 1, 'b'); go(100); must(f.peek().pictured, "its photo"); shot(f, "34-second");
    swipe(-200, 0); f.take("pic 8 2 0 0 -", now); go(100); must(f.peek().maps.at == 2 && !f.peek().pictured, "a card without a large photo"); shot(f, "34-example"); told.clear(); swipe(200, 0); must(f.peek().maps.at == 1 && f.peek().pictured && told == "find see 1;", "back to the second, its photo is still here");
    { auto rest = [&](float x, float y, bool lift = true) { now += 500; go(40); f.touch(x, y, true, now += 20); go(700); const bool on = f.talking; if (lift) { f.touch(x, y, false, now += 20); go(60); } return on; }; f.deaf = false; // a finger that rests asks about what is in view, and that stays in view
      told.clear(); must(rest(233, 200, false) && told == "talk 1 card 2;" && f.where() == 7, "held on a card it listens"); f.take("heard Is it open on", now); f.board.loud = .06f; go(200); shot(f, "34-hears"); f.take("heard Is it open on Sunday", now); go(60); f.touch(233, 200, false, now += 20); f.board.loud = 0; go(60); f.take("mood thinking", now); f.take("doing Reading their website", now); go(100); shot(f, "34-thinks");
      f.take("answer It is open until ten on Sunday.", now); f.take("mood speaking", now); f.take("saying It is open until ten on Sunday.", now); f.board.loud = .05f; go(300); must(f.where() == 7 && f.peek().maps.view == Maps::CARDS && !f.seen(), "it answers below the card"); shot(f, "34-answers"); f.take("mood done", now); f.board.loud = 0; go(9000); must(f.peek().maps.view == Maps::CARDS && f.peek().maps.at == 1 && f.peek().pictured && f.over_().find("hidden") != std::string::npos, "and then the card is there as before"); shot(f, "34-after");
      swipe(0, 200); must(f.peek().maps.view == Maps::LIST, "back to the list"); told.clear(); must(rest(233, 250) && told.rfind("talk 1 list;", 0) == 0, "held on the list it listens, too"); f.take("finds 8\tplaces\tRamen near Alexanderplatz\t\t0\t4\t1" + std::string(FOUND).substr(std::string(FOUND).find("\\n")), now); go(100); must(f.peek().maps.view == Maps::CARDS && f.peek().maps.at == 3, "a card can be opened by voice"); f.take("mood rest", now); go(100); f.deaf = true; f.take("pic 8 5 0 0 -", now); swipe(-200, 0); swipe(-200, 0); go(100); must(f.peek().maps.at == 5, "the last one"); shot(f, "34-none"); swipe(-200, 0); must(f.peek().maps.at == 5 && f.where() == 7, "the last one stays"); swipe(0, 200); must(f.peek().maps.view == Maps::LIST, "back to the list again"); tap(233, Maps::TOP + 40 + 78); must(f.peek().maps.at == 1 && f.peek().pictured, "the second once more"); rest(233, 200); f.take("mood thinking", now); f.take("answer It is a long walk.", now); f.take("mood speaking", now); f.board.loud = .05f; go(300); told.clear(); tap(233, 404); must(told == "find way 1;", "the way, also while it speaks over the key"); f.board.loud = 0; f.take("mood rest", now); go(100); }
    told.clear(); tap(233, 404); must(told == "find way 1;", "the way"); shot(f, "34-looks"); f.take("finds 8\tway\tTurn left onto Torstrasse.\t850 m, 11 min on foot\t42\t\t1" + std::string(FOUND).substr(std::string(FOUND).find("\\n")), now); all(42, 9, 'w'); go(200); must(f.peek().maps.view == Maps::WAY && f.peek().pictured, "the way is there"); shot(f, "34-way");
    told.clear(); tap(233, 233); must(told == "find again;", "from here"); f.take("finds 0\tnone\tNo map right now\t", now); go(100); shot(f, "34-problem"); swipe(0, 200); must(f.peek().maps.view == Maps::CARDS && f.peek().maps.at == 1 && f.peek().pictured, "back to the card with its photo"); told.clear(); tap(137, 404); must(f.peek().maps.view == Maps::LIST && told.empty(), "its key leads to the list"); swipe(200, 0); must(f.where() == 7 && f.peek().maps.view == Maps::AROUND, "back to the map"); swipe(0, -200); must(f.apps, "back to the icons"); swipe(0, 200); must(f.where() == 0 && !f.apps, "back to Home");
    f.take("finds 9\tthing\t\t\t42\\nTaj Mahal\tA marble mausoleum in Agra, India, built from 1632 on\t\t\tWikipedia\t\t", now); all(9, 0, 't'); go(200); must(f.peek().pictured, "a thing"); shot(f, "34-thing"); swipe(0, 200); must(f.where() == 0 && !f.apps, "from a thing it goes Home at once");
    f.take("finds 10\tsong\t\t\t42\\nA slow morning\tSpotify, on your Mac\t\t\t\t\t", now); f.take("pic 10 0 0 0 -", now); go(200); shot(f, "34-song"); swipe(0, 200);
    f.take("pic 10 0 5 9 AAAA", now); f.take("pic 10 77 0 1 AAAA", now); f.take("pic 10 0 0 99999 AAAA", now); f.take("pic", now); f.take("finds", now); f.take("finds \\n\\n\\n", now); go(100); // nonsense does nothing
    f.show("home"); f.choice.loud = 0; f.take("mood rest", now); f.take("mood thinking", now); f.take(FOUND, now); f.take("answer Cocoro.", now); f.take("mood done", now); go(200); must(f.over_().find("hidden") == std::string::npos, "without a voice its words are read first"); swipe(200, 0); must(f.where() == 7 && f.over_().find("hidden") != std::string::npos, "and then come the cards"); }
  if (!movements.empty()) { // every page wears the colour of who it is, at once: also those that were ready before
    Face f = face({"ideas Plan my day", "today 18:00\tCall the workshop\t21"}); auto go = [&] { for (int i = 0; i < 30; i++) if (f.draw(ring, now += 34)) paint(f); };
    for (int soul : {1, 3, 4}) { f.show("home"); go(); while (f.choice.soul != soul) f.nextOne(1, now); for (auto name : {"today", "music", "timer", "settings"}) { f.show(name); if (std::string(name) == "timer") for (int i = 0; i < 20; i++) f.touch(233 + 157 * sinf(i * .1f), 233 - 157 * cosf(i * .1f), i < 19, now += 30); go(); static uint16_t was[SIDE * SIDE]; memcpy(was, points, sizeof was); f.fresh = true; f.anew(); go(); int other = 0; for (int i = 0; i < SIDE * SIDE; i++) other += was[i] != points[i]; if (other && std::string(name) != "timer") { printf("%s keeps the colour of somebody else: %d points\n", name, other); wrong++; } save(to + "35-" + name + "-" + char('0' + soul)); } } }
  { // the lamps: all of them, or one; colours; and the page never jumps back to old news
    const char *LAMPS = "lamps Room\t1\t62\t#ffd9a0\\nDesk\t1\t40\t#a028ff\\nShelf\t0\t10\t#14ff78"; Face f = face({"light 1\t62\tWarm\t#ffb866", LAMPS}); std::string said; f.say = [&](const std::string &w) { said += w + ";"; };
    auto tap = [&](float x, float y) { f.touch(x, y, true, now += 500); f.draw(ring, now += 20); f.touch(x, y, false, now += 60); f.draw(ring, now += 20); }; auto want = [&](const char *is, const char *when) { if (said != is) { printf("the lamps, %s: %s\n", when, said.c_str()); wrong++; } said.clear(); };
    f.show("light"); f.draw(ring, now += 20); shot(f, "25-light"); tap(189, 366); want("", "the list opens"); shot(f, "25-lamps"); tap(233, 265); want("", "one is chosen"); shot(f, "25-one"); tap(277, 366); shot(f, "25-colours"); tap(233 - 166, 233); want("light purple\tDesk;", "one is purple");
    for (int i = 0; i < 9; i++) f.touch(233 + i, 233, true, now += 16); f.touch(233, 233, false, now += 16); f.draw(ring, now += 20); tap(233, 233); want("light off\tDesk;", "one is off"); f.take("light 1\t11\tOld", now += 100); f.draw(ring, now += 20); tap(189, 366); tap(233, 137); tap(233, 233); want("light off;", "all are off");
    f.touch(233, 73, true, now += 500); f.take("light 1\t11\tOld", now += 3000); f.draw(ring, now += 20); f.touch(300, 88, true, now += 16); f.touch(300, 88, false, now += 16); f.draw(ring, now += 20); if (said.rfind("light 5", 0) && said.rfind("light 6", 0)) { printf("old news moved the light under the finger: %s\n", said.c_str()); wrong++; } }
  { // the timer: a turn is an hour; it starts by itself, waits, is cancelled, rings, and a touch or a shake ends that
    Face f = face({}); int calls = 0, ticks = 0; f.shake = [&](int n) { calls += n == Face::CALL; ticks += n == Face::TICK; }; f.show("timer"); auto turn = [&](int ms) { for (int i = 0; i < ms; i += 40) { f.take("clock 1790000000\t0", now); f.draw(ring, now += 40); } };
    auto twist = [&](float a, float b) { for (float at = a; at <= b; at += 4) { f.touch(MIDDLE + 172 * sinf(at / 57.2958f), MIDDLE - 172 * cosf(at / 57.2958f), true, now += 16); f.draw(ring, now); } f.touch(0, 0, false, now += 16); f.draw(ring, now += 16); };
    turn(100); twist(0, 72); shot(f, "26-set"); if (f.clockIs(now) != 720 || ticks < 6) { printf("a fifth of a turn is %d s, felt %d times\n", f.clockIs(now), ticks); wrong++; } turn(1600); if (f.clockIs(now) >= 720 || f.clockIs(now) < 715) { printf("it does not start by itself: %d\n", f.clockIs(now)); wrong++; } shot(f, "26-runs");
    auto tap = [&](float x, float y) { f.touch(x, y, true, now += 500); f.draw(ring, now += 20); f.touch(x, y, false, now += 60); f.draw(ring, now += 20); }; tap(233, 200); const int waits = f.clockIs(now); turn(5000); if (f.clockIs(now) != waits) { printf("it does not wait\n"); wrong++; } tap(233, 340); if (f.clockIs(now)) { printf("it is not cancelled\n"); wrong++; }
    twist(0, 360); twist(0, 80); shot(f, "26-long"); if (f.clockIs(now) != 73 * 60 + 0 && std::abs(f.clockIs(now) - 73 * 60) > 60) { printf("more than a turn: %d\n", f.clockIs(now)); wrong++; } tap(233, 340);
    f.show("timer"); f.draw(ring, now += 500); f.touch(100, 233, true, now += 500); for (int i = 0; i < 14; i++) { f.touch(100 + i * 20, 233, true, now += 16); f.twist(1.4f, now); f.draw(ring, now); } f.touch(360, 233, false, now += 16); f.draw(ring, now += 16); if (!f.apps || f.clockIs(now)) { printf("a swipe in a hand that moves turns the timer: page %d, %d s\n", f.where(), f.clockIs(now)); wrong++; } f.show("timer"); f.draw(ring, now += 500);
    f.touch(233, 200, true, now += 500); for (int i = 0; i < 69; i++) { f.twist(1, now += 16); f.draw(ring, now); } f.touch(233, 200, false, now += 16); if (f.clockIs(now) < 600 || f.clockIs(now) > 900) { printf("turned in the hand: %d\n", f.clockIs(now)); wrong++; } tap(233, 340);
    twist(0, 6); f.show("home"); calls = 0; turn(64000); if (!calls || !f.busy()) { printf("it does not ring: %d\n", calls); wrong++; } shot(f, "26-rings"); f.touch(233, 200, true, now += 40); f.touch(233, 200, false, now += 60); if (f.busy() || f.apps) { printf("a touch does not end it, or does more\n"); wrong++; } }
  { // its characters: chosen by a tap, each with its own face; shaken it gets dizzy and is silent; a swing on the chain is no shake
    for (int n = 0; n < SOULS; n++) { Face f = face({}); f.choice.soul = n; f.show("home"); f.take("clock 1790000000\t0", now); f.wake(now); for (int i = 0; i < 240; i++) f.draw(ring, now += 33); shot(f, (std::string("27-") + ALL_SOULS[n].key).c_str()); f.take("mood listening", now); f.board.loud = .05f; f.take("heard What do we do tonight", now); shot(f, (std::string("28-") + ALL_SOULS[n].key).c_str()); f.take("mood thinking", now); f.take("answer Well, listen.", now); f.take("mood speaking", now); f.board.loud = .06f; shot(f, (std::string("29-") + ALL_SOULS[n].key).c_str()); }
    Face f = face({}); std::string said; f.say = [&](const std::string &w) { said += w + ";"; }; int kept = 0; f.chosen = [&] { kept++; }; f.show("moods"); f.draw(ring, now += 20); f.touch(381, 233, true, now += 500); f.draw(ring, now += 20); shot(f, "24-moods"); f.touch(0, 0, false, now += 40); f.draw(ring, now += 20); if (f.choice.soul != 2 || kept != 1) { printf("no character was chosen: %d\n", f.choice.soul); wrong++; } shot(f, "27-hello");
    f.take("mood thinking", now); f.take("answer Once upon a time.", now); f.take("mood speaking", now); for (int i = 0; i < 100; i++) f.tilt(.9f + .1f * sinf(i / 5.f), .25f * sinf(i / 4.f), .2f, now += 40); f.draw(ring, now += 20); if (said.find("stop") != std::string::npos) { printf("a walk shakes it\n"); wrong++; }
    for (int i = 0; i < 14; i++) f.tilt(.3f, i & 1 ? 1.1f : -1.1f, .6f, now += 40); f.draw(ring, now += 20); if (said.find("stop") == std::string::npos) { printf("a shake does not silence it\n"); wrong++; } f.take("mood rest", now); f.draw(ring, now += 200); paint(f); save(to + "27-dizzy"); }
  { // a pretended finger never opens the microphone, a real one does
    Face f = face({}); std::string said; f.say = [&](const std::string &w) { said += w + ";"; }; f.show("home"); f.draw(ring, now += 20); f.deaf = true;
    f.touch(233, 120, true, now += 500); for (int i = 0; i < 80; i++) f.draw(ring, now += 16); f.touch(233, 120, false, now += 16); f.key(true, now += 500); for (int i = 0; i < 40; i++) f.draw(ring, now += 16); f.key(false, now += 16);
    if (said.find("talk") != std::string::npos) { printf("a pretended finger opens the microphone: %s\n", said.c_str()); wrong++; }
    f.deaf = false; f.touch(233, 120, true, now += 900); for (int i = 0; i < 40; i++) f.draw(ring, now += 16); if (said.find("talk 1") == std::string::npos) { printf("a real finger is not heard\n"); wrong++; } f.touch(233, 120, false, now += 16); }
  { // after a restart: Cauta says done, but the answer was from before. The pages stay, not an empty glass
    Face f = face({"mood rest", "mood done"}); f.show("music"); f.draw(ring, now += 20); if (f.lit() < 5000) { printf("done without an answer covers the pages: %d points\n", f.lit()); wrong++; }
    f.take("answer Here it is.", now); if (!f.reading(now)) { printf("an answer that comes after done is not shown\n"); wrong++; } }
  { // the battery: near the end of charging it is nearly full; without the cable it only falls, slowly, also when a talk pulls the voltage down
    Gauge g; auto must = [&](bool good, const char *what, int is) { if (!good) { printf("the battery: %s, %d\n", what, is); wrong++; } }; uint32_t t = 1000; int is = g.read(4170, true, false, true, t); must(is > 85 && is < 100, "nearly full while it is charged", is);
    is = g.read(4190, false, true, true, t += 600000); must(is >= 90, "full", is); for (int i = 0; i < 30; i++) is = g.read(4190, false, true, true, t += 60000); must(is == 100, "not full at the end", is);
    is = g.read(3600, false, false, false, t += 1000); must(is >= 99, "one low reading empties it", is); int was = is; for (int i = 0; i < 4000; i++) { is = g.read(4150 - i / 5, false, false, false, t += 10000); if (is > was || was - is > 1) must(false, "it jumps", is); was = is; } must(is < 5, "it does not run empty", is);
    must(g.read(0, false, false, true, t += 1000) == -1, "there is none, and it says", 0); must(fabsf(Gauge::full(3840) - 50) < 1 && Gauge::full(3200) == 0 && Gauge::full(4300) == 100, "the curve", 0);
    static Life life; for (int i = 0; i < 100; i++) life.add({uint16_t(i), 0, 0, 0, 0}); must(life.count == 96 && life.all[0].millivolts == 4 && life.all[95].millivolts == 99, "the last day", life.count); }
  { // it speaks: the figure, and before its feet a board with the words of this moment. A finger elsewhere changes nothing, and at the end it is at home. Without a sound the words come by themselves
    auto talk = [&](Face &f) { f.board.power = true; for (auto one : {"mood listening", "heard Is it cold", "mood thinking", "answer Nine degrees. Take a coat.", "mood answering"}) { f.take(one, now); f.draw(ring, now += 40); } };
    auto wait = [&](Face &f, int ms, float loud) { for (int i = 0; i < ms; i += 50) { f.board.loud = loud; f.draw(ring, now += 50); } }; auto tap = [&](Face &f, float x, float y) { f.touch(x, y, true, now += 400); f.draw(ring, now += 20); f.touch(x, y, false, now += 60); f.draw(ring, now += 20); };
    auto must = [&](bool good, const char *what) { if (!good) { printf("an answer: %s\n", what); wrong++; } };
    { Face f = face({}); talk(f); f.take("mood speaking", now); wait(f, 3000, .05f); f.board.loud = .05f; shot(f, "30-speaks"); must(f.voiced(), "it is not spoken"); if (!movements.empty()) { tap(f, 233, 260); must(f.voiced(), "a finger on it shows the words"); } f.take("mood done", now); wait(f, 3000, 0); shot(f, "30-said"); must(f.voiced() && !f.reading(now), "the words come when it has spoken"); wait(f, 6000, 0); must(f.plain(now) && !f.where(), "it does not go home"); }
    { Face f = face({}); talk(f); f.take("mood speaking", now); wait(f, 1000, .05f); tap(f, 233, 372); must(f.reading(now), "the board does not open"); f.take("mood done", now); wait(f, 9000, 0); must(f.reading(now), "the words go away while they are read"); shot(f, "30-text"); }
    { Face f = face({}); talk(f); f.take("mood done", now); wait(f, 4000, 0); must(!f.reading(now), "the words come before the voice had time"); wait(f, 9000, 0); must(f.reading(now), "without a voice there are no words"); }
    { Face f = face({}); f.board.power = true; for (auto one : {"mood listening", "mood thinking", "answer It rains until six. After that it is dry, but cold, so take the long coat and a scarf with you when you go out tonight. I will tell you when to leave.", "mood answering", "mood speaking", "saying It rains until six."}) { f.take(one, now); f.draw(ring, now += 40); }
      f.board.loud = .05f; must(f.board_(now) == "It rains until six.", "the board does not follow the voice"); f.take("saying After that it is dry, but cold, so take the long coat and a scarf with you when you go out tonight.", now); const std::string first = f.board_(now); shot(f, "30-board"); wait(f, 5000, .05f); const std::string then = f.board_(now); must(first.rfind("After", 0) == 0 && then != first && then.find("tonight") != std::string::npos, "the board stays behind"); }
    { Face f = face({}); f.choice.loud = 0; talk(f); must(f.reading(now), "without volume there are no words"); } }
  { // the settings: two bars that are pulled, three buttons; pulling a bar does not turn the page
    Face f = face({}); std::string did; f.board.battery = 62; f.board.charging = true; f.sound = [&](int n) { did += n == 1 ? "sound;" : "echo;"; }; f.chosen = [&] { did += "kept;"; }; f.show("settings"); f.draw(ring, now += 20); shot(f, "20-settings");
    auto tap = [&](float x, float y) { f.touch(x, y, true, now += 900); f.draw(ring, now += 20); f.touch(x, y, false, now += 60); f.draw(ring, now += 20); };
    f.touch(200, 126, true, now += 900); for (int x = 200; x <= 340; x += 10) { f.touch(x, 128, true, now += 16); f.draw(ring, now); } f.touch(340, 128, false, now += 16); f.draw(ring, now += 20); shot(f, "20-louder");
    if (f.choice.loud < 85 || f.choice.loud > 92 || did != "kept;sound;") { printf("the volume bar: %d %s\n", f.choice.loud, did.c_str()); wrong++; }
    did.clear(); f.touch(330, 190, true, now += 900); for (int x = 330; x >= 60; x -= 10) f.touch(x, 190, true, now += 16); f.touch(60, 190, false, now += 16); f.draw(ring, now += 20); if (f.choice.light != 10 || did != "kept;") { printf("the light bar: %d %s\n", f.choice.light, did.c_str()); wrong++; } // never quite dark
    did.clear(); tap(150, 252); tap(316, 252); tap(233, 312); tap(80, 312); if (did != "kept;kept;kept;" || f.choice.sun || f.choice.buzz || f.choice.stay != 300) { printf("the three buttons: %s %d\n", did.c_str(), f.choice.stay); wrong++; }
    f.choice.light = 200; f.choice.stay = 30; f.board.power = false; f.draw(ring, now += 20); f.draw(ring, now += 28000); if (!f.brightness(now)) { printf("dark too early on the battery\n"); wrong++; } f.draw(ring, now += 3000); if (f.brightness(now)) { printf("bright too long on the battery\n"); wrong++; } }
  { // the mouse: its page, its looks, and the keys that go to the Mac at once. test/mouse.cpp tries what fingers and hand do there
    Face f = face({}); std::string did; f.say = [&](const std::string &w) { if (w.rfind("eyes", 0)) did += w + ";"; }; f.types = [&](const std::string &w) { did += "[" + w + "]"; }; f.findMac = [&] { did += "find;"; };
    auto turn = [&](int ms = 20) { f.take("clock 1790000000\t0", now); f.draw(ring, now += ms); }; auto tap = [&](float x, float y) { turn(400); f.touch(x, y, true, now); turn(); turn(60); f.touch(0, 0, false, now); turn(); };
    auto want = [&](const char *what, const std::string &is) { if (did != is) { printf("mouse, %s: %s instead of %s\n", what, did.c_str(), is.c_str()); wrong++; } did.clear(); };
    auto held = [&](const char *is) { if (f.held() != is) { printf("mouse: held %s instead of %s\n", f.held().c_str(), is); wrong++; } };
    f.show("mouse"); turn(); shot(f, "21-mouse"); tap(233, 253); want("a Mac is looked for", "find;"); f.mac = 1; turn(); shot(f, "21-looks"); f.mac = 3; turn(); shot(f, "21-here"); tap(233, 253); held("mouse "); shot(f, "21-air");
    turn(); turn(); f.pressed_ = 8; turn(); if (f.changed == ALL_ROWS || !f.changed) { printf("a press draws everything, or nothing: %llx\n", (unsigned long long)f.changed); wrong++; } shot(f, "21-moves"); f.pressed_ = 3; turn(); shot(f, "21-wheel"); f.pressed_ = 0; turn();
    { auto lie = [&](float up, float front, bool over, const char *how) { for (int i = 0; i < 30; i++) f.tilt(up, 0, front, now += 40); if (f.over != over) { printf("the mouse, %s: the picture %s\n", how, f.over ? "stands on its head" : "does not turn over"); wrong++; } };
      lie(.1f, .95f, false, "flat"); lie(-.7f, .7f, true, "held by its other side"); turn(); shot(f, "21-over"); lie(-.1f, .95f, true, "flat again"); f.pressed_ = 8; lie(.8f, .6f, true, "while a thumb holds it"); f.pressed_ = 0; lie(.8f, .6f, false, "turned back"); turn(); held("mouse "); }
    { Face g = face({}); g.board.power = true; g.mac = 3; g.mousing = true; bool seen = false; // left alone for a minute on the first page: the face must not come up over the mouse
      for (int i = 0; i < 60 * 25; i++) { if (i % 100 == 0) g.take("clock 1790000000\t0", now); g.draw(ring, now += 40); seen |= g.covered(); } if (seen || g.held() != "mouse ") { printf("the face covers the mouse: %s\n", g.held().c_str()); wrong++; }
      g.leave(); for (int i = 0; i < 60 * 25; i++) { if (i % 100 == 0) g.take("clock 1790000000\t0", now); g.draw(ring, now += 40); } if (!g.covered()) { printf("and without the mouse it should come\n"); wrong++; } }
    f.keysForMac(); f.fresh = true; turn(); held("mouse typing"); shot(f, "21-keys"); tap(336, 361); tap(402, 302); tap(224, 361); want("keys go at once", "[\n][\b][ ]"); f.take("typed Hello", now); want("spoken words", "[Hello ]"); tap(233, 50); held("mouse ");
    f.key(true, now += 400); turn(300); shot(f, "21-speaks"); f.key(false, now += 900); turn(); want("the side key speaks", "talk type;talk 0;");
    f.choice.air = false; f.fresh = true; turn(); shot(f, "21-pad"); f.pressed_ = 4 | 1 << 8; turn(); shot(f, "21-holds"); f.pressed_ = 0; f.mac = 2; turn(); held(""); }
  { // Claude Code: its chats, one of them, a message to it, and its question, which must be readable to its last letter
    Face f = face({"chats Pendant\tBash: run the tests\tworking\tc1\nThree signals\tLab\tasks\tc2\nWebsite\tSite\tdone\tc3\nNotes\tNotes\tdone\tc4"}); std::string said; f.say = [&](const std::string &w) { said += w + ";"; };
    auto tap = [&](float x, float y) { f.touch(x, y, true, now += 900); f.touch(x, y, false, now += 60); f.draw(ring, now += 20); };
    f.show("claude"); shot(f, "18-claude"); tap(233, 210); shot(f, "18-opens");
    f.take("chat c2\tThree signals\tdone\tThe three signals are filtered now, and the noise from the cable is gone. The plots are in the results folder. Shall I train the first model with them, or do you want to look at the plots before?", now); shot(f, "18-chat");
    tap(233, 220); shot(f, "18-reads"); f.touch(300, 200, true, now += 900); for (int x = 300; x > 120; x -= 20) f.touch(x, 200, true, now += 16); f.touch(120, 200, false, now); f.draw(ring, now += 20);
    tap(277, 366); f.draw(ring, now += 20); tap(277, 184); tap(336, 361); shot(f, "18-wrote"); tap(189, 366);
    if (said.find("claude open c2;") == std::string::npos || said.find("claude say c2 ") == std::string::npos || said.find("claude close;") == std::string::npos || said.find("enter") != std::string::npos) { printf("Claude's page: %s\n", said.c_str()); wrong++; }
    said.clear(); f.take("ask claude:0123456789ab\tClaude asks: Bash?\tgit commit -m 'Filter the three signals' && python3 -m unittest discover -s tests", now); shot(f, "18-asks"); tap(316, 340); if (said != "yes claude:0123456789ab;") { printf("allow: %s\n", said.c_str()); wrong++; }
    said.clear(); f.take("ask claude:0123456789ac\tClaude asks: Bash?\t" + std::string(60, 'w') + " " + std::string(300, 'm') + " rm everything", now); f.fresh = true; shot(f, "18-long"); tap(316, 340); if (said != "") { printf("allowed what cannot be read: %s\n", said.c_str()); wrong++; } tap(150, 340); if (said != "no claude:0123456789ac;") { printf("deny: %s\n", said.c_str()); wrong++; } }
  { // a moment: with its button, or with two short presses of the key. Held, the key still talks
    Face f = face({}); f.board.pocket = true; std::string said; f.say = [&](const std::string &w) { said += w + ";"; }; bool on = false; int turns = 0; f.keep = [&](bool wish) { turns++; return on = wish; };
    auto press = [&](int ms) { f.key(true, now += 120); for (int i = 0; i < ms; i += 20) f.draw(ring, now += 20); f.key(false, now); };
    f.show("record"); f.touch(233, 352, true, now += 900); f.touch(233, 352, false, now += 60); if (!on || !f.moment) { printf("the button keeps no moment\n"); wrong++; } now += 134000; shot(f, "02-moment");
    now += 1000; press(80); press(80); if (on || f.moment || said.find("talk") != std::string::npos) { printf("two presses do not end it: %s\n", said.c_str()); wrong++; }
    now += 1000; press(80); now += 900; press(80); now += 900; if (turns != 2) { printf("slow presses kept a moment\n"); wrong++; }
    press(700); if (said.find("talk 1;") == std::string::npos || said.find("talk 0;") == std::string::npos || turns != 2) { printf("the held key does not talk\n"); wrong++; } }
  { // recording the day: the pages stay as they are, the screen may sleep, and then a red point stays on it. It is drawn once
    Face f = face({}); f.board.power = false; f.recording = true; f.board.unsent = 3; f.recordedFrom = now - 5 * 3600000 - 420000; f.show("record"); shot(f, "02-my-day");
    if (f.busy()) { printf("recording keeps the screen on\n"); wrong++; }
    now += 1000000; int drawn = 0; for (int i = 0; i < 200; i++) if (f.draw(ring, now += 40)) { paint(f); drawn++; } shot(f, "12-records-asleep");
    if (drawn != 1 || !f.asleep(now) || f.brightness(now) < 20) { printf("the sleeping screen was drawn %d times, light %d\n", drawn, f.brightness(now)); wrong++; }
    f.slumber.sleeps = true; f.fresh = true; if (f.draw(ring, now += 40) || f.brightness(now)) { printf("while its owner sleeps the screen is not dark\n"); wrong++; } f.slumber.sleeps = false;
    f.recording = false; f.fresh = true; if (f.draw(ring, now += 40) || f.brightness(now)) { printf("without a recording the sleeping screen is not dark\n"); wrong++; }
    ring = Ring(); ring.begin(malloc); now = 1000; }
  if (!movements.empty()) { // Home says how long it records, above the clock. What is only changed there must be what a new picture shows; the figure below moves on
    Face f = face({}); f.board.power = false; f.recording = true; f.recordedFrom = now - 59 * 60000 - 50000; f.show("home"); std::vector<uint16_t> had;
    auto same = [&](const char *when) { paint(f); had.assign(points, points + SIDE * SIDE); f.fresh = true; f.draw(ring, now); paint(f); if (memcmp(had.data(), points, 80 * SIDE * 2)) { printf("the recording's time on Home is not drawn whole: %s\n", when); wrong++; } };
    for (int i = 0; i < 100; i++) if (f.draw(ring, now += 40)) paint(f);
    same("minutes"); for (int i = 0; i < 200; i++) if (f.draw(ring, now += 40)) paint(f);
    same("the hour"); shot(f, "31-home-records"); const auto with = had;
    f.moment = true; f.momentFrom = now; for (int i = 0; i < 9; i++) if (f.draw(ring, now += 40)) paint(f);
    same("a moment"); f.moment = f.recording = false; for (int i = 0; i < 9; i++) if (f.draw(ring, now += 40)) paint(f);
    same("nothing"); if (had == with) { printf("Home does not show that it records\n"); wrong++; } shot(f, "31-home");
    ring = Ring(); ring.begin(malloc); now = 1000; }
  { // a finger that rests a little before it swipes neither talks nor records; one that holds still does talk
    Face f = face({}); std::string said; bool records = false; f.say = [&](const std::string &w) { said += w + ";"; }; f.record = [&](bool on) { return records = on; };
    auto swipe = [&](int rest) { f.touch(330, 226, true, now += 900); for (int i = 0; i < rest; i += 16) { f.touch(330 - (i > 200) * 12, 226, true, now += 16); f.draw(ring, now); } for (int x = 318; x > 150; x -= 14) { f.touch(x, 226, true, now += 16); f.draw(ring, now); } f.touch(150, 226, false, now += 16); f.touch(233, 226, true, now += 40); f.touch(233, 226, false, now += 40); for (int i = 0; i < 60; i++) f.draw(ring, now += 16); };
    for (int i = 0; i < 8; i++) swipe(i * 150);
    if (said.find("talk") != std::string::npos || said.find("light") != std::string::npos || said.find("music") != std::string::npos || said.find("say") != std::string::npos || records) { printf("a swipe did more than swipe: %s\n", said.c_str()); wrong++; }
    f.show("record"); f.touch(80, 290, true, now += 900); f.touch(80, 290, false, now += 60); if (records) { printf("a tap beside the button recorded\n"); wrong++; }
    f.touch(233, 196, true, now += 900); f.touch(233, 196, false, now += 60); if (!records) { printf("the button does not record\n"); wrong++; } f.record = [](bool) { return false; }; f.touch(233, 196, true, now += 900); f.touch(233, 196, false, now += 60);
    f.show("home"); said.clear(); f.touch(233, 120, true, now += 900); for (int i = 0; i < 50; i++) { f.touch(234, 121, true, now += 16); f.draw(ring, now); } if (said.find("talk 1") == std::string::npos) { printf("holding does not talk\n"); wrong++; } f.touch(234, 121, false, now); }
  { Face f = face({"mood listening", "heard What do I have to do before the workshop closes"}); f.board.loud = .06f; for (int i = 0; i < 12; i++) f.fresh = true, now += 33, f.draw(ring, now), paint(f); shot(f, "03-listening"); }
  shot(face({"mood thinking", "heard What do I have to do before the workshop closes", "doing Looks at your reminders"}), "04-thinking");
  { Face f = face({"mood done", "mood thinking", "mood answering", "answer Call them before six about the hinge. Bring the printed ring too, it’s on your desk."}); f.choice.loud = 0; shot(f, "05-answer"); }
  { Face f = face({"mood thinking", "mood done", "answer The ring holds the glass. The plate behind it keeps the battery off the board, so nothing presses on it.\\n\\nThree things to check before you print:\\n- the size of the magnetic pins\\n- the plug of your converter, from the front of the glass\\n- how thick the chain is, with its small ring at the end\\n\\nPrint the ring first, because it is quick and shows at once whether the glass fits."}); f.choice.loud = 0; shot(f, "06-long");
    f.touch(233, 300, true, now); for (int y = 300; y > 120; y -= 20) f.touch(233, y, true, now += 16); f.touch(233, 120, false, now); shot(f, "07-scrolled"); }
  shot(face({"ask 12\tDelete 3 files from Documents?\tDraft one.pages, Draft two.pages"}), "08-ask");
  shot(face({"note Your glasses are at 20%. Time to charge them."}), "09-note");
  { Face f = face({}); f.board.code = 42917; shot(f, "10-code"); }
  { Face f; dress(f); f.keepIn(malloc); shot(f, "11-first"); }
  { Face f = face({}); f.touch(330, 200, true, now); for (int x = 330; x > 150; x -= 20) f.touch(x, 200, true, now += 16); shot(f, "13-sliding"); f.touch(150, 200, false, now); for (int i = 0; i < 60; i++) if (f.draw(ring, now += 16)) paint(f); shot(f, "14-slid"); }
  { Face f = face({}); now += 100000; shot(f, "12-asleep"); now = 1000; }
  }
  if (wants("asis") || wants("anew")) { // a finger that slides, scrolls and turns the light, picture by picture: once as on the board, once with everything drawn anew
    std::vector<size_t> seen[2]; int rings = 0, few = 0;
    for (int anew = 0; anew < 2; anew++) {
      if (!wants(anew ? "anew" : "asis")) continue;
      static Ring own[2]; own[anew].begin(malloc);
      Face f; dress(f); f.keepIn(malloc); f.board.battery = 80; f.board.card = 29000; f.board.cable = true; now = 5000; memset(glass, 0, sizeof glass);
      auto news = [&](std::initializer_list<const char *> lines) { for (auto line : lines) f.take(line, now); };
      news({"clock 1766591040\t0", "mood rest", "weather 9\tCloudy", "today 18:00\tCall the workshop", "light 1\t62\tBedroom", "music 1\tA slow morning\tSomebody"});
      float x = 0, y = 0;
      auto finger = [&](float a, float b) { f.touch(x = a, y = b, true, now); };
      for (int i = 0; i < 2300; i++) {
        now += 16;
        const int at = i % 60;
        if (i < 240) { if (at < 14) finger(330 - at * 14, 200); else if (at == 14) f.touch(x, y, false, now); } // five pages on
        else if (i == 250) news({"music 0\tRondo\tMozart", "job Compare\tReading\tworking", "weather 7\tRain"});
        else if (i == 260) f.show("light");
        else if (i > 280 && i < 400) { const float a = (i - 340) / 60.f * 2.2f; finger(MIDDLE + 160 * sinf(a), MIDDLE - 160 * cosf(a)); }
        else if (i == 400) f.touch(x, y, false, now);
        else if (i == 420) finger(233, 233); else if (i == 424) f.touch(x, y, false, now);
        else if (i == 500) news({"mood thinking", "mood answering", "answer One.\\n\\nTwo.\\n\\nThree.\\n\\nFour.\\n\\nFive.\\n\\nSix.\\n\\nSeven."});
        else if (i > 540 && i < 900) { if (at < 14) finger(233, i < 780 ? 330 - at * 14 : 130 + at * 14); else if (at == 14) f.touch(x, y, false, now); }
        else if (i == 900) news({"mood rest"});
        else if (i == 1100) f.show("timer");
        else if (i > 1110 && i < 1200) { const float a = (i - 1110) / 9.f; finger(MIDDLE + 172 * sinf(a), MIDDLE - 172 * cosf(a)); } else if (i == 1200) f.touch(x, y, false, now);
        else if (i == 1203) finger(233, 200); else if (i == 1205) f.touch(x, y, false, now); // it waits
        else if (i == 1207) finger(233, 340); else if (i == 1209) f.touch(x, y, false, now); // cancelled
        else if (i == 1210) { f.show("home"); } else if (i > 1215 && i < 1300) { const int t = i - 1216; if (t == 0 || t == 8) finger(233, 230); else if (t == 3 || t == 11) f.touch(x, y, false, now); else if (t >= 20 && t < 30) finger(320 - (t - 20) * 14, 233); else if (t == 30) f.touch(x, y, false, now); else if (t >= 42 && t < 50) finger(140 + (t - 42) * 20, 233); else if (t == 50) f.touch(x, y, false, now); else if (t == 78) { if (!f.choosing && f.plush()) { printf("the long run changes no character\n"); wrong++; } } }
        else if (i == 1300) f.show("maps"); else if (i > 1300 && i < 1350) { if (i == 1330) f.show("today"); if (i == 1332) news({"later 5", "note Call them"}); if (i == 1342) finger(316, 340); if (i == 1345) f.touch(x, y, false, now); }
        else if (i == 1350) f.show("moods");
        else if (i > 1355 && i < 1390) { const float a = (i - 1355) * .15f; finger(MIDDLE + 148 * sinf(a), MIDDLE - 148 * cosf(a)); } else if (i == 1390) f.touch(x, y, false, now);
        else if (i == 1410) { f.show("home"); f.tilt(.97f, 0, .1f, now); now += 26000; f.wake(now); }
        else if (i > 1410 && i < 1900) { // it hangs, swings a little, and Cauta's eyes do what Cauta does
          f.tilt(.97f, .2f * sinf(i / 11.f), .1f, now);
          if (i == 1500) news({"mood listening"}); else if (i == 1560) news({"mood thinking"}); else if (i == 1640) news({"mood speaking", "answer Secret."}); else if (i == 1720) news({"mood done"}); else if (i == 1800) news({"mood rest"});
          if (i == 1450 && f.held() != "hangs faces ") { printf("the long run shows no eyes: %s\n", f.held().c_str()); wrong++; }
          f.board.loud = i > 1640 && i < 1720 ? .04f : 0;
        }
        else if (i == 1900) { for (int k = 0; k < 20; k++) f.tilt(0, 0, 1, now); news({"chat c1\tPendant\tdone\tReady."}); f.show("claude"); f.wake(now); }
        else if (i > 1910 && i < 1930) f.tilt(.3f, i & 1 ? 1.1f : -1.1f, .6f, now);
        else if (i == 1990) finger(277, 366); else if (i == 1993) f.touch(x, y, false, now);
        else if (i == 1996 && f.held().find("typing") == std::string::npos) { printf("the long run has no keyboard: %s\n", f.held().c_str()); wrong++; }
        else if (i > 2000 && i < 2200) { if (i % 20 < 8) finger(60 + i * 37 % 340, 184 + i * 7 % 3 * 59); else if (i % 20 == 8) f.touch(x, y, false, now); }
        else if (i == 2205) finger(233, 50); else if (i == 2207) f.touch(x, y, false, now); // the keyboard goes
        else if (i == 2215) f.show("home");
        else if (i >= 2220 && i < 2228) finger(233, 330 - (i - 2220) * 12); else if (i == 2228) f.touch(x, y, false, now); // up: the icons
        else if (i >= 2240 && i < 2270) { const float a = i < 2250 ? 1.4f : (i - 2240) * .2f; finger(MIDDLE + 160 * sinf(a), MIDDLE - 160 * cosf(a)); if (i == 2241 && !f.apps) { printf("the long run has no icons\n"); wrong++; } } else if (i == 2270) f.touch(x, y, false, now);
        else if (i == 2290) finger(233, 414); else if (i == 2293) f.touch(x, y, false, now);
        if (anew) f.anew();
        if (!f.draw(own[anew], now)) { seen[anew].push_back(0); continue; }
        sent(own[anew], f, !i); rings += !f.changed; few += f.changed && f.changed != ALL_ROWS;
        size_t sum = 7;
        for (int k = 0; k < SIDE * SIDE; k++) { const float u = k % SIDE - MIDDLE + .5f, v = k / SIDE - MIDDLE + .5f; if (u * u + v * v < 233.5f * 233.5f) sum = sum * 1000003 + glass[k]; }
        seen[anew].push_back(sum);
      }
    }
    int other = 0, at = -1;
    if (!part.empty()) { FILE *f = fopen((to + part + ".sums").c_str(), "wb"); fwrite(seen[part == "anew"].data(), sizeof(size_t), 2300, f); fclose(f); } // test.sh compares them
    else for (size_t i = 0; i < seen[0].size(); i++) if (seen[0][i] != seen[1][i]) { if (at < 0) at = int(i); other++; }
    printf("%zu pictures, %d of them only the ring, %d only some rows, %d points wrong", std::max(seen[0].size(), seen[1].size()), rings, few, wrong); if (part.empty()) printf(", %d unlike the ones drawn anew (first: %d)", other, at); puts("");
    wrong += other;
  }
  if (!wants("bench")) return wrong != 0;
  for (auto name : {"home", "today", "light", "music", "claude", "mouse", "record", "settings", "timer", "maps", "moods", "messages", "change", "eclipse"}) { // the board needs very roughly a hundred times as long
    Face f = face({}); const bool sun = std::string(name) == "eclipse"; if (sun) f.choice.soul = ECLIPSE, f.show("home"), f.take("answer Well, listen.", now), f.take("mood speaking", now); else f.show(name); auto from = std::chrono::steady_clock::now();
    if (std::string(name) == "change") f.choosing = true, f.nextOne(1, now), f.wake(now); // the heads that roll
    for (int i = 0; i < 200; i++) { if (std::string(name) == "change" && i % 10 == 9) f.nextOne(1, now); f.fresh = true, f.board.loud = sun * .06f, f.draw(ring, now += std::string(name) == "change" || sun ? 16 : 0), paint(f); }
    printf("%s %.2f ms  ", name, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count() / 200);
  }
  puts("on this Mac");
  return wrong != 0;
}
