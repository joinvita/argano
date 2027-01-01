// SPDX-License-Identifier: GPL-3.0-only
// What the screen shows and what a touch does. No Arduino code: the tests and the preview pictures run exactly this.
// The screen decides nothing about the motor. It asks, and the machine checks every request again.
#pragma once
#include "canvas.h"
#include "screen_link.h"
#include <cstdio>

// Kept when the power is off.
struct Saved { float kg = 5, preset[3] = {5, 10, 20}; uint8_t mode = 0, percent = 25, gear = 5, drag = 3; uint16_t reps = 0; bool flipped = false; };

class Ui {
public:
  using Ask = screen::Ask; using Look = screen::Look;
  enum class Page { Lost, OtherVersion, Problem, Fault, FindingZero, Set, Home, Modes, Options };
  enum Id { None, Stop, Go, Less, More, Preset0, Preset1, Preset2, ModeChip, OptionsChip, Done, Flip, Mode0, Mode5 = Mode0 + 5, Less1, More1, Less2, More2, Weight };
  static constexpr uint32_t HOLD_MS = 700, LOST_MS = 1000, DIM_MS = 120000;
  Saved saved; bool dirty = false;   // dirty: saved has changed, store it

  void hear(const Look& l, uint32_t ms) {
    if (!heard || l.running() != look.running()) ownUntil = ms;   // a set began or ended: take its weight over
    look = l; lookAt = ms; heard = true; wrongVersion = false;
    if (l.is(Look::Running) && !l.is(Look::Homing)) {
      if (l.mode == screen::ROW) saved.mode = screen::ROW;
      else if (int32_t(ms - ownUntil) >= 0) saved.kg = std::round(l.targetKg);   // also follows the phone, and a weight the machine eased
      lastReps = l.reps; lastWas = l.mode;
    }
    if (l.maxKg > 0 && saved.kg > l.maxKg) saved.kg = std::floor(l.maxKg);
  }
  void hearOtherVersion(uint32_t ms) { lookAt = ms; heard = wrongVersion = true; }

  void sample(bool valid, bool down, int x, int y, uint32_t ms) {
    if (!valid) {
      // Never synthesize a tap on a missed release or finish a hold from stale data.
      pressed = None; isDown = swiping = stepped = false;
      requireRelease = true;
      return;
    }
    if (!down) requireRelease = false;
    if (requireRelease) {
      const Page p = page(ms);
      if ((p == Page::Set || p == Page::FindingZero) && rect(Stop, p).has(x,y)) {
        ask(Ask::Stop); stopUntil = ms + 1500;
      }
      return;
    }
    touch(down, x, y, ms);
  }
  void touch(bool down, int x, int y, uint32_t ms) {
    const Page now = page(ms);
    if (now != pressPage || !down) { if (!down && now == pressPage) lift(ms); pressed = None; swiping = false; if (now != pressPage && down) { blocked = true; } }
    if (!down) { blocked = false; isDown = false; pressPage = now; return; }
    if (!isDown) {             // a new finger
      isDown = true; pressPage = now; blocked = dimmed(ms); touchedAt = ms; downAt = ms; repeatAt = ms + 450; startX = x; startY = lastY = y; done = false;
      pressed = blocked ? None : at(x, y);
      if (pressed == Stop) { ask(Ask::Stop); stopUntil = ms + 1500; done = true; }   // at once, not when the finger lifts
    }
    touchedAt = ms; pressPage = now; if (blocked) return;
    if (pressed == Weight) {   // swipe up = heavier
      if (std::abs(y - startY) > 10) swiping = true;
      const int steps = (lastY - y) / 7; if (swiping && steps) { change(float(steps), ms); lastY -= steps * 7; }
      return;
    }
    if (pressed != None && !grown(pressed).has(x, y)) { pressed = None; return; }   // slid off: nothing happens
    if (done) return;
    if (isHold(pressed) && ms - downAt >= HOLD_MS) { held(ms); done = true; }
    if (repeats(pressed) && int32_t(ms - repeatAt) >= 0) { step(pressed, ms, ms - downAt > 2000 ? 5 : 1); repeatAt = ms + 130; stepped = true; }
  }
  // Call often. True when there is something to send.
  bool next(Ask& out, uint32_t ms) {
    if (stopUntil && int32_t(ms - stopUntil) < 0 && look.busy() && !look.is(Look::Easing) && ms - stopAgain > 100) { stopAgain = ms; out = Ask{}; out.op = Ask::Stop; return true; }
    if (waiting) { waiting = false; out = queued; seenAt = ms; return true; }
    if (weightWaiting && ms - weightAt >= 120) { weightWaiting = false; weightAt = ms; out = Ask{}; out.op = Ask::Weight; out.kg = saved.kg; return true; }
    if (ms - seenAt >= 200) { seenAt = ms; out = Ask{}; return true; }
    return false;
  }
  Page page(uint32_t ms) const {
    if (!heard || ms - lookAt > LOST_MS) return Page::Lost;
    if (wrongVersion) return Page::OtherVersion;
    if (look.is(Look::Fault)) return Page::Fault;
    if (look.is(Look::Homing)) return Page::FindingZero;
    if (look.busy()) return Page::Set;
    if (look.problem[0]) return Page::Problem;
    return local;
  }
  bool dimmed(uint32_t ms) const { return !look.busy() && ms - touchedAt > DIM_MS; }

