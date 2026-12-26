// What the pendant shows and what a finger on it does. It knows nothing about the board: lines of text come in from Cauta,
// touches come in from the glass, a picture and short orders go out. So test/ runs exactly this on the Mac.
//
// From Cauta, one fact a line:   name, a space, the words (\n for a new line, a tab between parts)
// To Cauta:                      talk 1, talk 0, yes 12, no 12, stop, light on|off|60, music toggle|next|previous|louder|quieter,
//                                say words (a suggestion was tapped), eyes 0|1|2 (its computer is in view, or near), start, pause, click 720 450, scroll up|down,
//                                type words, enter words (and Return), key BackSpace, talk type (what is said comes back as: typed words)
#pragma once
#include <array>
#include <atomic>
#include <cstring>
#include <functional>
#include "paint.h"

class Face {
public:
  // What the board itself knows. battery -1: none. card: free megabytes, -1: no card
  struct { int battery = -1; bool charging = false, power = true; int card = -1, unsent = 0; bool cable = false, air = false, busy = false; float loud = 0; uint32_t code = 0; int echo = 0; } board; // echo: 1 it listens for "Hear me", 2 it plays that
  struct { bool voice = true; int light = 200, loud = 70, stay = 60; bool air = true; int pace = 1; bool buzz = true; } choice; // air: the hand moves the pointer, not the finger; pace: 0 slow, 2 fast
  // The computer whose mouse this is. mac: 0 none yet, 1 one is being looked for, 2 it is known but not here, 3 it is here
  int mac = 0;
  std::function<void(const std::string &)> types = [](const std::string &) {};
  std::function<void()> findMac = [] {}; // kept by the board. loud: 0 to 100; stay: seconds until the glass sleeps on the battery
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
  bool talking = false; // a finger is on it, or the key is down: the microphones are open
  uint32_t heardFrom = 0; // when Cauta last sent something

  // ---- From Cauta ----
  void take(const std::string &line, uint32_t now) {
    const size_t gap = line.find(' ');
    const std::string name = line.substr(0, gap);
    std::string words = gap == std::string::npos ? "" : line.substr(gap + 1);
    for (size_t at = 0; (at = words.find('\\', at)) != std::string::npos && at + 1 < words.size(); at++) words.replace(at, 2, words[at + 1] == 'n' ? "\n" : std::string(1, words[at + 1]));
    const bool first = !heardFrom;
    heardFrom = now | 1;
    if (name == "clock") { const int was = offset; const bool had = epoch; epoch = strtoll(words.c_str(), nullptr, 10); const size_t t = words.find('\t'); offset = t == std::string::npos ? 0 : atoi(words.c_str() + t + 1); clockAt = now; if (!had || was != offset) renew(1 << HOME); return; } // a new minute draws the first page again, see compose()
    if (name == "mood") {
      if (words == mood) return;
      if (words == "listening" || words == "thinking" || words == "answering" || words == "speaking") { if (hidden) scroll = 0; hidden = false; note.clear(); wake(now); }
      if (words == "thinking") { scroll = 0; answer.clear(); }
      if (first && words == "done") hidden = true; // an old answer
      mood = words; moodAt = now;
    }
    else if (name == "typed") { if (mousing) { if (!typing && obeys(words)) { buzz(FINE); return; } types(words + " "); lately(words + " "); } else if (typing) { if (!typed.empty() && typed.back() != ' ') typed += ' '; typed = (typed + words).substr(0, MOST_TYPED); mark(sheets[3], ALL_ROWS); } return; }
    else if (name == "heard") heard = words;
    else if (name == "doing") doing = words;
    else if (name == "answer") {
      answer = words; wrapped.clear();
      for (size_t at = 0; at < answer.size(); at = std::min(answer.find('\n', at), answer.size() - 1) + 1) if (answer.compare(at, 2, "- ") == 0) answer.replace(at, 1, "•");
    }
    else if (name == "note") { note = words; noteAt = now; if (!words.empty()) { wake(now); buzz(CALL); } }
    else if (name == "ask") { ask = words; askSent = false; if (!words.empty()) { wake(now); buzz(CALL); } }
    else if (name == "weather") { if (words != weather) { weather = words; renew(1 << HOME | 1 << TODAY); } return; }
    else if (name == "today") { if (words != today) { today = words; renew(1 << HOME | 1 << TODAY); } return; }
    else if (name == "light" || name == "lamps") { (name == "light" ? lightNews : lampsNews) = words; lightCame = true; return; } // see compose(): not under the finger
    else if (name == "music") { if (words != music) { music = words; renew(1 << MUSIC); } return; }
    else if (name == "job") { if (words != job) { job = words; renew(1 << HOME | 1 << DESKTOP); } return; }
    else if (name == "ideas") { if (words != ideas) { ideas = words; renew(1 << HOME); } return; }
    else if (name == "chats") { if (words != chats) { chats = words; renew(1 << CLAUDE); } return; }
    else if (name == "chat") { if (words != chat) { chat = words; renew(1 << CLAUDE); } return; } // the one that is open: id, title, state, its last words
    else if (name == "screen") { if (words != screen) { screen = words; renew(1 << DESKTOP); if (part(screen, 0) != "on") { if (part(screen, 0) != "paused" && part(screen, 0) != "starting") view = {}; if (zoomed) unzoom(); } } return; }
    else return; // a fact this version does not show
    again(); // the pages stay as they are, ready for later
  }

  // Cauta's computer, as it looks now: the picture, and the same a third as wide. The caller keeps both until the next one. No big one: it is not here yet
  void see(const uint16_t *big, const uint16_t *small, int wide, int high) {
    view = {big, small, wide, high};
    if (zoomed) { if (plain(0)) mark(sheets[3], ALL_ROWS); }
    else if (sheets[DESKTOP % 3].key == DESKTOP && part(screen, 0) == "on") { sheets[DESKTOP % 3].stale |= rows_between(VIEW_Y, VIEW_Y + VIEW_H - 1); if (page == DESKTOP) dirty |= rows_between(VIEW_Y, VIEW_Y + VIEW_H - 1); }
    else renew(1 << DESKTOP);
  }

  // ---- The finger, and the key ----
  void key(bool down, uint32_t now) {
    // held: talk. Pressed twice: a moment begins or ends, without looking
    if (down) { wake(now); keyAt = now | 1; return; }
    if (talking && keyAt) end(now);
    else if (keyAt) { if (pressedOnce && now - pressedOnce < 500) { pressedOnce = 0; momentNow(now); } else pressedOnce = now | 1; }
    keyAt = 0;
  }
  void momentNow(uint32_t now) {
    const bool runs = keep(!moment);
    if (runs == moment) { if (!moment) { note = board.card < 0 ? "A moment needs a memory card" : "Connect me once, I need the time"; noteAt = now; fresh = true; } return; }
    buzz(FINE); moment = runs; momentFrom = now; page = RECORD; sub = 0; zoomed = apps = false; leave(); hidden = true; fresh = true;
  }
  void buzz(int how) { if (choice.buzz) shake(how); }
  // Where it is. 0 in the hand, 1 on its chain, 2 on its dock. Taken off the chain it is a mouse at once, if its computer is here
  void placed(int where, uint32_t now) {
    if (where == place) return;
    const int was = place; place = where; wake(now); buzz(FINE); openUntil = now + OPEN; faces = company = apps = false; if (was == 2) lean.off = now | 1;
    if (where) { typing = false; typesTo.clear(); leave(); page = HOME; sub = 0; apps = true; openUntil = now + (where == 2 ? 1500 : OPEN); again(); }
    else if (was == 1 && mac == 3 && plain(now)) { faces = false; zoomed = false; page = MACMOUSE; mousing = true; pressed_ = looked = 0; again(); }
  }
  int place = 0;
  void sleepNow(uint32_t now) { if (asleep(now)) wake(now); else awakeUntil = dimUntil = now; fresh = true; }
  void pinch(float x, float y, float x2, float y2, uint32_t now) { // two fingers: Cauta's computer nearer or further away
    if (!finger.down) touch(x, y, true, now);
    wake(now); finger.at = now;
    if (mousing) return;
    finger.moved = finger.strayed = true; slidAt = now | 1;
    if (talking || finger.woke || finger.blind || typing || apps || page != DESKTOP || !plain(now) || part(screen, 0) != "on" || !view.small) return;
    const float mx = (x + x2) / 2, my = (y + y2) / 2, apart = std::max(far_off(x - x2, y - y2), 30.f);
    if (!two.on) {
      if (!zoomed) { zoomed = true; eyesAt = 0; size = 1 / 3.f; panX = -VIEW_X; panY = -VIEW_Y; }
      speed = flick = 0;
      two = {true, apart, size, (panX + mx) / size, (panY + my) / size};
    }
    size = std::clamp(two.size * apart / two.apart, LEAST, MOST);
    panX = two.x * size - mx; panY = two.y * size - my; move(0, 0);
  }
  // How it is held. 1: the top of the glass, its right side, or the glass itself points to the sky
  void tilt(float up, float right, float front, uint32_t now) {
    const float k = lean.at ? .3f : 1; lean.up += (up - lean.up) * k; lean.right += (right - lean.right) * k; lean.front += (front - lean.front) * k; lean.at = now | 1;
    if (mousing) { lean.hangs = faces = false; lean.since = now; return; } // in the hand, not on the chain
    const bool hung = lean.hangs ? lean.up > .62f && lean.front < .62f : lean.up > .8f && lean.front < .45f; // as on a chain: the glass looks away from its owner
    if (hung != lean.hangs) { lean.hangs = hung; if (hung) openUntil = now + 2500; else { lean.left = now | 1; } }
    if (hung && (faces || !board.power)) lean.hung = now | 1; // on the cable only once it showed its eyes: a hand that moves it about on the desk is no chain
    const bool worn = lean.hung && now - lean.hung < 5000; // it was hanging a moment ago: lifted and flat already means "to its owner"
    const bool lifted = lean.off && now - lean.off < 15000; // from its dock, where it stands on its head: in the hand it soon turns back
    const bool want = over ? !(lean.up > (worn ? .5f : lifted ? -.3f : .3f)) : lean.up < -.5f || (worn && lean.front > .7f && lean.up < .4f);
    if (want == over || finger.down || talking) lean.since = now; // for a moment, so that a shake does not turn it
    else if (now - lean.since > 180) { over = want; lean.since = now; again(); if (over) { if (place != 2) openUntil = now + 20000; wake(now); } }
    if (!hung && lean.left && (over || lean.front > .5f)) { lean.left = 0; wake(now); }
    const bool was = faces; faces = lean.hangs && int32_t(now - openUntil) >= 0;
    if (was != faces) again();
  }
  std::string over_() const { return (board.code ? "code " : "") + std::string(ask.empty() ? "" : "question ") + (note.empty() ? "" : "note ") + (talking ? "talks " : "") + (hidden ? "hidden " : "") + (apps ? "icons " : "") + mood + " page " + std::to_string(page) + " " + held(); } // for !glass: what lies on the glass, without its words
  std::string held() const { return std::string(over ? "over " : "") + (lean.hangs ? "hangs " : "") + (faces ? "faces " : "") + (company ? "company " : "") + (zoomed ? "near " : "") + (mousing ? "mouse " : "") + (typing ? "typing" : ""); }
  bool covered() const { return faces || company; } // the face is on the glass: a touch is for the face, never for the mouse
  bool over = false; // the picture stands on its head, because its owner looks down on it

