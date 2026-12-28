// What the pendant shows and what a finger on it does. It knows nothing about the board: lines of text come in from Cauta,
// touches come in from the glass, a picture and short orders go out. So test/ runs exactly this on the Mac.
//
// From Cauta, one fact a line:   name, a space, the words (\n for a new line, a tab between parts)
// To Cauta:                      talk 1, talk 0, yes 12, no 12, stop, light on|off|60, music toggle|next|previous|louder|quieter,
//                                talk type (what is said comes back as: typed words), find map|see 1|way 1|by car|again|near food
#pragma once
#include <array>
#include <atomic>
#include <cstring>
#include <functional>
#include <thread>
#include "paint.h"
#include "souls.h"
#include "figure.h"
#include "eclipse.h"
#include "slumber.h"
#include "texts.h"
#include "maps.h"

class Face {
public:
  // What the board itself knows. battery -1: none. card: free megabytes, -1: no card
  struct { int battery = -1; bool charging = false, power = true, weak = false; int card = -1, unsent = 0; bool cable = false, air = false, busy = false, pocket = false; float loud = 0; uint32_t code = 0; int echo = 0; } board; // echo: 1 it listens for "Hear me", 2 it plays that
  struct { int light = 200, loud = 70, stay = 60; bool sun = true; bool air = true; int pace = 1; bool buzz = true; int soul = 0; bool tells = true; } choice; // tells: whether it says at once that somebody has written. // air: the hand moves the pointer, not the finger; pace: 0 slow, 2 fast
  // The computer whose mouse this is. mac: 0 none yet, 1 one is being looked for, 2 it is known but not here, 3 it is here
  int mac = 0;
  std::function<void(const std::string &)> types = [](const std::string &) {};
  std::function<void()> callMac = [] {}, findMac = [] {}; // kept by the board. loud: 0 to 100; stay: seconds until the glass sleeps on the battery
  Slumber slumber; bool records() const { return moment || (recording && !slumber.sleeps); } // the microphones are open for the card, and the white point says so
  bool recording = false, moment = false; uint32_t recordedFrom = 0, momentFrom = 0; 
  std::function<void(const std::string &)> say = [](const std::string &) {}; // to Cauta
  std::function<bool(bool)> record = [](bool) { return false; };              // the whole day, on the card. Tells whether it runs now
  std::function<bool(bool)> keep = [](bool) { return false; };                // a moment that its owner wants by itself. It works without the whole day, too
  std::function<void(int)> sound = [](int) {};                                 // 1: a few notes. 2: three seconds of the microphone, and back. Neither leaves the board
  enum { TICK, TALK, FINE, CALL }; // how it shakes
  std::function<void(int)> shake = [](int) {};                                 // the vibration motor, if there is one
  std::function<bool(const std::string &)> obeys = [](const std::string &) { return false; }; // spoken while it is a mouse: was it an order, such as "click"?
  std::function<void()> hush = [] {}, chosen = [] {}, louder = [] {}, forget = [] {};         // stop the voice; a choice changed; forget the phones
  using Work = std::function<void(uint16_t *slice)>; // it gets quick memory for so many rows
  std::function<void(const Work &)> share = [](const Work &work) { alignas(4) static uint16_t slice[SIDE * SLICE]; work(slice); }; // the same work on every core there is, at once
  bool memo = false;    // what is said now is only kept on the card: nobody hears it
  bool talking = false; // a finger is on it, or the key is down: the microphones are open
  uint32_t heardFrom = 0; // when Cauta last sent something

  // ---- From Cauta ----
  void take(const std::string &line, uint32_t now) {
    const size_t gap = line.find(' ');
    const std::string name = line.substr(0, gap);
    std::string words = gap == std::string::npos ? "" : line.substr(gap + 1);
    for (size_t at = 0; (at = words.find('\\', at)) != std::string::npos && at + 1 < words.size(); at++) words.replace(at, 2, words[at + 1] == 'n' ? "\n" : std::string(1, words[at + 1]));
    const bool first_ever = !heardFrom; heardFrom = now | 1;
    if (name == "clock") { const int was = offset; const bool had = epoch; epoch = strtoll(words.c_str(), nullptr, 10); const size_t t = words.find('\t'); offset = t == std::string::npos ? 0 : atoi(words.c_str() + t + 1); clockAt = now; if (!had || was != offset) renew(1 << HOME); return; } // a new minute draws the first page again, see compose()
    if (name == "mood") {
      if (words == mood) return;
      if (words == "listening" || (words == "thinking" && (mood == "rest" || mood == "done"))) aside = false; // a new talk
      if (words == "listening" || words == "thinking" || words == "answering" || words == "speaking") { if (!aside) { if (hidden) scroll = 0; hidden = false; } note.clear(); wake(now); }
      if (words == "thinking") { scroll = 0; answer.clear(); reads = false; voiceAt = voiceFrom = 0; saying.clear(); }
      if (words == "rest") now_ = false; else if (words != "done") now_ = true;
      if (first_ever && words == "done") hidden = true; // an old answer
      if (words == "rest" && (mood == "listening" || mood == "thinking") && heard.empty()) homeAt = now | 1; // nothing was heard: no message, only how to do it, for a moment
      mood = words; moodAt = now;
    }
    else if (name == "typed") { if (mousing) { if (!typing && obeys(words)) { buzz(FINE); return; } types(words + " "); lately(words + " "); } else if (typing) { if (!typed.empty() && typed.back() != ' ') typed += ' '; typed = (typed + words).substr(0, MOST_TYPED); mark(sheets[3], ALL_ROWS); } return; }
    else if (name == "heard") heard = words;
    else if (name == "saying") { saying = words; sayingAt = now | 1; return; } // the sentence that is heard from now on
    else if (name == "doing") doing = words;
    else if (name == "answer") {
      answer = words; wrapped.clear();
      for (size_t at = 0; at < answer.size(); at = std::min(answer.find('\n', at), answer.size() - 1) + 1) if (answer.compare(at, 2, "- ") == 0) answer.replace(at, 1, "•");
    }
    else if (name == "later") { later = words; return; } // the note that comes now is this reminder: it can be put off
    else if (name == "ideas") { if (words != ideas) { ideas = words; renew(1 << TODAY); } return; }
    else if (name == "note") {
      if (!words.empty() && words == own_.words && own_.at && ago(own_.at, now) < 3600000) { if (words != note) say("seen"); return; } // it rang here already, when Cauta was away
      if (!words.empty() && !later.empty()) { rings(words, later, now); return; }
      note = words; noteAt = now; if (!words.empty()) { wake(now); buzz(CALL); } }
    else if (name == "ask") { ask = words; askSent = false; if (!words.empty()) { wake(now); buzz(CALL); } }
    else if (name == "weather") { if (words != weather) { weather = words; renew(1 << HOME | 1 << TODAY); } return; }
    else if (name == "today") { if (words != today) { today = words; renew(1 << HOME | 1 << TODAY); } return; }
    else if (name == "light" || name == "lamps") { (name == "light" ? lightNews : lampsNews) = words; lightCame = true; return; } // see compose(): not under the finger
    else if (name == "music") { if (words != music) { music = words; renew(1 << MUSIC); } return; }
    else if (name == "chats") { if (words != chats) { chats = words; renew(1 << CLAUDE); } return; }
    else if (name == "chat") { if (words != chat) { chat = words; renew(1 << CLAUDE); } return; } // the one that is open: id, title, state, its last words
    else if (name == "texts") { texts.list(words); renew(1 << TEXTS); if (!wanted.empty() && texts.state == "ok") { const std::string who = wanted; wanted.clear(); if (const auto *one = texts.find_(who); one && page == TEXTS && texts.open.empty()) opens(one->id, one->name, one->group); } return; }
    else if (name == "text") { const bool low = scroll >= mostText() - 30 || !texts.came; if (texts.chat(words)) { if (low && page == TEXTS && !finger.down) scroll = mostText(), speed = 0; renew(1 << TEXTS); } return; }
    else if (name == "unread") { const int n = atoi(words.c_str()); if (n != unread) { unread = n; mark(sheets[4], iconRows(TEXTS)); renew(1 << HOME); } return; }
    else if (name == "quick") { texts.quick = words.empty() ? std::vector<std::string>{} : Texts::cut(words, '\n'); if (quicks) renew(1 << TEXTS); return; }
    else if (name == "finds") { halt(); const bool fresh_ = maps.found(words); if (fresh_) maps.cameAt = now | 1, finds(now); rollStale(0, 2 * SIDE); renew(1 << MAPS); if (page == MAPS) wake(now); return; }
    else if (name == "guide") { uint32_t is = 2166136261u; for (const char one : words) is = (is ^ uint8_t(one)) * 16777619u; if (is == maps.of || (words.empty() && !maps.guides())) return; /* the line changed, not the way */ maps.of = words.empty() ? 0 : is; const bool ran = maps.guides(); if (maps.guided(words)) maps.guideAt = now | 1, finds(now); else if (ran && page == MAPS && !apps) again(); renew(1 << MAPS); return; }
    else if (name == "going") { if (maps.goes(words)) { buzz(maps.state == "there" ? TALK : FINE); if (maps.view == Maps::GUIDE && page == MAPS && !apps) wake(now); else if (asleep(now) || (page == HOME && !apps)) maps.view = Maps::GUIDE, finds(now); } maps.follows(); renew(1 << MAPS); return; }
    else if (name == "chart") { if (unpacking_ && Maps::slotOf(unpacking_) == Maps::MAP) halt(); maps.charted(words); maps.mapAt = now | 1; return; }
    else if (name == "pic") { if (unpacking_ && Maps::slotOf(unpacking_) == Maps::slotIn(number(words, 1, ' '))) halt(); /* only what is read right now may not be written */ if (const int n = maps.piece(words); n >= 0) { if (n > Maps::MAP && maps.tiles[n - Maps::SMALL_] == Maps::NEVER) rollStale((n - Maps::SMALL_) * Maps::ROW, (n - Maps::SMALL_ + 1) * Maps::ROW); maps.took[n] = std::max(0, int(now - maps.cameAt)); renew(1 << MAPS); } return; }
    else if (name == "elsewhere") { const bool is = words == "1"; if (is != elsewhere) elsewhere = is, elsewhereAt = now; return; } // its voice comes out of the earphones that are joined to the iPhone
    else if (name == "arrived") { if (const std::string n = part(words, 2); n.empty() || n != toldNews) toldNews = n, wrote("whatsapp", part(words, 0), part(words, 1), "", now); return; } // id, name, number: both lines may tell it
    else return; // a fact this version does not show
    again(); // the pages stay as they are, ready for later
  }

  // ---- The finger, and the key ----
  uint32_t voiceCame = 0; // somebody spoke then
  bool keyed() const { return keyAt; } // the key is down, and means it
  void key(bool down, uint32_t now) {
    // held: talk. Pressed: home. Pressed twice: a moment begins or ends, without looking
    if (down) { slumber.wakes(now); wake(now); if (rang) { stopsRinging(); again(); return; } keyAt = now | 1; return; }
    if (talking && keyAt) end(now);
    else if (keyAt) { if (pressedOnce && now - pressedOnce < 500) { pressedOnce = 0; momentNow(now); } else { pressedOnce = now | 1; if (!board.code) { if (!ask.empty() && !askSent) ask.clear(); if (!quiet()) dismiss(); goHome(); } } } // pressed shortly: home, from anywhere
    keyAt = 0;
  }
  void momentNow(uint32_t now) {
    const bool runs = keep(!moment);
    if (runs == moment) { if (!moment) { note = board.card < 0 ? "A moment needs a memory card" : "Connect me once, I need the time"; noteAt = now; fresh = true; } return; }
    buzz(FINE); moment = runs; momentFrom = now; page = RECORD; sub = 0; apps = false; leave(); hidden = true; fresh = true;
  }
  void buzz(int how) { if (choice.buzz) shake(how); }
  // Where it is. 0 in the hand, 1 on its chain, 2 on its dock. Taken off the chain it is a mouse at once, if its computer is here
  void placed(int where, uint32_t now) {
    if (where == place) return;
    const int was = place; place = where; wake(now); buzz(FINE); openUntil = now + OPEN; faces = company = apps = false; if (was == 2) lean.off = now | 1;
    if (where) { typing = false; typesTo.clear(); leave(); page = HOME; sub = 0; apps = false; openUntil = now + (where == 2 ? 1500 : OPEN); again(); }
    else if (was == 1 && mac == 3 && plain(now)) { faces = false; page = MACMOUSE; mousing = true; pressed_ = looked = 0; again(); }
  }
  int place = 0;
  void sleepNow(uint32_t now) { if (asleep(now)) wake(now); else awakeUntil = dimUntil = now; fresh = true; }
  // How it is held. 1: the top of the glass, its right side, or the glass itself points to the sky
  void tilt(float up, float right, float front, uint32_t now) {
    hang(up, right, front, now); if (side()) { const float a = up, s = top == 1 ? 1 : -1; up = -s * right; right = s * a; }
    const float k = lean.at ? .3f : 1; lean.up += (up - lean.up) * k; lean.right += (right - lean.right) * k; lean.front += (front - lean.front) * k; lean.at = now | 1;
    if (mousing) { // in the hand, not on the chain. Held by its other side it turns over; flat it stays as it was
      lean.hangs = faces = false; const bool want = over ? lean.up < .42f : lean.up < -.42f;
      if (want == over || pressed_ || finger.down || talking) lean.since = now; else if (now - lean.since > 300) { over = want; lean.since = now; buzz(FINE); again(); }
      return; }
    const float jump = std::min(far_off(far_off(up - was_[0], right - was_[1]), front - was_[2]), 2.f); if (was_[3]) jolt = jolt * .8f + jump; was_[0] = up; was_[1] = right; was_[2] = front; was_[3] = 1;
    slumber.moved(jump > Slumber::MOVES, lean.hangs, now);
    if (jolt > 1.2f) { if (stirAt && ago(stirAt, now) > PATIENCE && quiet()) greetAt = now | 1; stirAt = now | 1; } // picked up: it comes, and says so
    if (jolt > SHAKEN && ago(dizzyAt, now) > 2500) shaken(now);
    if (front < -.8f) { if (!lean.down) lean.down = now | 1; else if (now - lean.down > 600 && lean.down != 1) { lean.down = 1; if (!quiet()) dismiss(); buzz(TICK); } } else if (front > -.4f) { if (lean.down == 1) dizzyAt = 0, liftAt = now | 1, wake(now); lean.down = 0; } // laid on its face: it is silent. Lifted: it is surprised
    const bool hung = lean.hangs ? lean.up > .62f && lean.front < .62f : lean.up > .8f && lean.front < .45f; // as on a chain: the glass looks away from its owner
    if (hung != lean.hangs) { lean.hangs = hung; if (hung) openUntil = now + 2500; else { lean.left = now | 1; } }
    if (hung && (faces || !board.power)) lean.hung = now | 1; // on the cable only once it showed its eyes: a hand that moves it about on the desk is no chain
    const bool worn = lean.hung && now - lean.hung < 5000; // it was hanging a moment ago: lifted and flat already means "to its owner"
    const bool lifted = lean.off && now - lean.off < 15000; // from its dock, where it stands on its head: in the hand it soon turns back
    const bool want = over ? !(lean.up > (worn ? .5f : lifted ? -.3f : .3f)) : lean.up < -.5f || (worn && lean.front > .7f && lean.up < .4f);
    if (want == over || finger.down || talking) lean.since = now; // for a moment, so that a shake does not turn it
    else if (now - lean.since > 180) { over = want; lean.since = now; again(); if (over) { if (place != 2) openUntil = now + 20000; wake(now); } }
    if (!hung && lean.left && (over || lean.front > .5f)) { lean.left = 0; wake(now); }
    const bool was = faces; faces = lean.hangs && page == HOME && !apps && !typing && int32_t(now - openUntil) >= 0; // never over a page that is in use: that stays until the glass sleeps
    if (was != faces) again();
  }
  std::string over_() const { return (board.code ? "code " : "") + std::string(ask.empty() ? "" : "question ") + (note.empty() ? "" : "note ") + (calls_in() ? "call " : "") + (mail.at ? "mail " : "") + (rang ? "rings " : "") + (typing ? "types " : "") + (talking ? "talks " : "") + (hidden ? "hidden " : "") + (apps ? "icons " : "") + mood + " page " + std::to_string(page) + " " + held(); } // for !glass: what lies on the glass, without its words
  int stands() const { return stood.pose.frame; } // for the test
  bool seen() const { return faced; } // the figure, or the old face, is on the glass
  std::string held() const { return std::string(side() ? top == 1 ? "side " : "side3 " : "") + (over ? "over " : "") + (lean.hangs ? "hangs " : "") + (faces ? "faces " : "") + (company ? "company " : "") + (mousing ? "mouse " : "") + (typing ? "typing" : ""); }
  void shaken(uint32_t now) { // it gets dizzy. What rings or speaks is silent
    if (finger.down || typing || mousing) return;
    dizzyAt = now | 1; wake(now); buzz(FINE); if (rang) rang = 0; else if (!quiet() && !talking) dismiss(); again(); }
  int clockIs(uint32_t now) const { return left(now); } // seconds on the timer
  bool twists() const { return page == TIMER && !apps && finger.down && !finger.woke && !finger.winds && plain(0) && far_off(finger.x - MIDDLE, finger.y - MIDDLE) < 100; } // held in the middle, the whole pendant is the knob
  void twist(float degrees, uint32_t now) { if (!twists() || fabsf(degrees) < .05f) return; if (!finger.twisted && (finger.strayed || now - finger.since < 300)) { twisted_ = 0; return; } /* a hand moves the pendant a little when it swipes: only a finger that lies still turns it */ twisted_ += degrees; if (!finger.twisted && fabsf(twisted_) < 6) return; finger.twisted = finger.strayed = true; wind(twisted_ * 1.5f, now); twisted_ = 0; wake(now); }
  float twisted_ = 0;
  static uint32_t ago(uint32_t at, uint32_t now) { return std::max<int32_t>(int32_t(now - at), 0); } // at may be a millisecond ahead: 0 means never
  bool covered() const { return faces || company; } // the face is on the glass: a touch is for the face, never for the mouse
  bool over = false; // the picture stands on its head, because its owner looks down on it
  // Which side of the board is up in its case: 0 its own top, 1 the USB port, 3 the side across from that. It feels that by itself when it hangs still
  int top = 0; bool turnsItself = true; static constexpr uint32_t SURE = 5000; std::function<void(int)> topped;
  bool side() const { return top & 1; }
  bool flips() const { return over != (top == 3); }
  void spot(float &x, float &y) const { if (side()) { const float a = x; x = SIDE - 1 - y; y = a; } if (flips()) x = SIDE - 1 - x, y = SIDE - 1 - y; } // from the glass to the picture
  void stand(int one) { if (one == top || one < 0 || one == 2 || one > 3) return; top = one; over = false; lean.at = 0; was_[3] = 0; jolt = 0; again(); if (topped) topped(top); }
  void hang(float up, float right, float front, uint32_t now) { // as the board itself feels it
    const int one = front > .45f || front < -.45f ? -1 : up > .85f ? 0 : right < -.85f ? 1 : right > .85f ? 3 : -1;
    if (one < 0 || one == top || !turnsItself || mousing || place == 2 || finger.down || talking) { sureFrom = 0; return; }
    if (one != sure || !sureFrom) { sure = one; sureFrom = now | 1; } else if (now - sureFrom > SURE) { sureFrom = 0; stand(one); if (!asleep(now)) buzz(FINE); }
  }
  int sure = 0; uint32_t sureFrom = 0;

  // Two fingers on the map: apart it grows, together it shrinks, and what lies between them stays between them. True: that was all they meant
  bool pinches(float x, float y, float x2, float y2, uint32_t now) {
    if (!finger.down) touch(x, y, true, now);
    if (finger.woke || typing || mousing || apps || talking || !mapped() || !(pictured() || lays_()) || !(plain(now) || (laid(now) && mood != "listening"))) return false;
    wake(now); auto &e = maps.eye; const float apart = std::max(far_off(x - x2, y - y2), 40.f), mx = (x + x2) / 2, my = (y + y2) / 2; finger.at = finger.twoAt = now; if (!plain(now)) hidden = aside = true, again();
    if (!finger.two) { finger.two = finger.pinched = finger.drags = finger.moved = finger.strayed = true; finger.onArc = false; finger.apart = apart; finger.k = e.k; maps.fastX = maps.fastY = 0; spark.much = 0; }
    else { const float k = std::clamp(finger.k * apart / finger.apart, .25f, 4.f), was = e.k; e.k = k;
      if (maps.view == Maps::GUIDE && !maps.free) maps.follows(); // directions stay with their owner
      else { maps.free = true; looks((finger.x - MIDDLE) / was - (mx - MIDDLE) / k, (finger.y - MIDDLE) / was - (my - MIDDLE) / k); }
      mark(sheets[MAPS % 3], ALL_ROWS); }
    maps.freeAt = now | 1; finger.x = mx; finger.y = my; return true; }
  void touch(float x, float y, bool down, uint32_t now) {
    if (down && !finger.down) {
      slumber.wakes(now);
      if (rang) { stopsRinging(); finger = {true, true, false, false, x, y, x, y, now}; finger.at = now; again(); return; } // any touch ends the ringing, and does nothing else
      if (!note.empty() && !bell() && ask.empty() && !board.code) { note.clear(); say("seen"); finger = {true, true, false, false, x, y, x, y, now}; finger.at = now; wake(now); again(); return; } // so does it with a message
      stirAt = now | 1; finger = {true, asleep(now) || (swipedAt && now - swipedAt < 260) || (covered() && (calls_in() || mail.at)), false, false, x, y, x, y, now}; if (faces || company) { faces = company = false; again(); }
      if (!faces) openUntil = std::max(openUntil, now + OPEN);
      finger.drags = !finger.woke && mapped() && (pictured() || lays_()) && far_off(x - MIDDLE, y - MIDDLE) < 208 && !typing && !mousing && (plain(now) || (laid(now) && mood != "listening")); maps.fastX = maps.fastY = 0; // the map goes with it; from the edge it is a swipe, as everywhere
      finger.at = now; finger.turnX = finger.rx = x; finger.ry = y; speed = 0; if (!finger.woke) poked = true;
      wake(now);
      if (!finger.woke && !typing && !mousing && page != HOME && !plush()) { if (spark.much > 0) dirty |= rows_between(spark.y - SPARK, spark.y + SPARK); spark = {x, y, onArc(x, y) ? 0.f : 1.f, 0}; } // on the circle its own point is the light
      if (typing && !finger.woke && plain(now)) { finger.keys = true; pressAt(x, y, now); return; }
      if ((apps || colours() || page == MOODS) && !finger.woke && plain(now)) { finger.picks = true; pick(x, y); return; }
      if (!finger.woke) finger.onArc = onArc(x, y) && plain(now);
      finger.winds = !finger.woke && page == TIMER && !apps && plain(now) && fabsf(far_off(x - MIDDLE, y - MIDDLE) - BEADS) < 40; if (finger.winds) timer.startAt = 0;
      finger.bar = finger.woke || page != SETTINGS || !plain(now) || fabsf(x - MIDDLE) > 165 ? 0 : fabsf(y - LOUD_Y) < 28 ? 1 : fabsf(y - SHINE_Y) < 28 ? 2 : 0;
      return;
    }
    if (down) {
      wake(now);
      if (finger.two) { if (now - finger.twoAt < 60) return; finger.two = false; finger.x = x; finger.y = y; finger.at = now; return; } // one of two was lifted, or was not felt for a moment. The other one goes on from where it is
      const float dy = y - finger.y, passed = std::max<uint32_t>(now - finger.at, 4);
      finger.at = now;
      if (!faces) openUntil = std::max(openUntil, now + OPEN);
      if (finger.woke) return;
      if (finger.keys) { if (!talking) pressAt(x, y, now); finger.x = x; finger.y = y; return; }
      if (finger.rolls ? finger.picks : (apps || colours() || page == MOODS) && plain(now)) if (rolls(x, y)) { finger.x = x; finger.y = y; return; }
      if (finger.picks) { if (far_off(x - finger.x0, y - finger.y0) < 20) return; unpick(); finger.picks = false; } // it swipes: then it opens nothing
      if ((finger.onArc || finger.winds || finger.bar) && !finger.sure) { // along the circle or the bar it turns or pulls; across it, it is a swipe
        const float ax = x - finger.x0, ay = y - finger.y0, far = far_off(ax, ay), rx = finger.x0 - MIDDLE, ry = finger.y0 - MIDDLE; if (far < 10) return;
        const float in = fabsf(ax * rx + ay * ry) / std::max(far_off(rx, ry), 1.f), along = sqrtf(std::max(far * far - in * in, 0.f)); finger.sure = true;
        if (finger.bar ? fabsf(ay) > fabsf(ax) : in > along * 1.3f) { if (finger.winds && timer.set > 0 && !timer.runs) timer.startAt = now + 1000; finger.onArc = finger.winds = false; finger.bar = 0; }
      }
      if (finger.onArc) { turnLight(x, y, now); finger.x = x; finger.y = y; return; }
      if (finger.winds) { float by = (atan2f(x - MIDDLE, -(y - MIDDLE)) - atan2f(finger.x - MIDDLE, -(finger.y - MIDDLE))) * 180 / float(M_PI); by += by > 180 ? -360 : by < -180 ? 360 : 0; if (fabsf(by) < 90) { wind(by, now); finger.moved |= far_off(x - finger.x0, y - finger.y0) > 6; } finger.x = x; finger.y = y; return; }
      if (finger.bar) { pull(x, y); finger.x = x; finger.y = y; return; }
      if (far_off(x - finger.x0, y - finger.y0) > 9) finger.strayed = true; // the beginning of a swipe: neither talking nor a tap
      if (!finger.moved && far_off(x - finger.x0, y - finger.y0) > 16) {
        finger.moved = true;
        finger.sideways = fabsf(x - finger.x0) > fabsf(y - finger.y0);
      }
      if (!talking) strokes(x, now);
      if (finger.moved && !talking) {
        slidAt = now | 1;
        if (finger.drags) { if (!plain(now)) hidden = aside = true, again(); drags(x - finger.x, dy, passed, now); }
        else if (!finger.sideways && (reading(now) || slides(now))) { scroll -= dy; speed += (-dy / passed - speed) * .5f; scrolled(); }
      }
      finger.x = x; finger.y = y;
      return;
    }
    if (!finger.down) return;
    finger.down = false;
    if (now - finger.at > 80) speed = 0; // it had stopped before it was lifted
    if (finger.keys) { finger.keys = false; if (talking) end(now); else release(now); return; }
    if (talking) return end(now);
    if (finger.picks) {
      const int one = picked; unpick();
      if (one >= 0) { buzz(TICK); if (!apps && page == MOODS) { if (one) { choice.soul = one - 1; chosen(); dressed(); } page = HOME; greetAt = now | 1; } else if (!apps) one ? colour(one - 1, now) : stepBack(); else page = one, sub = 0, apps = false, cameTo(); }
      speed = 0; again(); return;
    }
    if (finger.woke) return;
    if (finger.onArc) { turned = now | 1; tell(std::to_string(lamps[who].much)); return; }
    if (finger.winds || finger.twisted) { wound(now); return; }
    if (finger.bar) { const int bar = finger.bar; finger.bar = 0; pull(finger.x, finger.y, bar); chosen(); if (bar == 1) sound(1); return; }
    if (finger.pets) return;
    if (finger.moved) {
      const float far = far_off(finger.x - finger.x0, finger.y - finger.y0);
      if (far > 40) swipedAt = now | 1; // the chip sometimes loses a quick finger for a moment: what is left of the swipe is not a second one
      if (finger.drags) { swipedAt = 0; if (finger.pinched) pinched(now); if (now - finger.at > 80 || finger.two) maps.fastX = maps.fastY = 0; maps.freeAt = (finger.pinched ? now - 170 : now) | 1; return; }
      if (slides(now) && !finger.sideways) return; // it was moved, not left
      if (plain(now)) { if (far > 40) swiped(); }
      else if (calls_in() || mail.at) { if (far > 60 && !calls_in() && !board.code) { mail = {}; buzz(TICK); again(); } } // a call wants a button; a message can be swept away
      else if (!ask.empty()) { if (far > 60 && !askSent && !board.code) { ask.clear(); buzz(TICK); again(); } } // put aside, not answered: it still waits where it came from
      else if (bell()) { if (far > 60 && !board.code) noted(now); }
      else if ((finger.sideways || !reading(now)) && far > 60 && !board.code) { dismiss(); }
      return;
    }
    if ((finger.strayed && now - finger.since > 260) || now - finger.since > 800 || (slidAt && now - slidAt < 350)) return; // a page that was just swiped is not pressed
    buzz(TICK); tap(finger.x0, finger.y0, now);
    again(); sheets[page % 3].stale = ALL_ROWS; // the pages beside it did not change
  }

  // ---- Every moment ----
  bool quiet() const { return hidden || mood == "rest" || (mood == "done" && answer.empty()); } // done, but its words are not here: they were from before a restart
  bool plain(uint32_t) const { return !board.code && ask.empty() && note.empty() && !calls_in() && !mail.at && (typing || mousing ? !talking || dictates : !talking && quiet()); } // the pages are in view
  bool elsewhere = false; uint32_t elsewhereAt = 0; // the sound itself is not here then, so the mouth moves by itself
  float mouthing(uint32_t now) { if (elsewhere && ago(elsewhereAt, now) > 180000) elsewhere = false; return elsewhere && (mood == "speaking" || mood == "answering") ? .055f * (.55f + .45f * sinf(now / 61.f)) * (.6f + .4f * sinf(now / 233.f)) : 0; }
  bool speaks() const { return choice.loud > 0 || elsewhere; } // there is no switch that could be hit by mistake: without any volume the words are shown
  bool voiced() const { return speaks() && !reads && !hidden && (mood == "answering" || mood == "speaking" || (mood == "done" && now_ && !answer.empty())); } // it speaks with its face. The board before its feet shows what it says; a tap there makes it large
  // It said everything: then it is at home again. No sound came, because the computer that makes the voice is away: the words are shown, so no answer is lost
  void spoken(uint32_t now) {
    if (!voiced()) return;
    if (!talking && board.loud > .002f) voiceAt = now | 1, voiceFrom = voiceFrom ? voiceFrom : voiceAt;
    if (!voiceAt && ago(moodAt, now) > SILENT) { reads = true; scroll = 0; again(); }
    else if (voiceAt && mood == "done" && ago(voiceAt, now) > STAYS && ago(moodAt, now) > STAYS) { hidden = true; homeAt = 0; again(); }
  }
  static constexpr uint32_t SILENT = 12000, STAYS = 6000;
  std::string board_(uint32_t now) { // two lines of what is heard at this moment. Without `saying` it follows the whole answer, as fast as people talk
    const std::string &text = saying.empty() ? answer : saying; if (text != boardOf) boardOf = text, boardLines = lines_of(SMALL, text, 256);
    const uint32_t from = saying.empty() ? voiceFrom : sayingAt; float left = from ? ago(from, now) * .0155f : 0; size_t one = 0;
    while (one + 1 < boardLines.size() && left > boardLines[one].size()) left -= boardLines[one++].size() + 1;
    one &= ~size_t(1); return one < boardLines.size() ? boardLines[one] + (one + 1 < boardLines.size() ? "\n" + boardLines[one + 1] : "") : ""; }
  std::string saying, boardOf; std::vector<std::string> boardLines; uint32_t sayingAt = 0, voiceFrom = 0;
  bool reading(uint32_t) const { return !voiced() && !board.code && ask.empty() && note.empty() && !talking && !quiet() && (mood == "answering" || mood == "speaking" || mood == "done"); }
  bool asleep(uint32_t now) const { return int32_t(now - awakeUntil) >= 0 && !busy(); }
  bool busy() const { return rang || calls_in() || talking || board.code || !ask.empty() || (!hidden && (mood == "listening" || mood == "thinking" || mood == "answering" || mood == "speaking")); }
  bool vivid(uint32_t now) const { return choice.sun && !asleep(now); } // the glass's bright mode, with its strong colours
  int brightness(uint32_t now) const { // the same in the hand as on the cable. Shortly before the dark it is a little less, in the same colours
    const int most = choice.light;
    return asleep(now) ? (board.power ? 110 : records() ? 60 : 0) : int32_t(now - dimUntil) >= 0 && !busy() ? std::max(most * 3 / 4, 10) : most; }
  bool linked(uint32_t now) const { return board.pocket || (heardFrom && int32_t(now - heardFrom) < 30000); } // pocket: the iPhone's app sleeps, and wakes when it is needed