  void draw(Canvas& c, uint32_t ms) {
    c.clear(BLACK);
    switch (page(ms)) {
      case Page::Lost: notice(c, heard ? "No connection" : "Argano", heard ? "The machine does not answer. To stop it, press the red button on the machine." : "Waiting for the machine", heard ? ACCENT : WHITE); break;
      case Page::OtherVersion: notice(c, "Update needed", "The screen and the machine run different versions. Flash both from the same folder.", ACCENT); break;
      case Page::Problem: notice(c, problemTitle(), words(look.problem), ACCENT); break;
      case Page::Fault: notice(c, "Stopped", words(look.problem), RED); button(c, Go, "Hold to clear", WHITE, BLACK, ms); break;
      case Page::FindingZero: notice(c, "Finding zero", "The rope reels in slowly. Keep hands and hair away from the exit.", WHITE); stopButton(c); break;
      case Page::Set: drawSet(c, ms); break;
      case Page::Home: drawHome(c, ms); break;
      case Page::Modes: drawModes(c); break;
      case Page::Options: drawOptions(c); break;
    }
  }
  static const char* modeName(int m) {
    static const char* n[] = {"Constant", "Eccentric", "Chain", "Band", "Reverse chain", "Rowing"}; return n[m < 0 || m > 5 ? 0 : m];
  }
  static const char* words(const char* w) {
    static const char* t[][2] = {
      {"find_zero_first", "Find zero first."}, {"locked_see_commissioning", "This build is locked. Follow COMMISSIONING.md."},
      {"stop_loop_open", "The emergency stop is pressed."}, {"enable_self_test", "Checking that the motor switches off by itself."},
      {"enable_circuit_never_on", "The motor enable never came on. Emergency stop pressed, or a wire on DI5."},
      {"enable_circuit_stuck_on", "The motor enable does not switch off. Do not use the machine."}, {"enable_circuit_drops_too_late", "The motor enable switches off too late. Do not use the machine."},
      {"drive_not_answering", "The servo drive does not answer."}, {"motor_needs_rest", "The motor is hot. Go lighter or wait."}, {"rope_moving", "Hold the rope still."},
      {"drive_not_idle", "The servo drive is not ready."}, {"bad_setting", "That setting is out of range."}, {"busy", "Wait a moment."}, {"temperature", "Too hot. Let it cool down."},
      {"travel_limit", "The rope reached its end."}, {"overspeed", "The rope moved too fast."}, {"bus_voltage", "The drive's voltage is out of range."}, {"not_in_a_set_or_too_heavy", "That weight is not possible now."}};
    for (auto& e : t) if (!strcmp(e[0], w)) return e[1];
    static char other[40]; snprintf(other, sizeof other, "%s", w); for (char* p = other; *p; p++) if (*p == '_') *p = ' '; return other;
  }
  static Rect rect(Id id, Page p) {
    switch (id) {
      case Stop: return {8, 172, 304, 60};
      case Go: return p == Page::Home ? Rect{184, 180, 128, 52} : Rect{60, 180, 200, 52};
      case Less: return p == Page::Set ? Rect{170, 116, 60, 48} : Rect{8, 72, 56, 72};
      case More: return p == Page::Set ? Rect{238, 116, 60, 48} : Rect{256, 72, 56, 72};
      case Weight: return {70, 50, 180, 122};
      case Preset0: case Preset1: case Preset2: return {8 + 58 * (id - Preset0), 180, 52, 52};
      case ModeChip: return {8, 6, 150, 38};
      case OptionsChip: return {166, 6, 146, 38};
      case Done: return {200, 186, 112, 46};
      case Flip: return {8, 186, 140, 46};
      case Less1: return {152, 54, 48, 54}; case More1: return {264, 54, 48, 54};
      case Less2: return {152, 116, 48, 54}; case More2: return {264, 116, 48, 54};
      default: if (id >= Mode0 && id <= Mode5) return {8 + 156 * ((id - Mode0) % 2), 46 + 64 * ((id - Mode0) / 2), 148, 58};
        return {0, 0, 0, 0};
    }
  }

private:
  Look look; Page local = Page::Home, pressPage = Page::Lost; Id pressed = None;
  bool requireRelease = false;
  bool heard = false, wrongVersion = false, isDown = false, blocked = false, done = false, stepped = false, swiping = false, waiting = false, weightWaiting = false;
  int startX = 0, startY = 0, lastY = 0; uint32_t lookAt = 0, downAt = 0, repeatAt = 0, touchedAt = 0, ownUntil = 0, stopUntil = 0, stopAgain = 0, seenAt = 0, weightAt = 0;
  uint16_t lastReps = 0; uint8_t lastWas = 0; Ask queued;