  void touch(float x, float y, bool down, uint32_t now) {
    if (down && !finger.down) {
      finger = {true, asleep(now), false, false, x, y, x, y, now}; finger.blind = faces || company;
      if (!faces) openUntil = std::max(openUntil, now + OPEN);
      finger.at = now; speed = 0;
      wake(now);
      if (!finger.woke && !finger.blind && !typing && !mousing && !zoomed) { if (spark.much > 0) dirty |= rows_between(spark.y - SPARK, spark.y + SPARK); spark = {x, y, onArc(x, y) ? 0.f : 1.f, 0}; } // on the circle its own point is the light
      if (typing && !finger.woke && !finger.blind && plain(now)) { finger.keys = true; pressAt(x, y, now); return; }
      if ((apps || colours()) && !finger.woke && !finger.blind && plain(now)) { finger.picks = true; pick(x, y); return; }
      if (!finger.woke && !finger.blind) finger.onArc = onArc(x, y) && plain(now);
      finger.bar = finger.woke || finger.blind || page != SETTINGS || !plain(now) || fabsf(x - MIDDLE) > 165 ? 0 : fabsf(y - LOUD_Y) < 28 ? 1 : fabsf(y - SHINE_Y) < 28 ? 2 : 0;
      return;
    }
    if (down) {
      wake(now);
      const float dx = x - finger.x, dy = y - finger.y, passed = std::max<uint32_t>(now - finger.at, 4);
      finger.at = now;
      if (!faces) openUntil = std::max(openUntil, now + OPEN);
      if (finger.woke) return;
      if (finger.keys) { if (!talking) pressAt(x, y, now); finger.x = x; finger.y = y; return; }
      if (finger.picks) { if (!talking) pick(x, y); finger.x = x; finger.y = y; return; }
      if (two.on) { two.on = false; finger.x = x; finger.y = y; speed = flick = 0; return; } // one of two fingers was lifted: go on from here
      if (finger.blind) { if (far_off(x - finger.x0, y - finger.y0) > 16) finger.strayed = finger.moved = true; return; }
      if (finger.onArc) { turnLight(x, y, now); finger.x = x; finger.y = y; return; }
      if (finger.bar) { pull(x, y); finger.x = x; finger.y = y; return; }
      if (far_off(x - finger.x0, y - finger.y0) > 9) finger.strayed = true; // the beginning of a swipe: neither talking nor a tap
      if (!finger.moved && far_off(x - finger.x0, y - finger.y0) > 16) {
        finger.moved = true;
        finger.sideways = fabsf(x - finger.x0) > fabsf(y - finger.y0);
      }
      if (finger.moved && !talking) {
        slidAt = now | 1;
        if (zoomed && plain(now)) { move(-dx, -dy); flick += (-dx / passed - flick) * .5f; speed += (-dy / passed - speed) * .5f; } else
        if (!finger.sideways && reading(now)) { scroll -= dy; speed += (-dy / passed - speed) * .5f; scrolled(); }
      }
      finger.x = x; finger.y = y;
      return;
    }
    if (!finger.down) return;
    finger.down = false;
    if (now - finger.at > 80) speed = flick = 0; // it had stopped before it was lifted
    if (finger.keys) { finger.keys = false; if (talking) end(now); else release(now); return; }
    if (talking) return end(now);
    if (finger.picks) {
      const int one = picked; mark(sheets[apps ? 4 : 0], pickRows(one) | pickRows(0)); picked = -1;
      if (one >= 0) { buzz(TICK); if (!apps) one ? colour(one - 1, now) : stepBack(); else page = one, sub = 0, apps = false; }
      speed = 0; again(); return;
    }
    if (finger.woke) return;
    if (finger.blind) { openUntil = now + OPEN; faces = company = false; if (page == HOME) apps = true; again(); return; } // a touch opens the pages, it presses nothing that was not seen
    if (two.on || (zoomed && size < .45f)) { two.on = false; speed = flick = 0; if (zoomed && size < .45f) unzoom(); return; }
    if (finger.onArc) { turned = now | 1; tell(std::to_string(lamps[who].much)); return; }
    if (finger.bar) { const int bar = finger.bar; finger.bar = 0; pull(finger.x, finger.y, bar); chosen(); if (bar == 1) sound(1); return; }
    if (finger.moved) {
      if (zoomed && plain(now)) return;
      if (plain(now)) { if (far_off(finger.x - finger.x0, finger.y - finger.y0) > 50) finger.sideways ? stepBack() : open(); } // sideways: one step back. Up or down: all icons
      else if (finger.sideways && !plain(now) && ask.empty() && fabsf(finger.x - finger.x0) > 90) dismiss();
      return;
    }
    if (finger.strayed || now - finger.since > 600 || (slidAt && now - slidAt < 350)) return; // a page that was just swiped is not pressed
    buzz(TICK); tap(finger.x0, finger.y0, now);
    again(); sheets[page % 3].stale = ALL_ROWS; // the pages beside it did not change
  }

  // ---- Every moment ----
  bool quiet() const { return hidden || mood == "rest" || (mood == "done" && answer.empty()); } // done, but its words are not here: they were from before a restart
  bool plain(uint32_t) const { return !board.code && ask.empty() && note.empty() && (typing || mousing ? !talking || dictates : !talking && quiet()); } // the pages are in view
  bool reading(uint32_t) const { return !board.code && ask.empty() && note.empty() && !talking && !quiet() && (mood == "answering" || mood == "speaking" || mood == "done"); }
  bool asleep(uint32_t now) const { return int32_t(now - awakeUntil) >= 0 && !busy(); }
  bool busy() const { return talking || board.code || !ask.empty() || (!hidden && (mood == "listening" || mood == "thinking" || mood == "answering" || mood == "speaking")); }
  int brightness(uint32_t now) const { // on the battery it is dimmer: the glass takes more than everything else together
    const int most = board.power ? choice.light : std::max(choice.light * 45 / 100, 25);
    return asleep(now) ? (board.power ? 110 : recording || moment ? 60 : 0) : int32_t(now - dimUntil) >= 0 && !busy() ? std::max(most / 2, 10) : most; }
  bool linked(uint32_t now) const { return heardFrom && int32_t(now - heardFrom) < 30000; }

  // A picture is put together from sheets. A sheet is only written again when its words change. The ring, the small circle
  // and the light of a recording are added to each few rows on their way to the screen.
  // ---- All pages at once: icons of glass around Cauta's eyes. A tap opens one; a finger that glides round the circle reads their names
  int where() const { return page; }
  bool deaf = false; // the finger comes from a test, not from a hand: it never opens the microphone
  int lit() const { int n = 0; for (int i = 0; first && i < SIDE * SIDE; i++) n += first[i] != 0; return n; } // for !speed: a page that is empty is quick, too
  bool apps = true; void open() { apps = true; sub = 0; picked = -1; speed = 0; ringOf(); buzz(TICK); again(); }
  void stepBack() { if (!sub) return open(); sub = 0; buzz(TICK); again(); } // from a list or the colours to their page, from a page to the icons
  template <class Give> void keepIn(Give give) { for (auto &sheet : sheets) sheet.canvas.points = (uint16_t *)give(SIDE * SIDE * 2); if (ready()) dial.begin(give, ARC, 11, TEAL, LIME), orb.begin(give); }
  bool ready() const { return sheets[3].canvas.points; }
  bool headed() const { return orb.points(); }
  void anew() { remake = true; } // for the test: nothing drawn before counts, but the next picture comes when it would have come