  // A picture is put together from sheets. A sheet is only written again when its words change. The ring, the small circle
  // and the light of a recording are added to each few rows on their way to the screen.
  // ---- All pages at once: icons of glass around Cauta's eyes. A tap opens one; a finger that glides round the circle reads their names
  int seconds(uint32_t now) const { return left(now); } bool ringing() const { return rang; } const std::string &note_() const { return note; } const std::string &day_() const { return today; } // for tests
  size_t heardSoFar() const { return heard.size(); } // for tests: how many letters, not which
  auto peek() const { struct { const Maps &maps; bool pictured; int wanted, done, going, sheet; const Texts &texts; const Mail &mail; const Call &call; float scroll; const std::string &typed; int unread; } is{maps, pictured(), maps.wants() < 0 ? 0 : maps.id(maps.wants()), unpacked_, unpacking_, sheets[0].key, texts, mail, call, scroll, typed, unread}; return is; }
  int where() const { return page; } int points() const { return picked; } bool touched() const { return finger.down; }
  bool deaf = false; // the finger comes from a test, not from a hand: it never opens the microphone
  int lit() const { if (first == black()) return SIDE; int n = 0; for (int i = 0; first && i < SIDE * SIDE; i++) n += first[i] != 0; return n; } // for !speed: a page that is empty is quick, too
  bool apps = false; void open() { apps = true; named = -1; tapAt = 0; choosing = false; sub = 0; picked = -1; speed = 0; ringOf(); buzz(TICK); again(); }
  void stepBack() { if (!sub) return open(); sub = 0; buzz(TICK); again(); } // from a list or the colours to their page
  void goHome() { if (mousing) leave(); typing = false; typesTo.clear(); if (page != HOME || apps) buzz(TICK); page = HOME; sub = 0; apps = false; speed = 0; faces = company = choosing = false; tapAt = 0; if (aside && (mood == "thinking" || mood == "answering" || mood == "speaking")) aside = hidden = false; again(); } // at home it goes on with what it was telling
  // Tapped twice, it can be changed: a swipe to the side brings the next one
  static constexpr uint32_t TWICE = 300; uint32_t tapAt = 0, chooseAt = 0; bool choosing = false;
  void dressed() { for (auto &one : sheets) one.stale = ALL_ROWS; again(); }
  void nextOne(int by, uint32_t now) { roll += by; choice.soul = (choice.soul + by + SOULS) % SOULS; chooseAt = now | 1; chosen(); dressed(); buzz(TICK); again(); }
  int fed = -1;
  void moments(uint32_t now) { // what waits for its time
    alone_(now);
    if (fed != board.power) { if (fed == 0) { petAt = now | 1; tells(board.battery > 95 ? "I'm full, thank you" : "Mmh, energy", now); } fed = board.power; }
    if (mood == "thinking" && !talking && ago(moodAt, now) > 25000 && (!heardFrom || ago(heardFrom, now) > 25000)) { mood = "rest"; moodAt = now; note = "No answer came. Is your iPhone near, and online?"; noteAt = now; again(); }
    if (tapAt && !finger.down && ago(tapAt, now) >= TWICE) { tapAt = 0; if (page == HOME && !apps && plain(now)) open(); }
    if (choosing && (page != HOME || apps || !plain(now) || (!finger.down && ago(chooseAt, now) > 6000))) { choosing = false; again(); } }
  // Stroked to and fro, it is happy
  uint32_t petAt = 0, toldAt = 0; const char *line_ = ""; int played = 0; void tells(const char *words, uint32_t now) { line_ = words; toldAt = now | 1; }
  void strokes(float x, uint32_t now) {
    if (page != HOME || apps || choosing || !plush() || !plain(now)) return; const float d = x - finger.turnX;
    if (!finger.way) { if (fabsf(d) > 20) finger.way = d > 0 ? 1 : -1, finger.turnX = x; return; }
    if (d * finger.way > 0) finger.turnX = x; else if (fabsf(d) > 20) { finger.way = -finger.way; finger.turnX = x; if (++finger.turns < 2) return; if (!finger.pets) tells(soul().petted, now); finger.pets = true; petAt = now | 1; buzz(FINE); } }
  void swiped() { // the same in every direction. On Home it opens the icons; everywhere else it leads one step back: list, page, icons, Home
    if (typing || mousing) return;
    if (choosing) { const float x = finger.x - finger.x0; if (fabsf(x) > fabsf(finger.y - finger.y0)) nextOne(x < 0 ? 1 : -1, finger.at); else choosing = false, again(); return; }
    if (page == HOME && !apps) return open();
    if (page == CLAUDE && !apps && !chat.empty()) { chat.clear(); renew(1 << CLAUDE); say("claude close"); buzz(TICK); again(); return; }
    if (page == TEXTS && !apps && (quicks || !texts.open.empty())) return backText();
    if (page == MAPS && !apps && explored()) { buzz(TICK); return here(finger.at); } // moved or zoomed: first the map as it was
    if (page == MAPS && !apps && maps.view != Maps::AROUND) return backMaps();
    apps ? goHome() : stepBack(); }
  void unpick() { mark(sheets[apps ? 4 : page == MOODS ? MOODS % 3 : 0], pickRows(picked) | pickRows(0) | ownRows()); picked = -1; }
  Rows ownRows() const { return page == MOODS && !apps ? pickRows(choice.soul % SOULS + 1) : 0; } // who it is now is bright only while nobody else is pointed at
  template <class Give> void keepIn(Give give) { // with the figures, the ball of glass needs no memory
    for (auto &sheet : sheets) sheet.canvas.points = (uint16_t *)give(SIDE * SIDE * 2); if (ready()) dial.begin(give, ARC, 11, TEAL, LIME); if (ready() && !plush()) orb.begin(give); }
  // What plays on the iPhone itself, if it is paired here: then the buttons go straight to it
  std::function<bool(int)> sings = [](int) { return false; }; bool phoneHere = false; int phoneLoud = -1; uint32_t loudAt = 0; std::string phoneSong;
  void phoneSings(bool here, const std::string &words, int much, uint32_t now) { if (here == phoneHere && words == phoneSong && much == phoneLoud) return; if (here && phoneHere && much != phoneLoud) loudAt = now | 1; phoneHere = here; phoneSong = words; phoneLoud = much; renew(1 << MUSIC); }
  const std::string &song() const { return phoneHere ? phoneSong : music; }
  void wishes(int one, const char *words) { if (!(phoneHere && sings(one))) say(words); }
  bool ready() const { return sheets[3].canvas.points; }
  bool headed() const { return orb.points(); }
  void anew() { remake = true; } // for the test: nothing drawn before counts, but the next picture comes when it would have come

  Across across; // how wide the changed rows are
  Rows changed = 0; bool ringMoved = true; // since the last picture
  bool draw(Ring &ring, uint32_t now) { // true: there is a new picture, for paint()
    if (!compose(ring, now)) return false;
    const Shown is = {first, page, sub, dots};
    ringMoved = !ring.rests();
    first_ = first;
    changed = is == shown ? dirty : ALL_ROWS; across = own && changed == own ? ownAcross : Across{}; own = 0;
    shown = is; dirty = 0;
    return true;
  }

private:
  bool compose(Ring &ring, uint32_t now) {
    arrives(now); moments(now); tellsWhere(now);
    if (calls_in() || mail.at) callsOut(now);
    if (finger.down && (onIt(finger.x0, finger.y0) || (inChat(now) && finger.y0 < 436) || (shown_() && plain(now))) && !finger.woke && !finger.moved && !finger.strayed && !talking && int32_t(now - finger.since) > HOLD && ask.empty() && note.empty() && !board.code) begin(now);
    if (finger.keys && !talking) held(now);
    ticks(now); if (rang) rings(now); spoken(now);
    if (lightCame && !(finger.down && (finger.onArc || finger.picks)) && !(turned && now - turned <= 2500)) { lightCame = false; shine(lightNews, lampsNews); } // what the lamps say, once the finger has done
    if (keyAt && !talking && now - keyAt > 350) begin(now);
    if (!plain(now) && finger.picks) { finger.picks = false; sheets[apps ? 4 : page == MOODS ? MOODS % 3 : 0].stale |= pickRows(std::max(picked, 0)) | pickRows(0); picked = -1; }
    if (bell()) { if (rung < 2 && ago(noteAt, now) > (rung ? 300000u : 60000u)) { rung++; wake(now); buzz(CALL); } } // nobody saw it: once more, and then it waits
    else if (!note.empty() && now - noteAt > 8000) { note.clear(); say("seen"); again(); }
    if (mood == "done" && !hidden && now - moodAt > 60000 && asleep(now)) dismiss();
    if (talking && now - talkFrom > 60000) forgotten(now); // a finger that forgot itself
    else if (talking && keyAt && int32_t(now - std::max(talkFrom, voiceCame)) > 12000) forgotten(now); // the key is down and nobody speaks: it is stuck, or something leans on it
    const bool dark = asleep(now), pages = plain(now), moves = !dark && (busy() || finger.down || speed != 0 || spark.much > 0 || rolling);
    if (dark && !board.power) { // black costs nothing on this glass. While it records, a white point says so
      const bool points = records(), stays = wasDark && pointed == points; wasDark = true; pointed = points;
      if (stays || !points) return false;
      for (auto &one : sheets) one.stale = ALL_ROWS;
      dots = taped = false; live = nullptr; liveRows = 0; dirty = ALL_ROWS; ring.none(); way.at = 0;
      first = sheet(3, -1, [](Canvas &) {});
      return true;
    }
    pointed = false;
    const Facts facts = {int(time(now) / 60), board.battery, board.card, recording ? int(now - recordedFrom) / 60000 : -1, board.charging, linked(now), dark, board.unsent, moment ? int(now - momentFrom) / 1000 : -1};
    if (facts.linked != known.linked || dark) fresh |= !(facts == known);
    if (facts.minute != known.minute) { renew(1 << HOME); mark(sheets[4], iconRows(0)); }
    if (facts.battery != known.battery || facts.charging != known.charging) renew(1 << HOME | 1 << SETTINGS);
    if (board.echo != echoed) { echoed = board.echo; renew(1 << SETTINGS); if (echoed) wake(now); }
    if (board.power != powered) { powered = board.power; openUntil = std::max(openUntil, now + OPEN); wake(now); } // taken off the cable, it stays awake for as long as its owner chose
    if (facts.card != known.card || facts.recorded != known.recorded || facts.unsent != known.unsent || facts.kept != known.kept) renew(1 << RECORD);
    if ((facts.recorded < 0) != (known.recorded < 0) || (facts.kept < 0) != (known.kept < 0)) dirty = ALL_ROWS; // the white point
    known = facts;
    if (dark != wasDark) { wasDark = dark; again(); }
    const uint32_t passed = std::min<uint32_t>(now - drawnAt, 100);
    if (!fresh && !dirty && !(mousing && pressed_ != looked) && now - drawnAt < uint32_t(moves ? faced && plush() ? 16 : 8 : board.power && !dark && int32_t(now - dimUntil) < 0 ? (board.busy ? 45 : lively ? 16 : 33) : lively && !dark ? 33 : 66)) return false;
    drawnAt = now;
    if (!finger.down && speed != 0) { scroll += speed * passed; speed *= expf(-float(passed) / 380); if (fabsf(speed) < .015f) speed = 0; scrolled(); }
    loud += (std::clamp(board.loud * 9, 0.f, 1.f) - loud) * (1 - expf(-float(passed) / 75));
    if (fresh || remake) { for (auto &one : sheets) { one.stale = ALL_ROWS; one.whole &= !remake; } dirty = ALL_ROWS; fresh = remake = false; }
    live = nullptr; liveRows = 0; taped = false; rollsNow = false; if (page != MAPS || apps) mapsNow = false;

    if (spark.much > 0) { // a light in the glass under the finger, at once; it goes when the finger goes, or moves on
      if (!finger.down || finger.moved || dark) { spark.much *= expf(-float(passed) / 70); if (spark.much < .04f || dark) spark.much = 0; }
      if (spark.much != spark.drawn) { spark.drawn = spark.much; dirty |= rows_between(spark.y - SPARK, spark.y + SPARK); } // while the finger rests, so does its light
    }

    // The ring glides from one way of moving to the next. speed: rounds a second
    bool still = false; // while a finger moves something, the ring waits: the big memory has enough to do
    auto glide_ = [&](float speed, float deep, float strong, float sweep, Colour one = MINT, Colour two = LIME) {
      if (still && way.at) { way.at = now | 1; ring.lay(way.turn / (2 * M_PI), way.deep, way.strong, way.sweep, one, two, 0); return; }
      if (plush() && !(faced && !figured()) && !dark) { ring.none(); way.at = 0; return; } // black all around: only the figure and the words
      if (faced && !way.waits && way.at) { way.waits = true; ring.lay(way.turn / (2 * M_PI), way.deep, way.strong, way.sweep, one, two, 0); return; } // the face goes first: the ring comes along with every second picture
      way.waits = false;
      const float k = way.at ? 1 - expf(-float(now - way.at) / 180) : 1, h = way.at ? 1 - expf(-float(now - way.at) / 60) : 1;
      way.speed += (speed - way.speed) * k; way.deep += (deep - way.deep) * h; way.strong += (strong - way.strong) * k; way.sweep += (sweep - way.sweep) * k;
      if (way.at) way.turn += way.speed * std::min<uint32_t>(now - way.at, 200) / 1000;
      way.at = now | 1;
      ring.lay(way.turn / (2 * M_PI), way.deep, way.strong, way.sweep, one, two, fabsf(way.strong - strong) + fabsf(way.deep - deep) + fabsf(way.sweep - sweep) > .03f ? 1 : std::clamp(1 + int(.4f / (.06f * way.speed * (13 * way.deep + 2.5f) + .01f)), 1, 4)); // a row that waits is never off by more than .4 points
    };
    if (loudAt && ago(loudAt, now) >= 1600) { loudAt = 0; renew(1 << MUSIC); }
    if (!lamps.empty()) dial.tint(mix(lamps[who].look, 0, .55f), mix(lamps[who].look, 0xFFFFFF, .12f)); // also for the menu, which makes that page ready before it is opened
    dots = lively = faced = false; first = nullptr;
    if (dark && plush()) { slumbers(now); ring.none(); way.at = 0; return true; }
    if (dark) { first = sheet(3, -1, [](Canvas &) {}); glide_(.05f, .3f, .34f, 0); return true; } // only the ring, slowly: Cauta is there
    if (!openUntil) openUntil = now + OPEN | 1;
    if (mac == 3 && callAt) callAt = 0; if (gaveUp(now) != wasLost) { wasLost = !wasLost; renew(1 << MACMOUSE); fresh = true; }
    if (mac != wasMac) { wasMac = mac; renew(1 << MACMOUSE); if (mousing && mac != 3) { leave(); typing = false; typesTo.clear(); note = "Your Mac is away"; noteAt = now; } if (mac == 1) wake(now); fresh = true; }
    const bool alone = board.power && !lean.hangs && linked(now) && page == HOME && !apps && pages && !typing && !mousing && !finger.down && (mood == "rest" || (mood == "done" && answer.empty())) && int32_t(now - openUntil) >= 0;
    if (alone != company) { company = alone; again(); }
    if (rang && !board.code && !talking && (page != HOME || apps)) { first = sheet(3, -8, [](Canvas &c) { c.centred(TEXT, MIDDLE + 9, "Time's up", INK); }); glide_(1.6f, .5f, 1, 1, AMBER, 0xFFD9A0); return true; } // over a page only the words
    if (rang && !board.code && !talking) { head(now, "Time's up", false); glide_(1.6f, .5f, 1, 1, AMBER, 0xFFD9A0); return true; }
    const bool first_page = pages && page == HOME && !apps && !typing && !mousing; if (!first_page) homeAt = 0; else if (!homeAt) homeAt = now | 1;
    if ((faces || company || first_page) && !board.code && !(company && calls_in())) { // others see the glass: Cauta's face, and nothing that is only for its owner
      head(now, !faces && !company ? hint(now) : ago(dizzyAt, now) < DIZZY && dizzyAt ? soul().shaken : toldAt && ago(toldAt, now) < 2600 ? line_ : "", talking || mood == "listening" || mood == "speaking");
      const bool asks = !ask.empty();
      if (asks || !note.empty() || calls_in()) glide_(.5f, .3f, .85f, 0, AMBER, 0xFFD9A0);
      else if (talking || mood == "listening") glide_(1.1f, .25f + loud * .9f, .8f + loud * .3f, 0, soul().below, soul().second);
      else if (mood == "thinking") glide_(2.1f, .55f, 1, 1, soul().below, soul().second);
      else glide_(.35f, mood == "speaking" ? .2f + loud * .7f : .22f, .6f, 0, linked(now) ? soul().below : SOFT, linked(now) ? soul().second : SOFT);
      return true;
    }
    if (pages && typing) {
      first = sheet(3, -5, [this](Canvas &c) { keyboard(c); });
      if (talking) glide_(1.1f, .25f + loud * .9f, .8f + loud * .3f, 0); else { ring.none(); way.at = 0; }
      return true;
    }
    if (pages && mousing) {
      if (pressed_ != looked) { // only the part that looks different is drawn anew
        const int a = pressed_ & 15, b = looked & 15, tools = 5; Rows rows = 0;
        if (a == tools || b == tools) rows |= rows_between(344, 438);
        if (a == 6 || b == 6) rows |= rows_between(36, 88);
        if ((a && (a < 5 || a == 8)) || (b && (b < 5 || b == 8)) || (pressed_ ^ looked) >> 8) rows |= rows_between(100, 330);
        looked = pressed_; mark(sheets[3], rows);
      }
      first = sheet(3, -6, [this](Canvas &c) { hold(c); });
      if (talking) glide_(1.1f, .25f + loud * .9f, .8f + loud * .3f, 0); else { ring.none(); way.at = 0; } // still: the hand is what moves
      return true;
    }
    if (pages && apps) {
      shades.of_(soul().above, soul().below); first = sheet(4, -7, [this, now](Canvas &c) { icons(c, now); });
      if (plush()) middle(now);
      const int next = std::max(picked, 0); if (sheets[next % 3].key != next || sheets[next % 3].stale) pageSheet(next, now, 6); // what the finger is on is made ready before it is lifted
      glide_(.35f, .22f, linked(now) ? .5f : .2f, 0, linked(now) ? tone() : SOFT, linked(now) ? second_() : SOFT);
      return true;
    }
    if (pages) {
      if (laidOut) laidOut = false, strip.clear(), mark(sheets[MAPS % 3], ALL_ROWS);
      if (page == TEXTS || listing()) settleTexts(now);
      if (page == MAPS) { if (results()) resultsAt = now | 1; unpacksOne(now); if (maps.view == Maps::GUIDE && linked(now) != wasThere) wasThere = !wasThere, renew(1 << TEXTS | 1 << MAPS); if (maps.view == Maps::GUIDE && maps.look >= 0 && !finger.down && ago(maps.lookAt, now) > 15000) maps.look = -1, renew(1 << MAPS); } // back to where its owner is
      const bool moves_ = movesMap(passed, now), pulls = moves_ || (finger.down && (finger.onArc || finger.bar || finger.winds)) || (slides(now) && ((finger.down && finger.moved) || speed != 0 || scroll < 0 || scroll > mostText())); still = pulls; rollsNow = pulls && !sub && listing(); if (moves_ != mapsNow) mapsNow = moves_, mark(sheets[MAPS % 3], ALL_ROWS);
      first = sub ? subSheet(sub) : pageSheet(page, now, SLICES, pulls ? LIVE : NOW);
      ringOf();
      if (!finger.down) { // what may come next is made ready, a little with every picture
        if (sheets[4].key != -7 || sheets[4].stale) { shades.of_(soul().above, soul().below); sheet(4, -7, [this, now](Canvas &c) { icons(c, now); }, 4); }
        else if (page == LIGHT && !lamps.empty()) for (int one : {1, 2}) if (one != sub && (sheets[one - 1].key != -7 - one || sheets[one - 1].stale)) { subSheet(one, 4); break; }
      }
      dots = !sub && page != MOODS && !(page == TEXTS && !texts.open.empty()) && page != MAPS;
      glide_(.35f, .22f, linked(now) ? .5f : .2f, 0, linked(now) ? tone() : SOFT, linked(now) ? second_() : SOFT);
      return true;
    }
    const bool hears = talking || mood == "listening";
    { const bool is = laid(now); const std::string says = !is ? "" : hears ? heard : mood == "thinking" ? (doing.empty() ? "One moment" : doing) : board_(now); const int bars = is && hears ? 1 + int(loud * 6) : 0;
      if (is != laidOut || says != strip) mark(sheets[MAPS % 3], rows_between(STRIP - 70, SIDE - 1)); else if (bars != stripBars) mark(sheets[MAPS % 3], rows_between(STRIP + 10, STRIP + 50));
      laidOut = is; strip = says; stripBars = bars; stripHears = hears;
      if (is) { unpacksOne(now); first = pageSheet(MAPS, now); glide_(1.1f, .25f, .6f, 0, soul().below, soul().second); return true; } }
    if (!board.code && ask.empty() && note.empty() && !calls_in() && !mail.at && (linked(now) || memo) && (hears || mood == "thinking" || voiced())) { // it listens, thinks and speaks with its face
      offers = voiced(); head(now, hears ? (heard.empty() ? "Listening" : heard) : mood == "thinking" ? doing : offers ? board_(now) : "", hears || (offers && !plush() && mood == "speaking")); offers = false;
      if (hears) glide_(1.1f, .25f + loud * .9f, .8f + loud * .3f, 0, soul().below, soul().second); else if (voiced()) glide_(.6f, .2f + loud * .7f, .8f, 0, soul().below, soul().second); else glide_(2.1f, .55f, 1, 1, soul().below, soul().second);
      return true;
    }
    if (reading(now)) settle();
    const bool scrolls = reading(now) && ((finger.down && finger.moved) || speed != 0);
    still = scrolls;
    first = sheet(3, -1, [this, now](Canvas &c) {
      if (board.code) code(c);
      else if (calls_in()) ringing_(c);
      else if (!ask.empty()) question(c);
      else if (talking || mood == "listening") listening(c, now);
      else if (!note.empty()) notice(c);
      else if (mail.at) post(c);
      else if (mood == "thinking") thinking(c, now);
      else reply(c, now);
    }, SLICES, scrolls ? LIVE : NOW);
    if (board.code) glide_(.5f, .3f, .7f, 0);
    else if (!ask.empty()) glide_(.5f, .3f, .85f, 0, AMBER, 0xFFD9A0);
    else if (talking || mood == "listening") glide_(1.1f, .25f + loud * .9f, .8f + loud * .3f, 0);
    else if (!note.empty() || calls_in() || mail.at) glide_(.5f, .3f, .75f, 0);
    else if (mood == "thinking") glide_(2.1f, .55f, 1, 1);
    else glide_(mood == "done" ? .3f : 1.4f, mood == "speaking" ? .2f + loud * .7f : .12f, mood == "done" ? .4f : .8f, 0);
    return true;
  }

public:
  // A piece of the glass `g` straight out of the list while it moves, already turned: true if that was all there is to it. It must be the same as paint() and turn()
  bool slidesBy(uint16_t *out, const Piece &g, bool over) const {
    if (mapsNow) return mapsBy(out, g, over);
    const int x0 = over ? g.y : SIDE - g.y - g.rows, a = over ? SIDE - g.x1 : g.x0, b = over ? SIDE - g.x0 : g.x1; // its columns in the picture begin here, and these are its rows
    if (!rollLies || !live || !rollsNow || !listing() || laidOut || (spark.much > 0 && x0 < spark.x + SPARK + 1 && x0 + g.rows > spark.x - SPARK - 1) || a < int(Maps::TOP) / SLICE * SLICE || x0 + g.rows > 440 || (rows_between(a, b - 1) & ~liveRows)) return false; // the thin line at the right is drawn as everything else
    const float most = mostRoll(); const int slid = int(lroundf(maps.slid)) - Maps::TOP, wide = b - a; Canvas fade{nullptr}; fade.top = Maps::TOP; fade.bottom = SIDE; fade.fadeTop = maps.slid > 2 ? 30 : 0; fade.fadeBottom = maps.slid < most - 2 ? 56 : 0; const int fadeA = std::min(int(Maps::TOP) + fade.fadeTop, b), fadeB = SIDE - fade.fadeBottom; // as in within()
    for (int k = 0; k < g.rows; k++) { const int x = over ? g.y + k : SIDE - 1 - g.y - k; uint16_t *row = out + k * wide;
      auto fades = [&](int y, uint16_t &p) { const uint16_t was = p; if (!was) return; p = 0; const uint32_t much = fade.dim(y); if (much >= 256) p = was; else if (much) Ink(far1(was)).on(p, much); };
      for (int n : {0, 1}) { const int from = std::max({a, int(Maps::TOP), n * SIDE - slid}), to = std::min(b, (n + 1) * SIDE - slid); if (from < to) memcpy(row + from - a, sheets[n * 2].canvas.points + x * SIDE + from + slid - n * SIDE, (to - from) * 2); }
      if (const int empty = std::min(b, std::max(int(Maps::TOP), -slid)); empty > a) memset(row, 0, (empty - a) * 2); if (const int empty = std::max(a, 2 * SIDE - slid); empty < b) memset(row + empty - a, 0, (b - empty) * 2);
      for (int y = a; y < fadeA; y++) fades(y, row[y - a]); for (int y = std::max(a, fadeB); y < b; y++) fades(y, row[y - a]);
      if (over) std::reverse(row, row + wide); }
    return true; }
  // The same for a map that goes with the finger: nothing lies on it then but its owner
  void pointOn(Canvas &c, float x, float y) const { c.disc(x, y, moment ? 8 : 6, moment ? AMBER : INK); } // white and small: it is always there while something is recorded
  bool mapsBy(uint16_t *out, const Piece &g, bool over) const {
    if (!mapBy(out, g, over)) return false;
    if (records()) { const int wide = g.x1 - g.x0; Canvas c{out - g.y * wide - g.x0, g.y, g.y + g.rows}; c.left = g.x0; c.right = g.x1; c.wide = wide; over ? pointOn(c, SIDE - 1 - 25, MIDDLE) : pointOn(c, 25, SIDE - 1 - MIDDLE); } // round, so it is the same turned
    return true; }
  bool mapBy(uint16_t *out, const Piece &g, bool over) const {
    const int x0 = over ? g.y : SIDE - g.y - g.rows, a = over ? SIDE - g.x1 : g.x0, b = over ? SIDE - g.x0 : g.x1, wide = b - a;
    if (!live || !plateLies || !plated() || spark.much > 0 || laidOut || (rows_between(a, b - 1) & ~liveRows)) return false;
    if (float x, y; ownerAt(x, y) && x0 < x + 34 && x0 + g.rows > x - 34) return false;
    if (maps.eye.k != 1) { const Lens l(maps.eye); int f0 = a, t0 = b; l.clips(l.y, f0, t0); // larger or smaller
      for (int k = 0; k < g.rows; k++) { const int x = l.at(l.x, over ? g.y + k : SIDE - 1 - g.y - k); uint16_t *row = out + k * wide; const bool on = x >= 0 && x < Maps::WIDE; const int f = on ? f0 : b, t = on ? t0 : b; std::fill(row, row + f - a, OUTSIDE);
        if (on) { const uint16_t *in = plate(x); int32_t at = l.y + f * l.step; for (int y = f; y < t; y++, at += l.step) row[y - a] = in[at >> 16]; } std::fill(row + t - a, row + wide, OUTSIDE); if (over) std::reverse(row, row + wide); }
      return true; }
    const int px = int(lroundf(maps.eye.x)) + Maps::HALF - 233, py = int(lroundf(maps.eye.y)) + Maps::HALF - 233, from = std::clamp(a, -py, std::max(a, Maps::WIDE - py)), to = std::clamp(b, from, std::max(from, Maps::WIDE - py));
    for (int k = 0; k < g.rows; k++) { const int x = px + (over ? g.y + k : SIDE - 1 - g.y - k); uint16_t *row = out + k * wide; const int f = x >= 0 && x < Maps::WIDE ? std::min(from, b) : b, t = std::max(f, std::min(to, b));
      std::fill(row, row + f - a, OUTSIDE); if (t > f) memcpy(row + f - a, plate(x) + f + py, (t - f) * 2); std::fill(row + t - a, row + wide, OUTSIDE); if (over) std::reverse(row, row + wide); }
    return true; }
  bool copies() const { return mapsNow || rollsNow; } // what goes out is only copied: slidesBy()
  bool onMap() const { return page == MAPS && mapped() && plated(); }
  bool mapMoves(bool yes) { const bool was = mapsNow; mapsNow = yes; if (yes) live = [](Canvas &) {}, liveRows = ALL_ROWS; else anew(); return was; } // only to measure
  bool calm() const { return live && (first == black() || eclipsed()); } // it is drawn anew each time and in one piece: a figure, the eclipse
  void paint(const Ring &ring, uint16_t *out, int y, int rows, int x0 = 0, int x1 = SIDE) const { // this part of the picture
    const uint16_t *one = first + y * SIDE;
    const int wide = x1 - x0;
    uint16_t *to = out;
    const bool draws = live && rows_between(y, y + rows - 1) & liveRows; // these are drawn here and now
    if (draws || first == black()) memset(out, 0, rows * wide * 2);
    if (draws) {
      Canvas c{out - y * wide - x0, y, y + rows}; c.left = x0; c.right = x1; c.wide = wide;
      live(c);
    } else if (first != black()) for (int i = 0; i < rows; i++, one += SIDE, to += wide) memcpy(to, one + x0, wide * 2);
    if (spark.much > 0 && y < spark.y + SPARK && y + rows > spark.y - SPARK) {
      Canvas over{out - y * wide - x0, y, y + rows}; over.left = x0; over.right = x1; over.wide = wide; over.shines(spark.x, spark.y, SPARK, GLASS, .34f * spark.much);
    }
    ring.add(out, y, rows, x0, x1);
    if ((dots && y < 428 && y + rows > 396) || (records() && y < 50)) {
      Canvas over{out - y * wide - x0, y, y + rows}; over.left = x0; over.right = x1; over.wide = wide;
      if (dots) for (int n = 0; n < PAGES; n++) { const auto at = seat(n, 10.5f); over.disc(MIDDLE + at[0], 412 + at[1], n == page ? 3.2f : 2, n == page ? tone() : SOFT, n == page ? 1 : .6f); } // the same circle, small: a tap opens it
      if (records() && !taped) pointOn(over, MIDDLE, 25);
    }
  }