  bool row() const { return saved.mode == screen::ROW; }
  bool inSet() const { return look.is(Look::Running); }
  bool rowSet() const { return look.mode == screen::ROW; }
  bool needsZero() const { return !look.is(Look::Referenced); }
  Id at(int x, int y) const {
    static const Id home[] = {Go, Less, More, Preset0, Preset1, Preset2, ModeChip, OptionsChip, Weight}, set[] = {Stop, Less, More}, stop[] = {Stop}, fault[] = {Go},
      modes[] = {Mode0, Id(Mode0 + 1), Id(Mode0 + 2), Id(Mode0 + 3), Id(Mode0 + 4), Mode5}, options[] = {Less1, More1, Less2, More2, Flip, Done};
    const Id* list = nullptr; int n = 0;
    switch (pressPage) {
      case Page::Home: list = home; n = 9; break;
      case Page::Set: list = set; n = rowSet() ? 1 : 3; break;
      case Page::FindingZero: list = stop; n = 1; break;
      case Page::Fault: list = fault; n = 1; break;
      case Page::Modes: list = modes; n = 6; break;
      case Page::Options: list = options; n = 6; break;
      default: break;
    }
    for (int i = 0; i < n; i++) {
      if (pressPage == Page::Home && row() && list[i] >= Preset0 && list[i] <= Preset2) continue;
      if (pressPage == Page::Options && oneOption() && (list[i] == Less2 || list[i] == More2)) continue;
      if (rect(list[i], pressPage).has(x, y)) return list[i];
    }
    return None;
  }
  Rect grown(Id id) const { const Rect r = rect(id, pressPage); return {r.x - 12, r.y - 12, r.w + 24, r.h + 24}; }
  static bool repeats(Id i) { return i == Less || i == More || i == Less1 || i == More1 || i == Less2 || i == More2; }
  static bool isHold(Id i) { return i == Go || (i >= Preset0 && i <= Preset2); }
  bool oneOption() const { return saved.mode == 0; }