  Rows changed = 0; bool ringMoved = true; // since the last picture
  bool draw(Ring &ring, uint32_t now) { // true: there is a new picture, for paint()
    if (!compose(ring, now)) return false;
    const Shown is = {first, page, sub, dots};
    ringMoved = !ring.rests();
    first_ = first;
    changed = is == shown ? dirty : ALL_ROWS;
    shown = is; dirty = 0;
    return true;
  }

private:
  bool compose(Ring &ring, uint32_t now) {
    if (finger.down && !finger.woke && !finger.moved && !finger.onArc && !finger.bar && !finger.strayed && !talking && int32_t(now - finger.since) > HOLD && ask.empty() && !board.code && !finger.keys && (finger.blind || !button(finger.x, finger.y))) begin(now);
    if (finger.keys && !talking) held(now);
    if (lightCame && !(finger.down && (finger.onArc || finger.picks)) && !(turned && now - turned <= 2500)) { lightCame = false; shine(lightNews, lampsNews); } // what the lamps say, once the finger has done
    if (keyAt && !talking && now - keyAt > 260) begin(now);
    if (!plain(now) && finger.picks) { finger.picks = false; sheets[apps ? 4 : 0].stale |= pickRows(std::max(picked, 0)) | pickRows(0); picked = -1; }
    if (!note.empty() && now - noteAt > 20000) { note.clear(); say("seen"); again(); }
    if (mood == "done" && !hidden && now - moodAt > 60000 && asleep(now)) dismiss();
    if (talking && now - talkFrom > 60000) end(now); // a finger that forgot itself
    const bool dark = asleep(now), pages = plain(now), moves = !dark && (busy() || finger.down || speed != 0 || spark.much > 0);
    if (dark && !board.power) { // black costs nothing on this glass. While it records, a red point says so
      const bool records = recording || moment, stays = wasDark && pointed == records; wasDark = true; pointed = records;
      if (stays || !records) return false;
      for (auto &one : sheets) one.stale = ALL_ROWS;
      dots = false; live = nullptr; liveRows = 0; dirty = ALL_ROWS; ring.none(); way.at = 0;
      first = sheet(3, -1, [](Canvas &) {});
      return true;
    }
    pointed = false;
    const Facts facts = {int(time(now) / 60), board.battery, board.card, recording ? int(now - recordedFrom) / 60000 : -1, board.charging, linked(now), dark, board.unsent, moment ? int(now - momentFrom) / 1000 : -1};
    if (facts.linked != known.linked || dark) fresh |= !(facts == known);
    if (!facts.linked && known.linked && part(screen, 0) == "starting") screen = ""; // that wish is lost
    if (facts.minute != known.minute) { renew(1 << HOME); mark(sheets[4], iconRows(0)); }
    if (facts.battery != known.battery || facts.charging != known.charging) renew(1 << HOME | 1 << SETTINGS);
    if (board.echo != echoed) { echoed = board.echo; renew(1 << SETTINGS); if (echoed) wake(now); }
    if (board.power != powered) { powered = board.power; openUntil = std::max(openUntil, now + OPEN); wake(now); } // taken off the cable, it stays awake for as long as its owner chose
    if (facts.card != known.card || facts.recorded != known.recorded || facts.unsent != known.unsent || facts.kept != known.kept) renew(1 << RECORD);
    if ((facts.recorded < 0) != (known.recorded < 0) || (facts.kept < 0) != (known.kept < 0)) dirty = ALL_ROWS; // the red point
    known = facts;
    if (dark != wasDark) { wasDark = dark; again(); }
    const uint32_t passed = std::min<uint32_t>(now - drawnAt, 100);
    if (!fresh && !dirty && !(mousing && pressed_ != looked) && now - drawnAt < uint32_t(moves ? 8 : board.power && !dark && int32_t(now - dimUntil) < 0 ? (board.busy ? 45 : lively ? 16 : 33) : 66)) return false;
    drawnAt = now;
    if (tapAt && now - tapAt > 450) { tapAt = 0; if (zoomed) mark(sheets[3], ALL_ROWS); }
    const bool looks = !dark && pages && !faces && page == DESKTOP;
    if (looks ? !eyesAt || now - eyesAt > 8000 : eyesAt != 0) { eyesAt = looks ? now | 1 : 0; say(!looks ? "eyes 0" : zoomed ? "eyes 2" : "eyes 1"); }
    const bool glides = zoomed && pages && !finger.down && (speed != 0 || flick != 0);
    if (glides) { move(flick * passed, speed * passed); const float less = expf(-float(passed) / 260); speed *= less; flick *= less; if (fabsf(speed) + fabsf(flick) < .03f) speed = flick = 0; }
    else if (!finger.down && speed != 0) { scroll += speed * passed; speed *= expf(-float(passed) / 380); if (fabsf(speed) < .015f) speed = 0; scrolled(); }
    loud += (std::clamp(board.loud * 9, 0.f, 1.f) - loud) * (1 - expf(-float(passed) / 75));
    if (fresh || remake) { for (auto &one : sheets) { one.stale = ALL_ROWS; one.whole &= !remake; } dirty = ALL_ROWS; fresh = remake = false; }
    live = nullptr; liveRows = 0;

    if (spark.much > 0) { // a light in the glass under the finger, at once; it goes when the finger goes, or moves on
      if (!finger.down || finger.moved || dark) { spark.much *= expf(-float(passed) / 70); if (spark.much < .04f || dark) spark.much = 0; }
      if (spark.much != spark.drawn) { spark.drawn = spark.much; dirty |= rows_between(spark.y - SPARK, spark.y + SPARK); } // while the finger rests, so does its light
    }

    // The ring glides from one way of moving to the next. speed: rounds a second
    bool still = false; // while a finger moves something, the ring waits: the big memory has enough to do
    auto glide_ = [&](float speed, float deep, float strong, float sweep, Colour one = MINT, Colour two = LIME) {
      if (still && way.at) { way.at = now | 1; ring.lay(way.turn / (2 * M_PI), way.deep, way.strong, way.sweep, one, two, 0); return; }
      const float k = way.at ? 1 - expf(-float(now - way.at) / 180) : 1, h = way.at ? 1 - expf(-float(now - way.at) / 60) : 1;
      way.speed += (speed - way.speed) * k; way.deep += (deep - way.deep) * h; way.strong += (strong - way.strong) * k; way.sweep += (sweep - way.sweep) * k;
      if (way.at) way.turn += way.speed * std::min<uint32_t>(now - way.at, 200) / 1000;
      way.at = now | 1;
      ring.lay(way.turn / (2 * M_PI), way.deep, way.strong, way.sweep, one, two, fabsf(way.strong - strong) + fabsf(way.deep - deep) + fabsf(way.sweep - sweep) > .03f ? 1 : std::clamp(1 + int(.4f / (.06f * way.speed * (13 * way.deep + 2.5f) + .01f)), 1, 4)); // a row that waits is never off by more than .4 points
    };
    dots = lively = false; first = nullptr;
    if (dark) { first = sheet(3, -1, [](Canvas &) {}); glide_(.05f, .3f, .34f, 0); return true; } // only the ring, slowly: Cauta is there
    if (!openUntil) openUntil = now + OPEN | 1;
    if (mac != wasMac) { wasMac = mac; renew(1 << MACMOUSE); if (mousing && mac != 3) { leave(); typing = false; typesTo.clear(); note = "Your Mac is away"; noteAt = now; } if (mac == 1) wake(now); fresh = true; }
    const bool alone = board.power && !lean.hangs && linked(now) && (page == HOME || apps) && pages && !typing && !mousing && !zoomed && !finger.down && (mood == "rest" || (mood == "done" && answer.empty())) && int32_t(now - openUntil) >= 0;
    if (alone != company) { if (!(company && finger.down && finger.blind)) { company = alone; again(); } }
    if ((faces || company) && !board.code) { // others see the glass: Cauta's face, and nothing that is only for its owner
      head(now, "");
      const bool asks = !ask.empty();
      if (asks || !note.empty()) glide_(.5f, .3f, .85f, 0, AMBER, 0xFFD9A0);
      else if (talking || mood == "listening") glide_(1.1f, .25f + loud * .9f, .8f + loud * .3f, 0);
      else if (mood == "thinking") glide_(2.1f, .55f, 1, 1);
      else glide_(.35f, mood == "speaking" ? .2f + loud * .7f : .22f, .6f, 0);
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
        if ((a && a < 5) || (b && b < 5) || (pressed_ ^ looked) >> 8) rows |= rows_between(100, 330);
        looked = pressed_; mark(sheets[3], rows);
      }
      first = sheet(3, -6, [this](Canvas &c) { hold(c); });
      if (talking) glide_(1.1f, .25f + loud * .9f, .8f + loud * .3f, 0); else { ring.none(); way.at = 0; } // still: the hand is what moves
      return true;
    }
    if (pages && zoomed) {
      const bool moves = glides || (finger.down && finger.moved) || two.on;
      if (moves != panned) { panned = moves; mark(sheets[3], ALL_ROWS); }
      first = sheet(3, -1, [this, moves](Canvas &c) { closer(c, !moves); }, SLICES, moves ? LIVE : NOW);
      ring.none(); way.at = 0; // it would lie over the words
      return true;
    }
    if (pages && apps) {
      first = sheet(4, -7, [this, now](Canvas &c) { icons(c, now); });
      const int next = std::max(picked, 0); if (sheets[next % 3].key != next || sheets[next % 3].stale) pageSheet(next, now, 6); // what the finger is on is made ready before it is lifted
      glide_(.35f, .22f, linked(now) ? .5f : .2f, 0, linked(now) ? MINT : SOFT, linked(now) ? LIME : SOFT);
      return true;
    }
    if (pages) {
      const bool pulls = finger.down && (finger.onArc || finger.bar); still = pulls;
      if (page == LIGHT && !lamps.empty()) dial.tint(mix(lamps[who].look, 0, .55f), mix(lamps[who].look, 0xFFFFFF, .12f));
      first = sub ? subSheet(sub) : pageSheet(page, now, SLICES, pulls ? LIVE : NOW);
      ringOf();
      if (!finger.down) { // what may come next is made ready, a little with every picture
        if (sheets[4].key != -7 || sheets[4].stale) sheet(4, -7, [this, now](Canvas &c) { icons(c, now); }, 4);
        else if (page == LIGHT && !lamps.empty()) for (int one : {1, 2}) if (one != sub && (sheets[one - 1].key != -7 - one || sheets[one - 1].stale)) { subSheet(one, 4); break; }
      }
      dots = !sub;
      glide_(.35f, .22f, linked(now) ? .5f : .2f, 0, linked(now) ? MINT : SOFT, linked(now) ? LIME : SOFT);
      return true;
    }
    const bool hears = talking || mood == "listening";
    if (!board.code && ask.empty() && note.empty() && linked(now) && (hears ? heard.empty() : mood == "thinking" && doing.empty())) { // no words yet: its face says it
      head(now, hears ? "Listening" : "");
      if (hears) glide_(1.1f, .25f + loud * .9f, .8f + loud * .3f, 0); else glide_(2.1f, .55f, 1, 1);
      return true;
    }
    if (reading(now)) settle();
    const bool scrolls = reading(now) && ((finger.down && finger.moved) || speed != 0);
    still = scrolls;
    first = sheet(3, -1, [this, now](Canvas &c) {
      if (board.code) code(c);
      else if (!ask.empty()) question(c);
      else if (talking || mood == "listening") listening(c, now);
      else if (!note.empty()) notice(c);
      else if (mood == "thinking") thinking(c, now);
      else reply(c, now);
    }, SLICES, scrolls ? LIVE : NOW);
    if (board.code) glide_(.5f, .3f, .7f, 0);
    else if (!ask.empty()) glide_(.5f, .3f, .85f, 0, AMBER, 0xFFD9A0);
    else if (talking || mood == "listening") glide_(1.1f, .25f + loud * .9f, .8f + loud * .3f, 0);
    else if (!note.empty()) glide_(.5f, .3f, .75f, 0);
    else if (mood == "thinking") glide_(2.1f, .55f, 1, 1);
    else glide_(mood == "done" ? .3f : 1.4f, mood == "speaking" ? .2f + loud * .7f : .12f, mood == "done" ? .4f : .8f, 0);
    return true;
  }