  void show(const char *name) { tapAt = 0; choosing = false; apps = std::string(name) == "apps"; sub = std::string(name) == "colours" ? 1 : std::string(name) == "lamps" ? 2 : 0; page = sub || std::string(name) == "light" ? LIGHT : std::string(name) == "music" ? MUSIC : std::string(name) == "today" ? TODAY  : std::string(name) == "settings" ? SETTINGS : std::string(name) == "timer" ? TIMER : std::string(name) == "maps" ? MAPS : std::string(name) == "moods" ? MOODS : std::string(name) == "record" ? RECORD : std::string(name) == "mouse" ? MACMOUSE : std::string(name) == "claude" ? CLAUDE : std::string(name) == "messages" ? TEXTS : HOME; fresh = true; }
  int64_t time(uint32_t now) const { return epoch ? epoch + int32_t(now - clockAt) / 1000 + offset : 0; }
  void setClock(int64_t utc, int away, uint32_t now) { if (!epoch) { epoch = utc; offset = away; clockAt = now; fresh = true; } } // from the board's own clock
  int away() const { return offset; }
  bool showsOldAnswer() const { return hidden; }
  void wake(uint32_t now) { if (asleep(now)) { if (awakeUntil && ago(awakeUntil, now) > 4 * 3600000) longAt = now | 1; callAt = 0; if (!mousing && !typing && !timer.runs && !recording && !moment && !(page == MAPS && (maps.view == Maps::WAY || (maps.view == Maps::GUIDE && maps.guides()) || (awakeUntil && ago(awakeUntil, now) < (maps.view == Maps::AROUND ? 600000 : 3600000))))) page = HOME, sub = 0, apps = false; again(); if (quiet()) greetAt = now | 1; } awakeUntil = now + (board.power ? 900000 : choice.stay * 1000); dimUntil = now + (board.power ? 600000 : std::max(choice.stay - 6, 8) * 1000); }
  bool remake = false, fresh = true; // everything is drawn anew
  void again() { sheets[3].stale = dirty = ALL_ROWS; } // everything is sent anew, but the pages that are ready are kept

private:
  struct Facts { int minute = -1, battery = -2, card = -2, recorded = -1; bool charging = false, linked = false, dark = false; int unsent = 0, kept = -1;
    bool operator==(const Facts &o) const { return minute == o.minute && battery == o.battery && card == o.card && recorded == o.recorded && charging == o.charging && linked == o.linked && dark == o.dark && unsent == o.unsent && kept == o.kept; } } known;
  struct Sheet { Canvas canvas{nullptr}; int key = -2; bool whole = false; Rows stale = ALL_ROWS, black = 0; } sheets[5]; // three pages that were open or may come next, everything else, and the icons
  struct { double turn = 0; float speed = 0, deep = 0, strong = 0, sweep = 0; uint32_t at = 0; bool waits = false; } way;
  struct Shown { const uint16_t *first = nullptr; int page = 0, sub = 0; bool dots = false;
    bool operator==(const Shown &o) const { return first == o.first && page == o.page && sub == o.sub && dots == o.dots; } } shown;
  const uint16_t *first = nullptr, *first_ = nullptr; bool dots = false; // first_: of the last picture
  bool faced = false; // this picture is the face
  Rows dirty = ALL_ROWS, liveRows = 0, own = 0; Across ownAcross; // own: rows that only the face changed, and how wide
  std::function<void(Canvas &)> live;
  // NOW: write what is stale. LIVE: these words move with the
  // finger, so paint() draws the rows that changed straight for the screen; the big memory is too slow for that
  enum Way { NOW, LIVE };
  template <class Draw> const uint16_t *sheet(int which, int key, Draw draw, int most = SLICES, Way way = NOW) {
    Sheet &s = sheets[which]; if (const int is = unpacking_ ? Maps::slotOf(unpacking_) : Maps::SLOTS; which == 0 ? is <= Maps::MAP : which == 2 && is == Maps::MAP) halt(); // a picture may be on its way into this one
    if (s.key != key) { s.key = key; s.stale = ALL_ROWS; s.whole = false; }
    if (s.whole && way == LIVE) { live = draw; liveRows = s.stale; }
    if (!s.stale || (s.whole && way != NOW)) return s.canvas.points;
    Rows todo = 0;
    for (int n = 0; n < SLICES && most; n++) if (s.stale >> n & 1) { todo |= Rows(1) << n; most--; }
    std::atomic<int> next{0};
    std::atomic<uint32_t> blackLow{uint32_t(s.black)}, blackHigh{uint32_t(s.black >> 32)};
    share([&](uint16_t *slice) { // the cores take slice after slice
      for (int n; (n = next++) < SLICES;) {
        if (!(todo >> n & 1)) continue;
        const int y = n * SLICE, end = std::min(SIDE, y + SLICE), size = (end - y) * SIDE;
        Canvas c{slice - y * SIDE, y, end};
        c.clear(); draw(c);
        const uint32_t *words = (const uint32_t *)slice; bool black = true;
        for (int i = 0; i < size / 2 && black; i++) black = !words[i];
        std::atomic<uint32_t> &bits = n < 32 ? blackLow : blackHigh; const uint32_t bit = 1u << (n & 31);
        if (black && bits & bit) continue; // it was, and is
        if (black) bits |= bit; else bits &= ~bit;
        memcpy(s.canvas.points + y * SIDE, slice, size * 2);
      }
    });
    s.black = Rows(blackHigh) << 32 | blackLow;
    s.stale &= ~todo;
    if (!s.stale) s.whole = true;
    return s.canvas.points;
  }
  // The list of what was found is drawn once, as long as it is, into the two sheets that no page needs meanwhile. The finger only moves it, so nothing is written or cut out again
  static constexpr int ROLL = -14; void rollStale(float y0, float y1) { for (int n : {0, 1}) if (Sheet &s = sheets[n * 2]; s.key == ROLL - n && y1 > n * SIDE && y0 < (n + 1) * SIDE) s.stale |= rows_between(std::max(0.f, y0 - n * SIDE), std::min(SIDE - 1.f, y1 - n * SIDE)); }
  bool rollsNow = false, rollLies = false; // with the picture a quarter turned, the glass takes it column by column: then the list lies in the memory like that, too, and each piece of it is read in one go
  void writes(int n, Rows todo) {
    Sheet &s = sheets[n * 2]; s.black = 0; std::atomic<int> next{0}; const bool lies = rollLies;
    share([&](uint16_t *slice) { for (int k; (k = next++) < SLICES;) { if (!(todo >> k & 1)) continue; const int y = k * SLICE, end = std::min(SIDE, y + SLICE); Canvas c{slice - y * SIDE, y, end}; c.clear(); rolled(c, n * SIDE);
      if (!lies) memcpy(s.canvas.points + y * SIDE, slice, (end - y) * SIDE * 2); else for (int x = 0; x < SIDE; x++) { uint16_t *to = s.canvas.points + x * SIDE + y; const uint16_t *in = slice + x; for (int i = y; i < end; i++, in += SIDE) *to++ = *in; } } });
    s.stale &= ~todo; s.whole = !s.stale; }
  void rolls() { static_assert(MAPS % 3 == 1, "the list needs the sheets 0 and 2");
    if (rollLies != side()) rollLies = !rollLies, rollStale(0, 2 * SIDE);
    const int a = int(lroundf(maps.slid)), b = a + SIDE - Maps::TOP; bool more = !finger.down && speed == 0;
    for (int n : {0, 1}) { Sheet &s = sheets[n * 2]; const int key = ROLL - n, from = std::max(a - n * SIDE, 0), to = std::min(b - n * SIDE, SIDE); if (s.key != key) { if (!n && unpacking_ && Maps::slotOf(unpacking_) <= Maps::MAP) halt(); s.key = key; s.stale = ALL_ROWS; s.whole = false; }
      if (const Rows need = (from < to ? rows_between(from, to - 1) : 0) & s.stale) writes(n, need);
      else if (s.stale && more) { Rows some = 0, left = s.stale; for (int k = 0; k < 4 && left; k++) some |= left & -left, left &= left - 1; writes(n, some); more = false; } } } // what may be seen next, a little with every picture
  const uint16_t *pageSheet(int one, uint32_t now, int most = SLICES, Way way = NOW) { if (one == MAPS && page == MAPS && mapped() && lays_() && sheets[MAPS % 3].key == MAPS && sheets[MAPS % 3].whole) return sheets[MAPS % 3].canvas.points; /* what was there stays until the new map lies there */ if (one == MAPS && maps.view == Maps::LIST && !maps.cards.empty()) rolls(); return sheet(one % 3, one, [this, one, now](Canvas &c) { show(c, one, now); }, most, way); }
  void renew(int pages) { // these pages say something else now
    for (auto &one : sheets) if (one.key >= 0 && pages >> one.key & 1) one.stale = ALL_ROWS;
    if (pages >> page & 1) dirty = ALL_ROWS;
  }
  void mark(Sheet &one, Rows rows) { one.stale |= rows; dirty |= rows; }
  void scrolled() { if (listing() && plain(0)) { maps.slid = scroll; return mark(sheets[MAPS % 3], rows_between(Maps::TOP, SIDE - 1)); } page == TEXTS && !apps && plain(0) ? mark(sheets[TEXTS % 3], rows_between(TEXT_A, bottomText())) : mark(sheets[3], rows_between(84, 381)); }

  enum { HOME, MACMOUSE, CLAUDE, TODAY, MUSIC, LIGHT, TIMER, MAPS, RECORD, SETTINGS, MOODS, TEXTS, PAGES }; // what is used most lies nearest: the last one stands beside the first
  static constexpr float SPARK = 50; struct { float x = 0, y = 0, much = 0, drawn = 0; } spark;
  static constexpr int HOLD = 500; // ms until a finger that rests means talking
  static constexpr float ARC = 160;
  Dial dial; Orb orb; Canvas::Shades shades;
  std::string mood = "rest", heard, doing, answer, note, ask, weather, today, lightNews, lampsNews, music, chats, chat;
  std::vector<std::string> wrapped;
  int page = HOME;
  float scroll = 0, speed = 0, loud = 0; // speeds in points a millisecond
  bool lightCame = false;
  bool lively = false; // the eyes move: they get more pictures than the ring alone needs
  bool hidden = false, askSent = false, wasDark = false;
  uint32_t keyAt = 0, pressedOnce = 0; // the key: down since then; pressed shortly then
  int echoed = 0; bool powered = true;
  bool pointed = false; // the white point is on the sleeping screen
  uint32_t moodAt = 0, noteAt = 0, awakeUntil = 90000, dimUntil = 25000, drawnAt = 0, talkFrom = 0, clockAt = 0, turned = 0;
  int offset = 0;
  int64_t epoch = 0;
  struct { bool down = false, woke = false, moved = false, sideways = false; float x0 = 0, y0 = 0, x = 0, y = 0; uint32_t since = 0; bool onArc = false; int bar = 0; uint32_t at = 0; bool strayed = false, keys = false, picks = false, winds = false, twisted = false, sure = false, pets = false; float turnX = 0; int way = 0, turns = 0; bool rolls = false; float rx = 0, ry = 0, heading = 0, went = 0, bent = 0, turn = 0; bool drags = false, two = false, pinched = false; float apart = 0, k = 1; uint32_t twoAt = 0; } finger; // two: a second one is there now, on the map. // sure: it holds a control and is no swipe. keys: it is on the keyboard. picks: it is on the icons
  struct { float up = 0, right = 0, front = 0; bool hangs = false; uint32_t at = 0, hung = 0, left = 0, since = 0, off = 0, down = 0; } lean;
  float was_[4] = {}, jolt = 0; static constexpr float SHAKEN = 4; static constexpr uint32_t DIZZY = 1900; uint32_t dizzyAt = 0, liftAt = 0, homeAt = 0; // jolt: how hard it was shaken in the last moments, in g
  static constexpr uint32_t OPEN = 20000; uint32_t openUntil = 0; bool faces = false, company = false; // company: the same face on the desk, when nobody touches it for so long
  uint32_t slidAt = 0, swipedAt = 0;

  static std::string part(const std::string &words, int which, char gap = '\t') {
    size_t at = 0;
    while (which-- > 0) { at = words.find(gap, at); if (at == std::string::npos) return ""; at++; }
    return words.substr(at, words.find(gap, at) - at);
  }
  static int number(const std::string &words, int which, char gap = '\t') { return atoi(part(words, which, gap).c_str()); }

  void begin(uint32_t now) {
    if (deaf) return;
    memo = false;
    if (inChat(now)) { if (!reaches(now)) { keyAt = 0; return; } quicks = false; speed = 0; answers(""); finger.keys = finger.down; } // in a chat it is said to that person: the words come into the keyboard, and wait for the arrow
    if (!linked(now) && !mousing && !typing) { // nobody hears it now: it is kept on the card, as a moment of the day
      if (moment || recording) { tells("I'm recording already", now); keyAt = 0; again(); return; }
      if (!keep(true)) { note = "Nobody hears me yet. Open Cauta on your iPhone"; noteAt = now; keyAt = 0; again(); return; }
      leave(); hush(); buzz(TALK); choosing = false; tapAt = 0; talking = memo = moment = true; talkFrom = momentFrom = now; heard = "I'll keep it for later"; note.clear(); hidden = aside = false; mood = "listening"; moodAt = now; again(); return; }
    if (mousing && !linked(now)) { note = "Speaking needs Cauta: the cable, or your iPhone"; noteAt = now; keyAt = 0; again(); return; }
    if ((typing || mousing) && plain(now)) { hush(); talking = dictates = true; buzz(TALK); talkFrom = now; press = -1; mark(sheets[3], ALL_ROWS); say("talk type"); return; }
    typing = false; leave(); hush(); buzz(TALK); choosing = false; tapAt = 0; talking = true; talkFrom = now; heard.clear(); note.clear(); doing.clear(); hidden = aside = false; mood = "listening"; moodAt = now; lays = shown_(); again();
    say(!lays ? "talk 1" : maps.view == Maps::LIST ? "talk 1 list" : maps.view == Maps::CARDS ? "talk 1 card " + std::to_string(maps.at + 1) : maps.view == Maps::WAY || maps.view == Maps::GUIDE ? "talk 1 way" : "talk 1 map"); }
  // The microphones close, and stay closed until finger or key have been lifted. Before, a stuck key opened them again at once
  void forgotten(uint32_t now) {
    const bool key_ = keyAt; end(now); keyAt = 0; finger.strayed = true;
    if (key_) { note = "Is the button stuck? Hold the glass to talk"; noteAt = now; again(); }
  }
  void end(uint32_t now) {
    if (memo) { memo = talking = false; moment = keep(false); mood = "rest"; moodAt = now; hidden = true; heard.clear(); buzz(FINE); tells("Kept for later", now); again(); return; }
    if (dictates) { talking = dictates = false; mark(sheets[3], ALL_ROWS); say("talk 0"); return; }
    talking = false; mood = "thinking"; moodAt = now; doing.clear(); again(); say("talk 0"); }
  bool shown_() const { return page == MAPS && !apps && !typing && !mousing; } // what was found is on the glass
  bool lays = false; // asked from there: it listens and answers at the lower edge, and what was found stays in view
  bool laid(uint32_t now) const { return lays && shown_() && linked(now) && !board.code && ask.empty() && note.empty() && !calls_in() && !mail.at && !rang && (talking || mood == "listening" || mood == "thinking" || voiced()); }
  bool aside = false; // its owner left this talk for something else: it does not come back over that
  void dismiss() { hidden = aside = true; scroll = speed = 0; if (mood == "speaking" || mood == "answering") { hush(); say("stop"); } again(); }

  bool onIt(float x, float y) const { return faced && !apps && !typing && !mousing && (page == HOME || !quiet()) && fabsf(x - MIDDLE) < 125 && y > 84 && y < 400; } // it listens only when it is held itself, where it stands
  int shine() const { return std::clamp((choice.light - 10) * 100 / 245, 0, 100); }
  static int untilFull(int percent) { // minutes, for 1100 mAh at 400 mA: evenly up to about 85 of 100, slower after that
    return percent < 85 ? (85 - percent) * 1100 / 400 * 60 / 100 + 50 : std::max(5, (100 - percent) * 50 / 15);
  }
  void pull(float x, float, int which = 0) { // the bar under the finger
    const int much = std::clamp(int(lroundf((x - MIDDLE + 137) / 274 * 100)), 0, 100); which = which ? which : finger.bar;
    int &one = which == 1 ? choice.loud : choice.light; const int to = which == 1 ? much : 10 + much * 245 / 100;
    if (to == one) return;
    one = to; if (which == 1) louder();
    const float y = which == 1 ? LOUD_Y : SHINE_Y; mark(sheets[SETTINGS % 3], rows_between(y - 30, y + 30));
  }
  void bar(Canvas &c, float y, int much, const char *name) const {
    c.glass(MIDDLE, y, 330, 56, 28);
    const float wide = 56 + 274 * much / 100.f; c.block(MIDDLE - 165 + wide / 2, y, wide, 56, 28, tone(), .28f);
    c.words(SMALL, MIDDLE - 104, y + 8, name, INK);
    const std::string p = std::to_string(much) + "%"; const float at = MIDDLE + 142 - width_of(SMALL, p.c_str()); c.words(SMALL, at, y + 8, p, MIDDLE - 165 + wide > at - 4 ? INK : SOFT);
  }
  // ---- The lamps. The first one stands for all of them. Its page has two more behind it: 1 the colours, 2 which lamp
  struct Lamp { std::string name; bool on = false; int much = 0; Colour look = MINT; bool operator==(const Lamp &o) const { return name == o.name && on == o.on && much == o.much && look == o.look; } };
  std::vector<Lamp> lamps; int who = 0, sub = 0;
  struct Shade { const char *name; Colour look; }; // as Cauta calls them (core/bulb.py)
  static constexpr int SHADES = 12; static const Shade &shade(int n) {
    static constexpr Shade ALL[SHADES] = {{"white", 0xFFF1DC}, {"cold white", 0xD6E6FF}, {"cyan", 0x2FE4FF}, {"turquoise", 0x19E6B4}, {"green", 0x35E84A}, {"yellow", 0xFFDB26}, {"orange", 0xFF8A1C}, {"red", 0xFF3B30}, {"pink", 0xFF6CB8}, {"purple", 0xA848FF}, {"blue", 0x3A55FF}, {"warm white", 0xFFCB85}};
    return ALL[n]; }
  bool colours() const { return page == LIGHT && sub == 1 && !apps; }
  bool onArc(float x, float y) const { return page == LIGHT && !sub && !apps && !lamps.empty() && fabsf(far_off(x - MIDDLE, y - MIDDLE) - ARC) < 34 && !(y > 330 && fabsf(x - MIDDLE) < 84); }
  static Colour look_of(const std::string &hex) { // "#ff8800", never too dark to be seen on black
    if (hex.size() != 7) return MINT;
    const Colour is = strtoul(hex.c_str() + 1, nullptr, 16); const int most = std::max({is >> 16 & 255, is >> 8 & 255, is & 255}); return most < 150 ? mix(is, 0xFFFFFF, .3f) : is; }
  void shine(const std::string &all, const std::string &each) {
    const std::string was = who ? lamps[who].name : ""; std::vector<Lamp> now;
    if (!all.empty()) {
      now.push_back({"All lamps", number(all, 0) != 0, number(all, 1), look_of(part(all, 3))});
      for (int n = 0; n < 4; n++) { const std::string one = part(each, n, '\n'); if (one.empty()) break; now.push_back({part(one, 0), number(one, 1) != 0, number(one, 2), look_of(part(one, 3))}); } // so many fit on the glass
    }
    if (now == lamps) return;
    lamps = now; who = 0; for (size_t n = 1; n < lamps.size(); n++) if (lamps[n].name == was) who = int(n);
    relight(); if (lamps.empty()) sub = 0;
  }
  void relight() { renew(1 << LIGHT); for (int n : {0, 1}) if (sheets[n].key == -8 - n) sheets[n].stale = ALL_ROWS; } // the page, the colours, the list
  void tell(const std::string &what) { say("light " + what + (who ? "\t" + lamps[who].name : "")); }
  template <class Do> void each_(Do change) { change(lamps[who]); if (!who) for (auto &one : lamps) change(one); }
  void colour(int n, uint32_t now) { each_([&](Lamp &one) { one.look = shade(n).look; one.on = true; }); turned = now | 1; relight(); tell(shade(n).name); }
  const uint16_t *subSheet(int one, int most = SLICES) { return sheet(one - 1, page == TODAY ? -12 : -7 - one, [this, one](Canvas &c) { page == TODAY ? detail(c) : one == 1 ? palette(c) : choice_(c); }, most); }
  float rowY(int n) const { return MIDDLE + (n - (lamps.size() - 1) / 2.f) * 64; }
  void choice_(Canvas &c) const { // which lamp
    for (int n = 0; n < int(lamps.size()); n++) {
      const Lamp &one = lamps[n]; const float y = rowY(n), dy = fabsf(y - MIDDLE) + 26, wide = std::min(340.f, 2 * sqrtf(204 * 204 - dy * dy)), x = MIDDLE - wide / 2;
      if (!c.sees(y - 30, y + 30)) continue;
      c.glass(MIDDLE, y, wide, 54, 27, n == who ? tone() : GLASS, n == who ? 2.2f : 1.2f);
      if (one.on) c.disc(x + 29, y, 10, one.look); else c.ring(x + 29, y, 9, 1.4f, SOFT, .7f);
      const std::string much = one.on ? std::to_string(one.much) + "%" : "Off"; const float w = width_of(SMALL, much.c_str());
      c.words(SMALL, x + wide - 24 - w, y + 8, much, SOFT); c.brief(SMALL, x + 52, y + 8, one.name, wide - 52 - 24 - w - 12, INK);
    }
  }
  void palette(Canvas &c) const { // twelve colours in a ring. In the middle the lamp, as it is now
    const Lamp &one = lamps[who]; const int n = picked > 0 && !apps ? picked - 1 : -1; const Colour now = n >= 0 ? shade(n).look : one.look;
    c.disc(MIDDLE, 208, 34, now, n >= 0 || one.on ? 1 : .25f); c.glass(MIDDLE, 208, 72, 72, 36, GLASS, 1.6f);
    std::string name = n >= 0 ? shade(n).name : one.name; if (n >= 0) name[0] = char(toupper(name[0]));
    c.centredBrief(SMALL, 280, name, 170, n >= 0 ? INK : SOFT);
    for (int k = 0; k < SHADES; k++) {
      const auto at = seat(k + 1, WHEEL, SHADES); const float x = MIDDLE + at[0], y = MIDDLE + at[1]; if (!c.sees(y - 38, y + 38)) continue;
      const Colour is = shade(k).look; const bool on = k == n;
      c.disc(x, y, on ? 32 : 27, is); c.glass(x, y, on ? 72 : 62, on ? 72 : 62, on ? 36 : 31, is, on ? 2.6f : 1.4f);
      if (!on) c.disc(x - 8, y - 10, 5, 0xFFFFFF, .35f);
    }
  }
  void turnLight(float x, float y, uint32_t now) {
    float at = atan2f(x - MIDDLE, -(y - MIDDLE)) * 180 / float(M_PI); // 0 is up
    at = std::clamp(at, -135.f, 135.f);
    const int much = std::clamp(int(lroundf((at + 135) / 270 * 100)), 1, 100);
    Lamp &one = lamps[who]; if (much == one.much && one.on) return;
    const bool told = now - turned > 250, was = one.on; const float before = -135 + 2.7f * one.much, after = -135 + 2.7f * much;
    one.on = true; one.much = much; sheets[1].stale |= sheets[1].key == -9 ? ALL_ROWS : 0;
    if (told) { turned = now; tell(std::to_string(much)); }
    if (!was || sheets[LIGHT % 3].key != LIGHT) { renew(1 << LIGHT); return; }
    const float y0 = MIDDLE - ARC * cosf(before * float(M_PI) / 180), y1 = MIDDLE - ARC * cosf(after * float(M_PI) / 180);
    mark(sheets[LIGHT % 3], rows_between((before < 0) != (after < 0) ? MIDDLE - ARC - 18 : std::min(y0, y1) - 18, std::max(y0, y1) + 18) | rows_between(236 - BIG.size * 1.5f, 236 + BIG.size));
  }
  void tap(float x, float y, uint32_t now) {
    if (board.code) return;
    if (!ask.empty() && !calls_in()) {
      if (askSent || y < 300) return;
      if (x > MIDDLE && !whole()) return;
      say(std::string(x > MIDDLE ? "yes " : "no ") + part(ask, 0)); askSent = true;
      return;
    }
    if (calls_in()) { if (y > 280) answerCall(x > MIDDLE, now); return; }
    if (bell()) { if (y > 296) x < MIDDLE ? putOff(now) : noted(now); return; }
    if (mail.at && note.empty()) { if (y > 280) { if (x < MIDDLE) mail = {}; else reads_(now); again(); } return; }
    if (!note.empty()) { note.clear(); say("seen"); return; }
    if (page == TODAY && sub) { if (y > 296) x < MIDDLE ? moves(now) : does(now); return; }
    if (page == TODAY && plain(now) && !idea(now).empty() && fabsf(y - ideaY()) < 27 && fabsf(x - MIDDLE) < 170) { const std::string words = idea(now); goHome(); say("say " + words); return; }
    if (laid(now) && mood != "listening") { if (y > STRIP - 47 && !onKeys(x, y)) return dismiss(); hidden = aside = true; again(); return tapMaps(x, y, now); } // the voice goes on behind it, what was touched is done at once. On its words: it is silent
    if (!quiet()) { if (mood == "listening") return; if (voiced()) { if (!plush() || y > BOARD - 56) { reads = true; scroll = 0; } return; } return dismiss(); }
    if (page == HOME && backs(now) && y > 396 && fabsf(x - MIDDLE) < 126) { page = MAPS; sub = 0; apps = choosing = false; tapAt = 0; return backToThem(); }
    if (y > 402 && fabsf(x - MIDDLE) < 75 && !sub && page != MOODS && !(page == TEXTS && !texts.open.empty()) && page != MAPS) return open();
    if (page == TEXTS) return tapText(x, y, now);
    if (page == HOME) { // one tap opens the icons, a moment later, because two are for choosing who it is
      if (choosing) { if (fabsf(x - MIDDLE) > 118) nextOne(x > MIDDLE ? 1 : -1, now); else choosing = false; return; } if (!plush()) return open();
      if (tapAt && ago(tapAt, finger.since) < TWICE) { tapAt = 0; choosing = true; chooseAt = now | 1; buzz(FINE); return; }
      tapAt = now | 1; return; }
    if (page == CLAUDE) {

      if (!chat.empty()) {
        if (y > 336 && far_off(x - MIDDLE + 44, y - 366) < 36) { chat.clear(); renew(1 << CLAUDE); say("claude close"); }
        else if (y > 336 && far_off(x - MIDDLE - 44, y - 366) < 36) { typing = true; typed.clear(); layer = 0; press = -1; typesTo = part(chat, 0); }
        else if (y > 110 && y < 330 && !part(chat, 3).empty()) { answer = part(chat, 3); wrapped.clear(); mood = "done"; moodAt = now; hidden = false; scroll = 0; } // all of it, to scroll
        return;
      }
      const int row = int(lroundf((y - ROWS) / ROW)); const std::string one = row < 0 ? "" : part(chats, row, '\n');
      if (row > 3 || one.empty() || fabsf(x - MIDDLE) > 180) return;
      chat = part(one, 3) + "\t" + part(one, 0) + "\t" + part(one, 2) + "\t"; renew(1 << CLAUDE); say("claude open " + part(one, 3));
    } else if (page == MACMOUSE) {
      if (y > 206 && y < 300 && fabsf(x - MIDDLE) < 150) { if (mac == 3) { mousing = true; pressed_ = looked = 0; again(); } else if (!mac || (mac == 2 && gaveUp(now))) findMac(); else if (mac == 2 && !callAt) { callAt = now | 1; callMac(); renew(1 << MACMOUSE); } }
      else if (y > 320 && y < 384 && mac > 1) { if (x < MIDDLE) choice.air = !choice.air; else choice.pace = (choice.pace + 1) % 3; chosen(); renew(1 << MACMOUSE); }
    } else if (page == TODAY) {
      const int row = int(lroundf((y - 212) / 58)); const std::string one = row < 0 || row > 2 ? "" : part(today, row, '\n'); if (part(one, 2).empty() || fabsf(x - MIDDLE) > 175) return;
      opened = one; sub = 1; sheets[0].key = -2;
    } else if (page == MAPS) { tapMaps(x, y, now);
    } else if (page == LIGHT && sub == 2) {
      const int n = int(lroundf((y - rowY(0)) / 64)); if (n >= 0 && n < int(lamps.size()) && fabsf(x - MIDDLE) < 175) { who = n; sub = 0; relight(); }
    } else if (page == LIGHT && !lamps.empty() && y > 332 && y < 402 && fabsf(x - MIDDLE) < (lamps.size() > 2 ? 84 : 40)) {
      sub = lamps.size() > 2 && x < MIDDLE ? 2 : 1;
    } else if (page == LIGHT && !lamps.empty() && far_off(x - MIDDLE, y - MIDDLE) < 112) {
      const bool on = !lamps[who].on; each_([on](Lamp &one) { one.on = on; }); turned = now | 1; relight(); tell(on ? "on" : "off");
    } else if (page == TIMER) {
      if (far_off(x - MIDDLE, y - 340) < 38 && (timer.set > 0 || timer.runs)) stopTimer();
      else if (far_off(x - MIDDLE, y - MIDDLE) < 110 && timer.set > 0) { if (timer.runs) { timer.set = left(now); timer.runs = false; renew(1 << TIMER); } else goTimer(now); }
      else if (far_off(x - MIDDLE, y - MIDDLE) < 110 && !timer.runs) { timer.set = rests(now) ? 300 : 1500; restAt = 0; goTimer(now); } // one tap: time to work, or to rest
    } else if (page == MUSIC) {
      if (y > 215 && y < 330) x < 175 ? wishes(4, "music previous") : x > 291 ? wishes(3, "music next") : wishes(2, "music toggle");
      else if (y >= 330) x < MIDDLE ? wishes(6, "music quieter") : wishes(5, "music louder");
      if (std::string &is = phoneHere ? phoneSong : music; y > 215 && y < 330 && x >= 175 && x <= 291 && !is.empty()) is[0] = is[0] == '1' ? '0' : '1';
    } else if (page == RECORD && board.card >= 0 && fabsf(y - MOMENT_Y) < 30 && fabsf(x - MIDDLE) < 110) {
      momentNow(now);
    } else if (page == RECORD && board.card >= 0 && far_off(x - MIDDLE, y - RED_Y) < 58) { // only the button itself
      const bool runs = record(!recording);
      if (runs != recording) { recording = runs; recordedFrom = now; }
    } else if (page == SETTINGS && y > 220 && y < 344) {
      const bool left = x < MIDDLE, above = y < 282; if (!above && fabsf(x - MIDDLE) > 100) return;
      if (above && left) { choice.buzz = !choice.buzz; chosen(); buzz(FINE); }
      else if (above) { choice.sun = !choice.sun; chosen(); buzz(TICK); }
      else { choice.stay = choice.stay < 30 ? 30 : choice.stay < 60 ? 60 : choice.stay < 300 ? 300 : 15; chosen(); wake(now); }
      renew(1 << SETTINGS);
    }
  }