  void ask(Ask::Op op) { queued = Ask{}; queued.op = op; waiting = true; if (op != Ask::Weight) weightWaiting = false; }
  void held(uint32_t ms) {
    if (pressed >= Preset0 && pressed <= Preset2) { saved.preset[pressed - Preset0] = saved.kg; dirty = true; return; }
    if (pressPage == Page::Fault) { ask(Ask::Reset); return; }
    if (needsZero()) { ask(Ask::FindZero); return; }
    ask(Ask::Start); queued.kg = row() ? 0 : saved.kg; queued.mode = saved.mode; queued.percent = saved.percent; queued.reps = row() ? 0 : saved.reps;
    queued.gear = saved.gear; queued.drag = saved.drag; ownUntil = ms + 1000; dirty = true;
  }
  void lift(uint32_t ms) {
    const Id id = pressed; const bool was = stepped; stepped = false; if (id == None || done || blocked) return;
    if (repeats(id)) { if (!was) step(id, ms, 1); return; }
    if (id >= Preset0 && id <= Preset2) { saved.kg = capped(saved.preset[id - Preset0]); dirty = true; return; }
    if (id >= Mode0 && id <= Mode5) { saved.mode = uint8_t(id - Mode0); dirty = true; local = Page::Home; return; }
    if (id == ModeChip) local = Page::Modes;
    if (id == OptionsChip) local = Page::Options;
    if (id == Done) local = Page::Home;
    if (id == Flip) { saved.flipped = !saved.flipped; dirty = true; }
  }
  float capped(float kg) const { return std::max(0.f, std::min(look.maxKg > 0 ? std::floor(look.maxKg + .01f) : 5.f, kg)); }
  void change(float by, uint32_t ms) {
    if (row() && !inSet()) { saved.gear = clamp(saved.gear + int(by), 1, 10); dirty = true; return; }
    saved.kg = capped(std::round(saved.kg) + by); dirty = true;
    if (inSet()) { weightWaiting = true; ownUntil = ms + 1000; }
  }
  static uint8_t clamp(int v, int lo, int hi) { return uint8_t(std::max(lo, std::min(hi, v))); }
  void step(Id id, uint32_t ms, int by) {
    const int d = (id == Less || id == Less1 || id == Less2) ? -1 : 1;
    if (id == Less || id == More) { change(float(d * (row() && !inSet() ? 1 : by)), ms); return; }
    dirty = true; const bool first = id == Less1 || id == More1;
    if (row()) { uint8_t& v = first ? saved.gear : saved.drag; v = clamp(v + d, 1, 10); }
    else if (first) saved.reps = clamp(saved.reps + d, 0, 50);
    else saved.percent = clamp(saved.percent + 5 * d, 0, 100);
  }