public:
  void paint(const Ring &ring, uint16_t *out, int y, int rows, int x0 = 0, int x1 = SIDE) const { // this part of the picture
    const uint16_t *one = first + y * SIDE;
    const int wide = x1 - x0;
    uint16_t *to = out;
    const bool draws = live && rows_between(y, y + rows - 1) & liveRows; // these are drawn here and now
    if (draws) {
      memset(out, 0, rows * wide * 2);
      Canvas c{out - y * wide - x0, y, y + rows}; c.left = x0; c.right = x1; c.wide = wide;
      live(c);
    } else for (int i = 0; i < rows; i++, one += SIDE, to += wide) memcpy(to, one + x0, wide * 2);
    if (spark.much > 0 && y < spark.y + SPARK && y + rows > spark.y - SPARK) {
      Canvas over{out - y * wide - x0, y, y + rows}; over.left = x0; over.right = x1; over.wide = wide; over.shines(spark.x, spark.y, SPARK, GLASS, .34f * spark.much);
    }
    ring.add(out, y, rows, x0, x1);
    if ((dots && y < 428 && y + rows > 396) || ((recording || moment) && y < 50)) {
      Canvas over{out - y * wide - x0, y, y + rows}; over.left = x0; over.right = x1; over.wide = wide;
      if (dots) for (int n = 0; n < PAGES; n++) { const auto at = seat(n, 10.5f); over.disc(MIDDLE + at[0], 412 + at[1], n == page ? 3.2f : 2, n == page ? MINT : SOFT, n == page ? 1 : .6f); } // the same circle, small: a tap opens it
      if (recording || moment) over.disc(MIDDLE, 40, moment ? 8 : 6, moment ? AMBER : RED);
    }
  }

  void show(const char *name) { apps = std::string(name) == "apps"; sub = std::string(name) == "colours" ? 1 : std::string(name) == "lamps" ? 2 : 0; page = sub || std::string(name) == "light" ? LIGHT : std::string(name) == "music" ? MUSIC : std::string(name) == "today" ? TODAY  : std::string(name) == "settings" ? SETTINGS : std::string(name) == "computer" ? DESKTOP : std::string(name) == "record" ? RECORD : std::string(name) == "mouse" ? MACMOUSE : std::string(name) == "claude" ? CLAUDE : HOME; zoomed = false; fresh = true; }
  int64_t time(uint32_t now) const { return epoch ? epoch + int32_t(now - clockAt) / 1000 + offset : 0; }
  void setClock(int64_t utc, int away, uint32_t now) { if (!epoch) { epoch = utc; offset = away; clockAt = now; fresh = true; } } // from the board's own clock
  int away() const { return offset; }
  bool showsOldAnswer() const { return hidden; }
  void wake(uint32_t now) { if (asleep(now)) { again(); if (page == HOME) apps = true; } awakeUntil = now + (board.power ? 900000 : choice.stay * 1000); dimUntil = now + (board.power ? 120000 : std::max(choice.stay - 6, 8) * 1000); }
  bool remake = false, fresh = true; // everything is drawn anew
  void again() { sheets[3].stale = dirty = ALL_ROWS; } // everything is sent anew, but the pages that are ready are kept