  // ---- The timer. A turn round the circle is an hour, up to three. It starts by itself soon after the finger has gone
  struct { float whole = 0, set = 0; uint32_t from = 0, startAt = 0, felt = 0; bool runs = false; float angle = 0; } timer; // set: seconds. from: when it was so many
  static constexpr float BEADS = 157; uint32_t rang = 0, ringsAt = 0; // rang: since when its time is up
  int left(uint32_t now) const { return std::max(0, int(ceilf(timer.set - (timer.runs ? (now - timer.from) / 1000.f : 0)))); }
  static std::string span(int s) { char out[16]; if (s >= 3600) snprintf(out, sizeof out, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60); else snprintf(out, sizeof out, "%d:%02d", s / 60, s % 60); return out; }
  static int beads(int s) { return (s + 59) / 60; } // a minute that has begun has its light
  Rows beadRows(int a, int b) const { Rows out = 0; for (int n = std::min(a, b); n <= std::max(a, b) + 1; n++) { const float y = MIDDLE - BEADS * cosf(n * float(M_PI) / 30); out |= rows_between(y - 14, y + 14); } return out; }
  static constexpr int WORDS_A = 178, WORDS_B = 296;
  void wind(float degrees, uint32_t now) {
    const float was = left(now); const int before = beads(int(was));
    timer.set = std::clamp((timer.runs ? timer.set - (now - timer.from) / 1000.f : timer.set) + degrees * 10, 0.f, 10800.f); timer.from = now; timer.startAt = 0;
    const int is = beads(left(now)); if (is != before && now - timer.felt > 28) { timer.felt = now; buzz(TICK); }
    if (left(now) != int(was)) mark(sheets[TIMER % 3], rows_between(WORDS_A, WORDS_B) | (std::abs(is - before) < 30 && (is - 1) / 60 == (before - 1) / 60 && is && before ? beadRows(before, is) : ALL_ROWS) | (!before != !is || !was ? rows_between(330, 402) : 0));
  }
  void wound(uint32_t now) { // the finger has gone: whole minutes, and off it goes
    if (!timer.runs) { timer.set = roundf(timer.set / 60) * 60; timer.startAt = timer.set > 0 ? now + 1000 : 0; } else if (left(now) < 5) stopTimer();
    renew(1 << TIMER); }
  void stopTimer() { timer = {}; rang = 0; renew(1 << TIMER); mark(sheets[4], iconRows(TIMER)); again(); }
  void goTimer(uint32_t now) { timer.whole = std::max(timer.whole, timer.set); timer.runs = true; timer.from = now; timer.startAt = 0; buzz(FINE); renew(1 << TIMER); mark(sheets[4], iconRows(TIMER)); }
  int told = -1; // the second that is on the glass
  void ticks(uint32_t now) {
    if (timer.startAt && int32_t(now - timer.startAt) >= 0) goTimer(now);
    if (!timer.runs) return;
    const int is = left(now); if (is == told) return;
    if (beads(is) != beads(told)) mark(sheets[4], iconRows(TIMER));
    if (sheets[TIMER % 3].key == TIMER) { const Rows rows = rows_between(WORDS_A, WORDS_B) | (beads(is) == beads(told) ? 0 : told < 0 || beads(is) % 60 == 0 ? ALL_ROWS : beadRows(beads(is), beads(told))); sheets[TIMER % 3].stale |= rows; if (page == TIMER && !apps) dirty |= rows; }
    told = is; if (is > 0) return;
    restAt = timer.whole >= 1200 ? now | 1 : 0; timer = {}; renew(1 << TIMER); wake(now); rang = ringsAt = now | 1; buzz(CALL); sound(1); again();
  }
  void rings(uint32_t now) { if (ago(rang, now) > 60000) { rang = 0; again(); } else if (ago(ringsAt, now) > 1700) { ringsAt = now; buzz(CALL); sound(1); wake(now); } }
  void clockwork(Canvas &c, uint32_t now) const {
    const int s = left(now), m = beads(s), over = m > 120 ? 2 : m > 60 ? 1 : 0, lit = m - over * 60; const Colour one = over == 2 ? AMBER : over ? mix(tone(), 0xFFFFFF, .45f) : tone();
    for (int n = 1; n <= 60; n++) {
      const float a = n * float(M_PI) / 30, x = MIDDLE + BEADS * sinf(a), y = MIDDLE - BEADS * cosf(a); if (!c.sees(y - 13, y + 13)) continue;
      const bool on = n <= lit, five = n % 5 == 0; c.disc(x, y, n == lit ? 11 : on ? 5 : five ? 3.4f : 2.2f, n == lit ? 0xFFFFFF : on ? one : over ? (over == 2 ? mix(tone(), 0xFFFFFF, .45f) : tone()) : SOFT, on ? 1 : over ? .8f : five ? .6f : .35f);
    }
    c.centred(BIG, 240, span(s), s ? INK : SOFT);
    c.centred(SMALL, 282, timer.runs ? "Tap: pause" : timer.startAt ? "Starts" : s ? "Tap: go on" : rests(now) ? "Tap: rest 5 min" : "Tap: 25 min", timer.startAt ? tone() : SOFT, timer.startAt ? 1 : .8f);
    if (!s && !timer.runs) c.centred(SMALL, 340, "or twist", SOFT, .5f);
    if (s || timer.runs) { c.glass(MIDDLE, 340, 60, 60, 30, GLASS, 1.5f); c.line(MIDDLE - 9, 331, MIDDLE + 9, 349, 2.8f, INK); c.line(MIDDLE - 9, 349, MIDDLE + 9, 331, 2.8f, INK); }
  }

  // ---- Its characters ----
  const Soul &soul() const { return ALL_SOULS[choice.soul % SOULS]; }
  static void mini(Canvas &c, float x, float y, const Soul &one, float k) { // a small face
    if (!c.sees(y - 30 * k, y + 30 * k)) return;
    constexpr Colour DEEP_ = 0x08110D; const float w = 10 * k * one.w / 54, h = 17 * k * one.h / 80, up = y - 5 * k;
    for (int side : {-1, 1}) {
      const float ex = x + side * 11.5f * k, grown = 1 + (side < 0 ? one.uneven : -one.uneven) * 1.3f, tall = h * grown, lid = (side < 0 ? one.left : one.right) * tall, lean_ = one.slant * .2f * k;
      c.block(ex, up, w * grown, tall, w * grown / 2, one.below); c.block(ex, up - tall * .16f, w * grown * .7f, tall * .5f, w * .35f, one.above, .8f);
      if (lid > 0) for (int n = 0; n < 2; n++) c.line(ex - w * .42f, up - tall / 2 + lid - (n ? 5 : 2) * k + side * lean_ * .8f, ex + w * .42f, up - tall / 2 + lid - (n ? 5 : 2) * k - side * lean_ * .8f, 2 * k, DEEP_);
      if (one.glasses) c.ring(ex, up, 10.5f * k, .9f * k, one.above, .9f);
      if (one.blushes) c.disc(ex + side * 4 * k, up + 13 * k, 3.4f * k, one.below, .4f);
    }
    const float my = y + 13 * k; if (one.grins) smiles(c, x, my - 2 * k, 7 * k, one.below); else if (one.smile > 0) c.arc(x + one.tilt * .06f * k, my - 5 * k, 7 * k, 1.1f * k, 180 - one.wide + one.tilt, 180 + one.wide + one.tilt, one.below); else c.line(x - 5 * k, my, x + 5 * k, my, 1.1f * k, one.below);
  }
  static void smiles(Canvas &c, float x, float y, float r_, Colour one) { c.shape(x - r_ - 2, y - 2, x + r_ + 2, y + r_ + 2, one, .95f, [=](float a, float b) { return std::max(far_off(a - x, b - y) - r_, y - b); }); } // an open, laughing mouth
  void moods(Canvas &c) const {
    const int n = picked > 0 && !apps && page == MOODS ? picked - 1 : choice.soul % SOULS; const bool picks = picked > 0 && !apps && page == MOODS;
    if (plush()) { // all of them look out of their windows
      c.centred(TEXT, MIDDLE + 9, ALL_SOULS[n].name, INK);
      for (int k = 0; k < SOULS; k++) { const auto at = seat(k + 1, ROUND + 14, SOULS); const float x = MIDDLE + at[0], y = MIDDLE + at[1]; if (!c.sees(y - 50, y + 50)) continue; c.disc(x, y, 47, k == n ? cloth(k) : 0x232123); c.disc(x, y, 44.5f, 0x151415); if (k == ECLIPSE) Eclipse::paint(c, STILL, x, y, 29); else album.portrait(c, k, x, y, 44); }
      return; }
    mini(c, MIDDLE, 216, ALL_SOULS[n], 2.1f); c.centred(SMALL, 296, ALL_SOULS[n].name, picks ? INK : SOFT);
    for (int k = 0; k < SOULS; k++) {
      const auto at = seat(k + 1, ROUND, SOULS); const float x = MIDDLE + at[0], y = MIDDLE + at[1]; if (!c.sees(y - 48, y + 48)) continue; const bool on = k == n;
      c.glass(x, y, 90, 90, 45, on ? ALL_SOULS[k].below : GLASS, on ? 2.4f : 1.3f); mini(c, x, y, ALL_SOULS[k], 1.12f);
    }
  }

  // ---- The icons ----
  static constexpr float ROUND = 148, WIDER = 176, BALL = 86, INNER = 92; int picked = -1; float round_() const { return plush() ? WIDER : ROUND; }
  static constexpr float WHEEL = 166; static std::array<float, 2> seat(int one, float round, int many = PAGES - 1) { if (!one) return {0, 0}; const float a = (one - 1) * 2 * float(M_PI) / many; return {round * sinf(a), -round * cosf(a)}; } // the first stands in the middle, the others around it
  Rows iconRows(int one) const { if (!one && plush()) return 0; const float at = MIDDLE + seat(one, round_())[1], half = one ? BALL / 2 + 4 : 50; return rows_between(at - half, at + half); } // 0: the middle
  Rows pickRows(int one) const { if (apps) return iconRows(std::max(one, 0)); if (page == MOODS) { if (one <= 0) return rows_between(150, 316); const float at = MIDDLE + seat(one, ROUND + (plush() ? 14 : 0), SOULS)[1]; return rows_between(at - 50, at + 50); } if (one <= 0) return rows_between(160, 300); const float at = MIDDLE + seat(one, WHEEL, SHADES)[1]; return rows_between(at - 40, at + 40); }
  int ringFor = -1; // the page that is bright on it. The sheet stays ready: only what looks different is written again
  void ringOf() { if (ringFor == page) return; sheets[4].stale |= (ringFor > 0 ? iconRows(ringFor) : 0) | (page > 0 ? iconRows(page) : 0); ringFor = page; }
  int around() const { return apps ? PAGES - 1 : page == MOODS ? SOULS : SHADES; }
  // The wheel: a finger that goes round, anywhere on the glass, chooses in the direction where it is; lifted, it opens that. A swipe is nearly straight
  bool rolls(float x, float y) {
    constexpr float WHOLE = 2 * float(M_PI); auto bend = [](float a) { return a - WHOLE * roundf(a / WHOLE); };
    if (!finger.rolls) {
      const float step = far_off(x - finger.rx, y - finger.ry); if (step < 14) return false;
      const float way = atan2f(y - finger.ry, x - finger.rx); if (finger.went > 0) finger.bent += bend(way - finger.heading);
      finger.heading = way; finger.went += step; finger.rx = x; finger.ry = y; if (fabsf(finger.bent) < 1.05f || finger.went < 60) return false;
      finger.rolls = finger.picks = finger.moved = finger.strayed = true; speed = 0; }
    const float dx = x - MIDDLE, dy = y - MIDDLE, each = WHOLE / around(); if (far_off(dx, dy) < 26) return true; // so near to the middle it has no direction
    finger.turn = atan2f(dx, -dy); if (picked > 0 && fabsf(bend(finger.turn - (picked - 1) * each)) < each * .6f) return true; // it does not flutter between two
    pickOne(1 + (int(lroundf(finger.turn / each)) + around()) % around()); return true; }
  void pick(float x, float y) { const int many = around(); const float dx = x - MIDDLE, dy = y - MIDDLE; pickOne(far_off(dx, dy) < INNER ? 0 : 1 + (int(lroundf(atan2f(dx, -dy) / (2 * float(M_PI) / many))) + many) % many); }
  void pickOne(int one) {
    Sheet &on = sheets[apps ? 4 : page == MOODS ? MOODS % 3 : 0];
    if (one == picked) return;
    if (picked >= 0) buzz(TICK);
    if (picked <= 0 || one <= 0) mark(on, ownRows());
    for (int n : {picked, one}) if (n > 0) mark(on, pickRows(n));
    picked = one; mark(on, pickRows(0));
  }
  void icons(Canvas &c, uint32_t now) const {
    static const char *NAMES[PAGES] = {"Home", "Mouse", "Claude", "Today", "Music", "Light", "Timer", "Maps", "Record", "Settings", "Mood", "Messages"};
    if (plush()) return thin(c);
    constexpr Colour DEEP_ = 0x08110D;
    if (picked > 0) c.centred(TEXT, MIDDLE + 9, NAMES[picked], INK);
    else { for (int side : {-1, 1}) c.eye(MIDDLE + side * 23, MIDDLE - 8, 24, 35, 0, shades); c.centred(SMALL, MIDDLE + 40, time(now) ? clock(time(now)) : "Home", picked ? SOFT : soul().below); }
    for (int n = 1; n < PAGES; n++) {
      const auto at = seat(n, ROUND); const float x = MIDDLE + at[0], y = MIDDLE + at[1]; const bool on = n == picked, here = n == page;
      if (!c.sees(y - BALL / 2 - 2, y + BALL / 2 + 2)) continue;
      c.glass(x, y, BALL, BALL, BALL / 2, on || here ? MINT : GLASS, on ? 2.6f : 1.5f); if (on) c.disc(x, y, BALL / 2 - 1, MINT, .2f);
      if (n == MACMOUSE) { c.block(x, y, 27, 40, 13.5f, INK); c.block(x, y, 22, 35, 11, DEEP_); c.line(x, y - 10, x, y - 4, 1.8f, MINT); }
      else if (n == CLAUDE) { c.line(x - 15, y - 10, x - 4, y, 2.4f, INK); c.line(x - 4, y, x - 15, y + 10, 2.4f, INK); c.line(x + 3, y + 11, x + 16, y + 11, 2.4f, MINT); }
      else if (n == TODAY) { c.block(x, y + 1, 36, 34, 8, INK); c.block(x, y + 5, 31, 21, 5, DEEP_); for (int k : {-1, 1}) c.line(x + k * 8, y - 19, x + k * 8, y - 14, 1.8f, INK); c.disc(x + 7, y + 8, 3.4f, MINT); }
      else if (n == MUSIC) { c.disc(x - 10, y + 12, 6, INK); c.disc(x + 12, y + 8, 6, INK); c.line(x - 5.5f, y + 12, x - 5.5f, y - 13, 1.5f, INK); c.line(x + 16.5f, y + 8, x + 16.5f, y - 17, 1.5f, INK); c.line(x - 5, y - 13, x + 16, y - 17, 2.6f, MINT); }
      else if (n == LIGHT) { c.disc(x, y, 8.5f, MINT); for (int k = 0; k < 8; k++) { const float a = k * float(M_PI) / 4, s = sinf(a), o = cosf(a); c.line(x + s * 14, y + o * 14, x + s * 19, y + o * 19, 1.9f, INK); } }
      else if (n == TIMER) { c.ring(x, y + 2, 16, 1.8f, INK); c.line(x, y + 2, x, y - 7, 1.8f, MINT); c.line(x, y + 2, x + 6, y + 6, 1.8f, MINT); c.line(x - 5, y - 19, x + 5, y - 19, 2, INK); }
      else if (n == TEXTS) { c.block(x, y - 2, 36, 27, 9, INK); c.line(x - 8, y + 10, x - 10, y + 17, 2.4f, INK); for (int k : {-1, 1}) c.line(x - 9, y - 2 + k * 5, x + 9 - (k > 0 ? 5 : 0), y - 2 + k * 5, 1.8f, DEEP_); if (unread > 0) c.disc(x + 19, y - 15, 6, AMBER); }
      else if (n == MOODS) mini(c, x, y, soul(), 1);
      else if (n == MAPS) { pin(c, x, y - 2, 1.05f, 2, INK); c.disc(x, y - 6, 3.6f, MINT); }
      else if (n == RECORD) { c.ring(x, y, 17, 1.6f, INK); c.disc(x, y, 10.5f, RED); }
      else { for (int k : {-1, 1}) { c.line(x - 16, y + k * 8, x + 16, y + k * 8, 1.7f, INK); c.disc(x + k * 6, y + k * 8, 5.6f, DEEP_); c.ring(x + k * 6, y + k * 8, 5, 1.5f, MINT); } }
    }
  }

  uint32_t greetAt = 0, voiceAt = 0; bool reads = false, now_ = false; // voiceAt: when it was last heard in this answer. now_: the answer is of a talk that I saw begin
  bool tired() const { return board.battery >= 0 && board.battery < 15 && !board.power; }
  uint32_t longAt = 0; // it was left alone for hours, and was woken then
  const char *hello(uint32_t now) const { const int h = time(now) ? time(now) / 3600 % 24 : -1; return !longAt || ago(longAt, now) > 6000 || h < 0 ? soul().hello : h >= 5 && h < 12 ? "Good morning" : h >= 17 && h < 23 ? "Good evening" : soul().hello; }
  static constexpr const char *BACK_TO = "Back to "; uint32_t resultsAt = 0; bool backs(uint32_t now) const { return results() && resultsAt && ago(resultsAt, now) < 600000 && linked(now) && !timer.runs && !timer.startAt && !choosing && !tired(); } // what was found is one tap away, for a while
  std::string hint(uint32_t now) const { // a few words below its mouth
    if (dizzyAt && ago(dizzyAt, now) < DIZZY) return soul().shaken;
    if (choosing) return soul().name; if (toldAt && ago(toldAt, now) < 2600) return line_;
    if (greetAt && ago(greetAt, now) < 2600) return hello(now);
    if (!linked(now)) return phoneHere ? "Open Cauta on iPhone" : !board.power ? "No iPhone near" : heardFrom ? "Connecting" : "Connect me to your Mac";
    if (tired()) return "Tired. " + std::to_string(board.battery) + "% left";
    if (timer.runs || timer.startAt) return span(left(now));
    if (backs(now)) return std::string(BACK_TO) + shortened(SMALL, maps.name.empty() ? "results" : maps.name, 104);
    if (const std::string is = next(now); !is.empty()) return is;
    if (unread > 0) return unread == 1 ? "1 new message" : std::to_string(unread) + " new messages";
    return ago(homeAt, now) < 6000 ? "Hold and talk" : ""; }

  // ---- The figure ----
public:
  Figure figure; Album album; bool plush() const { return album.here(); } bool figured() const { return plush(); } // without their pictures: faces of glass
  struct Told : std::atomic<uint32_t> { Told() : std::atomic<uint32_t>(0) {} Told(const Told &o) : std::atomic<uint32_t>(o.load()) {} using std::atomic<uint32_t>::operator=; } coming; const uint8_t *shelf = nullptr; std::function<void(int)> bring = [](int) {}; // the board unpacks one of them to `shelf` and says here who, in the highest eight bits, and how much of it is there
  bool useAlbum(const void *data, size_t size) { album.open(data, size); Canvas::shiny = !plush(); remake = true; return plush(); }
  void arrives(uint32_t now) { // the one that was chosen is fetched, and stands there as soon as it can
    if (!plush()) return; const int who = choice.soul % SOULS;
    if (eclipsed()) { if (who != called) { called = who; complete = false; figure.close(); actor = small = {}; named = -1; stood.pose = {}; grown = 1; greetAt = now | 1; again(); } return; } // nothing to fetch
    const size_t size = album.one(who).whole;
    if (who != called) { called = who; complete = false; figure.close(); actor = small = {}; named = -1; stood.pose = {}; coming = uint32_t(who) << 24; again(); bring(who); }
    const uint32_t is = coming; const size_t loaded = int(is >> 24) == who ? is & 0xFFFFFF : 0; if (complete || !loaded) return;
    if (!figure.here() && figure.open(shelf, size, loaded)) grown = 0, stood.vt = 0, again();
    if (figure.here() && loaded >= size) { complete = true; greetAt = now | 1; } }
  int called = -1; bool complete = false;
  Eclipse sun; bool eclipsed() const { return plush() && choice.soul % SOULS == ECLIPSE; }
  std::string acts() const { char out[90]; snprintf(out, sizeof out, "who=%d whole=%d plays=%d picture=%d lean=%d tall=%d", called, complete, actor.plays(), stood.pose.frame, stood.pose.lean, stood.pose.tall); return out; }
private:
  static const uint16_t *black() { static const uint16_t none = 0; return &none; } // a page that is black and needs no memory
  Actor actor; bool offers = false, poked = false; uint32_t slept = 0; // offers: the board with its words
  struct { Figure::Pose pose; std::string top, low, tape; bool amber = false, waves = false; std::string board; int cell = -1; float lean = 0, vl = 0, tall = 1, vt = 0, right = 0, up = 0; uint32_t at = 0;  } stood;
  static constexpr float TOP = 60, BENEATH = 428, SWING = 416, BOARD = 372; // where its words stand: above it while the waves are below
  static Colour cloth(int n) { static constexpr Colour ALL[] = {0xA9D6BA, 0xEBA9B5, 0xEBC55F, 0x7F97C6, 0xEA9560, 0x95BFDC, 0xB8A3DF, 0xDFCDA8, 0xC9CCD1}; return ALL[n % SOULS]; } // the colours of their pile
  Colour wool() const { return cloth(choice.soul); } Colour tone() const { return plush() ? wool() : MINT; } // every page wears the colour of who it is
  Colour moss() const { return mix(wool(), 0, .42f); } Colour second_() const { return eclipsed() ? soul().second : LIME; }
  // Cauta's sign in the place of a figure
  static inline const Eclipse::Pose STILL = {}; static constexpr float SUN = 108, SUN_Y = 238; uint32_t greeted = 0;
  Eclipse::Mood shows(uint32_t now) { // what it does at this moment, as a figure would
    const int does = wants(now); if (!ask.empty() || calls_in() || rang) return Eclipse::ASKS;
    switch (does) { case Figure::LISTENS: return Eclipse::LISTENS; case Figure::THINKS: return Eclipse::THINKS; case Figure::SPEAKS: return Eclipse::SPEAKS; case Figure::SLEEPS: return Eclipse::SLEEPS; case Figure::DIZZY: return Eclipse::SPINS; case Figure::JOY: case Figure::GLAD: return does == Figure::JOY || busy_(now) >= 0 ? Eclipse::GLAD : Eclipse::REST; default: return Eclipse::REST; } }
  bool shines(uint32_t now, float passed) { // the moon turns to a finger, and swings when the pendant is moved
    if (greetAt && greeted != greetAt) greeted = greetAt, sun.wake();
    const bool near_ = finger.down && !choosing && !talking; const float look_ = near_ ? atan2f(SUN_Y - finger.y, finger.x - MIDDLE) : Eclipse::UP - stood.lean * .04f;
    return sun.go(passed, shows(now), loud, look_, stood.tall); }
  uint32_t stirAt = 0; static constexpr uint32_t PATIENCE = 10000; // since when nothing has happened, and how long it waits until it sits down
  int wants(uint32_t now) { // what it does at this moment
    const int does = busy_(now); if (does >= 0 || !stirAt || finger.down || choosing) stirAt = now | 1; if (does >= 0) return does;
    if (!faces && int32_t(now - openUntil) > 240000) return Figure::SLEEPS; if (finger.down) return Figure::REST;
    if (ago(stirAt, now) > (tired() ? 2500 : PATIENCE)) return Figure::SITS;
    const uint32_t slot = now / 2700, r = (slot * 2654435761u) >> 9; if (now % 2700 > 1700) return Figure::REST; // now and then it looks somewhere
    switch (r % 8) { case 0: return Figure::LEFT; case 1: return Figure::RIGHT; case 2: return Figure::CURIOUS; case 3: return Figure::GLAD; default: return Figure::REST; } }
  int busy_(uint32_t now) const {
    if (dizzyAt && ago(dizzyAt, now) < DIZZY && !talking) return Figure::DIZZY; if (rang) return Figure::JOY;
    if (talking || mood == "listening") return Figure::LISTENS; if (!ask.empty() || !note.empty() || calls_in() || mail.at) return Figure::HELLO;
    if (mood == "thinking" && !hidden) return Figure::THINKS; if (!hidden && (mood == "speaking" || mood == "answering")) return Figure::SPEAKS;
    if (petAt && ago(petAt, now) < 1300) return Figure::JOY; if (greetAt && ago(greetAt, now) < 2300) return Figure::HELLO; if (liftAt && ago(liftAt, now) < 1200) return Figure::CURIOUS;
    return mood == "done" && !hidden && ago(moodAt, now) < 4000 ? int(Figure::GLAD) : -1; }
  bool swings(uint32_t now) { // it is soft: it leans when the pendant is moved, and gives way under a finger
    const float dt = std::min<uint32_t>(now - stood.at, 60) / 1000.f; if (!stood.at) stood.right = lean.right, stood.up = lean.up; stood.at = now | 1;
    stood.right += (lean.right - stood.right) * std::min(1.f, dt * 1.3f); stood.up += (lean.up - stood.up) * std::min(1.f, dt * 1.3f);
    if (poked) { poked = false; stood.vt -= .85f; }
    const float to = finger.down && !finger.woke && page == HOME && !apps && !choosing && !talking ? std::clamp((finger.x - MIDDLE) * .1f, -14.f, 14.f) : 0; // it bends towards the finger
    const float aim = to - std::clamp((lean.right - stood.right) * 34, -15.f, 15.f), high = 1 + std::clamp((lean.up - stood.up) * .07f, -.05f, .05f);
    for (float left = dt; left > 0; left -= .01f) { const float d = std::min(left, .01f); stood.vl += ((aim - stood.lean) * 210 - stood.vl * 9) * d; stood.lean += stood.vl * d; stood.vt += ((high - stood.tall) * 420 - stood.vt * 13) * d; stood.tall = std::clamp(stood.tall + stood.vt * d, .90f, 1.07f); }
    if (actor.seated(figure)) stood.lean = stood.vl = 0; // its chair stands still
    return fabsf(stood.lean) > .5f || fabsf(stood.vl) > 6 || fabsf(stood.tall - 1) > .004f || fabsf(stood.vt) > .05f; }
  static std::string ending(const std::string &says, float wide) { size_t at = 0; while (width_of(SMALL, says.c_str() + at) > wide) { const size_t gap = says.find(' ', at + 1); if (gap == std::string::npos) break; at = gap + 1; } return says.substr(at); } // of what was said, the end
  void stands(uint32_t now, const std::string &says, bool waves) {
    slept = 0;
    const bool there = first_ == black() && stood.pose.frame >= 0; const Rows others = there ? dirty : ALL_ROWS; const float passed = stood.at ? now - stood.at : 0; const auto was = stood.pose;
    const bool star = eclipsed(); if (!stood.at || ago(stood.at, now) > 700) { stirAt = now | 1; if (star) sun.wake(); } // it has just come into view
    const bool is = star || figure.here(), moves = is && swings(now); if (star) {} else if (is) { const int wish = wants(now); actor.go(figure, std::min(passed, 200.f), complete ? wish : int(Figure::REST), loud); } else stood.at = now | 1;
    if (const int is_ = actor.plays(); is_ != played) { if (is_ == Figure::SITS && played == Figure::REST) tells(soul().sits, now); else if (is_ == Figure::SITS && played == Figure::SLEEPS) tells(soul().wakes, now); played = is_; }
    const bool rolled = rolling, turns = carousel(passed);
    const bool shone = star && shines(now, passed);
    if (star) stood.pose = {0}; else stood.pose = {is ? actor.frame(figure) : -1, moves ? int(lroundf(stood.lean)) : 0, moves ? int(lroundf(stood.tall * 128)) * 2 : 256, int(lroundf(roll * BESIDE)), bodyTo()};
    Figure::Part part; if (shone) { const float r = sun.reach(SUN); part.add(SUN_Y - r, SUN_Y + r, int(MIDDLE - r), int(MIDDLE + r) + 1); } else if (is && !star) part = figure.differs(was, stood.pose); if (rolled || turns) part.add(84, 400, 0, SIDE);
    look.waves += ((waves ? 1 : 0) - look.waves) * .3f; if (!waves && look.waves < .03f) look.waves = 0;
    if (look.waves > 0 || stood.waves) { part.add(SWING - 23, SWING + 23, int(MIDDLE - SPAN) - 2, int(MIDDLE + SPAN) + 3); threads(now, SWING, 15); }
    const bool waved = stood.waves; stood.waves = look.waves > 0;
    const bool amber = rang || !ask.empty() || !note.empty() || calls_in(); const std::string top = waves ? ending(says, 268) : time(now) ? clock(time(now)) : "", low = waves || offers ? "" : is ? ending(says, 210) : soul().name;
    const int cell = !waves && !top.empty() && board.battery >= 0 ? board.battery * 2 + board.charging : -1; // the battery stands beside the time
    if (const std::string board = offers ? says : ""; board != stood.board) { part.add(BOARD - 46, BOARD + 46, 74, 392); stood.board = board; }
    if (const std::string tape = taping(now); tape != stood.tape) { part.add(10, TOP + 12, 90, 376); stood.tape = tape; } taped = !stood.tape.empty();
    if (top != stood.top || waved != stood.waves || cell != stood.cell) part.add(TOP - 24, TOP + 12, 90, 376); stood.cell = cell; if (low != stood.low || amber != stood.amber) part.add(BENEATH - 30, BENEATH + 14, 106, 360); stood.top = top; stood.low = low; stood.amber = amber;
    first = black(); live = [this](Canvas &c) { standing(c); }; liveRows = ALL_ROWS; lively = moves || turns || look.waves > 0 || (star && (sun.pose().corona > 0 || sun.pose().flash > 0)); dirty |= part.rows; own = others ? 0 : dirty; ownAcross = part.across(); }
  // Another character: the heads stand in a row that goes with the finger. The one in the middle is as large as the figure, whose body folds in when it leaves and unfolds when it has come
  static constexpr int BESIDE = 186; float roll = 0, rollV = 0, rollFrom = 0, near = 0, grown = 1; bool rolling = false, holds = false; // roll: how far the row is from its place, in heads. near: 1 when those beside it are in view
  bool carousel(float passed) {
    const float dt = std::min(passed, 50.f) / 1000; const float was = roll, had = near, body = grown; if (!finger.down) holds = false;
    if (choosing && finger.down && finger.moved && finger.sideways) { const float by = (finger.x - finger.x0) / BESIDE; if (!holds) holds = true, rollFrom = roll - by; roll = std::clamp(rollFrom + by, -1.3f, 1.3f); rollV = 0; }
    else if (roll != 0) { for (float left = dt; left > 0; left -= .008f) { const float d = std::min(left, .008f); rollV += (-roll * 230 - rollV * 27) * d; roll += rollV * d; } if (fabsf(roll) < .004f && fabsf(rollV) < .05f) roll = rollV = 0; }
    near = std::clamp(near + (choosing ? dt : -dt) / .22f, 0.f, 1.f);
    if (grown < 1 && figure.here() && fabsf(roll) < .1f) { grown = std::min(1.f, grown + dt / .26f); if (grown == 1) stood.vt = -.75f; } // and lands
    return rolling = roll != was || near != had || grown != body || roll != 0; }
  static float eased(float t) { t = std::clamp(t, 0.f, 1.f); return t * t * (3 - 2 * t); }
  int bodyTo() const { const float far = fabsf(roll); return far >= .2f ? 296 : grown == 1 && far == 0 ? SIDE : 296 + int(98 * std::min(1 - eased(far / .2f), eased(grown))); }
  void heads(Canvas &c) const {
    const bool body = figure.here() && fabsf(roll) < .2f; const float n = eased(near); if (body) figure.paint(c, stood.pose);
    for (int by = -2; by <= 2; by++) { const float p = by + roll, far = fabsf(p); if (far > 1.6f || (!by && body)) continue; if (far > .5f && n == 0) continue; const int who = (choice.soul + by + SOULS) % SOULS;
      const float t = eased((far - .2f) / .8f), out = far > .5f ? (p < 0 ? -1 : 1) * (1 - n) * 90 : 0; if (who == ECLIPSE) { Eclipse::paint(c, by ? STILL : sun.pose(), MIDDLE + p * BESIDE + out, SUN_Y + (233 - SUN_Y) * t, SUN + (34 - SUN) * t); continue; }
      album.head(c, who, MIDDLE + Album::aside(who) * (1 - t) + p * BESIDE + out, Album::HEAD_Y + 37 * t, Album::FULL + (1 - Album::FULL) * t, 150 - 116 * t); } }
  bool taped = false; // the white point stands beside how long it records, and not alone
  std::string taping(uint32_t now) const { return recording && !moment && records() ? lasts((now - recordedFrom) / 60000) : ""; }
  static std::string lasts(int m) { char out[16]; if (m < 60) snprintf(out, sizeof out, "%d min", m); else snprintf(out, sizeof out, "%d h %02d", m / 60, m % 60); return out; }
  void standing(Canvas &c) const {
    heads(c);
    if (!stood.board.empty() && c.sees(BOARD - 46, BOARD + 46)) { // a small board that stands before its feet
      c.block(MIDDLE, BOARD, 306, 88, 28, mix(DISC, wool(), .5f)); c.block(MIDDLE, BOARD, 302, 84, 26, DISC); const size_t gap = stood.board.find('\n');
      if (gap == std::string::npos) c.centred(SMALL, BOARD + 8, stood.board, INK); else c.centred(SMALL, BOARD - 8, stood.board.substr(0, gap), INK), c.centred(SMALL, BOARD + 24, stood.board.substr(gap + 1), INK); }
    if (!stood.tape.empty() && c.sees(10, 42)) { c.disc(MIDDLE - width_of(SMALL, stood.tape.c_str()) / 2 - 5, 25, 6, INK); c.centred(SMALL, 32, stood.tape, INK, .8f, MIDDLE + 9); }
    if (const float TOP = stood.tape.empty() ? Face::TOP : Face::TOP + 4; c.sees(TOP - 24, TOP + 8)) { const float by = stood.cell < 0 ? 0 : 22; c.centred(SMALL, TOP, stood.top, INK, stood.waves ? 1 : .8f, MIDDLE - by); if (by) battery(c, MIDDLE - by + width_of(SMALL, stood.top.c_str()) / 2 + 26, TOP - 8, stood.cell / 2, stood.cell & 1); }
    if (stood.low.rfind(BACK_TO, 0) == 0 && c.sees(BENEATH - 30, BENEATH + 14)) c.glass(MIDDLE, BENEATH - 8, width_of(SMALL, stood.low.c_str()) + 36, 40, 20, GLASS, 1.2f), c.centred(SMALL, BENEATH, stood.low, INK);
    else if (!stood.low.empty() && c.sees(BENEATH - 22, BENEATH + 8)) c.centred(SMALL, BENEATH, stood.low, stood.amber ? AMBER : SOFT);
    if (stood.waves && c.sees(SWING - 23, SWING + 23)) waves(c, wool(), moss(), moss()); }
  void slumbers(uint32_t now) { // on its cable, at night: one small light that breathes, and never stays at one place for long
    const uint32_t minute = now / 60000; const float x = MIDDLE + int(minute * 37 % 81) - 40, y = MIDDLE + int(minute * 53 % 81) - 40, much = .30f + .30f * sinf(now / 900.f); const bool there = first_ == black() && slept;
    dirty |= there ? rows_between(y - 8, y + 8) | (slept != minute + 1 ? ALL_ROWS : 0) : ALL_ROWS; slept = minute + 1; first = black(); liveRows = ALL_ROWS; live = [x, y, much, k = wool()](Canvas &c) { c.disc(x, y, 5, k, much); }; stood.pose = {}; stood.at = 0; }
  // In the menu it stands in the middle and points at what the finger is on. Left alone it looks around: from one icon to another, a rest in between
  uint32_t tourAt = 0, tourFrom = 0, stepAt = 0, tourDice = 5; int tourTo = 0;
  int looks(uint32_t now) {
    if (!tourAt || named < 0) { tourAt = tourFrom = now | 1; tourTo = 0; } if (ago(tourFrom, now) > 25000) return 0; // nobody chooses: it stands and waits
    if (ago(tourAt, now) > (tourTo ? 1700u : 1300u)) { tourAt = now | 1; tourDice = tourDice * 1103515245 + 12345; const int one = tourDice >> 16 & 0x7FFF; tourTo = tourTo && one % 4 == 0 ? 0 : 1 + (std::max(tourTo, 1) + 1 + one / 4 % 4) % (PAGES - 1); }
    return tourTo; }
  static constexpr float NAME = 338, SMALL_SUN = 64, SMALL_Y = 222; Actor small; int named = -1;
  void middle(uint32_t now) {
    const Rows others = first_ == first && named >= 0 ? dirty : ALL_ROWS; const float passed = stood.at ? now - stood.at : 34; stood.at = now | 1; const auto was = stood.pose; Figure::Part part; int to = -1;
    if (eclipsed()) { // the moon points at what the finger is on
      if (picked > 0) tourAt = 0; const int one = picked > 0 ? picked : looks(now); const float to_ = finger.down && finger.rolls ? finger.turn : (one - 1) * 2 * float(M_PI) / (PAGES - 1);
      if (sun.go(passed, Eclipse::REST, 0, one > 0 ? float(M_PI) / 2 - to_ : Eclipse::UP, 1)) { const float r = sun.reach(SMALL_SUN); part.add(SMALL_Y - r, SMALL_Y + r, int(MIDDLE - r), int(MIDDLE + r) + 1); } stood.pose = {0}; }
    else if (complete) {
      const auto &all = figure.clip(Figure::POINTS), &one = figure.clip(Figure::SMALL); const int n = all.round; const bool aims = was.frame >= all.first && was.frame < all.first + n;
      if (picked > 0) tourAt = 0;
      if (const int one_ = picked > 0 ? picked : looks(now); one_ > 0) { const bool wheel = finger.down && finger.rolls; const int most = wheel ? 3 : picked > 0 ? 2 : 1, aim = wheel ? (int(lroundf(finger.turn / (2 * float(M_PI)) * n)) + n) % n : (one_ - 1) * n / (PAGES - 1); int from = aims ? was.frame - all.first : aim, by = ((aim - from) % n + n) % n; if (by > n / 2) by -= n; const bool slow = picked <= 0 && ago(stepAt, now) < 60; if (by && !slow) stepAt = now | 1; from += slow ? 0 : std::clamp(by, -most, most); to = all.first + (from + n) % n; }
      else { small.go(figure, std::min(passed, 200.f), Figure::REST, 0); const int f = small.frame(figure), rest = figure.clip(Figure::REST).first + figure.clip(Figure::REST).round; to = one.first + (f >= rest && (f - rest) % 2 ? one.round : 0); }
      stood.pose = {to, 0, 256}; part = figure.differs(was.frame >= all.first ? was : Figure::Pose{}, stood.pose); }
    else stood.pose = {};
    const int name = std::max(picked, 0); const std::string low = name ? NAMES[name] : time(now) ? clock(time(now)) : ""; if (low != stood.low || named != name) part.add(NAME - 24, NAME + 12, 146, 322); stood.low = low; named = name; stood.top = "";
    const uint16_t *under = first; live = [this, under](Canvas &c) { for (int y = c.from; y < c.to; y++) memcpy(c.points + y * c.wide + c.left, under + y * SIDE + c.left, (c.right - c.left) * 2); if (eclipsed()) Eclipse::paint(c, sun.pose(), MIDDLE, SMALL_Y, SMALL_SUN); else if (figure.here()) figure.paint(c, stood.pose); c.centred(TEXT, NAME, stood.low, named > 0 ? INK : SOFT); };
    liveRows = rows_between(124, 354); dirty |= part.rows; own = others ? 0 : dirty; ownAcross = part.across(); }
  static constexpr const char *NAMES[PAGES] = {"Home", "Mouse", "Claude", "Today", "Music", "Light", "Timer", "Maps", "Record", "Settings", "Mood", "Messages"};
  void thin(Canvas &c) const { // icons of one thin line. What is picked lies on a full, quiet colour
    for (int n = 1; n < PAGES; n++) {
      const auto at = seat(n, WIDER); const float x = MIDDLE + at[0], y = MIDDLE + at[1]; if (!c.sees(y - 42, y + 42)) continue;
      const bool on = n == picked, here = n == page; const Colour k = on ? 0x131512 : here ? wool() : INK; constexpr float W = 1.35f; if (on) c.disc(x, y, 38, wool());
      auto line = [&](std::initializer_list<float> all) { const float *p = all.begin(); for (size_t i = 0; i + 3 < all.size(); i += 2) c.line(x + p[i], y + p[i + 1], x + p[i + 2], y + p[i + 3], W, k); };
      if (n == MACMOUSE) line({-8, -13, -8, 10, -3, 5, 1.5f, 13, 5, 11.4f, .8f, 3.4f, 8, 2.6f, -8, -13});
      else if (n == CLAUDE) { c.arc(x, y - 1, 14.5f, W, -150, 150, k); line({-7.2f, 11.5f, -10.5f, 17, -1, 13.6f}); c.arc(x, y - 1, 14.5f, W, 150, 184, k); for (int i = -1; i < 2; i++) c.disc(x + i * 6, y - 1, 1.9f, k); }
      else if (n == TODAY) { line({-13, -9, -10, -12, 10, -12, 13, -9, 13, 11, 10, 14, -10, 14, -13, 11, -13, -9}); line({-13, -4, 13, -4}); line({-6, -16, -6, -12}); line({6, -16, 6, -12}); c.disc(x + 6, y + 6, 2.2f, k); }
      else if (n == MUSIC) { line({-5.5f, 10, -5.5f, -11, 11, -14, 11, 7}); c.ring(x - 9.5f, y + 10, 4, W, k); c.ring(x + 7, y + 7, 4, W, k); }
      else if (n == LIGHT) { c.arc(x, y - 4, 11.5f, W, -142, 142, k); line({-7, 5, -4.8f, 11, 4.8f, 11, 7, 5}); line({-3.4f, 16, 3.4f, 16}); }
      else if (n == TIMER) { c.ring(x, y + 2, 13.5f, W, k); line({0, 2, 0, -6}); line({-4, -16, 4, -16}); }
      else if (n == MAPS) { pin(c, x, y - 1, 1, W, k); c.ring(x, y - 5, 4, W, k); }
      else if (n == RECORD) { c.ring(x, y, 14.5f, W, k); c.disc(x, y, 6, on ? k : RED); }
      else if (n == TEXTS) { line({-14, -8, -11, -11, 11, -11, 14, -8, 14, 6, 11, 9, -3, 9, -9, 15, -9, 9, -11, 9, -14, 6, -14, -8}); line({-7, -4, 7, -4}); line({-7, 2, 3, 2}); if (unread > 0) { c.disc(x + 15, y - 13, 8, 0); c.disc(x + 15, y - 13, 5.5f, on ? k : AMBER); } }
      else if (n == MOODS) { c.ring(x, y, 14.5f, W, k); for (int i : {-1, 1}) c.disc(x + i * 5, y - 3.4f, 2, k); c.arc(x, y, 7.4f, W, 125, 235, k); }
      else { const float at[3] = {5, -5, 3}; for (int i = 0; i < 3; i++) { const float v = (i - 1) * 9; line({-14, v, at[i] - 5, v}); line({at[i] + 5, v, 14, v}); c.ring(x + at[i], y + v, 3.7f, W, k); } } }
  }