  // ---- drawing
  void face(Canvas& c, Id id, Color fill, Color border) const {
    const Page p = drawPage; const bool on = pressed == id && !blocked; c.outline(rect(id, p), 10, on ? WHITE : border, on ? EDGE : fill);
  }
  void button(Canvas& c, Id id, const char* s, Color fill, Color ink, uint32_t ms) const {   // a button to hold: it fills up
    const Rect r = rect(id, pressPageFor(ms)); c.round(r, 10, fill);
    if (pressed == id && !blocked) c.round(r, 10, ACCENT, std::min(1.f, float(ms - downAt) / HOLD_MS));
    c.label(BODY, r, s, ink);
  }
  Page pressPageFor(uint32_t ms) const { return page(ms); }
  void stopButton(Canvas& c) const { const Rect r = rect(Stop, Page::Set); c.round(r, 12, pressed == Stop ? WHITE : RED); c.label(LARGE, r, "STOP", pressed == Stop ? RED : WHITE); }
  void sign(Canvas& c, Id id, bool plus) const {
    face(c, id, PANEL, EDGE); const Rect r = rect(id, drawPage); c.box({r.cx() - 10, r.cy() - 2, 20, 4}, WHITE); if (plus) c.box({r.cx() - 2, r.cy() - 10, 4, 20}, WHITE);
  }
  void notice(Canvas& c, const char* title, const char* body, Color tint) const { c.middle(LARGE, 160, 66, title, tint); c.wrapped(BODY, 160, 102, 290, 25, body, WHITE); }
  const char* problemTitle() const { return !strcmp(look.problem, "enable_self_test") ? "Starting" : !strcmp(look.problem, "locked_see_commissioning") ? "Locked" : "Not ready"; }
  void bigNumber(Canvas& c, const Font& f, int cx, int y, int value, const char* unit, Color ink) const {
    char b[12]; snprintf(b, sizeof b, "%d", value); const int w = Canvas::width(f, b), u = unit[0] ? Canvas::width(BODY, unit) + 6 : 0;
    const int x = cx - (w + u) / 2; c.text(f, x, y, b, ink); if (u) c.text(BODY, x + w + 6, y, unit, SOFT);
  }
  void heatBar(Canvas& c, int x, int y, int w) const {   // how much of the motor's overload time is used
    if (look.heat < .36f) return;
    c.round({x, y, w, 4}, 2, PANEL); c.round({x, y, std::max(4, int(w * std::min(1.f, look.heat / .65f))), 4}, 2, ACCENT);
  }
  void drawHome(Canvas& c, uint32_t ms) {
    drawPage = Page::Home; char b[48];
    face(c, ModeChip, PANEL, EDGE); c.label(BODY, rect(ModeChip, drawPage), modeName(saved.mode), WHITE);
    if (row()) snprintf(b, sizeof b, "Drag %d", saved.drag); else if (saved.reps) snprintf(b, sizeof b, "%d reps", saved.reps); else snprintf(b, sizeof b, "No rep limit");
    face(c, OptionsChip, PANEL, EDGE); c.label(BODY, rect(OptionsChip, drawPage), b, WHITE);
    sign(c, Less, false); sign(c, More, true);
    const unsigned rest = look.cooldownSeconds();
    const bool compact = saved.kg >= 100 || rest;
    if (row()) { bigNumber(c, NUMBER, 160, 136, saved.gear, "", WHITE); c.middle(SMALL, 160, 70, "Gear", SOFT); }
    else bigNumber(c, compact ? NUMBER : HUGE_, 160, compact ? 136 : 148, int(std::lround(saved.kg)), compact ? "kg" : "", WHITE);
    const char* line = look.refused[0] ? words(look.refused) : needsZero() ? "Hold the rope still, then find zero" : row() ? "" : saved.kg >= 100 ? "" : "kg";
    if (rest && (!look.refused[0] || !strcmp(look.refused, "motor_needs_rest"))) {
      snprintf(b, sizeof b, "Go lighter or rest about %u:%02u", rest / 60, rest % 60);
      line = b;
    }
    c.middle(SMALL, 160, 169, line, look.refused[0] ? ACCENT : SOFT);
    if (!row()) for (int i = 0; i < 3; i++) {
      const Id id = Id(Preset0 + i); const Rect r = rect(id, drawPage); const bool same = std::lround(saved.preset[i]) == std::lround(saved.kg);
      face(c, id, PANEL, same ? ACCENT : EDGE); snprintf(b, sizeof b, "%ld", std::lround(saved.preset[i])); c.label(BODY, r, b, WHITE);
      if (pressed == id && !blocked) c.round({r.x + 8, r.y + r.h - 8, r.w - 16, 3}, 1, ACCENT, std::min(1.f, float(ms - downAt) / HOLD_MS));
    }
    button(c, Go, needsZero() ? "Hold: zero" : "Hold: start", WHITE, BLACK, ms);
  }
  void drawModes(Canvas& c) {
    drawPage = Page::Modes; c.middle(BODY, 160, 29, "Resistance", SOFT);
    for (int i = 0; i < 6; i++) { const Id id = Id(Mode0 + i); face(c, id, i == saved.mode ? ACCENT_DIM : PANEL, i == saved.mode ? ACCENT : EDGE); c.label(BODY, rect(id, drawPage), modeName(i), WHITE); }
  }
  void option(Canvas& c, Id less, Id more, const char* name, const char* value) const {
    const Rect a = rect(less, Page::Options), z = rect(more, Page::Options); sign(c, less, false); sign(c, more, true);
    c.text(BODY, 12, a.cy() + 7, name, WHITE); c.middle(BODY, (a.x + a.w + z.x) / 2, a.cy() + 7, value, WHITE);
  }
  void drawOptions(Canvas& c) {
    drawPage = Page::Options; char b[16]; c.middle(BODY, 160, 29, modeName(saved.mode), SOFT);
    if (row()) { snprintf(b, sizeof b, "%d", saved.gear); option(c, Less1, More1, "Gear", b); snprintf(b, sizeof b, "%d", saved.drag); option(c, Less2, More2, "Drag", b); }
    else {
      if (saved.reps) snprintf(b, sizeof b, "%d", saved.reps); else snprintf(b, sizeof b, "No limit");
      if (saved.reps) option(c, Less1, More1, "Rep limit", b); else { option(c, Less1, More1, "Rep limit", ""); c.middle(SMALL, 232, 86, "None", WHITE); }
      if (!oneOption()) { snprintf(b, sizeof b, "%d %%", saved.percent); option(c, Less2, More2, saved.mode == 1 ? "Extra return" : saved.mode == 4 ? "Less at top" : "Extra at top", b); }
    }
    face(c, Flip, PANEL, EDGE); c.label(BODY, rect(Flip, drawPage), "Flip screen", WHITE); c.round(rect(Done, drawPage), 10, WHITE); c.label(BODY, rect(Done, drawPage), "Done", BLACK);
  }
  void drawSet(Canvas& c, uint32_t ms) {
    drawPage = Page::Set; char b[32]; (void)ms;
    static const char* extended[] = {"","Mountain","Lighter return","Ski","Sled"};
    const unsigned extra = look.flags >> 13;
    const char* line = look.is(Look::Easing) ? "Easing off" : look.is(Look::LetGo) ? "Handle released, reeling in" : look.refused[0] ? words(look.refused)
      : look.is(Look::Gate) ? "Pull out to pick up the new weight" : look.is(Look::Eased) ? "Motor hot: weight eased" : look.is(Look::Learning) ? "First rep: measuring your range" : extra && extra <= 4 ? extended[extra] : look.is(Look::Custom) ? "Custom" : look.is(Look::Damper) ? "Damper" : modeName(look.mode);
    const bool loud = look.flags & (Look::LetGo | Look::Gate | Look::Eased) || look.refused[0];
    c.text(SMALL, 10, 22, line, loud ? ACCENT : SOFT);
    if (!loud && !look.is(Look::Learning)) {
      const unsigned rest = look.cooldownSeconds();
      if (rest) {
        snprintf(b, sizeof b, "Rest %u:%02u", rest / 60, rest % 60);
        c.middle(SMALL, 250, 22, b, ACCENT);
      } else heatBar(c, 226, 14, 72);
    }
    if (rowSet()) {
      bigNumber(c, NUMBER, 82, 112, int(std::lround(look.watts)), "", WHITE); bigNumber(c, NUMBER, 228, 112, int(std::lround(look.spm)), "", WHITE);
      c.middle(SMALL, 82, 146, "Watts", SOFT); c.middle(SMALL, 228, 146, "Strokes a minute", SOFT);
    } else {
      bigNumber(c, NUMBER, 78, 104, look.reps, "", WHITE); if (look.repTarget) snprintf(b, sizeof b, "of %d reps", look.repTarget); else snprintf(b, sizeof b, look.reps == 1 ? "rep" : "reps");
      c.middle(BODY, 78, 146, b, SOFT); bigNumber(c, MID, 226, 97, int(std::lround(saved.kg)), "kg", look.is(Look::Gate) ? ACCENT : WHITE); sign(c, Less, false); sign(c, More, true);
    }
    c.round({306, 34, 6, 130}, 3, PANEL);   // rope out, full scale 2 m
    const int h = std::max(6, std::min(130, int(130 * look.ropeM / 2))); c.round({306, 164 - h, 6, h}, 3, ACCENT);
    stopButton(c);
  }
  Page drawPage = Page::Home;
};