private:
  struct Facts { int minute = -1, battery = -2, card = -2, recorded = -1; bool charging = false, linked = false, dark = false; int unsent = 0, kept = -1;
    bool operator==(const Facts &o) const { return minute == o.minute && battery == o.battery && card == o.card && recorded == o.recorded && charging == o.charging && linked == o.linked && dark == o.dark && unsent == o.unsent && kept == o.kept; } } known;
  struct Sheet { Canvas canvas{nullptr}; int key = -2; bool whole = false; Rows stale = ALL_ROWS, black = 0; } sheets[5]; // three pages that were open or may come next, everything else, and the icons
  struct { double turn = 0; float speed = 0, deep = 0, strong = 0, sweep = 0; uint32_t at = 0; } way;
  struct Shown { const uint16_t *first = nullptr; int page = 0, sub = 0; bool dots = false;
    bool operator==(const Shown &o) const { return first == o.first && page == o.page && sub == o.sub && dots == o.dots; } } shown;
  const uint16_t *first = nullptr, *first_ = nullptr; bool dots = false; // first_: of the last picture
  Rows dirty = ALL_ROWS, liveRows = 0;
  std::function<void(Canvas &)> live;
  // NOW: write what is stale. LIVE: these words move with the
  // finger, so paint() draws the rows that changed straight for the screen; the big memory is too slow for that
  enum Way { NOW, LIVE };
  template <class Draw> const uint16_t *sheet(int which, int key, Draw draw, int most = SLICES, Way way = NOW) {
    Sheet &s = sheets[which];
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
  const uint16_t *pageSheet(int one, uint32_t now, int most = SLICES, Way way = NOW) { return sheet(one % 3, one, [this, one, now](Canvas &c) { show(c, one, now); }, most, way); }
  void renew(int pages) { // these pages say something else now
    for (auto &one : sheets) if (one.key >= 0 && pages >> one.key & 1) one.stale = ALL_ROWS;
    if (pages >> page & 1) dirty = ALL_ROWS;
  }
  void mark(Sheet &one, Rows rows) { one.stale |= rows; dirty |= rows; }
  void scrolled() { mark(sheets[3], rows_between(84, 381)); }

  enum { HOME, MACMOUSE, CLAUDE, TODAY, MUSIC, LIGHT, DESKTOP, RECORD, SETTINGS, PAGES }; // what is used most lies nearest
  static constexpr int VIEW_W = 352, VIEW_H = 220, VIEW_X = (SIDE - VIEW_W) / 2, VIEW_Y = 106, KEY_Y = 366, OFF_Y = 330; // its computer on the page: a third of the picture that comes
  struct { const uint16_t *big = nullptr, *small = nullptr; int wide = 0, high = 0; } view;
  bool zoomed = false, panned = false; float panX = 0, panY = 0; // what lies in the upper left corner
  uint32_t tapAt = 0, eyesAt = 0; float tapX = 0, tapY = 0;
  void move(float dx, float dy) { // the corners can come to where the glass is wide enough to see them
    constexpr float MORE = 96;
    panX = std::clamp(panX + dx, -MORE, std::max(-MORE, view.wide * size - SIDE + MORE)); panY = std::clamp(panY + dy, -MORE, std::max(-MORE, view.high * size - SIDE + MORE));
    mark(sheets[3], ALL_ROWS);
  }
  // Two fingers. size: 1 is a point of the sharp picture for a point of the glass
  static constexpr float LEAST = .36f, MOST = 3; float size = 1;
  struct { bool on = false; float apart = 1, size = 1, x = 0, y = 0; } two;
  void unzoom() { zoomed = typing = two.on = false; size = 1; eyesAt = 0; speed = flick = 0; tapAt = 0; fresh = true; }
  static constexpr float SPARK = 50; struct { float x = 0, y = 0, much = 0, drawn = 0; } spark;
  static constexpr int HOLD = 400; // ms until a finger that rests means talking
  static constexpr float ARC = 160;
  Dial dial; Orb orb; Canvas::Shades shades;
  std::string mood = "rest", heard, doing, answer, note, ask, weather, today, lightNews, lampsNews, music, job, ideas, screen, chats, chat;
  std::vector<std::string> wrapped;
  int page = HOME;
  float flick = 0, scroll = 0, speed = 0, loud = 0; // speeds in points a millisecond
  bool lightCame = false;
  bool lively = false; // the eyes move: they get more pictures than the ring alone needs
  bool hidden = false, askSent = false, wasDark = false;
  uint32_t keyAt = 0, pressedOnce = 0; // the key: down since then; pressed shortly then
  int echoed = 0; bool powered = true;
  bool pointed = false; // the red point is on the sleeping screen
  uint32_t moodAt = 0, noteAt = 0, awakeUntil = 90000, dimUntil = 25000, drawnAt = 0, talkFrom = 0, clockAt = 0, turned = 0;
  int offset = 0;
  int64_t epoch = 0;
  struct { bool down = false, woke = false, moved = false, sideways = false; float x0 = 0, y0 = 0, x = 0, y = 0; uint32_t since = 0; bool onArc = false; int bar = 0; uint32_t at = 0; bool strayed = false, blind = false, keys = false, picks = false; } finger; // blind: it touched the eyes. keys: it is on the keyboard. picks: it is on the icons
  struct { float up = 0, right = 0, front = 0; bool hangs = false; uint32_t at = 0, hung = 0, left = 0, since = 0, off = 0; } lean;
  static constexpr uint32_t OPEN = 20000; uint32_t openUntil = 0; bool faces = false, company = false; // company: the same face on the desk, when nobody touches it for so long
  uint32_t slidAt = 0;

  static std::string part(const std::string &words, int which, char gap = '\t') {
    size_t at = 0;
    while (which-- > 0) { at = words.find(gap, at); if (at == std::string::npos) return ""; at++; }
    return words.substr(at, words.find(gap, at) - at);
  }
  static int number(const std::string &words, int which) { return atoi(part(words, which).c_str()); }

  void begin(uint32_t now) {
    if (deaf) return;
    if (mousing && !linked(now)) { note = "Speaking needs Cauta: the cable, or your iPhone"; noteAt = now; keyAt = 0; again(); return; }
    if ((typing || mousing) && plain(now)) { hush(); talking = dictates = true; buzz(TALK); talkFrom = now; press = -1; mark(sheets[3], ALL_ROWS); say("talk type"); return; }
    typing = false; leave(); hush(); buzz(TALK); talking = true; talkFrom = now; heard.clear(); note.clear(); hidden = false; mood = "listening"; moodAt = now; again(); say("talk 1"); }
  void end(uint32_t now) {
    if (dictates) { talking = dictates = false; mark(sheets[3], ALL_ROWS); say("talk 0"); return; }
    talking = false; mood = "thinking"; moodAt = now; doing.clear(); again(); say("talk 0"); }
  void dismiss() { hidden = true; scroll = speed = 0; if (mood == "speaking" || mood == "answering") { hush(); say("stop"); } again(); }

  bool button(float x, float y) const { // where a long touch does not mean talking
    if (mousing) return true;
    if (apps && plain(0)) return far_off(x - MIDDLE, y - MIDDLE) > INNER; // the middle is for talking too
    return page == LIGHT || page == MACMOUSE || page == MUSIC || page == RECORD || page == SETTINGS ? !reading(0) && (note.empty() && quiet()) && far_off(x - MIDDLE, y - MIDDLE) < 200 : false;
  }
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
  static void bar(Canvas &c, float y, int much, const char *name) {
    c.glass(MIDDLE, y, 330, 56, 28);
    const float wide = 56 + 274 * much / 100.f; c.block(MIDDLE - 165 + wide / 2, y, wide, 56, 28, MINT, .28f);
    c.words(SMALL, MIDDLE - 104, y + 8, name, INK);
    const std::string p = std::to_string(much) + "%"; c.words(SMALL, MIDDLE + 142 - width_of(SMALL, p.c_str()), y + 8, p, SOFT);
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
  const uint16_t *subSheet(int one, int most = SLICES) { return sheet(one - 1, -7 - one, [this, one](Canvas &c) { one == 1 ? palette(c) : choice_(c); }, most); }
  float rowY(int n) const { return MIDDLE + (n - (lamps.size() - 1) / 2.f) * 64; }
  void choice_(Canvas &c) const { // which lamp
    for (int n = 0; n < int(lamps.size()); n++) {
      const Lamp &one = lamps[n]; const float y = rowY(n), dy = fabsf(y - MIDDLE) + 26, wide = std::min(340.f, 2 * sqrtf(204 * 204 - dy * dy)), x = MIDDLE - wide / 2;
      if (!c.sees(y - 30, y + 30)) continue;
      c.glass(MIDDLE, y, wide, 54, 27, n == who ? MINT : GLASS, n == who ? 2.2f : 1.2f);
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
    if (!ask.empty()) {
      if (askSent || y < 300) return;
      if (x > MIDDLE && !whole()) return;
      say(std::string(x > MIDDLE ? "yes " : "no ") + part(ask, 0)); askSent = true;
      return;
    }
    if (!note.empty()) { note.clear(); say("seen"); return; }
    if (!quiet()) { if (mood == "listening") return; return dismiss(); }
    if (zoomed) {
      for (int i = 0; i < 4; i++) if (far_off(x - TOOL_X[i], y - TOOL_Y[i]) < 37) {
        if (i == 1) { typing = true; typed.clear(); typesTo.clear(); layer = 0; press = -1; return; }
        if (i == 2) return unzoom();
        return say(i ? "scroll down" : "scroll up");
      }
      tapX = panX + x; tapY = panY + y;
      if (tapX < 0 || tapY < 0 || tapX >= view.wide * size || tapY >= view.high * size) return;
      tapAt = now | 1; mark(sheets[3], ALL_ROWS);
      say("click " + std::to_string(int(tapX * 1440 / view.wide / size)) + " " + std::to_string(int(tapY * 1440 / view.wide / size)));
      return;
    }
    if (y > 402 && fabsf(x - MIDDLE) < 75 && !sub) return open();
    if (page == HOME) {
      if (!linked(now)) return;
      const int row = int(lroundf((y - CHIPS) / CHIP));
      if (row < 0 || fabsf(y - CHIPS - row * CHIP) > 27 || fabsf(x - MIDDLE) > 165) return;
      const auto all = chips();
      if (row >= int(all.size())) return;
      if (!job.empty() && !row) { page = DESKTOP; return; }
      heard = all[row]; mood = "thinking"; moodAt = now; doing.clear(); answer.clear(); hidden = false; hush(); say("say " + all[row]);
    } else if (page == DESKTOP) {
      const std::string is = part(screen, 0);
      if (is == "on" && view.small && y > VIEW_Y && y < VIEW_Y + VIEW_H) { zoomed = true; eyesAt = 0; size = 1; panX = (x - VIEW_X) * 3 - MIDDLE; panY = (y - VIEW_Y) * 3 - MIDDLE; speed = flick = 0; move(0, 0); }
      else if (is == "on" && far_off(x - MIDDLE, y - KEY_Y) < 38) { screen = "paused"; renew(1 << DESKTOP); say("pause"); }
      else if ((is == "off" || is == "paused") && linked(now) && far_off(x - MIDDLE, y - (is == "off" ? OFF_Y : VIEW_Y + VIEW_H / 2)) < 60) { screen = "starting"; renew(1 << DESKTOP); say("start"); }
    } else if (page == CLAUDE) {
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
      if (y > 206 && y < 300 && fabsf(x - MIDDLE) < 150) { if (mac == 3) { mousing = true; pressed_ = looked = 0; again(); } else if (mac != 1) findMac(); }
      else if (y > 320 && y < 384 && mac) { if (x < MIDDLE) choice.air = !choice.air; else choice.pace = (choice.pace + 1) % 3; chosen(); renew(1 << MACMOUSE); }
    } else if (page == LIGHT && sub == 2) {
      const int n = int(lroundf((y - rowY(0)) / 64)); if (n >= 0 && n < int(lamps.size()) && fabsf(x - MIDDLE) < 175) { who = n; sub = 0; relight(); }
    } else if (page == LIGHT && !lamps.empty() && y > 332 && y < 402 && fabsf(x - MIDDLE) < (lamps.size() > 2 ? 84 : 40)) {
      sub = lamps.size() > 2 && x < MIDDLE ? 2 : 1;
    } else if (page == LIGHT && !lamps.empty() && far_off(x - MIDDLE, y - MIDDLE) < 112) {
      const bool on = !lamps[who].on; each_([on](Lamp &one) { one.on = on; }); turned = now | 1; relight(); tell(on ? "on" : "off");
    } else if (page == MUSIC) {
      if (y > 215 && y < 330) say(x < 175 ? "music previous" : x > 291 ? "music next" : "music toggle");
      else if (y >= 330) say(x < MIDDLE ? "music quieter" : "music louder");
      if (y > 215 && y < 330 && x >= 175 && x <= 291 && !music.empty()) music[0] = music[0] == '1' ? '0' : '1';
    } else if (page == RECORD && board.card >= 0 && fabsf(y - MOMENT_Y) < 30 && fabsf(x - MIDDLE) < 110) {
      momentNow(now);
    } else if (page == RECORD && board.card >= 0 && far_off(x - MIDDLE, y - RED_Y) < 58) { // only the button itself
      const bool runs = record(!recording);
      if (runs != recording) { recording = runs; recordedFrom = now; }
    } else if (page == SETTINGS && y > 220 && y < 344) {
      const bool left = x < MIDDLE, above = y < 282;
      if (above && left) { choice.buzz = !choice.buzz; chosen(); buzz(FINE); }
      else if (above) { if (!board.echo) sound(2); }
      else if (left) { choice.voice = !choice.voice; if (!choice.voice) hush(); chosen(); }
      else { choice.stay = choice.stay < 30 ? 30 : choice.stay < 60 ? 60 : choice.stay < 300 ? 300 : 15; chosen(); wake(now); }
      renew(1 << SETTINGS);
    }
  }

  // ---- The icons ----
  static constexpr float ROUND = 148, BALL = 86, INNER = 92; int picked = -1;
  static constexpr float WHEEL = 166; static std::array<float, 2> seat(int one, float round, int many = 8) { if (!one) return {0, 0}; const float a = (one - 1) * 2 * float(M_PI) / many; return {round * sinf(a), -round * cosf(a)}; } // the first stands in the middle, the others around it
  static Rows iconRows(int one) { const float at = MIDDLE + seat(one, ROUND)[1], half = one ? BALL / 2 + 4 : 50; return rows_between(at - half, at + half); } // 0: the middle
  Rows pickRows(int one) const { if (apps) return iconRows(std::max(one, 0)); if (one <= 0) return rows_between(160, 300); const float at = MIDDLE + seat(one, WHEEL, SHADES)[1]; return rows_between(at - 40, at + 40); }
  int ringFor = -1; // the page that is bright on it. The sheet stays ready: only what looks different is written again
  void ringOf() { if (ringFor == page) return; sheets[4].stale |= (ringFor > 0 ? iconRows(ringFor) : 0) | (page > 0 ? iconRows(page) : 0); ringFor = page; }
  void pick(float x, float y) {
    const int many = apps ? 8 : SHADES; Sheet &on = sheets[apps ? 4 : 0]; const float dx = x - MIDDLE, dy = y - MIDDLE; const int one = far_off(dx, dy) < INNER ? 0 : 1 + (int(lroundf(atan2f(dx, -dy) / (2 * float(M_PI) / many))) + many) % many;
    if (one == picked) return;
    if (picked >= 0) buzz(TICK);
    for (int n : {picked, one}) if (n > 0) mark(on, pickRows(n));
    picked = one; mark(on, pickRows(0));
  }
  void icons(Canvas &c, uint32_t now) const {
    static const char *NAMES[PAGES] = {"Home", "Mouse", "Claude", "Today", "Music", "Light", "Computer", "Record", "Settings"};
    constexpr Colour DEEP_ = 0x08110D;
    static const Canvas::Shades small = [] { Canvas::Shades one; one.of_(0xDFFFF0, MINT); return one; }();
    if (picked > 0) c.centred(TEXT, MIDDLE + 9, NAMES[picked], INK);
    else { for (int side : {-1, 1}) c.eye(MIDDLE + side * 23, MIDDLE - 8, 24, 35, 0, small); c.centred(SMALL, MIDDLE + 40, time(now) ? clock(time(now)) : "Home", picked ? SOFT : MINT); }
    for (int n = 1; n < PAGES; n++) {
      const auto at = seat(n, ROUND); const float x = MIDDLE + at[0], y = MIDDLE + at[1]; const bool on = n == picked, here = n == page;
      if (!c.sees(y - BALL / 2 - 2, y + BALL / 2 + 2)) continue;
      c.glass(x, y, BALL, BALL, BALL / 2, on || here ? MINT : GLASS, on ? 2.6f : 1.5f); if (on) c.disc(x, y, BALL / 2 - 1, MINT, .2f);
      if (n == MACMOUSE) { c.block(x, y, 27, 40, 13.5f, INK); c.block(x, y, 22, 35, 11, DEEP_); c.line(x, y - 10, x, y - 4, 1.8f, MINT); }
      else if (n == CLAUDE) { c.line(x - 15, y - 10, x - 4, y, 2.4f, INK); c.line(x - 4, y, x - 15, y + 10, 2.4f, INK); c.line(x + 3, y + 11, x + 16, y + 11, 2.4f, MINT); }
      else if (n == TODAY) { c.block(x, y + 1, 36, 34, 8, INK); c.block(x, y + 5, 31, 21, 5, DEEP_); for (int k : {-1, 1}) c.line(x + k * 8, y - 19, x + k * 8, y - 14, 1.8f, INK); c.disc(x + 7, y + 8, 3.4f, MINT); }
      else if (n == MUSIC) { c.disc(x - 10, y + 12, 6, INK); c.disc(x + 12, y + 8, 6, INK); c.line(x - 5.5f, y + 12, x - 5.5f, y - 13, 1.5f, INK); c.line(x + 16.5f, y + 8, x + 16.5f, y - 17, 1.5f, INK); c.line(x - 5, y - 13, x + 16, y - 17, 2.6f, MINT); }
      else if (n == LIGHT) { c.disc(x, y, 8.5f, MINT); for (int k = 0; k < 8; k++) { const float a = k * float(M_PI) / 4, s = sinf(a), o = cosf(a); c.line(x + s * 14, y + o * 14, x + s * 19, y + o * 19, 1.9f, INK); } }
      else if (n == DESKTOP) { c.block(x, y - 4, 42, 29, 6, INK); c.block(x, y - 4, 37, 24, 4, DEEP_); c.line(x, y + 11, x, y + 16, 2, INK); c.line(x - 9, y + 17, x + 9, y + 17, 1.8f, INK); for (int k : {-1, 1}) c.block(x + k * 6, y - 4, 5, 9, 2.5f, MINT); }
      else if (n == RECORD) { c.ring(x, y, 17, 1.6f, INK); c.disc(x, y, 10.5f, RED); }
      else { for (int k : {-1, 1}) { c.line(x - 16, y + k * 8, x + 16, y + k * 8, 1.7f, INK); c.disc(x + k * 6, y + k * 8, 5.6f, DEEP_); c.ring(x + k * 6, y + k * 8, 5, 1.5f, MINT); } }
    }
  }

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
  static constexpr int CHIPS = 222, CHIP = 60; // the first suggestion, and from one to the next
  std::vector<std::string> chips() const { // things to tap on the first page. With a job, the first one leads to its computer
    std::vector<std::string> all;
    if (!job.empty()) all.push_back(part(job, 0));
    for (int i = 0; all.size() < 3; i++) { const std::string one = part(ideas, i, '\n'); if (one.empty()) break; all.push_back(one); }
    return all;
  }
  void closer(Canvas &c, bool buttons) const { // its computer so near that words can be read. A tap there clicks. The buttons go while it moves
    const int px = int(lroundf(panX)), py = int(lroundf(panY));
    if (size == 1) { if (!view.big) c.blown(view.small, view.wide / 3, view.high / 3, px, py); else c.picture(view.big, view.wide, view.high, px, py, 0, 0, SIDE, SIDE); }
    else if (!view.big || (!buttons && size < .6f)) c.scaled(view.small, view.wide / 3, view.high / 3, px, py, size * 3, buttons);
    else c.scaled(view.big, view.wide, view.high, px, py, size, buttons);
    if (tapAt) { const float x = tapX - px, y = tapY - py; c.disc(x, y, 20, MINT, .35f); c.ring(x, y, 20, 3, MINT); }
    if (buttons && c.sees(340, 442)) for (int i = 0; i < 4; i++) {
      const float x = TOOL_X[i], y = TOOL_Y[i];
      c.disc(x, y, 29, 0x07100C, .82f); c.glass(x, y, 58, 58, 29, i == 2 ? MINT : GLASS, 1.6f);
      if (i == 1) { c.block(x, y, 34, 24, 6, INK); c.block(x, y, 30, 20, 4, 0x07100C); for (int k = 0; k < 6; k++) c.disc(x - 9 + k % 3 * 9, y - 5 + k / 3 * 5, 1.6f, INK); c.line(x - 6, y + 6, x + 6, y + 6, 1.3f, INK); }
      else if (i != 2) { const float s = i ? -1 : 1; c.line(x - 9, y + 4 * s, x, y - 5 * s, 3, INK); c.line(x, y - 5 * s, x + 9, y + 4 * s, 3, INK); }
      else { c.line(x - 8, y - 8, x + 8, y + 8, 3, INK); c.line(x - 8, y + 8, x + 8, y - 8, 3, INK); }
    }
  }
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
    if (typed.empty()) { if (!repeated && typesTo.empty()) say("key BackSpace"); return; }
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
      if (!typesTo.empty()) { if (is == GO && !typed.empty()) say("claude say " + typesTo + " " + typed); }
      else if (is == GO) say("enter " + typed); else if (!typed.empty()) say("type " + typed);
      typed.clear(); typesTo.clear(); typing = false; fresh = true; }
    else if (typed.size() < MOST_TYPED) { typed += is == SPACE ? ' ' : char(is); if (layer == 1) layer = 0; if (is == SPACE && layer & 2) layer = 0; }
  }
  void lately(const std::string &words) { if (!typing) return; typed += words; if (typed.size() > MOST_TYPED) typed.erase(0, typed.size() - MOST_TYPED / 2); mark(sheets[3], ALL_ROWS); }

  // ---- The mouse. Its fingers and its hand are felt elsewhere (Pad in mouse.h); here is how it looks ----
public:
  bool mousing = false; int pressed_ = 0; // pressed_: Pad::looks()
  void leave() { mousing = false; pressed_ = 0; }
  void keysForMac() { typing = true; typed.clear(); typesTo = "mac"; layer = 0; press = -1; }
private:
  int wasMac = 0, looked = 0;
  bool zoneIs(int one) const { return (pressed_ & 15) == one; }
  int toolIs() const { return zoneIs(5) ? pressed_ >> 4 & 15 : -1; }
  int downIs() const { return pressed_ >> 8; }
  void hold(Canvas &c) const {
    c.glass(MIDDLE, 62, 148, 46, 23, MINT, zoneIs(6) ? 2.4f : 1.4f); c.centred(SMALL, 70, talking ? "Speak" : choice.air ? "Air" : "Trackpad", MINT);
    if (choice.air) {
      for (int side : {-1, 1}) {
        const bool on = downIs() == (side < 0 ? 1 : 2); const float x = MIDDLE + side * 112;
        c.glass(x, 215, 146, 226, 40, on ? MINT : GLASS, on ? 2.6f : 1); if (on) c.block(x, 215, 146, 226, 40, MINT, .16f);
        c.centred(SMALL, 223, side < 0 ? "Left" : "Right", on ? MINT : SOFT, 1, x);
      }
      c.glass(MIDDLE, 215, 54, 226, 27, zoneIs(3) ? MINT : GLASS, zoneIs(3) ? 2 : 1);
      for (int n = -2; n <= 2; n++) c.line(MIDDLE - 8, 215 + n * 16, MIDDLE + 8, 215 + n * 16, 1.4f, n ? SOFT : INK, n ? .6f : 1);
    } else {
      c.glass(MIDDLE, 215, 372, 226, 44, downIs() ? MINT : GLASS, downIs() ? 2.6f : 1);
      c.centred(TEXT, 200, downIs() ? "Holding" : "Slide", downIs() ? MINT : SOFT); c.centred(SMALL, 242, downIs() ? "move, then let go" : "tap: click  ·  two: right", SOFT, .7f); if (!downIs()) c.centred(SMALL, 278, "tap, then slide: drag", SOFT, .7f);
    }
    if (c.sees(340, 442)) for (int i = 0; i < 4; i++) {
      const float x = TOOL_X[i], y = TOOL_Y[i]; const bool on = toolIs() == i;
      c.glass(x, y, 58, 58, 29, on || i == 2 ? MINT : GLASS, on ? 2.6f : 1.4f);
      if (i == 1) { c.block(x, y, 34, 24, 6, INK); c.block(x, y, 30, 20, 4, 0x07100C); for (int k = 0; k < 6; k++) c.disc(x - 9 + k % 3 * 9, y - 5 + k / 3 * 5, 1.6f, INK); c.line(x - 6, y + 6, x + 6, y + 6, 1.3f, INK); }
      else if (i == 2) { c.line(x - 8, y - 8, x + 8, y + 8, 3, INK); c.line(x - 8, y + 8, x + 8, y - 8, 3, INK); }
      else { c.line(x - 9, y, x + 9, y, 2.4f, INK); if (i) c.line(x, y - 9, x, y + 9, 2.4f, INK); }
    }
  }
  void keyboard(Canvas &c) const {
    c.glass(MIDDLE, 113, 330, 50, 25, talking ? MINT : GLASS, talking ? 2 : press == FIELD ? 1.6f : 1);
    if (talking) c.centred(SMALL, 121, "Speak, I write it", MINT);
    else if (typed.empty()) c.centred(SMALL, 121, "Type, or hold to speak", SOFT, .8f);
    else { // its end is always in view
      size_t at = 0; while (at < typed.size() && width_of(TEXT, typed.c_str() + at) > 286) { at++; while (at < typed.size() && (typed[at] & 0xC0) == 0x80) at++; }
      const float end = c.words(TEXT, 88, 123, typed.substr(at), INK); const float cursor = end + (typed.back() == ' ' ? 8 : 0) + 3; c.line(cursor, 101, cursor, 125, 1.4f, MINT);
    }
    keys([&](const Key &k) {
      const bool on = k.code == press; const float y = k.y;
      if (k.code == FIELD) return;
      if (k.code < FIELD) { const char out[2] = {char(k.code), 0}; if (on) c.block(k.x, y, 40, 50, 14, MINT, .3f); c.centred(TEXT, y + 10, out, INK, 1, k.x); return; }
      const bool round = k.code == DONE;
      c.glass(k.x, y, round ? 50 : k.w, round ? 50 : 46, round ? 25 : 16, k.code == GO || (k.code == SHIFT && layer & 1) ? MINT : GLASS, on ? 2.6f : k.code == GO ? 1.8f : 1);
      if (k.code == SIGNS) c.centred(SMALL, y + 8, layer & 2 ? "abc" : "123", SOFT, 1, k.x);
      else if (k.code == SPACE) c.line(k.x - 22, y + 6, k.x + 22, y + 6, 1.6f, SOFT);
      else if (k.code == GO) { c.line(k.x + 13, y - 8, k.x + 13, y + 3, 2, INK); c.line(k.x + 13, y + 3, k.x - 13, y + 3, 2, INK); c.line(k.x - 13, y + 3, k.x - 7, y - 3, 2, INK); c.line(k.x - 13, y + 3, k.x - 7, y + 9, 2, INK); }
      else if (k.code == SHIFT) { c.line(k.x, y - 9, k.x - 10, y + 1, 2, INK); c.line(k.x, y - 9, k.x + 10, y + 1, 2, INK); c.line(k.x, y - 7, k.x, y + 10, 2, INK); }
      else if (k.code == BACK) { c.line(k.x - 12, y, k.x + 12, y, 2, INK); c.line(k.x - 12, y, k.x - 4, y - 8, 2, INK); c.line(k.x - 12, y, k.x - 4, y + 8, 2, INK); }
      else if (typed.empty() || !typesTo.empty()) { c.line(k.x - 7, y - 7, k.x + 7, y + 7, 2.4f, INK); c.line(k.x - 7, y + 7, k.x + 7, y - 7, 2.4f, INK); }
      else { c.line(k.x - 9, y, k.x - 3, y + 7, 2.4f, MINT); c.line(k.x - 3, y + 7, k.x + 10, y - 7, 2.4f, MINT); }
    });
    if (press >= 0 && press < FIELD) keys([&](const Key &k) { // large, above the finger
      if (k.code != press) return;
      const char out[2] = {char(k.code), 0}; const float x = std::clamp(k.x, 72.f, SIDE - 72.f), y = k.y - 68;
      c.disc(x, y, 37, 0x0D2A1E); c.ring(x, y, 36, 1.2f, MINT); c.centred(BIG, y + 14, out, INK, 1, x);
    });
  }

  // ---- Cauta's eyes: what others see while it hangs ----
  static constexpr float LOOK_Y = 212, DEEP = 150; // DEEP: how far from the middle of the ball the eyes are
  // The face of this moment, worked out once for each picture. Only the rows where it is, or was a picture ago, go to the glass
  struct Look { struct { float x, y, w, h; } eye[2]; float bend, mx, my, smile, wide, open, deep; Colour above, below; bool shine, closed; Rows rows, words; const char *says; float glint; } look = {};
  // The head is a ball of glass that is always ready; only the rows with the eyes and the mouth are drawn on their way to the glass
  void head(uint32_t now, const char *says) {
    const bool there = first_ == orb.points(); const Rows old = there ? look.rows : 0, spoke = there ? look.words : 0;
    lively = pose(now); shades.of_(look.above, look.below); if (says != look.says || !there) { look.says = says; dirty |= spoke; look.words = *says ? rows_between(346, 380) : 0; dirty |= look.words; }
    first = orb.points(); live = [this](Canvas &c) { looking(c); }; liveRows = look.rows | old | look.words | spoke; dirty |= look.rows | old;
  }
  bool pose(uint32_t now) { // true: they are just on their way somewhere, or blink
    const float t = now / 1000.f; const uint32_t slot = now / 2600, r = (slot * 2654435761u) >> 8; // every moment it looks somewhere else
    auto soft = [](float x) { x = std::clamp(x, 0.f, 1.f); return x * x * (3 - 2 * x); };
    auto spot = [](uint32_t n) { const uint32_t h = (n * 2654435761u) >> 8; return std::array<float, 2>{h % 7 < 3 ? 0.f : (int(h >> 4 & 63) - 32) * .75f, h % 7 < 3 ? 0.f : (int(h >> 11 & 31) - 16) * .7f}; };
    const auto old = spot(slot - 1), aim = spot(slot); const float way_ = soft((now % 2600) / 190.f);
    float x = old[0] + (aim[0] - old[0]) * way_ - std::clamp(lean.right, -.6f, .6f) * 46, y = old[1] + (aim[1] - old[1]) * way_ + std::sin(t * 1.3f) * 2.5f; // and it leans with the chain
    const uint32_t beat = now % (3400 + r % 1700); const float shut = beat < 210 ? 1 - fabsf(beat / 105.f - 1) : 0;
    float w = 54, h = 80, bend = 0, more = 0; Colour above = 0xDFFFF0, below = MINT; // more: how much larger the eye is on the side it looks to
    float smile = 26, wide = 34, open = 0; // the mouth: how round, how far, and how far open
    const bool asks = !ask.empty() || !note.empty(), idle = !asks && !talking && quiet(), sleepy = idle && !faces && now - openUntil > 240000;
    if (asks) { above = 0xFFEDD2; below = AMBER; h = 88; x *= .3f; smile = 0; wide = 9; }
    else if (talking || mood == "listening") { w = 60; h = 88 + loud * 16; x *= .25f; y *= .25f; smile = 0; wide = 0; open = 7; }
    else if (mood == "thinking") { w = 48; h = 58; x = sinf(t * 1.9f) * 30; y = -22 + cosf(t * 3.8f) * 5; smile = 0; wide = 11; }
    else if (mood == "speaking" || mood == "answering") { h = 74 - loud * 14; bend = .15f; open = 5 + loud * 26; wide = 0; }
    else if (mood == "done" && !hidden) { h = 34; w = 60; bend = .8f; smile = 34; wide = 52; }
    else if (sleepy) { x = 0; y = sinf(t * .9f) * 4; smile = 16; wide = 24; }
    else if (r % 5 == 1) { more = .13f; smile = 22; wide = 28; } // curious
    else if (r % 5 == 2) { h = 58; bend = .3f; smile = 32; wide = 46; } // glad
    look.shine = h > 30; h = std::max(9.f, h * (1 - .92f * shut));
    for (int i = -1; i <= 1; i += 2)
    { // they lie on the ball: one that turns away gets narrow and moves less
      const float turned = x / DEEP + i * .441f, side = cosf(turned) / .904f; look.eye[i > 0] = {MIDDLE + DEEP * sinf(turned) * cosf(y / DEEP), LOOK_Y + y, w * std::max(side, .3f), h * (.94f + .06f * side) * (1 + (x * i > 0 ? more : -more * .4f))};
    }
    look.glint = -x * .16f; // the lamp stands still, so its reflection slides over them
    look.bend = bend; look.mx = MIDDLE + x * .62f; look.my = LOOK_Y + 84 + y * .6f; look.smile = smile; look.wide = wide; look.open = open; look.deep = mood == "speaking" || mood == "answering" ? 40 - loud * 10 : open * 2;
    look.above = above; look.below = below; look.closed = sleepy;
    const float tall = std::max(look.eye[0].h, look.eye[1].h) / 2 + 23 + bend * w * .4f, mouth = std::max(open, 5.f) + 3;
    const Rows here = rows_between(int(LOOK_Y + y - tall), int(LOOK_Y + y + tall)) | rows_between(int(look.my - mouth), int(look.my + mouth));
    look.rows = here;
    return way_ < 1 || shut > 0 || !idle;
  }
  void looking(Canvas &c) const {
    for (int y = c.from; y < c.to; y++) memcpy(c.points + y * c.wide + c.left, orb.points() + y * SIDE + c.left, (c.right - c.left) * 2);
    for (auto &e : look.eye) {
      if (look.closed) { c.arc(e.x, e.y - 24, 32, 4, 145, 215, MINT, .9f); continue; }
      c.eye(e.x, e.y, e.w, e.h, look.bend, shades);
      if (!look.shine || e.h <= 26) continue; // the lamp, on each of them
      c.block(e.x - e.w * .14f + look.glint, e.y - e.h * .29f, e.w * .34f, e.h * .15f, e.h * .07f, 0xFFFFFF, .85f);
      if (look.bend < .5f) c.disc(e.x + e.w * .2f + look.glint * .6f, e.y + e.h * .25f, e.w * .06f, 0xFFFFFF, .45f);
    }
    if (look.open > 0) c.block(look.mx, look.my, look.deep, look.open * 2, std::min(look.open, 20.f), look.below, .95f);
    else if (look.smile > 0) c.arc(look.mx, look.my - look.smile * .8f, look.smile, 2.8f, 180 - look.wide * .9f, 180 + look.wide * .9f, look.below, .95f);
    else c.line(look.mx - look.wide, look.my, look.mx + look.wide, look.my, 2.8f, look.below, .95f);
    if (*look.says) c.centred(SMALL, 370, look.says, MINT);
  }

  void show(Canvas &c, int which, uint32_t now) {
    const int64_t at = time(now);
    switch (which) {
      case HOME: { // Cauta, not a clock: what it can do now
        const bool there = linked(now);
        const std::string small = at ? clock(at) : "";
        const float wide = width_of(SMALL, small.c_str()) + (board.battery >= 0 ? 46 : 0), x = MIDDLE - wide / 2;
        c.words(SMALL, x, 74, small, SOFT);
        if (board.battery >= 0) battery(c, x + wide - 18, 66, board.battery, board.charging);
        const int hour = at / 3600 % 24;
        c.centred(BIG, 136, !heardFrom ? "Cauta" : !at ? "Hello" : hour < 5 ? "Still up?" : hour < 12 ? "Good morning" : hour < 18 ? "Good afternoon" : "Good evening", INK);
        if (!heardFrom) { centredLines(c, TEXT, "Connect me to your Mac,\nor open Cauta on iPhone", 236, 400, 3, AMBER, 38); break; }
        c.centred(SMALL, 172, there ? "Hold and tell me what to do" : "Connecting", SOFT); // a short gap does not take the page away
        float y = CHIPS; int row = 0;
        for (auto &one : chips()) {
          const bool works = !job.empty() && !row++;
          c.glass(MIDDLE, y, 330, 50, 25, works ? MINT : GLASS, works ? 1.6f : 1);
          if (works) c.disc(96, y, 4.5f, part(job, 2) == "asks" ? AMBER : MINT);
          c.centredBrief(SMALL, y + 8, one, works ? 240 : 290, there ? INK : SOFT, there ? 1 : .6f, works ? MIDDLE + 10 : MIDDLE);
          y += CHIP;
        }
        break;
      }
      case DESKTOP: { // Cauta's own computer, live
        const std::string is = part(screen, 0);
        const bool asks = part(job, 2) == "asks";
        if (job.empty()) c.centred(SMALL, 88, "Cauta's computer", SOFT);
        else { c.centredBrief(SMALL, 64, part(job, 0), 230, INK); c.centredBrief(SMALL, 92, part(job, 1), 290, asks ? AMBER : MINT); }
        const bool still = is == "paused" || is == "starting";
        if ((is == "on" || still) && view.small) {
          c.picture(view.small, view.wide / 3, view.high / 3, 0, 0, VIEW_X, VIEW_Y, VIEW_W, VIEW_H, 16);
          if (still) c.block(MIDDLE, VIEW_Y + VIEW_H / 2, VIEW_W, VIEW_H, 16, 0, .6f);
        } else if (is != "paused") { c.block(MIDDLE, 196, 150, 92, 14, SOFT, .16f); c.block(MIDDLE, 252, 44, 5, 2.5f, SOFT, .3f); } // a screen
        if (is == "on" && view.small) { // pause
          c.glass(MIDDLE, KEY_Y, 58, 58, 29, MINT, 1.6f); c.line(MIDDLE - 7, KEY_Y - 9, MIDDLE - 7, KEY_Y + 9, 4, INK); c.line(MIDDLE + 7, KEY_Y - 9, MIDDLE + 7, KEY_Y + 9, 4, INK);
          break;
        }
        const bool wakes = is == "off" || is == "paused";
        if (wakes) { const float y = is == "off" ? OFF_Y : VIEW_Y + VIEW_H / 2; c.glass(MIDDLE, y, 84, 84, 42, MINT, 1.8f); play(c, MIDDLE + 3, y, 17, 1); }
        if (is != "paused") c.centred(TEXT, view.small ? VIEW_Y + VIEW_H / 2 + 8 : 206, is == "off" ? "Off" : is == "starting" ? "Starting" : is == "far" || is == "away" ? "Away" : "…", view.small ? INK : SOFT);
        centredLines(c, SMALL, is == "off" ? "" : is == "paused" ? "Paused" : is == "starting" ? "A few seconds" : is == "far" ? "I show it live on the Mac's cable" : is == "away" ? "It needs your Mac" : linked(now) ? "One moment" : "Connecting", 356, 300, 2, SOFT, 30);
        break;
      }
      case CLAUDE: { // Claude Code on the Mac: its chats, or one of them
        auto dot = [&](float x, float y, const std::string &is) { c.disc(x, y, 5, is == "asks" ? AMBER : is == "working" ? MINT : SOFT, is == "done" ? .5f : 1); };
        if (!chat.empty()) {
          const std::string title = shortened(SMALL, part(chat, 1), 230), words = part(chat, 3); const float wide = width_of(SMALL, title.c_str());
          dot(MIDDLE - wide / 2 - 14, 74, part(chat, 2)); c.centred(SMALL, 82, title, SOFT);
          if (words.empty()) centredLines(c, TEXT, "One moment", 220, 330, 1, SOFT, 34); else centredLines(c, SMALL, words, 216, 362, 7, INK, 30);
          for (int i = -1; i <= 1; i += 2) c.glass(MIDDLE + i * 44, 366, 62, 62, 31, i > 0 ? MINT : GLASS, 1.6f);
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
      case MACMOUSE: {
        c.centred(SMALL, 78, "Mouse", SOFT);
        c.block(MIDDLE, 146, 58, 86, 29, INK); c.block(MIDDLE, 146, 52, 80, 26, 0x07100C); c.line(MIDDLE, 122, MIDDLE, 136, 2.4f, MINT);
        const char *does[] = {"Connect my Mac", "Looking", "Connect again", "Start"};
        if (mac == 1) centredLines(c, SMALL, "On your Mac open\nSystem Settings, Bluetooth,\nand take Cauta Pendant", 258, 330, 3, INK, 32);
        else { c.glass(MIDDLE, 253, 290, 66, 33, MINT, mac == 3 ? 2 : 1.4f); c.centred(TEXT, 263, does[mac & 3], INK); }
        if (mac == 2) c.centred(SMALL, 312, "Your Mac is not here", SOFT);
        else if (mac == 3) c.centred(SMALL, 312, "Your Mac is here", SOFT);
        if (mac) for (int side : {-1, 1}) { c.glass(MIDDLE + side * 76, 352, 142, 50, 25); c.centred(SMALL, 360, side < 0 ? (choice.air ? "Air" : "Trackpad") : choice.pace == 0 ? "Slow" : choice.pace == 2 ? "Fast" : "Medium", INK, 1, MIDDLE + side * 76); }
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
          const float x = c.words(SMALL, 82, y + 8, part(one, 0), MINT);
          c.brief(SMALL, x + 14, y + 8, part(one, 1), 384 - x - 14, INK);
        }
        if (!row) centredLines(c, SMALL, "No reminders.\nHold and say: remind me at six", 264, 330, 3, SOFT, 32);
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
        const bool plays = number(music, 0);
        centredLines(c, TEXT, part(music, 1).empty() ? "Nothing plays" : part(music, 1), part(music, 2).empty() ? 160 : 134, 310, 2, INK, 36);
        if (!part(music, 2).empty()) c.centredBrief(SMALL, 196, part(music, 2), 300, SOFT);
        c.glass(MIDDLE, 272, 92, 92, 46, MINT, 1.5f); c.glass(118, 272, 72, 72, 36); c.glass(348, 272, 72, 72, 36);
        if (plays) { c.line(222, 256, 222, 288, 4.5f, INK); c.line(244, 256, 244, 288, 4.5f, INK); } else play(c, 236, 272, 17, 1);
        play(c, 343, 272, 11, 1); c.line(360, 262, 360, 282, 2.5f, INK); play(c, 123, 272, 11, -1); c.line(106, 262, 106, 282, 2.5f, INK);
        c.glass(188, 358, 74, 48, 24); c.glass(278, 358, 74, 48, 24);
        c.line(178, 358, 198, 358, 2.2f, INK); c.line(268, 358, 288, 358, 2.2f, INK); c.line(278, 348, 278, 368, 2.2f, INK);
        break;
      }
      case RECORD: {
        char out[40];
        if (board.unsent) snprintf(out, sizeof out, "My day, %d to send", board.unsent); else snprintf(out, sizeof out, "My day");
        c.centred(SMALL, 104, out, SOFT);
        if (board.card < 0) { centredLines(c, TEXT, "Put in a memory card\n(FAT32)", 236, 330, 4, INK, 40); break; }
        c.ring(MIDDLE, RED_Y, 50, 3, INK, .8f);
        if (recording) c.block(MIDDLE, RED_Y, 36, 36, 8, RED); else c.disc(MIDDLE, RED_Y, 39, RED);
        const int m = (now - recordedFrom) / 60000, s = (now - momentFrom) / 1000;
        if (!recording) snprintf(out, sizeof out, "Record all day"); else if (m < 60) snprintf(out, sizeof out, "%d min", m); else snprintf(out, sizeof out, "%d h %02d", m / 60, m % 60);
        c.centred(TEXT, 290, out, INK);
        if (moment) snprintf(out, sizeof out, "End  %d:%02d", s / 60, s % 60); else snprintf(out, sizeof out, "Save a moment");
        c.glass(MIDDLE, MOMENT_Y, 216, 54, 27, moment ? AMBER : MINT, moment ? 2.2f : 1.5f);
        c.centred(SMALL, MOMENT_Y + 8, out, moment ? AMBER : INK);
        break;
      }
      case SETTINGS: { // two bars to pull, four buttons, and what the battery does
        c.centred(SMALL, 74, "Settings", SOFT);
        bar(c, LOUD_Y, choice.loud, "Volume"); bar(c, SHINE_Y, shine(), "Brightness");
        const float a = LOUD_Y, x = MIDDLE - 132; // a loudspeaker and a sun
        c.block(x - 5, a, 7, 10, 2, INK); c.line(x - 3, a, x + 3, a - 7, 1.6f, INK); c.line(x - 3, a, x + 3, a + 7, 1.6f, INK); c.line(x + 3, a - 7, x + 3, a + 7, 1.6f, INK); if (choice.loud) c.arc(x + 3, a, 9, 1.4f, 50, 130, INK); else c.line(x + 8, a - 4, x + 15, a + 4, 1.4f, INK);
        c.disc(x, SHINE_Y, 5, INK); for (int i = 0; i < 8; i++) c.line(x + 9 * cosf(i * .7854f), SHINE_Y + 9 * sinf(i * .7854f), x + 12 * cosf(i * .7854f), SHINE_Y + 12 * sinf(i * .7854f), 1.2f, INK);
        auto pill = [&](int side, float y, const std::string &words, bool on) { c.glass(MIDDLE + side * 84, y, 158, 52, 26, on ? MINT : GLASS, on ? 1.6f : 1); c.centred(SMALL, y + 8, words, on ? MINT : INK, 1, MIDDLE + side * 84); };
        pill(-1, 252, choice.buzz ? "Buzz on" : "Buzz off", choice.buzz); pill(1, 252, board.echo == 1 ? "Speak now" : board.echo == 2 ? "Playing" : "Hear me", board.echo);
        pill(-1, 312, choice.voice ? "Voice on" : "Voice off", choice.voice); pill(1, 312, choice.stay < 60 ? "Dark " + std::to_string(choice.stay) + " s" : "Dark " + std::to_string(choice.stay / 60) + " min", false);
        const int left = untilFull(board.battery); char out[48];
        if (board.battery < 0) snprintf(out, sizeof out, "No battery");
        else if (!board.charging) snprintf(out, sizeof out, board.power && board.battery > 95 ? "Battery full" : "Battery %d%%", board.battery);
        else if (left < 60) snprintf(out, sizeof out, "%d%%, full in %d min", board.battery, left); else snprintf(out, sizeof out, "%d%%, full in %d h %02d", board.battery, left / 60, left % 60);
        c.centred(SMALL, 376, out, SOFT);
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
    c.centred(SMALL, 104, "Listening", MINT);
    if (heard.empty()) return centredLines(c, BIG, linked(now) ? "Go ahead" : "I have no line\nto Cauta", MIDDLE, 330, 2, linked(now) ? INK : AMBER, 50);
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
  void notice(Canvas &c) { c.centred(SMALL, 112, "Cauta", MINT); centredLines(c, TEXT, note, MIDDLE, 330, 6, INK, 39); c.centred(SMALL, 372, "Tap: okay", SOFT, .8f); }
};