  // ---- What was found, and the map ----
  // The picture is unpacked into the first sheet, which no other page needs while this one is open. Whoever takes the sheet back stops that first
public:
  Maps maps; using Put = std::function<bool(int x, int y, int w, int h, const uint8_t *rgb)>;
  std::function<void()> unpacks; // the board calls unpack() on its other core then. Without it, it is done at once
  std::function<bool(const uint8_t *, size_t, const Put &)> jpeg = [](const uint8_t *, size_t, const Put &) { return false; }; std::function<void *(size_t)> gives;
  void unpack() { // may run beside everything else: it touches only the first sheet, or for a map the first and the third, and says when it has finished
    if (!unpacking_) return; const int slot = Maps::slotOf(unpacking_), side = slot > Maps::MAP ? Maps::TILE : SIDE; uint16_t *to = side == SIDE ? sheets[0].canvas.points : maps.tile(slot - Maps::SMALL_);
    static constexpr uint8_t GRAIN[4][4] = {{0, 4, 1, 5}, {6, 2, 7, 3}, {1, 5, 0, 4}, {7, 3, 6, 2}}; // so that a sky has no steps
    const bool good = slot == Maps::MAP ? jpeg(maps.data(slot), maps.slots[slot].size, [this](int x, int y, int w, int h, const uint8_t *in) { // twice as large, and soft between the points
      if (stop_ || x < 0 || y < 0 || x + w > Maps::HALF || y + h > Maps::HALF) return false;
      const bool lies = plateLies; const int many = lies ? w : h, longer = lies ? h : w, step = lies ? w * 3 : 3, next = lies ? 3 : w * 3;
      for (int b = 0; b < many * 2; b++) { uint16_t *to = plate((lies ? x : y) * 2 + b) + (lies ? y : x) * 2; const uint8_t *one = in + b / 2 * next, *two = b & 1 && b / 2 + 1 < many ? one + next : one;
        for (int a = 0; a < longer; a++, one += step, two += step) { const int on = a + 1 < longer ? step : 0; int p[3], q[3]; for (int k = 0; k < 3; k++) p[k] = one[k] + two[k], q[k] = (p[k] + one[k + on] + two[k + on]) >> 2, p[k] >>= 1;
          to[a * 2] = far565(p[0], p[1], p[2]); to[a * 2 + 1] = far565(q[0], q[1], q[2]); } }
      return true; }) && writesNames(maps.slots[slot].of) : jpeg(maps.data(slot), maps.slots[slot].size, [this, to, side](int x, int y, int w, int h, const uint8_t *in) {
      if (stop_) return false; if (x < 0 || y < 0 || x + w > 480 || y + h > 480) return false;
      for (int b = y; b < std::min(y + h, side); b++) for (int a = x; a < std::min(x + w, side); a++) { const uint8_t *p = in + ((b - y) * w + a - x) * 3; const int g = side == SIDE ? GRAIN[b & 3][a & 3] : 0;
        to[b * side + a] = far565(std::min(p[0] + g, 255), std::min(p[1] + g / 2, 255), std::min(p[2] + g, 255)); }
      return true; });
    if (!stop_) { if (side == SIDE) unpacked_ = good ? int(unpacking_) : -int(unpacking_); else tiled_ = good ? slot : -slot; } unpacking_ = 0; }
private:
  static uint16_t far565(int r, int g, int b) { return __builtin_bswap16(uint16_t(r >> 3 << 11 | g >> 2 << 5 | b >> 3)); }
  // The map: 656 lines of 656 points, half of them in the first sheet and half in the third. With the picture a quarter turned they stand upright, as in the list
  static constexpr int PLATE = -30, SPLIT = SIDE * SIDE / Maps::WIDE; static constexpr uint16_t OUTSIDE = 0xE418; bool plateLies = false, mapsNow = false; // OUTSIDE: where the map ends
  struct Lens { int32_t x, y, step; Lens(const Maps::Eye &e) : x(from(e.x, e.k)), y(from(e.y, e.k)), step(int32_t(65536 / e.k)) {} static int32_t from(float e, float k) { return int32_t((e + Maps::HALF - 233 / k) * 65536); } int at(int32_t base, int n) const { return (base + n * step) >> 16; } // which point of the map lies under one of the glass, when it is shown larger or smaller
    void clips(int32_t base, int &a, int &b) const { while (a < b && at(base, a) < 0) a++; while (b > a && at(base, b - 1) >= Maps::WIDE) b--; } };
  uint16_t *plate(int line) const { return line < SPLIT ? sheets[0].canvas.points + line * Maps::WIDE : sheets[2].canvas.points + (line - SPLIT) * Maps::WIDE; }
  bool plateHere() const { return sheets[0].key == PLATE && sheets[2].key == PLATE - 1; }
  bool lays_() const { return unpacking_ && Maps::slotOf(unpacking_) == Maps::MAP; } // a map is on its way into it
  bool plated() const { return plateHere() && !lays_() && unpacked_ > 0 && Maps::slotOf(unpacked_) == Maps::MAP && maps.laid == laidMap(); }
  bool mapped() const { return shown_() && (maps.view == Maps::AROUND || maps.view == Maps::WAY || (maps.view == Maps::GUIDE && maps.look < 0)); } // a map belongs on the glass
  bool writesNames(int number) { // the names are written on it once, and then go with it
    for (auto &all : maps.names) if (number && all.map == number) for (auto &one : all.all) { if (stop_) return false;
      const int half = int(width_of(SMALL, one.is.c_str()) / 2) + 5, px = one.x + Maps::HALF, py = one.y + Maps::HALF, x0 = std::max(0, px - half), x1 = std::min(Maps::WIDE, px + half), y0 = std::max(0, py - 20), y1 = std::min(Maps::WIDE, py + 18), wide = x1 - x0; if (wide < 8 || y1 - y0 < 8) continue;
      std::vector<uint16_t> piece(size_t(wide) * (y1 - y0)); auto copy = [&](bool back) { for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) { uint16_t &there = plateLies ? plate(x)[y] : plate(y)[x], &here = piece[(y - y0) * wide + x - x0]; back ? there = here : here = there; } };
      copy(false); Canvas c{piece.data() - y0 * wide - x0, y0, y1}; c.left = x0; c.right = x1; c.wide = wide;
      for (int a : {-2, 0, 2}) for (int b : {-2, 0, 2}) if (a || b) c.centred(SMALL, py + 8 + b, one.is, 0x0D0F11, 1, px + a); c.centred(SMALL, py + 8, one.is, 0xE4E1D8, 1, px); copy(true); }
    return true; }
  bool ownerAt(float &x, float &y) const { const auto *at = maps.view == Maps::GUIDE && maps.guides() ? maps.stand(maps.laid) : nullptr; if (!at) return false; x = MIDDLE + (at->x - maps.eye.x) * maps.eye.k; y = MIDDLE + (at->y - maps.eye.y) * maps.eye.k; return x > -30 && x < SIDE + 30 && y > -30 && y < SIDE + 30; }
  void drags(float dx, float dy, float passed, uint32_t now) { auto &e = maps.eye; maps.free = true; maps.freeAt = now | 1; looks(-dx / e.k, -dy / e.k); maps.fastX += (-dx / e.k / passed - maps.fastX) * .5f; maps.fastY += (-dy / e.k / passed - maps.fastY) * .5f; }
  void looks(float dx, float dy) { const float most = Maps::HALF + 60 / maps.eye.k; maps.eye.x = std::clamp(maps.eye.x + dx, -most, most); maps.eye.y = std::clamp(maps.eye.y + dy, -most, most); mark(sheets[MAPS % 3], ALL_ROWS); }
  bool movesMap(float passed, uint32_t now) { // true while it moves. When it rests, the part that is missing is asked for
    if (page != MAPS || !mapped() || !plated()) { maps.fastX = maps.fastY = 0; return false; }
    if (finger.down && finger.drags && finger.moved) return true;
    if (maps.fastX || maps.fastY) { looks(maps.fastX * passed, maps.fastY * passed); const float k = expf(-passed / 200); maps.fastX *= k; maps.fastY *= k; if (far_off(maps.fastX, maps.fastY) * maps.eye.k > .03f) return true; maps.fastX = maps.fastY = 0; }
    if (finger.down || !maps.free) return false; const auto &e = maps.eye;
    if (maps.view == Maps::GUIDE && ago(maps.freeAt, now) > 20000) { here(now); return false; } // back to where they are
    const float room = Maps::HALF - 233 / e.k; if (ago(maps.freeAt, now) < 250 || (e.k == 1 && std::max(fabsf(e.x), fabsf(e.y)) < room - 40)) return false;
    const Maps::Came wish = {maps.laid, roundf(e.x * 10) / 10, roundf(e.y * 10) / 10, 1, roundf(log2f(e.k) * 100) / 100}; if (wish.from == maps.wish.from && fabsf(wish.nearer - maps.wish.nearer) < .006f && far_off(wish.x - maps.wish.x, wish.y - maps.wish.y) < 1) return false;
    if (!linked(now)) return false; maps.wish = wish; char words[60]; snprintf(words, sizeof words, "find view %d %.1f %.1f %.2f", wish.from, wish.x, wish.y, wish.nearer); say(words); return false; }
  bool explored() const { return mapped() && maps.free; } // it does not show any more what it came to show
  void here(uint32_t now) { // back to the map as it came: at once, if it is still kept. Cauta is only asked for a new one when it is not, or when its owner may have gone on
    const bool guide = maps.view == Maps::GUIDE; if (lays_()) halt(); const bool kept = !guide && maps.returns(); maps.free = false; maps.wish = {}; maps.fastX = maps.fastY = 0;
    if (!kept || (maps.view == Maps::AROUND && ago(maps.mapAt, now) > 60000)) { if (!linked(now)) { if (!kept) maps.problem = "Cauta is not connected"; } else { say("find here"); if (!kept && !guide) maps.asked = now | 1; } }
    maps.follows(); renew(1 << MAPS); }
  void zooms(uint32_t now) { // directions stay with their owner, only nearer or further
    char words[48]; snprintf(words, sizeof words, "find view %d 0 0 %.2f", maps.laid, log2f(maps.eye.k)); if (maps.eye.k != 1 && linked(now)) say(words); }
  void pinched(uint32_t now) { if (fabsf(maps.eye.k - 1) < .06f) maps.eye.k = 1; if (maps.view == Maps::GUIDE && !maps.free) maps.follows(), zooms(now); renew(1 << MAPS); } // hardly at all: it stays sharp
  void nearer(int by, uint32_t now, float x = MIDDLE, float y = MIDDLE) { // at once, as well as it goes; the sharp map follows. x, y: what stays where it is
    if (!pictured()) return; auto &e = maps.eye; const float k = std::clamp(e.k * (by > 0 ? 2.f : .5f), .25f, 4.f), was = e.k; if (k == was) return; e.k = k; maps.freeAt = now | 1; buzz(TICK);
    if (maps.view == Maps::GUIDE && !maps.free) maps.follows(), zooms(now); else { maps.free = true; looks((x - MIDDLE) * (1 / was - 1 / k), (y - MIDDLE) * (1 / was - 1 / k)); } renew(1 << MAPS); }
  static constexpr int PHOTO = -20; struct Flag : std::atomic<int> { Flag() : std::atomic<int>(0) {} Flag(const Flag &o) : std::atomic<int>(o.load()) {} using std::atomic<int>::operator=; } unpacking_, unpacked_, stop_, tiled_; int seenPicture = 0; // which picture is on its way, and which one is in the sheet (below 0: it is broken)
  void halt() { if (!unpacking_) return; stop_ = 1; while (unpacking_) std::this_thread::yield(); stop_ = 0; }
  int laidMap() const { return plateHere() && unpacked_ > 0 && !unpacking_ && Maps::slotOf(unpacked_) == Maps::MAP ? (unpacked_ - 1) / 16 / 8 : 0; } // the number of the map in the first sheet
  bool pictured() const { if (maps.wants() < 0) return false; if (maps.wants() == Maps::MAP) return plated() && (maps.view == Maps::GUIDE || plateAround == (maps.view == Maps::AROUND)); const int id = maps.id(maps.wants()); return id && sheets[0].key == PHOTO && unpacked_ == id && !unpacking_; } bool plateAround = false;
  void unpacksOne(uint32_t now) {
    if (maps.view == Maps::AROUND && !maps.around && !maps.asked && maps.problem.empty()) asks("map", now);
    if (maps.asked && ago(maps.asked, now) > 25000) maps.asked = 0, maps.problem = "No answer came", renew(1 << MAPS);
    if (!unpacking_) if (const int is = tiled_) { tiled_ = 0; const int n = std::abs(is) - Maps::SMALL_; maps.tiles[n] = is > 0 ? Maps::HERE : Maps::NEVER; maps.slots[std::abs(is)] = {}; rollStale(n * Maps::ROW, (n + 1) * Maps::ROW); renew(1 << MAPS); }
    if (!unpacking_ && laidMap() && maps.laid != laidMap()) maps.lands(), maps.follows(), plateAround = maps.around, renew(1 << MAPS);
    const int id = maps.id(maps.wants()); const bool map = id && Maps::slotOf(id) == Maps::MAP, moved = map && plated() && ((finger.down && finger.drags) || maps.fastX || maps.fastY); // under the finger it stays as it is
    if (!unpacking_ && id && !moved && (!(map ? plateHere() : sheets[0].key == PHOTO) || std::abs(int(unpacked_)) != id || (map && plateLies != side()))) { for (int n = 0; n <= (map ? 2 : 0); n += 2) sheets[n].key = map ? PLATE - n / 2 : PHOTO, sheets[n].whole = false, sheets[n].stale = ALL_ROWS, sheets[n].black = 0; if (map) plateLies = side(); unpacked_ = 0; unpacking_ = id; if (unpacks) unpacks(); else unpack(); }
    if (!unpacking_ && !tiled_) for (int n = 0; n < Maps::MOST; n++) if (const auto &one = maps.slots[Maps::SMALL_ + n]; one.here() && maps.tiles[n] == Maps::WAITS) { unpacking_ = (one.of * 8 + n) * 16 + Maps::SMALL_ + n + 1; if (unpacks) unpacks(); else unpack(); break; }
    if (lays_()) return; // the map before stays until the new one is there
    if (laidMap() && maps.laid != laidMap()) maps.lands(), maps.follows(), plateAround = maps.around, renew(1 << MAPS);
    if (const int is = pictured() ? int(unpacked_) : 0; is != seenPicture) seenPicture = is, renew(1 << MAPS); }
  void room_() { if (!maps.store && gives) maps.store = (uint8_t *)gives(Maps::room()); }
  void asks(const char *what, uint32_t now) { if (!linked(now)) { maps.problem = "Cauta is not connected"; renew(1 << MAPS); return; } room_(); maps.problem.clear(); maps.asked = now | 1; say(std::string("find ") + what); renew(1 << MAPS); }
  void finds(uint32_t now) { // it is shown at once, over what was there. The voice goes on behind it
    room_(); if (typing || mousing || talking) return; if (page != MAPS || apps) buzz(FINE);
    if (finger.down) { if (finger.picks) unpick(); if (finger.winds || finger.twisted) wound(now); finger.picks = finger.onArc = finger.winds = finger.twisted = false; finger.bar = 0; finger.woke = true; } // what the finger was doing was meant for the page before
    page = MAPS; sub = 0; apps = choosing = faces = company = false; tapAt = 0; scroll = maps.slid; speed = 0; wake(now); if (speaks() && !quiet() && mood != "listening") hidden = aside = true; again(); }
  void toCard(int one) { maps.view = Maps::CARDS; maps.at = one; say("find see " + std::to_string(one) + (maps.has(one) ? "" : " 1")); buzz(TICK); renew(1 << MAPS); again(); } // 1: its photo is not here (any more)
  void toList() { maps.view = Maps::LIST; scroll = maps.slid; speed = 0; maps.problem.clear(); buzz(TICK); renew(1 << MAPS); again(); }
  void backMaps() { // way, card, list, map: one step at a time. To the side, from one card to the next
    const float x = finger.x - finger.x0; const int many = int(maps.cards.size());
    if (maps.view == Maps::CARDS && fabsf(x) > fabsf(finger.y - finger.y0)) { const int to = maps.at + (x < 0 ? 1 : -1); if (to >= many) { buzz(TICK); return; } if (to >= 0) return toCard(to); }
    if (maps.view == Maps::GUIDE) { // on a step, to the side: the steps by hand. Else the map of the way, and the directions go on
      if (maps.look >= 0) { const int to = maps.look + (x < 0 ? 1 : -1); buzz(TICK); maps.lookAt = finger.at | 1; if (fabsf(x) <= fabsf(finger.y - finger.y0)) maps.look = -1; else if (to >= 0 && to < int(maps.steps.size())) maps.look = to; return renew(1 << MAPS); }
      maps.view = Maps::WAY; maps.free = false; again(); buzz(TICK); return asks("whole", finger.at); }
    if (maps.view == Maps::WAY && many) return toCard(maps.at);
    if (maps.view == Maps::CARDS && many > 1) return toList();
    if (maps.view != Maps::WAY && maps.kind != "places" && maps.kind != "way") return goHome();
    maps.view = Maps::AROUND; maps.problem.clear(); buzz(TICK); renew(1 << MAPS); again(); }
  static constexpr float KEY_X = 187, KEY_Y = 31, GO_Y = 404; // on a map: back and where they are at the left, nearer and further at the right, so far from the middle; what is done at the bottom
  static constexpr float WAYS_Y = 344, WAY_W = 116; float wayAt(size_t n) const { return MIDDLE + (n - (maps.ways.size() - 1) / 2.f) * (WAY_W + 8); } uint32_t mapTap = 0; float mapX = 0, mapY = 0; // on foot or by car, above Start
  bool results() const { return !maps.cards.empty(); }
  bool onKeys(float x, float y) const { return maps.view == Maps::CARDS && !maps.cards.empty() && y > GO_Y - 34 && y < GO_Y + 34 && fabsf(x - MIDDLE) < 126; } // they are covered while it speaks, and still where the finger expects them
  void tapMaps(float x, float y, uint32_t now) {
    if (mapped() && fabsf(y - MIDDLE) < 66 && fabsf(x - MIDDLE) > KEY_X - 34) { const bool upper = y < MIDDLE; if (x > MIDDLE) return nearer(upper ? 1 : -1, now); if (!upper || explored()) { buzz(TICK); return here(now); } if (maps.view == Maps::AROUND) return results() ? backToThem() : stepBack(); finger.x = finger.x0; finger.y = finger.y0 + 100; return backMaps(); }
    if (mapped() && y > 146 && y < WAYS_Y - 26) { const bool twice = mapTap && ago(mapTap, now) < 450 && far_off(x - mapX, y - mapY) < 50; mapTap = twice ? 0 : now | 1; mapX = x; mapY = y; if (twice) nearer(1, now, x, y); return; } // twice on a place: nearer to it
    if (maps.view == Maps::WAY && !maps.guides() && maps.ways.size() > 1 && fabsf(y - WAYS_Y) < 27) { for (size_t n = 0; n < maps.ways.size(); n++) if (fabsf(x - wayAt(n)) < WAY_W / 2 + 4) { if (maps.ways[n].on) return; for (auto &one : maps.ways) one.on = &one == &maps.ways[n]; buzz(TICK); return asks(("by " + maps.ways[n].how).c_str(), now); } return; }
    if (maps.view == Maps::WAY) { if (maps.guides()) { if (y < GO_Y - 40) return; maps.view = Maps::GUIDE; maps.look = -1; maps.asked = 0; buzz(TICK); maps.free = false; say("find on"); renew(1 << MAPS); return again(); } if (y > GO_Y - 40) asks("go", now); return; }
    if (maps.view == Maps::GUIDE) { if (y > GO_Y - 34) { buzz(TICK); return asks("end", now); } if (maps.look >= 0) { maps.look = -1; buzz(TICK); return renew(1 << MAPS); } if (y < 146) { say("find tell"); buzz(TICK); maps.look = maps.shown(); maps.lookAt = now | 1; renew(1 << MAPS); } return; } // on its words: they are said once more, and the steps can be looked through
    if (maps.view == Maps::LIST) { const int n = int(floorf((y - Maps::TOP + maps.slid) / Maps::ROW)); if (y > Maps::TOP && n >= 0 && n < int(maps.cards.size())) toCard(n); return; }
    if (maps.view == Maps::CARDS && maps.cards.empty()) return;
    if (maps.view == Maps::CARDS && y > GO_Y - 34 && (fabsf(x - MIDDLE) > 66 || (maps.cards.size() < 2 && maps.cards[0].far.empty()))) { if (x > MIDDLE - 66) hintAt = now | 1, renew(1 << MAPS); else if (maps.cards.size() > 1) toList(); return; }
    if (maps.view == Maps::CARDS) { if (y > GO_Y - 34 && fabsf(x - MIDDLE) < 84 && !maps.cards.empty() && !maps.cards[maps.at].far.empty()) asks(("way " + std::to_string(maps.at)).c_str(), now); return; }
    if (y > GO_Y - 36) for (int n = 0, many = results() ? 3 : 2; n < many; n++) if (fabsf(x - MIDDLE - (n - (many - 1) / 2.f) * 66) < 33) return n < 2 ? asks(n ? "near coffee" : "near food", now) : backToThem(); }
  void backToThem() { if (maps.cards.size() == 1) return toCard(0); toList(); } // what was found last
  static void pin(Canvas &c, float x, float y, float k, float w, Colour colour) { c.arc(x, y - 4 * k, 12 * k, w, -122, 122, colour); for (int side : {-1, 1}) c.line(x + side * 10.2f * k, y + 2.4f * k, x, y + 17 * k, w, colour); }
  static void star(Canvas &c, float x, float y, float r_, Colour one) { c.shape(x - r_, y - r_, x + r_, y + r_, one, 1, [=](float a, float b) { float t = atan2f(a - x, y - b); const float fifth = 2 * float(M_PI) / 5; t = fabsf(t - fifth * roundf(t / fifth)); const float d = far_off(a - x, b - y); return (d * cosf(t) - r_ * .8f) * .55f + d * sinf(t) * .84f - r_ * .10f; }); }
  static void fork(Canvas &c, float x, float y, float k, Colour colour) { for (int one : {-1, 0, 1}) c.line(x + (one * 4 - 8) * k, y - 13 * k, x + (one * 4 - 8) * k, y - 5 * k, 1.5f * k, colour); c.arc(x - 8 * k, y - 5 * k, 4 * k, 1.5f * k, 90, 270, colour); c.line(x - 8 * k, y - k, x - 8 * k, y + 13 * k, 1.7f * k, colour); c.arc(x + 9 * k, y - 3 * k, 10 * k, 1.5f * k, 270, 360, colour); c.line(x + 9 * k, y - 13 * k, x + 9 * k, y + 13 * k, 1.7f * k, colour); c.line(x - k, y - 2 * k, x + 9 * k, y - 2 * k, 1.5f * k, colour); }
  static void cup(Canvas &c, float x, float y, float k, Colour colour) { c.line(x - 11 * k, y - 4 * k, x + 7 * k, y - 4 * k, 1.6f * k, colour); c.arc(x - 2 * k, y - 4 * k, 9 * k, 1.6f * k, 90, 270, colour); c.arc(x + 9 * k, y - k, 4.5f * k, 1.5f * k, 0, 180, colour); c.line(x - 11 * k, y + 11 * k, x + 7 * k, y + 11 * k, 1.6f * k, colour); for (int one : {-1, 1}) c.line(x + (one * 3.5f - 2) * k, y - 13 * k, x + (one * 3.5f - 2) * k, y - 9 * k, 1.5f * k, colour); }
  static void goes_(Canvas &c, const std::string &how, float x, float y, Colour k) { // on foot, by bike, by car
    auto line = [&](std::initializer_list<float> all) { const float *p = all.begin(); for (size_t i = 0; i + 3 < all.size(); i += 2) c.line(x + p[i], y + p[i + 1], x + p[i + 2], y + p[i + 3], 1.9f, k); };
    if (how == "walk") { c.disc(x + 1, y - 11, 2.8f, k); line({0, -6, -1, 2, 3.5f, 5.5f, 5, 11.5f}); line({-1, 2, -3, 7, -6.5f, 11.5f}); line({-6, 0, -4.6f, -4, 0, -6, 3, -1.6f, 6.6f, -.6f}); }
    else if (how == "bike") { c.ring(x - 8, y + 4, 5, 1.7f, k); c.ring(x + 8, y + 4, 5, 1.7f, k); line({-8, 4, -4, -4, 5, -4, 0, 4, -8, 4}); line({8, 4, 4, -8, 8, -8}); line({-4, -4, -5, -7}); line({-7.5f, -7, -2.5f, -7}); }
    else { line({-13, 4, -13, -1, -8.6f, -2.4f, -5, -8, 4.6f, -8, 8.6f, -2.4f, 13, -.6f, 13, 4, 10.6f, 4}); line({-13, 4, -10.6f, 4}); line({-3.4f, 4, 3.4f, 4}); c.ring(x - 7, y + 4.6f, 2.9f, 1.8f, k); c.ring(x + 7, y + 4.6f, 2.9f, 1.8f, k); } }
  // Where its owner is on the map, and where they head: an arrowhead, light with a dark rim
  static void owner(Canvas &c, float x, float y, float degrees, bool unsure = false) { // unsure: nobody knows it now, it is where they were last
    const float a = degrees * float(M_PI) / 180, sn = sinf(a), cs = cosf(a); c.disc(x, y, 27, 0x0D0F11, .5f);
    for (const float rim : {4.f, 0.f}) c.shape(x - 30, y - 30, x + 30, y + 30, rim ? 0x0D0F11 : unsure ? 0x8E8C88 : 0xFFFFFF, 1, [=](float px, float py) {
      const float dx = px - x, dy = py - y, u = fabsf(dx * cs + dy * sn), v = dx * sn - dy * cs; // to its side, and forward
      return std::max((u * 34 + (v - 20) * 15) / 37.2f, (-8 - u * .45f - v) / 1.1f) - rim; }); }
  // Where to go: a broad line with a head. It comes from below and leaves to where the sign says. k: how large
  static void arrow(Canvas &c, const std::string &sign, float x, float y, Colour colour, float k = 1) {
    if (sign == "there") return pin(c, x, y, 2.9f * k, 6 * k, colour); const float W = 8 * (k < 1 ? k * 1.1f : k), HEAD = 27 * k;
    auto line = [&](float x0, float y0, float x1, float y1) { c.line(x + x0 * k, y + y0 * k, x + x1 * k, y + y1 * k, W, colour); };
    auto head = [&](float tx, float ty, float at) { for (int side : {-1, 1}) { const float a = (at + side * 138) * float(M_PI) / 180; c.line(x + tx * k, y + ty * k, x + tx * k + HEAD * sinf(a), y + ty * k - HEAD * cosf(a), W, colour); } };
    if (sign == "back") { line(26, 52, 26, -18); c.arc(x, y - 18 * k, 26 * k, W, 270, 450, colour); line(-26, -18, -26, 34); return head(-26, 40, 180); }
    if (sign == "round") { c.ring(x, y + 12 * k, 23 * k, W, colour); line(0, 38, 0, 56); line(0, -14, 0, -48); return head(0, -54, 0); }
    const float way = sign.find("left") != std::string::npos ? -1 : 1; const bool slight = sign.rfind("slight", 0) == 0, sharp = sign.rfind("sharp", 0) == 0;
    if (!slight && !sharp && sign != "left" && sign != "right") { line(0, 54, 0, -48); return head(0, -54, 0); }
    if (slight) { line(-way * 20, 54, -way * 20, 6); line(-way * 20, 6, way * 26, -40); return head(way * 30, -44, way * 45); }
    if (sharp) { line(-way * 36, 54, -way * 36, -40); line(-way * 36, -40, way * 30, 26); return head(way * 34, 30, way * 135); }
    line(-way * 32, 54, -way * 32, 4); c.arc(x - way * 6 * k, y + 4 * k, 26 * k, W, way > 0 ? 270 : 0, way > 0 ? 360 : 90, colour); line(-way * 6, -22, way * 40, -22); head(way * 46, -22, way * 90); }
  static void microphone(Canvas &c, float x, float y, Colour colour) { c.block(x, y - 5, 12, 22, 6, colour); c.arc(x, y - 4, 11, 1.5f, 95, 265, colour); c.line(x, y + 8, x, y + 13, 1.5f, colour); }
  void sign(Canvas &c, const Maps::Card &one, float x, float y, float k, Colour colour) const { // what it is, where there is no photo
    if (one.sign == "food") fork(c, x, y, k, colour); else if (one.sign == "cup") cup(c, x, y, k, colour);
    else if (maps.kind == "song") { c.ring(x - 8 * k, y + 9 * k, 4 * k, k, colour); c.ring(x + 10 * k, y + 6 * k, 4 * k, k, colour); c.line(x - 4 * k, y + 9 * k, x - 4 * k, y - 12 * k, k, colour); c.line(x + 14 * k, y + 6 * k, x + 14 * k, y - 15 * k, k, colour); c.line(x - 4 * k, y - 12 * k, x + 14 * k, y - 15 * k, k, colour); }
    else if (maps.kind == "places") pin(c, x, y - k, .95f * k, 1.3f * k, colour); else { c.arc(x, y, 12 * k, 1.6f * k, 25, 335, colour); c.disc(x, y, 3 * k, colour); } }
  static Colour far1(uint16_t raw) { const uint16_t v = __builtin_bswap16(raw); return Colour(v >> 11 << 19 | (v >> 5 & 63) << 10 | (v & 31) << 3); }
  void tiled(Canvas &c, int card, float x, float y, float veil) const { // the small photo with round corners. veil: how much darker
    const int side = Maps::TILE, x0 = int(x) - side / 2, y0 = int(y) - side / 2; const uint16_t *in = maps.tile(card);
    for (int b = std::max(y0, c.from); b < std::min(y0 + side, c.to); b++) { const uint32_t much = c.dim(b);
      for (int a = std::max(x0, c.left); a < std::min(x0 + side, c.right); a++) { const float edge = .5f - Canvas::box(a + .5f, b + .5f, x0 + side / 2.f, y0 + side / 2.f, side, side, 20); if (edge <= 0) continue;
        uint16_t &p = c.points[b * c.wide + a]; const uint16_t raw = in[(b - y0) * side + a - x0]; if (edge >= 1 && much >= 256 && veil <= 0) p = raw; else Ink(veil > 0 ? mix(far1(raw), 0, veil) : far1(raw)).on(p, uint32_t(std::min(edge, 1.f) * much)); } } }
  void blown(Canvas &c, int card) const { // the same as large as a photo, until the photo itself is here: soft, and in its colours
    const int side = Maps::TILE; const uint16_t *in = maps.tile(card); const float k = float(side - 1) / SIDE, down = (side - 1 - 289 * k) / 2;
    for (int y = c.from; y < std::min(c.to, 290); y++) { const float v = down + y * k; const int b = int(v), g = int((v - b) * 256); const float much = y < 200 ? 1 : powf((290 - y) / 90.f, 1.4f);
      for (int x = c.left; x < c.right; x++) { const float u = x * k; const int a = int(u), f = int((u - a) * 256); const Colour one = mix(mix(far1(in[b * side + a]), far1(in[b * side + a + 1]), f / 256.f), mix(far1(in[(b + 1) * side + a]), far1(in[(b + 1) * side + a + 1]), f / 256.f), g / 256.f); c.points[y * c.wide + x] = packed(mix(0, one, much * .8f)); } } }
  std::string strip; int stripBars = 0; bool laidOut = false, stripHears = false; static constexpr float STRIP = 360; // what is heard, thought or said, below what was found
  void strips(Canvas &c) const {
    for (int y = std::max(c.from, int(STRIP) - 47); y < c.to; y++) { const float dark = std::min(1.f, (y - STRIP + 47) / 6); uint16_t *row = c.points + y * c.wide; for (int x = c.left; x < c.right; x++) if (row[x]) row[x] = packed(mix(far1(row[x]), 0, dark)); }
    if (stripHears) for (int n = -2; n <= 2; n++) { const float tall = 7 + std::max(0, stripBars - 1) * (5 - std::abs(n) * 1.3f); c.block(MIDDLE + n * 11, STRIP + 30, 5, std::min(tall, 36.f), 2.5f, soul().below); }
    if (strip.empty()) return c.centred(SMALL, STRIP + 2, stripHears ? "Listening" : "", INK);
    auto all = lines_of(SMALL, strip, 330); if (stripHears && !all.empty()) c.centredBrief(SMALL, STRIP + 2, all.back(), 330, INK);
    else for (size_t n = 0; n < std::min<size_t>(all.size(), 3); n++) c.centredBrief(SMALL, STRIP + 6 + n * 28, all[n], n < 2 ? 330 : 250, INK); }
  void rated(Canvas &c, float x, float y, const Maps::Card &one) const { star(c, x + 8, y - 8, 9, AMBER); c.words(SMALL, x + 22, y, one.rating, INK, .95f); }
  void rolled(Canvas &c, int up) const { // the rows of the list, from its point `up` on. Each has its room, wherever it stands
    const int many = int(maps.cards.size()); constexpr float x = 108, from = 166, w = 252;
    for (int n = 0; n < many; n++) { const auto &one = maps.cards[n]; const float y = (n + .5f) * Maps::ROW - up; if (!c.sees(y - 50, y + 50)) continue;
      if (maps.tiles[n] == Maps::HERE) tiled(c, n, x, y, 0);
      else { c.block(x, y, Maps::TILE, Maps::TILE, 20, DISC); sign(c, one, x, y, 1.5f, mix(tone(), 0, maps.tiles[n] == Maps::WAITS ? .5f : .2f)); }
      const bool shut = one.hours == "closed now"; std::string far = shut ? one.far + ", closed" : one.far; auto title = lines_of(SMALL, one.title, w); const bool two = title.size() > 1; float row = y + (two ? -20 : one.about.empty() && one.rating.empty() ? -4 : -18);
      c.brief(SMALL, from, row, title.empty() ? one.title : title[0], w, INK); if (two) c.brief(SMALL, from, row += 26, title.size() > 2 ? title[1] + " …" : title[1], w, INK); row += 27;
      if (!one.rating.empty()) { rated(c, from, row, one); const float a = 30 + width_of(SMALL, one.rating.c_str()) + 4; c.brief(SMALL, from + a, row, far, w - a, shut ? AMBER : SOFT, .9f); }
      else c.brief(SMALL, from, row, far.empty() ? one.about : far, w, shut ? AMBER : SOFT, .9f);
      if (!two && !far.empty()) c.brief(SMALL, from, row + 26, one.about, w - 10, SOFT, .7f); }
    const float y = many * Maps::ROW + 30 - up; if (c.sees(y - 24, y + 8)) c.centred(SMALL, y, "Hold to ask more", SOFT, .75f); }
  float mostRoll() const { return std::max(0.f, maps.cards.size() * Maps::ROW + Maps::REST - (SIDE - Maps::TOP)); }
  void listed(Canvas &c) const { // everything that was found, one below the other. A tap opens one, a finger that rests asks about them
    if (c.sees(40, 80)) c.centredBrief(SMALL, 66, maps.problem.empty() ? maps.name.empty() ? "Found" : maps.name : maps.problem, 296, maps.problem.empty() ? SOFT : AMBER);
    within(c, Maps::TOP, SIDE, mostRoll(), [&] { const int slid = int(lroundf(maps.slid)) - Maps::TOP;
      if (rollLies) { for (int n : {0, 1}) { const int a = std::max(c.from, n * SIDE - slid), b = std::min(c.to, (n + 1) * SIDE - slid); if (a < b) for (int x = c.left; x < c.right; x++) { const uint16_t *in = sheets[n * 2].canvas.points + x * SIDE + a + slid - n * SIDE; uint16_t *to = c.points + a * c.wide + x; for (int y = a; y < b; y++, to += c.wide) *to = *in++; } }
        for (int y = c.from; y < c.to; y++) if (const uint32_t much = c.dim(y); much < 256) { uint16_t *row = c.points + y * c.wide; for (int x = c.left; x < c.right; x++) if (const uint16_t was = row[x]) { row[x] = 0; if (much) Ink(far1(was)).on(row[x], much); } } return; }
      for (int y = c.from; y < c.to; y++) { const int at = y + slid; if (at < 0 || at >= 2 * SIDE) continue;
      const uint16_t *in = sheets[at / SIDE * 2].canvas.points + at % SIDE * SIDE; uint16_t *row = c.points + y * c.wide; const uint32_t much = c.dim(y);
      if (much >= 256) memcpy(row + c.left, in + c.left, (c.right - c.left) * 2); else if (much) for (int x = c.left; x < c.right; x++) if (in[x]) Ink(far1(in[x])).on(row[x], much); } }, maps.slid, 56); }
  void findings(Canvas &c, uint32_t now) const {
    if (maps.view == Maps::LIST && !maps.cards.empty()) return listed(c);
    if (mapped() || (maps.view == Maps::GUIDE && maps.look < 0)) return mapsOn(c, now);
    if (pictured()) for (int y = c.from; y < std::min(c.to, 290); y++) memcpy(c.points + y * c.wide + c.left, sheets[0].canvas.points + y * SIDE + c.left, (c.right - c.left) * 2);
    if (maps.view == Maps::CARDS && !maps.cards.empty()) {
      const auto &one = maps.cards[maps.at]; const int many = int(maps.cards.size()); const bool place = !one.far.empty(), soft = !pictured() && maps.tiles[maps.at] == Maps::HERE, bare = !pictured() && !soft; const float up = bare && maps.none[maps.at] ? -62 : 0;
      if (soft) blown(c, maps.at); else if (bare && c.sees(50, 230)) sign(c, one, MIDDLE, 136, 3, mix(tone(), 0, .25f));
      c.centredBrief(TEXT, 306 + up, one.title, 350, INK);
      if (!place) { centredLines(c, SMALL, one.about, 346 + up, 330, 2, SOFT, 28); if (!one.source.empty() && maps.kind == "thing") c.centredBrief(SMALL, many > 1 ? GO_Y + 8 : 446, one.source, 130, SOFT, .6f); }
      else {
        std::string rest = one.rating.empty() ? one.about : one.many.empty() ? one.source : "(" + one.many + ") " + one.source; const float y = 340 + up;
        if (one.rating.empty()) c.centredBrief(SMALL, y, rest.empty() ? one.far : rest + ", " + one.far, 320, SOFT);
        else { rest = shortened(SMALL, rest, 230); const float a = width_of(SMALL, one.rating.c_str()), wide = 24 + a + 10 + width_of(SMALL, rest.c_str()), x = MIDDLE - wide / 2; if (c.sees(y - 26, y + 10)) { star(c, x + 8, y - 8, 10, AMBER); c.words(SMALL, x + 24, y, one.rating, INK); c.words(SMALL, x + 24 + a + 10, y, rest, SOFT); } }
        if (const std::string more = one.rating.empty() ? one.hours : one.far + (one.hours.empty() ? one.about.empty() ? "" : ", " + one.about : ", " + one.hours); !more.empty()) c.centredBrief(SMALL, 366 + up, more, 290, one.hours == "closed now" ? AMBER : SOFT);
        c.glass(MIDDLE, GO_Y, 120, 46, 23, tone(), 1.6f); c.centred(SMALL, GO_Y + 8, maps.asked ? "Looking" : "Way", tone()); }
      if (c.sees(GO_Y - 26, GO_Y + 26)) for (int side : {-1, 1}) { if (side < 0 && many < 2) continue; const float x = MIDDLE + (place || many > 1 ? side * 96 : 0), y = GO_Y; c.glass(x, y, 46, 46, 23, GLASS, 1.2f); if (side > 0) microphone(c, x, y, INK); else for (int k : {-1, 0, 1}) { c.disc(x - 9, y + k * 7, 1.7f, INK); c.line(x - 4, y + k * 7, x + 10, y + k * 7, 1.4f, INK); } }
      if (hintAt) { c.block(MIDDLE, 350, 230, 44, 22, DISC); c.centred(SMALL, 358, "Hold, and speak", tone()); }
      if (!maps.problem.empty()) c.centredBrief(SMALL, 80, maps.problem, 300, AMBER);
      if (many > 1) for (int n = 0; n < many; n++) c.disc(MIDDLE + (n - (many - 1) / 2.f) * 12, 446, n == maps.at ? 3.4f : 2.2f, n == maps.at ? tone() : SOFT, n == maps.at ? 1 : .6f);
      return; }
    if (maps.view == Maps::GUIDE && maps.guides()) { // the steps by hand: one at a time
      const int n = maps.shown(); const auto &one = maps.steps[n]; const Colour k = n == maps.leg ? tone() : SOFT; c.centredBrief(SMALL, 62, "Step " + std::to_string(n + 1) + " of " + std::to_string(maps.steps.size()), 230, SOFT);
      arrow(c, one.sign, MIDDLE, 150, k); centredLines(c, SMALL, one.text, 276, 350, 3, INK, 28); c.glass(MIDDLE, GO_Y + 4, 116, 46, 23, GLASS, 1.4f); c.centred(SMALL, GO_Y + 12, maps.state == "there" ? "Done" : "End", INK); } }
  void laysMap(Canvas &c) const { // the part of the map that the eye looks at
    const auto &e = maps.eye; if (e.k == 1) { const int px = int(lroundf(e.x)) + Maps::HALF - 233, py = int(lroundf(e.y)) + Maps::HALF - 233; const bool lies = plateLies; const int W = Maps::WIDE;
      if (!lies) for (int y = c.from; y < c.to; y++) { uint16_t *row = c.points + y * c.wide; const int a = y + py < 0 || y + py >= W ? c.right : std::clamp(-px, c.left, c.right), b = std::clamp(W - px, a, std::max(a, c.right)); std::fill(row + c.left, row + a, OUTSIDE); if (b > a) memcpy(row + a, plate(y + py) + a + px, (b - a) * 2); std::fill(row + b, row + c.right, OUTSIDE); }
      else for (int x = c.left; x < c.right; x++) { const uint16_t *in = x + px < 0 || x + px >= W ? nullptr : plate(x + px) + py; uint16_t *to = c.points + c.from * c.wide + x; for (int y = c.from; y < c.to; y++, to += c.wide) *to = in && y + py >= 0 && y + py < W ? in[y] : OUTSIDE; }
      return; }
    const Lens l(e); const bool lies = plateLies, soft = e.k > 1 && !mapsNow; const int n0 = lies ? c.left : c.from, n1 = lies ? c.right : c.to, next = lies ? c.wide : 1; const int32_t across = lies ? l.x : l.y, along = lies ? l.y : l.x; // line by line, as they lie in the memory
    int a = lies ? c.from : c.left, b = lies ? c.to : c.right; const int a0 = a, b0 = b; l.clips(along, a, b);
    for (int n = n0; n < n1; n++) { const int at = l.at(across, n); uint16_t *to = lies ? c.points + n : c.points + n * c.wide; if (at < 0 || at >= Maps::WIDE) { for (int m = a0; m < b0; m++) to[m * next] = OUTSIDE; continue; }
      for (int m = a0; m < a; m++) to[m * next] = OUTSIDE; for (int m = b; m < b0; m++) to[m * next] = OUTSIDE; const uint16_t *in = plate(at); int32_t p = along + a * l.step;
      if (!soft) { for (int m = a; m < b; m++, p += l.step) to[m * next] = in[p >> 16]; continue; }
      const uint16_t *in2 = plate(std::min(at + 1, Maps::WIDE - 1)); const uint32_t v = (across + n * l.step) >> 11 & 31; auto wide_ = [](uint16_t raw) { const uint32_t one = __builtin_bswap16(raw); return (one | one << 16) & 0x07E0F81Fu; }; auto mixed = [](uint32_t one, uint32_t two, uint32_t f) { return ((one * (32 - f) + two * f) >> 5) & 0x07E0F81Fu; };
      int last = -1; uint32_t here = 0, there = 0; for (int m = a; m < b; m++, p += l.step) { const int q = p >> 16; if (q != last) { const int r = std::min(q + 1, Maps::WIDE - 1); here = mixed(wide_(in[q]), wide_(in2[q]), v); there = mixed(wide_(in[r]), wide_(in2[r]), v); last = q; } const uint32_t z = mixed(here, there, p >> 11 & 31); to[m * next] = __builtin_bswap16(uint16_t(z | z >> 16)); } } }
  static void shades_(Canvas &c, float deepTop, float topEnd, float bottomFrom, float bottomDeep, float least) { // darker behind the words, and as it is in between
    for (int y = c.from; y < c.to; y++) { const float much = y < topEnd ? std::max(least, 1 - (topEnd - y) / (topEnd - deepTop) * (1 - least)) : y > bottomFrom ? std::max(least, 1 - (y - bottomFrom) / (bottomDeep - bottomFrom) * (1 - least)) : 1; const uint32_t f = uint32_t(much * 32); if (f >= 32) continue;
      uint16_t *row = c.points + y * c.wide; for (int x = c.left; x < c.right; x++) { const uint32_t v = __builtin_bswap16(row[x]), z = ((v | v << 16) & 0x07E0F81Fu) * f >> 5 & 0x07E0F81Fu; row[x] = __builtin_bswap16(uint16_t(z | z >> 16)); } } }
  void keyOn(Canvas &c, float x, float y, int what) const { // 0 back, 1 where they are, 2 nearer, 3 further, 4 food, 5 coffee, 6 the list
    const float r = what > 3 ? 28 : 25; if (!c.sees(y - r - 4, y + r + 4)) return; c.disc(x, y, r, 0x0D0F11, .55f); c.glass(x, y, r * 2, r * 2, r, GLASS, 1.2f);
    if (what == 0) c.line(x + 4, y - 9, x - 5, y, 1.8f, INK), c.line(x - 5, y, x + 4, y + 9, 1.8f, INK); else if (what == 1) { const Colour k = maps.free ? tone() : INK; c.ring(x, y, 7, 1.4f, k); c.disc(x, y, 2.4f, k); for (int n = 0; n < 4; n++) { const float a = n == 0 ? 1 : n == 1 ? -1 : 0, b = n == 2 ? 1 : n == 3 ? -1 : 0; c.line(x + a * 8, y + b * 8, x + a * 12, y + b * 12, 1.4f, k); } }
    else if (what < 4) { c.line(x - 8, y, x + 8, y, 1.8f, INK); if (what == 2) c.line(x, y - 8, x, y + 8, 1.8f, INK); }
    else if (what == 4) fork(c, x, y, .95f, INK); else if (what == 5) cup(c, x, y, .95f, INK); else for (int k : {-1, 0, 1}) c.disc(x - 9, y + k * 7, 1.7f, INK), c.line(x - 4, y + k * 7, x + 10, y + k * 7, 1.4f, INK); }
  void mapsOn(Canvas &c, uint32_t now) const { // around them, the whole way, or the way under them while they go
    const bool here = pictured(), guide = maps.view == Maps::GUIDE && maps.guides(), way = maps.view == Maps::WAY, there = maps.state == "there", choice_ = way && !maps.guides() && maps.ways.size() > 1; float ox, oy;
    if (here) laysMap(c); if (here && guide && ownerAt(ox, oy)) owner(c, ox, oy, maps.stand(maps.laid)->turn, maps.state == "blind"); if (mapsNow) return; // under the finger it is only the map
    if (here) guide ? shades_(c, 108, 158, maps.state == "blind" ? 322 : 358, maps.state == "blind" ? 348 : 386, .09f) : way ? choice_ ? shades_(c, 96, 140, 298, 326, .09f) : shades_(c, 96, 140, 318, 344, .09f) : shades_(c, 66, 104, 350, 386, .14f);
    if (here) { keyOn(c, MIDDLE + KEY_X, MIDDLE - KEY_Y, 2); keyOn(c, MIDDLE + KEY_X, MIDDLE + KEY_Y, 3); } keyOn(c, MIDDLE - KEY_X, MIDDLE - KEY_Y, 0); if (here) keyOn(c, MIDDLE - KEY_X, MIDDLE + KEY_Y, 1);
    const std::string waits = !maps.problem.empty() ? "" : here ? "" : guide || way ? "Getting the map" : "Looking around you"; if (!waits.empty()) c.centred(SMALL, 240, waits, SOFT);
    if (guide) { const auto &one = maps.steps[maps.shown()]; const bool lost = maps.state == "lost", blind = maps.state == "blind", away = !linked(now);
      if (lost || away) c.centred(SMALL, 84, away ? "Cauta is not connected" : "Finding a new way", AMBER);
      else { const std::string ahead = blind || there ? "" : maps.ahead; const float wide = width_of(BIG, ahead.c_str()), x = MIDDLE - (ahead.empty() ? 0 : wide / 2 + 6); arrow(c, there ? "there" : one.sign, x, 54, tone(), .5f); if (!ahead.empty()) c.words(BIG, x + 40, 70, ahead, INK); centredLines(c, SMALL, there ? "You are there" : one.text, 113, 320, 2, INK, 26); if (blind && !maps.rest.empty()) c.centredBrief(SMALL, 368, maps.rest, 330, AMBER); }
      c.glass(MIDDLE, 406, 116, 46, 23, GLASS, 1.4f); c.centred(SMALL, 414, there ? "Done" : "End", INK); if (!blind && !maps.rest.empty()) c.centredBrief(SMALL, 450, maps.rest, 190, SOFT); return; }
    if (!maps.problem.empty()) { if (here) c.block(MIDDLE, 226, 290, 110, 30, 0x101211, .9f); centredLines(c, SMALL, maps.problem, 226, 270, 3, INK, 30); }
    if (way) { centredLines(c, SMALL, maps.above, 74, 270, 2, INK, 28); if (!choice_) c.centred(TEXT, 366, maps.below, INK); else { c.centredBrief(SMALL, 454, maps.below.substr(0, maps.below.find(',')), 180, SOFT);
        if (c.sees(WAYS_Y - 24, WAYS_Y + 24)) for (size_t n = 0; n < maps.ways.size(); n++) { const auto &one = maps.ways[n]; const float x = wayAt(n), wide = one.time.empty() ? 0 : width_of(SMALL, one.time.c_str()) + 8, from = x - (26 + wide) / 2; const Colour k = one.on ? 0x131512 : INK; if (one.on) c.block(x, WAYS_Y, WAY_W, 44, 22, wool()); else c.glass(x, WAYS_Y, WAY_W, 44, 22, GLASS, 1.2f); goes_(c, one.how, from + 13, WAYS_Y, k); c.words(SMALL, from + 34, WAYS_Y + 8, one.time, k); } }
      c.glass(MIDDLE, GO_Y + 4, 132, 52, 26, tone(), 2); c.centred(SMALL, GO_Y + 12, maps.asked ? "Looking" : maps.guides() ? "Go on" : "Start", INK); return; }
    c.centredBrief(SMALL, 64, maps.asked && here ? "Looking" : here ? maps.above : "Maps", 230, INK); for (int n = 0, many = results() ? 3 : 2; n < many; n++) keyOn(c, MIDDLE + (n - (many - 1) / 2.f) * 66, GO_Y, 4 + n); }

  // ---- The screens ----
  static std::string clock(int64_t at) { char out[8]; snprintf(out, sizeof out, "%02d:%02d", int(at / 3600 % 24), int(at / 60 % 60)); return out; }
  static std::string day(int64_t at) {
    static const char *DAYS[] = {"Thu", "Fri", "Sat", "Sun", "Mon", "Tue", "Wed"}, *MONTHS[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
    int64_t z = at / 86400 + 719468; const int64_t era = z / 146097; const unsigned doe = z - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    return std::string(DAYS[at / 86400 % 7]) + " " + std::to_string(doy - (153 * mp + 2) / 5 + 1) + " " + MONTHS[mp < 10 ? mp + 2 : mp - 10];
  }
  static void battery(Canvas &c, float x, float y, int percent, bool charging) {
    c.block(x, y, 30, 16, 5, SOFT, .35f);
    const float wide = std::max(4.f, 26 * percent / 100.f);
    c.block(x - 13 + wide / 2, y, wide, 12, 3.5f, charging ? MINT : percent <= 20 ? AMBER : INK);
    c.block(x + 17.5f, y, 3, 7, 1.5f, SOFT, .5f);
  }
  static void centredLines(Canvas &c, const Letters &set, const std::string &words, float middle, float width, int most, Colour colour, float step) {
    if (!c.sees(middle - most * step / 2 - set.size, middle + most * step / 2 + set.size)) return;
    std::vector<std::string> all = lines_of(set, words, width);
    if (int(all.size()) > most) { all.resize(most); all.back() = shortened(set, all.back() + " …", width); }
    float base = middle - (all.size() - 1) * step / 2 + set.size * .35f;
    for (auto &line : all) { c.centred(set, base, line, colour); base += step; }
  }

  static constexpr float ROWS = 146, ROW = 64; // the first chat of Claude Code, and from one to the next
  static constexpr float LOUD_Y = 126, SHINE_Y = 190; // the two bars of the settings
  static constexpr float RED_Y = 196, MOMENT_Y = 352; // on the page of the day
  static constexpr float TOOL_X[4] = {MIDDLE - 118, MIDDLE - 40, MIDDLE + 40, MIDDLE + 118}, TOOL_Y[4] = {374, 408, 408, 374}; // up, keyboard, away, down

  // ---- The keyboard. A key counts when the finger is lifted, so a finger that hit the wrong one can still slide to the right one ----
public:
  bool typing = false;
private:
  static constexpr size_t MOST_TYPED = 300;
  static constexpr int FIELD = 200, SHIFT = 201, BACK = 202, SIGNS = 203, SPACE = 204, GO = 205, DONE = 206; // above every letter
 
  bool dictates = false; std::string typed, typesTo; int layer = 0, press = -1; uint32_t pressedAt = 0, repeated = 0; // layer: 1 is shift, 2 are the signs
  struct Key { int code; float x, y, w; };
  static const char *row(int layer, int n) {
    static const char *ROWS[4][3] = {{"qwertyuiop", "asdfghjkl", "zxcvbnm"}, {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"}, {"1234567890", "@#/-_:;()", ".,?!'\"+"}, {"[]{}%^*=|~", "<>$&\\`+-_", ".,?!'\"="}};
    return ROWS[layer & 3][n];
  }
  template <class Each> void keys(Each each) const {
    static constexpr float Y[3] = {184, 243, 302}, PITCH[3] = {42.5f, 44, 41};
    for (int n = 0; n < 3; n++) { const char *all = row(layer, n); const int many = strlen(all); for (int i = 0; i < many; i++) each(Key{all[i], MIDDLE + (i - (many - 1) / 2.f) * PITCH[n], Y[n], PITCH[n]}); }
    each(Key{SHIFT, 64, 302, 50}); each(Key{BACK, 402, 302, 50});
    each(Key{SIGNS, 118, 361, 58}); each(Key{SPACE, 224, 361, 140}); each(Key{GO, 336, 361, 72});
    each(Key{DONE, MIDDLE, 50, 56}); each(Key{FIELD, MIDDLE, 113, 330});
  }
  void pressAt(float x, float y, uint32_t now) {
    int best = -1; float least = 1e9;
    keys([&](const Key &k) { const float dx = std::max(fabsf(x - k.x) - k.w / 2, 0.f), dy = fabsf(y - k.y), far = dx * dx * 4 + dy * dy + fabsf(x - k.x) * .01f; if (far < least) least = far, best = k.code; });
    if (best == press) return;
    press = best; pressedAt = now; repeated = 0; mark(sheets[3], ALL_ROWS);
  }
  void held(uint32_t now) { // a finger that stays: speak, or take away more and more
    if (press == FIELD && now - pressedAt > 450) begin(now);
    else if (press == BACK && now - pressedAt > 500 && now - repeated > 90) { repeated = now | 1; back(); }
  }
  void back() {
    if (mousing) types("\b");
    if (typed.empty()) return;
    while (typed.size() > 1 && (typed.back() & 0xC0) == 0x80) typed.pop_back(); // a letter of several bytes goes as one
    typed.pop_back(); mark(sheets[3], ALL_ROWS);
  }
  void release(uint32_t) {
    const int is = press; press = -1; mark(sheets[3], ALL_ROWS);
    if (is < 0 || is == FIELD) return;
    if (is == SHIFT) layer ^= 1;
    else if (is == SIGNS) layer = layer & 2 ? 0 : 2;
    else if (is == BACK) { if (!repeated) back(); }
    else if (mousing) { // every letter goes at once
      if (is == DONE) { typed.clear(); typesTo.clear(); typing = false; fresh = true; }
      else if (is == GO) { types("\n"); typed.clear(); }
      else { const std::string one(1, is == SPACE ? ' ' : char(is)); types(one); lately(one); if (layer == 1 || (is == SPACE && layer & 2)) layer = 0; }
    }
    else if (is == GO || is == DONE) {
      if (is == GO && !typed.empty()) { if (typesTo.rfind("text:", 0) == 0) { sendsText(typed); } else say("claude say " + typesTo + " " + typed); }
      typed.clear(); typesTo.clear(); typing = false; fresh = true; }
    else if (typed.size() < MOST_TYPED) { typed += is == SPACE ? ' ' : char(is); if (layer == 1) layer = 0; if (is == SPACE && layer & 2) layer = 0; }
  }
  void lately(const std::string &words) { if (!typing) return; typed += words; if (typed.size() > MOST_TYPED) typed.erase(0, typed.size() - MOST_TYPED / 2); mark(sheets[3], ALL_ROWS); }

  // ---- The mouse. Its fingers and its hand are felt elsewhere (Pad in mouse.h); here is how it looks ----
public:
  // A reminder. It stays until it was seen, and can be put off. When Cauta is away it rings here, from the list of the day
  std::string later, belled, opened, ideas; int rung = 0, minuteWas = -1; struct { std::string words; uint32_t at = 0; } own_, again_; // later: its number at Cauta. opened: the row of today that is open
  bool bell() const { return !note.empty() && note == belled; }
  void rings(const std::string &words, const std::string &number, uint32_t now) { note = belled = words; later = number; belledAt = time(now) ? clock(time(now)) : ""; noteAt = now; rung = 0; wake(now); buzz(CALL); if (speaks()) sound(1); again(); }
  std::string belledAt; void unring() { note.clear(); belled.clear(); later.clear(); buzz(TICK); again(); }
  void noted(uint32_t now) { say("seen"); unring(); petAt = now | 1; tells("Good", now); }
  void putOff(uint32_t now) { if (linked(now) && later != "0") say("later " + later + " 10"); else again_.words = note, again_.at = now + 600000; say("seen"); unring(); tells("In 10 minutes", now); }
  void drops() { const size_t at = today.find(opened); if (at != std::string::npos) today.erase(at, opened.size() + 1); if (!today.empty() && today.back() == '\n') today.pop_back(); sub = 0; renew(1 << TODAY); buzz(TICK); again(); }
  bool reaches(uint32_t now) { if (linked(now)) return true; note = "That needs Cauta: the cable, or your iPhone"; noteAt = now; again(); return false; }
  void does(uint32_t now) { if (!reaches(now)) return; say("done " + part(opened, 2)); drops(); if (today.empty()) { page = HOME; petAt = now | 1; tells("All done", now); } }
  void moves(uint32_t now) { if (!reaches(now)) return; say("move " + part(opened, 2) + " 60"); drops(); }
  static int minuteOf(const std::string &at) { return at.size() == 5 && at[2] == ':' ? atoi(at.c_str()) * 60 + atoi(at.c_str() + 3) : -1; } // of today; "Mon 08:00" is another day
  void alone_(uint32_t now) {
    if (again_.at && int32_t(now - again_.at) >= 0 && note.empty() && !talking) { own_ = {again_.words, now | 1}; again_.at = 0; rings(own_.words, "0", now); }
    const int64_t at = time(now); if (!at) return; const int minute = at / 60 % 1440; if (minute == minuteWas) return; minuteWas = minute; if (linked(now) || !note.empty() || talking) return;
    for (int n = 0; n < 3; n++) if (const std::string one = part(today, n, '\n'); minuteOf(part(one, 0)) == minute) { own_ = {part(one, 1), now | 1}; rings(own_.words, "0", now); return; } }
  std::string next(uint32_t now) const { // what comes in the next two hours, for a glance
    const int64_t at = time(now); if (!at) return ""; const int minute = at / 60 % 1440;
    for (int n = 0; n < 3; n++) { const std::string one = part(today, n, '\n'); const int is = minuteOf(part(one, 0)); if (is > minute && is - minute <= 120) return shortened(SMALL, part(one, 0) + "  " + part(one, 1), 206); } return ""; }
  std::string idea(uint32_t now) const { return linked(now) && part(today, 2, '\n').empty() ? part(ideas, 0, '\n') : ""; } // when there is room for it
  float ideaY() const { return today.empty() ? 342 : 212 + 58 * (1 + std::count(today.begin(), today.end(), '\n')); }
  void two(Canvas &c, const char *left, const char *right) const { c.glass(145, 340, 160, 64, 32); c.glass(321, 340, 160, 64, 32, tone(), 2.2f); c.centred(TEXT, 350, left, INK, 1, 145); c.centred(TEXT, 350, right, tone(), 1, 321); }
  void detail(Canvas &c) const { c.centred(TEXT, 112, part(opened, 0), tone()); centredLines(c, TEXT, part(opened, 1), 208, 330, 4, INK, 37); two(c, "+ 1 hour", "Done"); }
  // After a long stretch of work the timer offers a rest
  uint32_t restAt = 0; bool rests(uint32_t now) const { return restAt && ago(restAt, now) < 900000; }
  void stopsRinging() { rang = 0; if (restAt && page == HOME) page = TIMER, apps = false, sub = 0; renew(1 << TIMER); }

  // ---- Messages: the owner's WhatsApp, which Cauta reads and writes on the Mac. A row opens a chat; there a finger that rests, or the key, says the answer
  Texts texts; int unread = 0; bool quicks = false; std::string wanted; // quicks: the answers that are ready. wanted: whose chat opens when the list is here
  static constexpr float TEXT_A = 92, TEXT_B = 338, QUICK = 58;
  float bottomText() const { return texts.open.empty() || quicks ? 392 : TEXT_B; }
  bool listing() const { return shown_() && maps.view == Maps::LIST; }
  float mostText() const { if (listing()) return std::max(0.f, maps.cards.size() * Maps::ROW + Maps::REST - (SIDE - Maps::TOP)); return std::max(0.f, (texts.open.empty() ? texts.people.size() * Texts::ROW + 14 : quicks ? texts.quick.size() * QUICK + 10 : texts.tall) - (bottomText() - TEXT_A)); }
  bool slides(uint32_t now) const { return (page == TEXTS || listing()) && !apps && !typing && !mousing && plain(now) && mostText() > 0; }
  bool inChat(uint32_t now) const { return page == TEXTS && !apps && !typing && !mousing && !texts.open.empty() && plain(now); }
  void settleTexts(uint32_t now) { if (listing() && scroll != maps.slid && !finger.down && !speed) scroll = maps.slid; /* an answer was read meanwhile */ if (hintAt && ago(hintAt, now) > 2200) hintAt = 0, renew(1 << TEXTS | 1 << MAPS); if (linked(now) != wasThere) wasThere = !wasThere, renew(1 << TEXTS); if (finger.down) return; const float most = mostText(); if (scroll < 0 || scroll > most) { const float to = scroll < 0 ? 0 : most, off = scroll - to; scroll = fabsf(off) > .5f ? to + off * .7f : to; speed = 0; scrolled(); } }
  void cameTo() { if (page == MAPS) { maps.view = maps.guides() ? Maps::GUIDE : maps.cards.size() > 1 ? Maps::LIST : maps.cards.size() ? Maps::CARDS : Maps::AROUND; scroll = maps.slid; maps.problem.clear(); renew(1 << MAPS); } if (page != TEXTS) return; texts.open.clear(); quicks = false; scroll = speed = 0; renew(1 << TEXTS); }
  std::string looksAt = "close"; // what Cauta was told last. Only what is really looked at counts as read: not behind another page, and not in the dark
  std::string toldNews; void tellsWhere(uint32_t now) { const std::string is = page != TEXTS || apps || asleep(now) ? "close" : texts.open.empty() ? "list" : "open " + texts.open; if (is != looksAt) looksAt = is, say("text " + is); }
  void opens(const std::string &id, const std::string &who, bool crowd) { if (const auto *one = texts.find_(who); one && one->unread && !crowd && unread) unread--; texts.enter(id, who, crowd); quicks = false; scroll = speed = 0; mark(sheets[4], iconRows(TEXTS)); renew(1 << TEXTS); again(); }
  void backText() { if (quicks) quicks = false, scroll = mostText(); else { texts.open.clear(); scroll = 0; } speed = 0; buzz(TICK); renew(1 << TEXTS); again(); }
  void answers(const std::string &words) { typing = true; typed = words; layer = 0; press = -1; typesTo = "text:" + texts.open; again(); }
  void sendsText(const std::string &words) { say("text say " + typesTo.substr(5) + " " + words); if (typesTo.substr(5) == texts.open) { texts.mine(words); scroll = mostText(); renew(1 << TEXTS); } buzz(FINE); }
  static constexpr float DO_X[4] = {MIDDLE - 118, MIDDLE - 40, MIDDLE + 40, MIDDLE + 118}, DO_Y[4] = {374, 408, 408, 374}; // away, speak, ready answers, keyboard: where the mouse has its tools
  void tapText(float x, float y, uint32_t now) {
    if (texts.open.empty()) {
      if (y < TEXT_A) { choice.tells = !choice.tells; chosen(); renew(1 << TEXTS); return; }
      const int n = int((y - TEXT_A - 7 + scroll) / Texts::ROW); if (y > 392 || y + scroll < TEXT_A + 7 || n >= int(texts.people.size())) return;
      const auto one = texts.people[n]; opens(one.id, one.name, one.group); return; }
    if (quicks) { const int n = int((y - TEXT_A - 5 + scroll) / QUICK); if (y < TEXT_A || y > 392 || n >= int(texts.quick.size())) return; const std::string words = texts.quick[n]; quicks = false; scroll = mostText(); renew(1 << TEXTS); return answers(words); }
    int hit = -1; for (int i = 0; i < 4; i++) if (far_off(x - DO_X[i], y - DO_Y[i]) < 38) hit = i;
    if (hit == 0) backText(); else if (hit == 1) { hintAt = now | 1; renew(1 << TEXTS); } else if (hit == 2) { if (!texts.quick.empty()) quicks = true, scroll = 0, renew(1 << TEXTS); } else if (hit == 3 && reaches(now)) answers(""); }
  bool wasThere = false; uint32_t hintAt = 0; // the microphone was only tapped
  template <class Draw> void within(Canvas &c, float a, float b, float most, Draw draw, float scroll, int fadeAt = 34) const { // what is moved by the finger, between two soft edges
    const int from = c.from, to = c.to; c.top = a; c.bottom = b; c.from = std::max(from, c.top); c.to = std::min(to, c.bottom); c.fadeTop = scroll > 2 ? 30 : 0; c.fadeBottom = scroll < most - 2 ? fadeAt : 0; if (c.from < c.to) draw(); c.from = from; c.to = to; c.fadeTop = c.fadeBottom = 0;
    if (most > 0) { const float at = 78 + 24 * std::clamp(scroll / most, 0.f, 1.f); c.arc(MIDDLE, MIDDLE, 221, 2, at - 5, at + 5, SOFT, .8f); } }
  void face_(Canvas &c, float x, float y, float r, const std::string &name) const { const Colour k = cloth(Texts::shade(name)); c.disc(x, y, r, mix(k, 0, .62f)); const std::string is = Texts::letter(name); if (r > 40) c.centred(BIG, y + 15, is, k, 1, x); else c.centred(SMALL, y + 8, is, k, 1, x); }
  void people(Canvas &c, uint32_t now) const {
    const float w = width_of(SMALL, "Messages") / 2; c.centred(SMALL, 72, "Messages", SOFT, 1, MIDDLE - 12); // the bell beside it: whether it tells at once
    { const float x = MIDDLE + w + 10, y = 64; const Colour k = choice.tells ? tone() : SOFT; c.arc(x, y - 1, 6, 1.3f, -90, 90, k); c.line(x - 6, y - 1, x - 6, y + 4, 1.3f, k); c.line(x + 6, y - 1, x + 6, y + 4, 1.3f, k); c.line(x - 9, y + 5, x + 9, y + 5, 1.3f, k); c.line(x - 2, y + 9, x + 2, y + 9, 1.3f, k); if (!choice.tells) c.line(x - 9, y - 9, x + 9, y + 10, 1.5f, k); }
    if (texts.people.empty()) return centredLines(c, SMALL, !linked(now) ? "Connecting" : texts.state == "link" ? "WhatsApp needs linking\nagain on your Mac" : texts.state == "away" ? "WhatsApp's bridge\ndoes not run on your Mac" : "One moment", 236, 330, 3, SOFT, 32);
    within(c, TEXT_A, 392, mostText(), [&] { for (int n = 0; n < int(texts.people.size()); n++) {
      const auto &one = texts.people[n]; const float y = TEXT_A + 7 + n * Texts::ROW + Texts::ROW / 2 - scroll; if (!c.sees(y - 34, y + 34)) continue; const bool fresh_ = one.unread > 0; const float t = width_of(SMALL, one.time.c_str());
      face_(c, 80, y, 24, one.name); c.brief(SMALL, 116, y - 5, one.name, 288 - t, INK); c.words(SMALL, 412 - t, y - 5, one.time, fresh_ ? tone() : SOFT, fresh_ ? 1 : .75f);
      c.brief(SMALL, 116, y + 20, one.last, fresh_ ? 250 : 290, fresh_ ? INK : SOFT, fresh_ ? .9f : .8f);
      if (fresh_) { const std::string much = one.unread > 99 ? "99" : std::to_string(one.unread); c.block(400, y + 13, std::max(24.f, width_of(SMALL, much.c_str()) + 12), 24, 12, tone()); c.centred(SMALL, y + 21, much, 0x131512, 1, 400); } } }, scroll); }
  void chatting(Canvas &c, uint32_t now) const {
    { const std::string name = shortened(SMALL, texts.name, 190); const float w = width_of(SMALL, name.c_str()) / 2; face_(c, MIDDLE - w - 6, 58, 17, texts.name); c.centred(SMALL, 66, name, INK, 1, MIDDLE + 18); }
    if (!texts.came && texts.said.empty()) centredLines(c, SMALL, linked(now) ? "One moment" : "Connecting", 220, 330, 1, SOFT, 32);
    else within(c, TEXT_A, TEXT_B, mostText(), [&] { const float room = std::max(0.f, TEXT_B - TEXT_A - texts.tall); for (auto &one : texts.said) { // a short chat stands at the bottom, as everywhere
      const float y = TEXT_A + room + one.y - scroll; if (!c.sees(y - 34, y + one.tall + 2)) continue; if (!one.time.empty()) c.centred(SMALL, y - 12, one.time, SOFT, .6f);
      const float x = one.mine ? 418 - one.wide / 2 : 48 + one.wide / 2; c.block(x, y + one.tall / 2, one.wide, one.tall, std::min(20.f, one.tall / 2), one.mine ? mix(tone(), 0, .66f) : 0x242322, one.waits ? .55f : 1); float base = y + Texts::PAD + 17;
      if (!one.who.empty()) { c.brief(SMALL, x - one.wide / 2 + Texts::PAD + 3, base, one.who, Texts::WIDE, cloth(Texts::shade(one.who))); base += Texts::STEP; } for (auto &line : one.lines) { c.words(SMALL, x - one.wide / 2 + Texts::PAD + 3, base, line, INK, one.waits ? .6f : 1); base += Texts::STEP; } } }, scroll);
    if (hintAt) { c.block(MIDDLE, 312, 210, 44, 22, DISC); c.centred(SMALL, 320, "Hold, and speak", tone()); }
    for (int i = 0; i < 4; i++) { const float x = DO_X[i], y = DO_Y[i]; if (!c.sees(y - 31, y + 31)) continue; c.glass(x, y, 58, 58, 29, i == 1 ? tone() : GLASS, i == 1 ? 2.4f : 1.2f);
      if (i == 0) { c.line(x + 4, y - 9, x - 5, y, 2.4f, INK); c.line(x - 5, y, x + 4, y + 9, 2.4f, INK); }
      else if (i == 1) { c.block(x, y - 5, 12, 22, 6, INK); c.arc(x, y - 4, 11, 1.5f, 95, 265, INK); c.line(x, y + 8, x, y + 13, 1.5f, INK); }
      else if (i == 2) { c.line(x + 3, y - 13, x - 7, y + 2, 2, INK); c.line(x - 7, y + 2, x + 6, y - 1, 2, INK); c.line(x + 6, y - 1, x - 3, y + 13, 2, INK); }
      else { c.block(x, y, 34, 24, 6, INK); c.block(x, y, 30, 20, 4, 0x07100C); for (int k = 0; k < 6; k++) c.disc(x - 9 + k % 3 * 9, y - 5 + k / 3 * 5, 1.6f, INK); c.line(x - 6, y + 6, x + 6, y + 6, 1.3f, INK); } } }
  void quickly(Canvas &c) const { c.centredBrief(SMALL, 72, "To " + texts.name, 260, SOFT); within(c, TEXT_A, 392, mostText(), [&] { for (int n = 0; n < int(texts.quick.size()); n++) { const float y = TEXT_A + 5 + n * QUICK + QUICK / 2 - scroll; if (!c.sees(y - 28, y + 28)) continue; c.glass(MIDDLE, y, 310, 50, 25); c.centredBrief(SMALL, y + 8, texts.quick[n], 280, INK); } }, scroll); }

  // Somebody has written. It says who, never what: others see the glass too. Over a page in use it only buzzes
  struct Mail { std::string app, id, name, words; uint32_t at = 0; } mail; bool byPhone = false; // the iPhone tells itself who writes
  void wrote(const std::string &app, const std::string &id, const std::string &who, const std::string &words, uint32_t now) {
    if (id.size() && looksAt == "open " + id) return; if (app == "whatsapp" && id.empty()) if (const auto *one = texts.find_(who); one && one->group) return;
    if (!choice.tells || slumber.sleeps || calls_in()) return; if (mail.at && mail.name == who) { if (!id.empty()) mail.id = id; if (!words.empty()) mail.words = words; return; } if (byPhone && !id.empty()) return; // the phone has told it before Cauta
    buzz(FINE); const bool uses = !asleep(now) && (page != HOME || apps); if (!quiet() || talking || typing || mousing || uses || board.code || !ask.empty() || !note.empty() || rang) return;
    if (asleep(now) && page != HOME) page = HOME, sub = 0, apps = false; mail = {app, id, who, words, now | 1}; choosing = false; wake(now); again(); }
  void reads_(uint32_t now) {
    const auto one = mail; mail = {}; if (one.app == "whatsapp" && linked(now)) { page = TEXTS; sub = 0; apps = false; quicks = false; texts.open.clear(); if (!one.id.empty()) opens(one.id, one.name, false); else { wanted = one.name; cameTo(); } return; }
    answer = one.name + "\n" + (one.words.empty() ? "Your iPhone does not show me the words" : one.words); wrapped.clear(); mood = "done"; now_ = false; reads = true; moodAt = now; hidden = false; scroll = 0; }
  void post(Canvas &c) const { face_(c, MIDDLE, 118, 46, mail.name); c.centredBrief(TEXT, 214, width_of(TEXT, mail.name.c_str()) > 4 ? mail.name : "Somebody", 340, INK); c.centred(SMALL, 250, mail.app == "whatsapp" ? "wrote to you" : "sent a text", SOFT); two(c, "Later", "Read"); }

  // The iPhone rings. Its own sound goes on there; here it can be answered or declined
  struct Call { uint32_t id = 0, at = 0, buzzAt = 0; std::string name; bool yes = false, no = false; } call; std::function<bool(uint32_t, bool)> picksUp = [](uint32_t, bool) { return false; };
  bool calls_in() const { return call.id; }
  void callComes(uint32_t id, const std::string &who, bool yes, bool no, uint32_t now) {
    if (id == call.id || (id && slumber.sleeps)) return; if (!id) { call = {}; again(); return; }
    call.id = id; call.at = now; call.name = who; call.yes = yes; call.no = no; call.buzzAt = now | 1; mail = {}; if (talking) end(now); if (!quiet()) dismiss(); wake(now); buzz(CALL); again(); }
  void answerCall(bool yes, uint32_t now) { if (!(yes ? call.yes : call.no)) return; const bool went = picksUp(call.id, yes); call = {}; buzz(FINE); tells(!went ? "That did not reach it" : yes ? "Speak on your iPhone" : "Declined", now); again(); }
  void callsOut(uint32_t now) {
    if (calls_in()) { if (ago(call.at, now) > 90000) { call = {}; again(); } else if (ago(call.buzzAt, now) > 2200 && !finger.down) { call.buzzAt = now | 1; buzz(CALL); wake(now); } }
    else if (mail.at && !finger.down) { if (faces && ago(mail.at, now) < 30000) mailSeen = now | 1; else if (ago(std::max(mail.at, mailSeen), now) > 9000) { mail = {}; again(); } } }
  uint32_t mailSeen = 0; // while it hangs its owner does not see the card: it waits a little longer
  void ringing_(Canvas &c) const { face_(c, MIDDLE, 118, 50, call.name); c.centredBrief(TEXT, 218, width_of(TEXT, call.name.c_str()) > 4 ? call.name : "Somebody", 340, INK); c.centred(SMALL, 254, "is calling", SOFT);
    auto button = [&](float x, Colour k, float turn, bool can) { const float s = sinf(turn / 57.2958f), o = cosf(turn / 57.2958f), y = 340; c.disc(x, y, 42, k, can ? 1 : .25f); auto at = [&](float a, float b) { return std::array<float, 2>{x + a * o - b * s, y + a * s + b * o}; }; // a handset, lying or lifted
      const auto m = at(0, 13); c.arc(m[0], m[1], 19, 4.2f, turn - 54, turn + 54, 0x131512); for (int i : {-1, 1}) { const auto p = at(i * 15.5f, 2), q = at(i * 14.5f, 7); c.line(p[0], p[1], q[0], q[1], 5.4f, 0x131512); } };
    button(146, RED, 0, call.no); button(320, 0x8FD6A0, 225, call.yes); }

  uint32_t callAt = 0; bool gaveUp(uint32_t now) const { return callAt && ago(callAt, now) > 20000; } // it was called, and did not come
  bool mousing = false; int pressed_ = 0; // pressed_: Pad::looks()
  void leave() { mousing = false; pressed_ = 0; }
  void backFromMouse(uint32_t now) { leave(); swipedAt = now | 1; buzz(TICK); again(); } // what is left of the swipe is not a second one
  void keysForMac() { typing = true; typed.clear(); typesTo = "mac"; layer = 0; press = -1; }
private:
  int wasMac = 0, looked = 0; bool wasLost = false;
  bool zoneIs(int one) const { return (pressed_ & 15) == one; }
  int toolIs() const { return zoneIs(5) ? pressed_ >> 4 & 15 : -1; }
  int downIs() const { return pressed_ >> 8; }
  void hold(Canvas &c) const {
    c.glass(MIDDLE, 62, 148, 46, 23, tone(), zoneIs(6) ? 2.4f : 1.4f); c.centred(SMALL, 70, talking ? "Speak" : choice.air ? "Air" : "Trackpad", tone());
    const bool rolls = zoneIs(3), grips = zoneIs(8); const float wx = choice.air ? 386 : 391, wh = choice.air ? 190 : 226; // the wheel is at the right rim, under a thumb
    c.glass(wx, 215, 54, wh, 27, rolls ? tone() : GLASS, rolls ? 2.4f : 1); for (int n = -3; n <= 3; n++) c.line(wx - 9, 215 + n * 18, wx + 9, 215 + n * 18, 1.6f, rolls ? tone() : n ? SOFT : INK, n ? .7f : 1);
    if (choice.air) {
      const bool on = downIs() == 2; c.glass(80, 215, 82, 150, 36, on ? tone() : GLASS, on ? 2.6f : 1); c.centred(SMALL, 212, "Right", on ? tone() : SOFT, 1, 80); c.centred(SMALL, 236, "click", on ? tone() : SOFT, .7f, 80);
      c.glass(MIDDLE, 215, 196, 196, 98, grips ? tone() : TEAL, grips ? 3 : 1.6f); if (grips) c.block(MIDDLE, 215, 196, 196, 98, tone(), .06f);
      c.centred(TEXT, 210, downIs() == 1 ? "Dragging" : grips ? "Moving" : "Hold", INK); c.centred(SMALL, 240, grips ? "let go to stop" : "to move", grips ? INK : SOFT, .85f); if (!grips) c.centred(SMALL, 268, "tap: click", SOFT, .7f);
    } else {
      c.glass(204, 215, 306, 226, 44, downIs() ? tone() : GLASS, downIs() ? 2.6f : 1);
      c.centred(TEXT, 200, downIs() ? "Holding" : "Slide", downIs() ? tone() : SOFT, 1, 204); c.centred(SMALL, 242, downIs() ? "move, then let go" : "tap: click  ·  two: right", SOFT, .7f, 204); if (!downIs()) c.centred(SMALL, 278, "tap, then slide: drag", SOFT, .7f, 204);
    }
    if (c.sees(340, 442)) for (int i = 0; i < 4; i++) {
      const float x = TOOL_X[i], y = TOOL_Y[i]; const bool on = toolIs() == i;
      c.glass(x, y, 58, 58, 29, on || i == 2 ? tone() : GLASS, on ? 2.6f : 1.4f);
      if (i == 1) { c.block(x, y, 34, 24, 6, INK); c.block(x, y, 30, 20, 4, 0x07100C); for (int k = 0; k < 6; k++) c.disc(x - 9 + k % 3 * 9, y - 5 + k / 3 * 5, 1.6f, INK); c.line(x - 6, y + 6, x + 6, y + 6, 1.3f, INK); }
      else if (i == 2) { c.line(x - 8, y - 8, x + 8, y + 8, 3, INK); c.line(x - 8, y + 8, x + 8, y - 8, 3, INK); }
      else { c.line(x - 9, y, x + 9, y, 2.4f, INK); if (i) c.line(x, y - 9, x, y + 9, 2.4f, INK); }
    }
  }
  void keyboard(Canvas &c) const {
    c.glass(MIDDLE, 113, 330, 50, 25, talking ? tone() : GLASS, talking ? 2 : press == FIELD ? 1.6f : 1);
    if (talking) c.centred(SMALL, 121, "Speak, I write it", tone());
    else if (typed.empty()) c.centredBrief(SMALL, 121, typesTo.rfind("text:", 0) == 0 ? "To " + texts.name : "Type, or hold to speak", 280, SOFT, .8f);
    else if (typesTo.rfind("text:", 0) == 0 && width_of(TEXT, typed.c_str()) > 286) { // a long one in two small lines, so that it can be read before it goes
      const auto all = lines_of(SMALL, typed, 292); const size_t from = all.size() > 2 ? all.size() - 2 : 0; for (size_t i = from; i < all.size(); i++) c.words(SMALL, 86, 109 + (i - from) * 23, (i == from && from ? "…" : "") + all[i], INK); }
    else { // its end is always in view
      size_t at = 0; while (at < typed.size() && width_of(TEXT, typed.c_str() + at) > 286) { at++; while (at < typed.size() && (typed[at] & 0xC0) == 0x80) at++; }
      const float end = c.words(TEXT, 88, 123, typed.substr(at), INK); const float cursor = end + (typed.back() == ' ' ? 8 : 0) + 3; c.line(cursor, 101, cursor, 125, 1.4f, tone());
    }
    keys([&](const Key &k) {
      const bool on = k.code == press; const float y = k.y;
      if (k.code == FIELD) return;
      if (k.code < FIELD) { const char out[2] = {char(k.code), 0}; if (on) c.block(k.x, y, 40, 50, 14, tone(), .3f); c.centred(TEXT, y + 10, out, INK, 1, k.x); return; }
      const bool round = k.code == DONE;
      c.glass(k.x, y, round ? 50 : k.w, round ? 50 : 46, round ? 25 : 16, k.code == GO || (k.code == SHIFT && layer & 1) ? tone() : GLASS, on ? 2.6f : k.code == GO ? 1.8f : 1);
      if (k.code == SIGNS) c.centred(SMALL, y + 8, layer & 2 ? "abc" : "123", SOFT, 1, k.x);
      else if (k.code == SPACE) c.line(k.x - 22, y + 6, k.x + 22, y + 6, 1.6f, SOFT);
      else if (k.code == GO) { c.line(k.x + 13, y - 8, k.x + 13, y + 3, 2, INK); c.line(k.x + 13, y + 3, k.x - 13, y + 3, 2, INK); c.line(k.x - 13, y + 3, k.x - 7, y - 3, 2, INK); c.line(k.x - 13, y + 3, k.x - 7, y + 9, 2, INK); }
      else if (k.code == SHIFT) { c.line(k.x, y - 9, k.x - 10, y + 1, 2, INK); c.line(k.x, y - 9, k.x + 10, y + 1, 2, INK); c.line(k.x, y - 7, k.x, y + 10, 2, INK); }
      else if (k.code == BACK) { c.line(k.x - 12, y, k.x + 12, y, 2, INK); c.line(k.x - 12, y, k.x - 4, y - 8, 2, INK); c.line(k.x - 12, y, k.x - 4, y + 8, 2, INK); }
      else if (typed.empty() || !typesTo.empty()) { c.line(k.x - 7, y - 7, k.x + 7, y + 7, 2.4f, INK); c.line(k.x - 7, y + 7, k.x + 7, y - 7, 2.4f, INK); }
      else { c.line(k.x - 9, y, k.x - 3, y + 7, 2.4f, tone()); c.line(k.x - 3, y + 7, k.x + 10, y - 7, 2.4f, tone()); }
    });
    if (press >= 0 && press < FIELD) keys([&](const Key &k) { // large, above the finger
      if (k.code != press) return;
      const char out[2] = {char(k.code), 0}; const float x = std::clamp(k.x, 72.f, SIDE - 72.f), y = k.y - 68;
      c.disc(x, y, 37, 0x0D2A1E); c.ring(x, y, 36, 1.2f, tone()); c.centred(BIG, y + 14, out, INK, 1, x);
    });
  }

  // ---- Cauta's eyes: what others see while it hangs ----
  static constexpr float LOOK_Y = 212, DEEP = 150; // DEEP: how far from the middle of the ball the eyes are
  // The face of this moment, worked out once for each picture. Only the rows where it is, or was a picture ago, go to the glass
  struct Look { struct { float x, y, w, h, lid; } eye[2]; float slant, crooked, up, down; bool grins; float waves, wave[3], beat; float bend, mx, my, smile, wide, open, deep; Colour above, below; bool shine, closed; Rows rows, words; std::string says, end; float glint; } look = {};
  // The head is a ball of glass that is always ready; only the rows with the eyes and the mouth are drawn on their way to the glass
  void head(uint32_t now, const std::string &says, bool waves = false) {
    faced = true; if (figured()) return stands(now, says, waves);
    const Rows others = dirty; // of somebody else, so perhaps wider
    const bool there = first_ == orb.points(); const Rows old = there ? look.rows : 0, spoke = there ? look.words : 0;
    lively = pose(now); shades.of_(look.above, look.below); if (orb.tint(soul().below)) dirty = ALL_ROWS;
    if (says != look.says || !there) { look.says = says; // of what was said, the end
      size_t at = 0; while (width_of(SMALL, says.c_str() + at) > 312) { const size_t gap = says.find(' ', at + 1); if (gap == std::string::npos) break; at = gap + 1; } look.end = says.substr(at); dirty |= spoke; look.words = says.empty() ? 0 : rows_between(WORD - 26, WORD + 10); dirty |= look.words; }
    look.waves += ((waves ? 1 : 0) - look.waves) * .25f; if (!waves && look.waves < .03f) look.waves = 0;
    if (look.waves > 0) { // three threads that swing with the voice
      threads(now, WAVE, 19);
      look.rows |= rows_between(WAVE - 24, WAVE + 24); lively = true; }
    first = orb.points(); live = [this](Canvas &c) { looking(c); }; liveRows = look.rows | old | look.words | spoke; dirty |= look.rows | old; own = others ? 0 : dirty; ownAcross = {60, 406};
  }
  bool pose(uint32_t now) { // true: they are just on their way somewhere, or blink
    const Soul &me = soul(); const uint32_t EACH = 2600 / me.pace;
    const float t = now / 1000.f; const uint32_t slot = now / EACH, r = (slot * 2654435761u) >> 8; // every moment it looks somewhere else
    auto soft = [](float x) { x = std::clamp(x, 0.f, 1.f); return x * x * (3 - 2 * x); };
    auto spot = [](uint32_t n) { const uint32_t h = (n * 2654435761u) >> 8; return std::array<float, 2>{h % 7 < 3 ? 0.f : (int(h >> 4 & 63) - 32) * .75f, h % 7 < 3 ? 0.f : (int(h >> 11 & 31) - 16) * .7f}; };
    const auto old = spot(slot - 1), aim = spot(slot); const float way_ = soft((now % EACH) / 190.f);
    { // its eyes hang on springs: they lag behind the hand, and swing a little when it stops
      const float dt = std::min<uint32_t>(now - swing.at, 60) / 1000.f; swing.at = now; if (lean.up != 0 && !swing.set) swing.up = lean.up, swing.set = true; swing.up += (lean.up - swing.up) * std::min(1.f, dt * 1.5f);
      const float wx = -std::clamp(lean.right, -.7f, .7f) * 52, wy = std::clamp((lean.up - swing.up) * 46, -26.f, 26.f);
      for (float left = dt; left > 0; left -= .012f) { const float d = std::min(left, .012f); swing.vx += ((wx - swing.x) * 190 - swing.vx * 9) * d; swing.vy += ((wy - swing.y) * 190 - swing.vy * 9) * d; swing.x += swing.vx * d; swing.y += swing.vy * d; } }
    float x = old[0] + (aim[0] - old[0]) * way_ + swing.x, y = old[1] + (aim[1] - old[1]) * way_ + std::sin(t * 1.3f) * 2.5f * me.sway + swing.y; // and it leans with the chain
    if (me.sway > 1) x += std::sin(t * 1.9f) * 3 * (me.sway - 1);
    const uint32_t beat = now % (3400 + r % 1700); const float shut = beat < 210 ? 1 - fabsf(beat / 105.f - 1) : 0;
    float w = me.w, h = me.h, bend = 0, more = 0; Colour above = me.above, below = me.below; // more: how much larger the eye is on the side it looks to
    float lids = 1, slant = me.slant, crooked = me.tilt; bool grins = false;
    float smile = me.smile, wide = me.wide, open = 0; // the mouth: how round, how far, and how far open
    const bool asks = !ask.empty() || !note.empty(), idle = !asks && !talking && quiet(), sleepy = idle && !faces && int32_t(now - openUntil) > 240000;
    const uint32_t dizzy = dizzyAt ? ago(dizzyAt, now) : DIZZY, lifted = liftAt ? ago(liftAt, now) : 9999; float spin = 0;
    if (dizzy < DIZZY && !talking) { spin = 1 - soft((dizzy - 900.f) / 1000); w = 58; h = 62; x = sinf(t * 17) * 9 * spin; y = 0; lids = 1 - spin; smile = 0; wide = 13; crooked = 0; }
    else if (rang) { above = 0xFFEDD2; below = AMBER; h = 84 + sinf(t * 12) * 8; y += fabsf(sinf(t * 6)) * -9; lids = 0; grins = true; smile = 32; }
    else if (lifted < 900) { h = 92; w = 60; lids = 0; smile = 0; wide = 0; open = 9; x *= .2f; y -= 6; }
    else if (asks) { above = 0xFFEDD2; below = AMBER; h = 88; x *= .3f; smile = 0; wide = 9; lids = 0; crooked = 0; }
    else if (talking || mood == "listening") { w += 5; h += 8 + loud * 16; x *= .25f; y *= .25f; lids = .5f; smile = 16; wide = 30; }
    else if (mood == "thinking") { w = 48; h = 58; x = sinf(t * 1.9f) * 30; y = -22 + cosf(t * 3.8f) * 5; lids *= .6f; smile = 0; wide = 11; }
    else if (mood == "speaking" || mood == "answering") { h -= 6 + loud * 14; bend = me.slant > 0 ? 0 : .15f; open = 5 + loud * 26; wide = 0; }
    else if (mood == "done" && !hidden) { h = 34; w = 60; bend = .8f; lids = 0; smile = 34; wide = 52; }
    else if (sleepy) { x = 0; y = sinf(t * .9f) * 4; smile = 16; wide = 24; lids = 0; crooked = 0; }
    else if (r % 5 == 1) { more = .13f; lids *= .5f; } // curious
    else if (r % 5 == 2) { if (me.grins) grins = true; else if (me.smile > 0) { h *= .74f; bend = .3f; lids *= .4f; smile *= 1.15f; wide *= 1.25f; } } // glad
    else if (me.grins && r % 5 != 3) grins = true;
    look.shine = h > 30; h = std::max(9.f, h * (1 - .92f * shut));
    for (int i = -1; i <= 1; i += 2)
    { // they lie on the ball: one that turns away gets narrow and moves less
      const float turned = x / DEEP + i * .441f, side = cosf(turned) / .904f; look.eye[i > 0] = {MIDDLE + DEEP * sinf(turned) * cosf(y / DEEP), LOOK_Y + y, w * std::max(side, .3f), h * (.94f + .06f * side) * (1 + (x * i > 0 ? more : -more * .4f) - i * me.uneven * (idle || dizzy < DIZZY ? 1 : .4f)), std::clamp((i < 0 ? me.left : me.right) * lids, 0.f, .8f)};
      if (spin > 0) { look.eye[i > 0].x += cosf(t * 19 * i) * 11 * spin; look.eye[i > 0].y += sinf(t * 19) * 12 * spin; }
    }
    look.glint = -x * .16f; // the lamp stands still, so its reflection slides over them
    look.bend = bend; look.mx = MIDDLE + x * .62f; look.my = LOOK_Y + 84 + y * .6f; look.smile = smile; look.wide = wide; look.open = open; look.deep = mood == "speaking" || mood == "answering" ? 40 - loud * 10 : open * 2;
    look.above = above; look.below = below; look.closed = sleepy;
    look.slant = slant * std::min(lids, 1.f); look.crooked = crooked; look.grins = grins && open <= 0; look.up = std::max(open, 14.f) + 4; look.down = look.grins ? smile + 5 : std::max(open, 7.f) + 4;
    const float tall = std::max(std::max(look.eye[0].h, look.eye[1].h) / 2 + 23 + bend * w * .4f + spin * 13, me.glasses ? 56.f : me.blushes ? 70.f : 0.f);
    const Rows here = rows_between(int(LOOK_Y + y - tall), int(LOOK_Y + y + tall)) | rows_between(int(look.my - look.up), int(look.my + look.down));
    look.rows = here;
    return way_ < 1 || shut > 0 || !idle || spin > 0 || lifted < 900 || me.sway > 1.2f || fabsf(swing.vx) + fabsf(swing.vy) > 12;
  }
  static uint16_t between(uint16_t a, uint16_t b, float much) { // of two points as the glass wants them
    a = __builtin_bswap16(a); b = __builtin_bswap16(b); const int k = int(much * 32); auto one = [&](int at, int bits) { const int p = a >> at & bits, q = b >> at & bits; return (p + ((q - p) * k >> 5)) << at; };
    return __builtin_bswap16(uint16_t(one(11, 31) | one(5, 63) | one(0, 31))); }
  void looking(Canvas &c) const {
    for (int y = c.from; y < c.to; y++) memcpy(c.points + y * c.wide + c.left, orb.points() + y * SIDE + c.left, (c.right - c.left) * 2);
    const Soul &me = soul(); const bool amber = look.below == AMBER;
    for (int i = 0; i < 2; i++) {
      const auto &e = look.eye[i];
      if (look.closed) { c.arc(e.x, e.y - 24, 32, 4, 145, 215, look.below, .9f); continue; }
      if (me.blushes && !amber) c.shines(e.x + (i ? 30 : -30), e.y + 46, 34, look.below, .26f);
      c.eye(e.x, e.y, e.w, e.h, look.bend, shades);
      if (look.shine && e.h > 26) { // the lamp, on each of them
        c.block(e.x - e.w * .14f + look.glint, e.y - e.h * .29f, e.w * .34f, e.h * .15f, e.h * .07f, 0xFFFFFF, .85f);
        if (look.bend < .5f) c.disc(e.x + e.w * .2f + look.glint * .6f, e.y + e.h * .25f, e.w * .06f, 0xFFFFFF, .45f);
      }
      if (e.lid > .01f) { // its lid: the head's own glass comes back over it
        const int x0 = std::max(c.left, int(e.x - e.w / 2 - 22)), x1 = std::min(c.right, int(e.x + e.w / 2 + 23)); const float top = e.y - e.h / 2; const float slope = look.slant * (i ? -1 : 1) / (e.w / 2);
        for (int y = std::max(c.from, int(top - 23)); y < c.to && y < e.y + e.h / 2; y++) { uint16_t *line = c.points + y * c.wide; const uint16_t *skin = orb.points() + y * SIDE;
          for (int x = x0; x < x1; x++) { const float over = top + e.h * e.lid + slope * (x - e.x) - y; if (over >= 1) line[x] = skin[x]; else if (over > 0) line[x] = between(line[x], skin[x], over); } }
      }
      if (me.glasses) { c.ring(e.x, e.y, 46, 2.2f, look.above, .75f); if (!i) c.line(e.x + 47, e.y - 6, look.eye[1].x - 47, look.eye[1].y - 6, 2, look.above, .75f); }
    }
    if (look.open > 0) c.block(look.mx, look.my, look.deep, look.open * 2, std::min(look.open, 20.f), look.below, .95f);
    else if (look.grins) smiles(c, look.mx, look.my - 4, look.smile, look.below);
    else if (look.smile > 0) c.arc(look.mx + look.crooked * .5f, look.my - look.smile * .8f, look.smile, 2.8f, 180 - look.wide * .9f + look.crooked, 180 + look.wide * .9f + look.crooked, look.below, .95f);
    else c.line(look.mx - look.wide, look.my, look.mx + look.wide, look.my, 2.8f, look.below, .95f);
    if (!look.end.empty() && c.sees(WORD - 26, WORD + 10))
      c.centredBrief(SMALL, WORD, look.end, 318, mix(look.above, look.below, .35f));
    if (look.waves > 0 && c.sees(WAVE - 24, WAVE + 24)) waves(c);
  }
  static constexpr float WORD = 356, WAVE = 386, SPAN = 96;
  struct { float x = 0, y = 0, vx = 0, vy = 0, up = 0; bool set = false; uint32_t at = 0; } swing;
  static constexpr int THREAD = int(SPAN) * 2 + 1; float thread[3][THREAD] = {}; // where each runs in this picture
  static constexpr float MANY[3] = {7.5f, 10.5f, 5.2f}, TALL[3] = {1, .7f, .5f}, CLEAR[3] = {1, .6f, .4f};
  void threads(uint32_t now, float at, float high) { // three threads that swing with the voice, for this picture
    const float t = now / 1000.f; look.beat = look.waves * (3 + loud * high); look.wave[0] = t * 7.1f; look.wave[1] = -t * 5.3f + 1; look.wave[2] = t * 3.7f + 2;
    for (int n = 0; n < 3; n++) { // a sine that goes on from point to point: no sine is worked out for each
      const float by = MANY[n] / SPAN, sb = sinf(by), cb = cosf(by), from = fmodf(look.wave[n], 2 * float(M_PI)) - MANY[n]; float s_ = sinf(from), c_ = cosf(from); const float high_ = look.beat * TALL[n];
      for (int i = 0; i < THREAD; i++) { const float u = (i - SPAN) / SPAN, k = 1 - u * u; thread[n][i] = at + high_ * k * k * s_; const float next = s_ * cb + c_ * sb; c_ = c_ * cb - s_ * sb; s_ = next; } } }
  void waves(Canvas &c) const { waves(c, mix(look.below, 0xFFFFFF, .35f), soul().second, look.below); }
  void waves(Canvas &c, Colour one, Colour two, Colour three) const { // what it hears, or says, as three threads of light
    const Colour colours_[3] = {one, two, three};
    for (int n = 2; n >= 0; n--) { const Ink ink(colours_[n]); float was = thread[n][0];
      for (int i = 0; i < THREAD; i++) {
        const int x = int(MIDDLE - SPAN) + i; const float y = thread[n][i], a = std::min(was, y) - 1.3f, b = std::max(was, y) + 1.3f; was = y;
        if (x < c.left || x >= c.right || b < c.from || a >= c.to) continue;
        const float much = 256 * CLEAR[n] * look.waves * std::min(1.f, std::min(i, THREAD - 1 - i) * 5 / SPAN);
        for (int row = std::max(c.from, int(a)); row < c.to && row <= int(b); row++) ink.on(c.points[row * c.wide + x], uint32_t(much * std::clamp(std::min(row + 1 - a, b - row), 0.f, 1.f)));
      } }
  }

  void show(Canvas &c, int which, uint32_t now) {
    switch (which) {
      case HOME: break; // its face, see head()
      case CLAUDE: { // Claude Code on the Mac: its chats, or one of them
        auto dot = [&](float x, float y, const std::string &is) { c.disc(x, y, 5, is == "asks" ? AMBER : is == "working" ? MINT : SOFT, is == "done" ? .5f : 1); };
        if (!chat.empty()) {
          const std::string title = shortened(SMALL, part(chat, 1), 230), words = part(chat, 3); const float wide = width_of(SMALL, title.c_str());
          dot(MIDDLE - wide / 2 - 14, 74, part(chat, 2)); c.centred(SMALL, 82, title, SOFT);
          if (words.empty()) centredLines(c, TEXT, "One moment", 220, 330, 1, SOFT, 34); else centredLines(c, SMALL, words, 216, 362, 7, INK, 30);
          for (int i = -1; i <= 1; i += 2) c.glass(MIDDLE + i * 44, 366, 62, 62, 31, i > 0 ? tone() : GLASS, 1.6f);
          c.line(MIDDLE - 52, 358, MIDDLE - 36, 374, 3, INK); c.line(MIDDLE - 52, 374, MIDDLE - 36, 358, 3, INK);
          c.block(MIDDLE + 44, 366, 34, 24, 6, INK); c.block(MIDDLE + 44, 366, 30, 20, 4, 0x07100C); for (int k = 0; k < 6; k++) c.disc(MIDDLE + 35 + k % 3 * 9, 361 + k / 3 * 5, 1.6f, INK); c.line(MIDDLE + 38, 372, MIDDLE + 50, 372, 1.3f, INK);
          break;
        }
        c.centred(SMALL, 92, "Claude", SOFT);
        int row = 0;
        for (; row < 4; row++) {
          const std::string one = part(chats, row, '\n');
          if (one.empty()) break;
          const float y = ROWS + row * ROW, wide = row == 3 ? 270 : 350, x = MIDDLE - wide / 2;
          c.glass(MIDDLE, y, wide, 56, 28, part(one, 2) == "asks" ? AMBER : GLASS);
          dot(x + 22, y, part(one, 2));
          c.brief(SMALL, x + 38, y - 3, part(one, 0), wide - 62, INK);
          c.brief(SMALL, x + 38, y + 20, part(one, 1), wide - 62, SOFT, .8f);
        }
        if (!row) centredLines(c, SMALL, linked(now) ? "No chats of Claude Code\non your Mac" : "Connecting", 236, 330, 3, SOFT, 32);
        break;
      }
      case TEXTS: if (texts.open.empty()) people(c, now); else quicks ? quickly(c) : chatting(c, now); break;
      case MACMOUSE: {
        c.centred(SMALL, 78, "Mouse", SOFT);
        c.block(MIDDLE, 146, 58, 86, 29, INK); c.block(MIDDLE, 146, 52, 80, 26, 0x07100C); c.line(MIDDLE, 122, MIDDLE, 136, 2.4f, tone());
        const bool lost_ = gaveUp(now); const char *does[] = {"Connect my Mac", "Looking", lost_ ? "Pair again" : callAt ? "Calling it" : "Call my Mac", "Start"};
        if (mac == 1) centredLines(c, SMALL, "Mac: Settings, Bluetooth.\nIs Cauta Pendant there?\nClick its i, then Forget.\nThen click Connect.", 258, 340, 4, INK, 32);
        else { c.glass(MIDDLE, 253, 290, 66, 33, tone(), mac == 3 ? 2 : 1.4f); c.centred(TEXT, 263, does[mac & 3], INK); }
        if (mac == 2) c.centred(SMALL, 312, lost_ ? "It does not answer" : "Your Mac is not here", SOFT);
        else if (mac == 3) c.centred(SMALL, 312, "Your Mac is here", SOFT);
        if (mac > 1) for (int side : {-1, 1}) { c.glass(MIDDLE + side * 76, 352, 142, 50, 25); c.centred(SMALL, 360, side < 0 ? (choice.air ? "Air" : "Trackpad") : choice.pace == 0 ? "Slow" : choice.pace == 2 ? "Fast" : "Medium", INK, 1, MIDDLE + side * 76); }
        break;
      }
      case TODAY: {
        c.centred(TEXT, 104, "Today", SOFT);
        if (!weather.empty()) c.centred(BIG, 160, part(weather, 0) + "°  " + part(weather, 1), INK);
        int row = 0;
        for (; row < 3; row++) {
          const std::string one = part(today, row, '\n');
          if (one.empty()) break;
          const float y = 212 + row * 58;
          c.glass(MIDDLE, y, 340, 48, 24);
          const float x = c.words(SMALL, 82, y + 8, part(one, 0), tone());
          c.brief(SMALL, x + 14, y + 8, part(one, 1), 384 - x - 14, INK);
        }
        if (!row) centredLines(c, SMALL, "Nothing planned.\nHold and say: remind me at six", 246, 330, 3, SOFT, 32);
        if (const std::string one = idea(now); !one.empty()) c.glass(MIDDLE, ideaY(), 340, 48, 24, wool(), .9f), c.centred(SMALL, ideaY() + 8, one, wool());
        break;
      }
      case LIGHT: {
        if (lamps.empty()) {
          dial.draw(c, -135);
          centredLines(c, TEXT, "I can't reach\nyour lamps", MIDDLE, 260, 3, SOFT, 38); break; }
        const Lamp &one = lamps[who]; const float end = -135 + 270 * one.much / 100.f; const bool many = lamps.size() > 2;
        dial.draw(c, one.on ? end : -135);
        if (one.on) { const float a = end * float(M_PI) / 180; c.disc(MIDDLE + ARC * sinf(a), MIDDLE - ARC * cosf(a), 16, 0xFFFFFF); }
        c.centredBrief(SMALL, 174, one.name, 210, SOFT);
        c.centred(BIG, 236, one.on ? std::to_string(one.much) + "%" : "Off", one.on ? INK : SOFT);
        c.centred(SMALL, 278, one.on ? "Tap: off" : "Tap: on", SOFT, .7f);
        if (c.sees(334, 400)) {
          if (many) { const float x = MIDDLE - 44, y = 366; c.glass(x, y, 64, 64, 32, GLASS, 1.6f); // which lamp
            c.line(x - 5, y - 15, x + 5, y - 15, 1.8f, INK); c.line(x - 5, y - 15, x - 11, y - 1, 1.8f, INK); c.line(x + 5, y - 15, x + 11, y - 1, 1.8f, INK); c.line(x - 11, y - 1, x + 11, y - 1, 1.8f, INK); c.line(x, y, x, y + 14, 1.8f, INK); c.line(x - 8, y + 15, x + 8, y + 15, 1.8f, INK); }
          const float x = MIDDLE + (many ? 44 : 0), y = 366; c.glass(x, y, 64, 64, 32, one.look, 1.6f); c.disc(x, y, 7.5f, one.look); // its colour
          for (int k = 0; k < 6; k++) { const float a = k * float(M_PI) / 3; c.disc(x + 17 * sinf(a), y - 17 * cosf(a), 4, shade(k * 2 + 1).look); }
        }
        break;
      }
      case MUSIC: {
        const std::string &is = song(); const bool plays = number(is, 0), turns = phoneHere && phoneLoud >= 0 && loudAt && ago(loudAt, now) < 1600;
        const std::string below = turns ? "Volume " + std::to_string(phoneLoud) + "%" : !part(is, 2).empty() ? part(is, 2) : phoneHere ? "iPhone" : "";
        centredLines(c, TEXT, part(is, 1).empty() ? "Nothing plays" : part(is, 1), below.empty() ? 160 : 134, 310, 2, INK, 36);
        if (!below.empty()) c.centredBrief(SMALL, 196, below, 300, SOFT);
        c.glass(MIDDLE, 272, 92, 92, 46, tone(), 1.5f); c.glass(118, 272, 72, 72, 36); c.glass(348, 272, 72, 72, 36);
        if (plays) { c.line(222, 256, 222, 288, 4.5f, INK); c.line(244, 256, 244, 288, 4.5f, INK); } else play(c, 236, 272, 17, 1);
        play(c, 343, 272, 11, 1); c.line(360, 262, 360, 282, 2.5f, INK); play(c, 123, 272, 11, -1); c.line(106, 262, 106, 282, 2.5f, INK);
        c.glass(188, 358, 74, 48, 24); c.glass(278, 358, 74, 48, 24);
        c.line(178, 358, 198, 358, 2.2f, INK); c.line(268, 358, 288, 358, 2.2f, INK); c.line(278, 348, 278, 368, 2.2f, INK);
        break;
      }
      case TIMER: clockwork(c, now); break;
      case MAPS: findings(c, now); if (laidOut) strips(c); break;
      case MOODS: moods(c); break;
      case RECORD: {
        char out[40];
        if (board.unsent) snprintf(out, sizeof out, "My day, %d to send", board.unsent); else snprintf(out, sizeof out, "My day");
        c.centred(SMALL, 104, out, SOFT);
        if (board.card < 0) { centredLines(c, TEXT, "Put in a memory card\n(FAT32)", 236, 330, 4, INK, 40); break; }
        c.ring(MIDDLE, RED_Y, 50, 3, INK, .8f);
        if (recording) c.block(MIDDLE, RED_Y, 36, 36, 8, RED); else c.disc(MIDDLE, RED_Y, 39, RED);
        const int s = (now - momentFrom) / 1000;
        c.centred(TEXT, 290, recording ? lasts((now - recordedFrom) / 60000) : "Record all day", INK);
        if (moment) snprintf(out, sizeof out, "End  %d:%02d", s / 60, s % 60); else snprintf(out, sizeof out, "Save a moment");
        c.glass(MIDDLE, MOMENT_Y, 216, 54, 27, moment ? AMBER : tone(), moment ? 2.2f : 1.5f);
        c.centred(SMALL, MOMENT_Y + 8, out, moment ? AMBER : INK);
        break;
      }
      case SETTINGS: { // two bars to pull, three buttons, and what the battery does
        c.centred(SMALL, 74, "Settings", SOFT);
        bar(c, LOUD_Y, choice.loud, "Volume"); bar(c, SHINE_Y, shine(), "Brightness");
        const float a = LOUD_Y, x = MIDDLE - 132; // a loudspeaker and a sun
        c.block(x - 5, a, 7, 10, 2, INK); c.line(x - 3, a, x + 3, a - 7, 1.6f, INK); c.line(x - 3, a, x + 3, a + 7, 1.6f, INK); c.line(x + 3, a - 7, x + 3, a + 7, 1.6f, INK); if (choice.loud) c.arc(x + 3, a, 9, 1.4f, 50, 130, INK); else c.line(x + 8, a - 4, x + 15, a + 4, 1.4f, INK);
        { const Colour k = INK;
        c.disc(x, SHINE_Y, 5, k); for (int i = 0; i < 8; i++) c.line(x + 9 * cosf(i * .7854f), SHINE_Y + 9 * sinf(i * .7854f), x + 12 * cosf(i * .7854f), SHINE_Y + 12 * sinf(i * .7854f), 1.2f, k); }
        auto pill = [&](int side, float y, const std::string &words, bool on) { c.glass(MIDDLE + side * 84, y, 158, 52, 26, on ? tone() : GLASS, on ? 1.6f : 1); c.centred(SMALL, y + 8, words, on ? tone() : INK, 1, MIDDLE + side * 84); };
        pill(-1, 252, choice.buzz ? "Buzz on" : "Buzz off", choice.buzz); pill(1, 252, choice.sun ? "Vivid on" : "Vivid off", choice.sun);
        pill(0, 312, choice.stay < 60 ? "Dark " + std::to_string(choice.stay) + " s" : "Dark " + std::to_string(choice.stay / 60) + " min", false);
        const int left = untilFull(board.battery); char out[48];
        if (board.battery < 0) snprintf(out, sizeof out, board.weak ? "No battery: check its plug" : "No battery");
        else if (board.weak) snprintf(out, sizeof out, "%d%%, but check its plug", board.battery); // it broke off a while ago, and has not carried it for a minute since
        else if (!board.charging) snprintf(out, sizeof out, board.power && board.battery > 95 ? "Battery full" : "Battery %d%%", board.battery);
        else if (left < 60) snprintf(out, sizeof out, "%d%%, full in %d min", board.battery, left); else snprintf(out, sizeof out, "%d%%, full in %d h %02d", board.battery, left / 60, left % 60);
        const float by = board.battery < 0 ? 0 : 22; c.centred(SMALL, 376, out, SOFT, 1, MIDDLE + by); if (by) battery(c, MIDDLE + by - width_of(SMALL, out) / 2 - 26, 368, board.battery, board.charging);
        break;
      }
    }
  }
  static void play(Canvas &c, float x, float y, float s, float way) { // a triangle with round corners
    c.shape(x - s * 1.2f, y - s * 1.2f, x + s * 1.2f, y + s * 1.2f, INK, 1, [=](float a, float b) { const float u = (a - x) * way, v = fabsf(b - y); return std::max(-u - s * .62f, u * .53f + v * .85f - s * .47f) - 2; });
  }
  void code(Canvas &c) {
    char out[12]; snprintf(out, sizeof out, "%03u %03u", unsigned(board.code / 1000), unsigned(board.code % 1000));
    c.centred(TEXT, 170, mac == 1 ? "Type on your Mac" : "Type on your iPhone", SOFT); c.centred(BIG, 248, out, INK);
  }
  bool ofClaude() const { return ask.rfind("claude:", 0) == 0; }
  bool whole() const { return !ofClaude() || lines_of(SMALL, part(ask, 2), 366).size() <= 6; } // nobody allows what they cannot read
  void question(Canvas &c) {
    if (ofClaude()) {
      c.centredBrief(SMALL, 92, part(ask, 1), 290, AMBER);
      centredLines(c, SMALL, part(ask, 2), 198, 366, 6, INK, 29);
      c.glass(150, 340, 140, 64, 32); c.centred(TEXT, 350, "Deny", INK, askSent ? .4f : 1, 150);
      if (whole()) { c.glass(316, 340, 140, 64, 32, AMBER, askSent ? .5f : 2.2f); c.centred(TEXT, 350, "Allow", AMBER, askSent ? .4f : 1, 316); }
      else c.centred(SMALL, 348, "On your Mac", SOFT, 1, 310);
      return;
    }
    centredLines(c, TEXT, part(ask, 1), part(ask, 2).empty() ? 196 : 164, 330, 4, INK, 37);
    if (!part(ask, 2).empty()) centredLines(c, SMALL, part(ask, 2), 258, 340, 2, SOFT, 28);
    c.glass(150, 340, 140, 64, 32); c.glass(316, 340, 140, 64, 32, AMBER, askSent ? .5f : 2.2f);
    c.centred(TEXT, 350, "No", INK, askSent ? .4f : 1, 150); c.centred(TEXT, 350, "Yes", AMBER, askSent ? .4f : 1, 316);
  }
  void listening(Canvas &c, uint32_t now) {
    c.centred(SMALL, 104, "Listening", tone());
    if (heard.empty()) return centredLines(c, BIG, memo ? "I keep it\nfor later" : "Go ahead", MIDDLE, 330, 2, memo ? AMBER : INK, 50);
    std::vector<std::string> all = lines_of(TEXT, heard, 340);
    const int from = std::max(0, int(all.size()) - 6);
    float y = MIDDLE + 10 - (all.size() - from - 1) * 19;
    for (size_t i = from; i < all.size(); i++, y += 38) c.centred(TEXT, y, all[i], INK);
  }
  void thinking(Canvas &c, uint32_t) {
    if (!heard.empty()) centredLines(c, SMALL, heard, 140, 310, 2, SOFT, 30);
    centredLines(c, doing.empty() ? BIG : TEXT, doing.empty() ? "One moment" : doing, 246, 330, 3, INK, 40);
  }
  static constexpr float ROOM = 268;
  void settle() { // how an answer is broken into lines, and how far it is scrolled
    if (wrapped.empty()) wrapped = lines_of(TEXT, answer, 344);
    const float most = std::max(0.f, wrapped.size() * 38.f - ROOM);
    if (finger.down) return;
    if (scroll < 0) { scroll = scroll < -.5f ? scroll * .7f : 0; speed = 0; scrolled(); } else if (scroll > most) { scroll = scroll > most + .5f ? most + (scroll - most) * .7f : most; speed = 0; scrolled(); }
  }
  void reply(Canvas &c, uint32_t) const {
    const float tall = wrapped.size() * 38.f, most = std::max(0.f, tall - ROOM);
    const int from = c.from, to = c.to;
    c.top = 84; c.bottom = 382; c.from = std::max(from, c.top); c.to = std::min(to, c.bottom); c.fadeTop = scroll > 2 ? 40 : 0; c.fadeBottom = scroll < most - 2 ? 46 : 0;
    float y = (tall < ROOM ? MIDDLE - tall / 2 : 98) + 28 - scroll;
    if (c.from < c.to) for (auto &line : wrapped) {
      if (y > 60 && y < 420) { if (tall < ROOM) c.centred(TEXT, y, line, INK); else c.words(TEXT, 62, y, line, INK); }
      y += 38;
    }
    c.from = from; c.to = to; c.fadeTop = c.fadeBottom = 0;
    if (most > 0) c.arc(MIDDLE, MIDDLE, 196, 2, 90 - 12 + 24 * std::clamp(scroll / most, 0.f, 1.f) - 6, 90 - 12 + 24 * std::clamp(scroll / most, 0.f, 1.f) + 6, SOFT, .8f);
  }
  void notice(Canvas &c) {
    if (bell()) { if (eclipsed()) Eclipse::paint(c, STILL, MIDDLE, 78, 40); else if (plush()) album.head(c, choice.soul, MIDDLE, 78, .9f, 60); c.centred(SMALL, 144, belledAt, AMBER); centredLines(c, TEXT, note, 214, 340, 3, INK, 37); two(c, "In 10 min", "Done"); return; }
    c.centred(SMALL, 112, "Cauta", tone()); centredLines(c, TEXT, note, MIDDLE, 330, 6, INK, 39); c.centred(SMALL, 372, "Tap: okay", SOFT, .8f); }
};
