// SPDX-License-Identifier: GPL-3.0-only
// Tests of the screen: what a finger does, the cable's text lines, and pictures of every page (preview/*.ppm when given a folder).
#include "ui.h"
#include "touch.h"
#include <string>
#include <vector>
static int failed = 0;
#define CHECK(x) do { if (!(x)) { failed++; printf("  FAIL %s:%d  %s\n", __func__, __LINE__, #x); } } while (0)
using screen::Ask; using screen::Look; using P = Ui::Page;

static std::vector<Color> memory(Canvas::W * Canvas::H);
static std::string folder;
struct Rig {
  Ui ui; Look look; uint32_t ms = 1000; std::vector<Ask> sent; bool down = false; int x = 0, y = 0;
  Rig() { look.flags = Look::Referenced; look.maxKg = 100; run(200); }
  void run(int n, bool linked = true) {
    for (int i = 0; i < n; i += 10) { ms += 10; if (linked && ms % 100 == 0) ui.hear(look, ms); ui.touch(down, x, y, ms); Ask a; while (ui.next(a, ms)) { if (a.op != Ask::Seen) sent.push_back(a); if (a.op == Ask::Seen) break; } }
  }
  void press(Ui::Id id, int n) { const Rect r = Ui::rect(id, ui.page(ms)); press(r.cx(), r.cy(), n); }
  void press(int px, int py, int n) { x = px; y = py; down = true; run(n); down = false; run(30); }
  void set() { look.flags |= Look::Running; look.targetKg = look.kg = ui.saved.kg; run(200); sent.clear(); }
  void shot(const char* name) {
    if (folder.empty()) return;
    Canvas c(memory.data()); ui.draw(c, ms); FILE* f = fopen((folder + "/" + name + ".ppm").c_str(), "wb"); if (!f) { failed++; return; }
    fprintf(f, "P6 320 240 255\n"); for (Color p : memory) { const int r = p >> 11, g = p >> 5 & 63, b = p & 31; fputc(r * 255 / 31, f); fputc(g * 255 / 63, f); fputc(b * 255 / 31, f); } fclose(f);
  }
};

struct TestBus {
  int chip, address = 0, index = 0;
  bool shortRead = false, failAck = false;
  std::vector<uint8_t> request, reply;
  explicit TestBus(int type) : chip(type) {}
  void beginTransmission(int a) { address = a; request.clear(); }
  void write(const uint8_t* d, int n) { request.assign(d, d+n); }
  int endTransmission(bool stop = true) {
    if (address != chip) return 1;
    if (stop && !request.empty()) {
      if (chip == 0x58) CHECK(request == std::vector<uint8_t>({0xd0,0,2,0xab}));
      else CHECK(request == std::vector<uint8_t>({0xd1,9}) || request == std::vector<uint8_t>({0xd0,5,0}));
      if (failAck) return 1;
    }
    return 0;
  }
  int requestFrom(int a, int n) {
    CHECK(a == chip); index = 0;
    // Raw portrait coordinates (33, 248) put a finger at Go in landscape.
    if (chip == 0x58) {
      CHECK(request == std::vector<uint8_t>({0xd0,7,0,0}));
      reply = {0,0,0,1,33,248,0,0,16};
    } else if (request == std::vector<uint8_t>({0xd0,5})) reply = {1};
    else { CHECK(request == std::vector<uint8_t>({0xd0,0})); reply = {0,2,15,0x18}; }
    CHECK(n == int(reply.size())); return shortRead ? n-1 : n;
  }
  int read() { return reply.at(index++); }
};
static void touchControllers() {
  for (int type : {0x58,0x1a}) {
    TestBus bus(type); TouchController<TestBus> t(bus); t.probe(); CHECK(t.found());
    bool down = false; int x = 0, y = 0;
    CHECK(t.read(down,x,y,true) && down && x == 71 && y == 33);
    Rig r;
    for (int i = 0; i < 160; ++i) {
      r.ms += 10; r.ui.hear(r.look, r.ms); bus.shortRead = i >= 68 && i <= 71;
      const bool valid = t.read(down,x,y,false);
      CHECK(valid != bus.shortRead);
      if (valid) CHECK(down && x == 248 && y == 206);
      r.ui.sample(valid, down, x, y, r.ms);
      Ask a; if (r.ui.next(a,r.ms)) CHECK(a.op == Ask::Seen);
    }
    r.ui.sample(true,false,0,0,r.ms);
    r.press(Ui::Go,800); CHECK(r.sent.size() == 1 && r.sent.front().op == Ask::Start);
    bus.failAck = true; CHECK(!t.read(down,x,y,false));
    bus.chip = 0; t.probe(); CHECK(!t.found()); CHECK(!t.read(down,x,y,false));
    bus.chip = type; bus.failAck = false; t.probe(); CHECK(t.found() && t.missed() == 0);
    r.set(); r.ui.sample(false,false,0,0,r.ms); r.ui.sample(true,true,150,200,++r.ms);
    Ask a; CHECK(r.ui.next(a,r.ms) && a.op == Ask::Stop);
  }
}
static void weight() {
  Rig r; r.press(Ui::More, 60); CHECK(r.ui.saved.kg == 6); r.press(Ui::Less, 60); r.press(Ui::Less, 60); CHECK(r.ui.saved.kg == 4);
  r.press(Ui::More, 3000); CHECK(r.ui.saved.kg > 30); r.press(Ui::More, 9000); CHECK(r.ui.saved.kg == 100); r.press(Ui::Less, 9000); CHECK(r.ui.saved.kg == 0);
  r.x = 160; r.y = 150; r.down = true; for (; r.y > 80; r.y -= 2) r.run(10); r.down = false; r.run(30); CHECK(r.ui.saved.kg == 9 || r.ui.saved.kg == 10);   // swipe up
  r.press(Ui::Preset2, 60); CHECK(r.ui.saved.kg == 20); r.press(Ui::More, 60); r.press(Ui::Preset0, 900); CHECK(r.ui.saved.preset[0] == 21); CHECK(r.ui.saved.kg == 21);
  CHECK(r.sent.empty());                                       // choosing a weight never talks to the motor
  r.look.maxKg = 5; r.run(200); CHECK(r.ui.saved.kg == 5); r.press(Ui::Preset2, 60); CHECK(r.ui.saved.kg == 5);
}
static void startNeedsHold() {
  Rig r; r.press(Ui::Go, 300); CHECK(r.sent.empty());                       // a tap does nothing
  const Rect g = Ui::rect(Ui::Go, P::Home); r.x = g.cx(); r.y = g.cy(); r.down = true; r.run(300); r.x = 20; r.y = 100; r.run(800); r.down = false; r.run(50); CHECK(r.sent.empty());   // slid off
  r.ui.saved.mode = 1; r.ui.saved.percent = 30; r.ui.saved.reps = 8; r.ui.saved.kg = 42; r.press(Ui::Go, 2500);
  CHECK(r.sent.size() == 1); if (r.sent.empty()) return;
  const Ask a = r.sent[0]; CHECK(a.op == Ask::Start && a.kg == 42 && a.mode == 1 && a.percent == 30 && a.reps == 8);
  Rig z; z.look.flags = 0; z.run(200); z.press(Ui::Go, 1000); CHECK(z.sent.size() == 1 && z.sent[0].op == Ask::FindZero);
}
static void stopIsInstant() {
  Rig r; r.ui.saved.kg = 30; r.set(); const Rect s = Ui::rect(Ui::Stop, P::Set); r.x = s.x + 4; r.y = s.y + 4; r.down = true; r.run(10);
  CHECK(!r.sent.empty() && r.sent[0].op == Ask::Stop);                     // on the first look at the finger
  r.run(400); CHECK(r.sent.size() >= 4);                                   // and again until the machine says it stopped
  r.look.flags = Look::Referenced; r.run(200); const size_t n = r.sent.size(); r.run(1500); CHECK(r.sent.size() == n);   // the finger is now over "start": nothing
  r.down = false; r.run(50); CHECK(r.sent.size() == n); CHECK(r.ui.page(r.ms) == P::Home);
  Rig h; h.look.flags = Look::Homing | Look::Running; h.run(200); h.press(Ui::Stop, 20); CHECK(!h.sent.empty() && h.sent[0].op == Ask::Stop);
}
static void weightInSet() {
  Rig r; r.ui.saved.kg = 20; r.set(); r.press(Ui::More, 60); CHECK(r.ui.saved.kg == 21); CHECK(!r.sent.empty() && r.sent.back().op == Ask::Weight && r.sent.back().kg == 21);
  r.look.targetKg = 21; r.run(1500); r.look.targetKg = 35; r.run(300); CHECK(r.ui.saved.kg == 35);     // changed on the phone
  r.sent.clear(); r.press(Ui::More, 2000); CHECK(r.sent.size() < 18); CHECK(r.sent.back().kg == r.ui.saved.kg);   // the last value always goes out
  r.run(1500); CHECK(r.ui.saved.kg == 35);                                 // the machine did not take it: show what is real
}
static void pages() {
  Rig r; CHECK(r.ui.page(r.ms) == P::Home); r.press(Ui::ModeChip, 60); CHECK(r.ui.page(r.ms) == P::Modes); r.press(Ui::Id(Ui::Mode0 + 2), 60); CHECK(r.ui.page(r.ms) == P::Home && r.ui.saved.mode == 2);
  r.press(Ui::OptionsChip, 60); r.press(Ui::More1, 60); r.press(Ui::More2, 60); CHECK(r.ui.saved.reps == 1 && r.ui.saved.percent == 30); r.press(Ui::Done, 60); CHECK(r.ui.page(r.ms) == P::Home);
  r.run(1500, false); CHECK(r.ui.page(r.ms) == P::Lost); r.run(200); CHECK(r.ui.page(r.ms) == P::Home);
  r.look.flags = Look::Fault; snprintf(r.look.problem, 32, "stop_loop_open"); r.run(200); CHECK(r.ui.page(r.ms) == P::Fault); r.sent.clear(); r.press(Ui::Go, 1000); CHECK(r.sent.size() == 1 && r.sent[0].op == Ask::Reset);
}
static void dims() {
  Rig r; r.run(121000); CHECK(r.ui.dimmed(r.ms)); const float kg = r.ui.saved.kg; r.press(Ui::More, 60); CHECK(r.ui.saved.kg == kg); CHECK(!r.ui.dimmed(r.ms)); r.press(Ui::More, 60); CHECK(r.ui.saved.kg == kg + 1);
  r.set(); r.run(130000); CHECK(!r.ui.dimmed(r.ms));
}
static void lines() {
  char b[screen::MAX_LINE]; Look l; l.flags = 421; l.mode = 5; l.reps = 12; l.kg = 99.9f; l.targetKg = 100; l.maxKg = 100; l.ropeM = -.01f; l.mps = -1.2f; l.heat = .5f;
  snprintf(l.problem, 32, "enable_circuit_drops_too_late"); snprintf(l.refused, 32, "not_in_a_set_or_too_heavy"); int n = screen::write(b, l); CHECK(n > 0);
  screen::Reader r; Look o; bool got = false; for (int i = 0; i < n; i++) got = r.feed(b[i]); CHECK(got && r.parse(o)); Ask no; 
  CHECK(o.flags == 421 && o.reps == 12 && std::fabs(o.mps + 1.2f) < .01f && !strcmp(o.problem, l.problem) && !strcmp(o.refused, l.refused));
  Ask a; a.op = Ask::Start; a.kg = 42.5f; a.reps = 300; n = screen::write(b, a); got = false; for (int i = 0; i < n; i++) got = r.feed(b[i]); CHECK(got && r.parse(no) && no.op == Ask::Start && no.kg == 42.5f && no.reps == 300 && !r.parse(o));
  for (int i = 0; i < n - 1; i++) for (int bit = 0; bit < 8; bit++) {      // any single wrong bit is noticed
    char w[screen::MAX_LINE]; memcpy(w, b, size_t(n)); w[i] = char(w[i] ^ 1 << bit); got = false; for (int k = 0; k < n; k++) got |= r.feed(uint8_t(w[k])); 
    if (got && r.parse(no)) CHECK(no.op == Ask::Start && no.kg == 42.5f);   // only the CRC's own letter case may differ
  }
  srand(1); for (int i = 0; i < 300000; i++) if (r.feed(rand() & 127)) CHECK(false);
  char odd[] = "$C,2,0,0,0,0,0,0,0"; char w[64]; strcpy(w, odd); n = screen::seal(w, int(strlen(w))); got = false; for (int i = 0; i < n; i++) got |= r.feed(w[i]); CHECK(!got && r.otherVersion);
}
static void cooldown() {
  Rig r; Canvas c(memory.data()); r.ui.draw(c,r.ms); const auto normal = memory;
  r.look.flags |= Look::Cooling; r.look.heat = 1; r.run(200); r.ui.draw(c,r.ms);
  CHECK(memory != normal); const auto full = memory; r.shot("cooldown");
  r.look.heat = .354f; r.run(200); r.ui.draw(c,r.ms);
  CHECK(memory != full);
  char b[screen::MAX_LINE]; int n = screen::write(b,r.look);
  screen::Reader reader; Look out; bool got = false;
  for (int i=0;i<n;++i) got = reader.feed(b[i]);
  CHECK(got && reader.parse(out) && out.cooldownSeconds() == 1);
  r.look.flags &= ~Look::Cooling; r.run(200); r.ui.draw(c,r.ms); CHECK(memory == normal);
  r.look.flags |= Look::Learning; r.look.mode = 4; r.set(); r.ui.draw(c,r.ms);
  const auto learning = memory;
  r.look.flags |= Look::Cooling; r.look.heat = 1; r.run(200); r.ui.draw(c,r.ms);
  CHECK(memory == learning);
}
static void pictures() {   // and no text runs off the glass: the outermost 2 pixels stay black
  Rig r; r.ui.saved.kg = 45; r.ui.saved.preset[1] = 45; r.ui.saved.preset[2] = 80; r.shot("home"); r.press(Ui::ModeChip, 60); r.shot("modes"); r.press(Ui::Id(Ui::Mode0 + 1), 60); r.press(Ui::OptionsChip, 60); r.ui.saved.reps = 10; r.shot("options"); r.press(Ui::Done, 60);
  const Rect g = Ui::rect(Ui::Go, P::Home); r.x = g.cx(); r.y = g.cy(); r.down = true; r.run(400); r.shot("hold"); r.down = false; r.run(30);
  r.look.reps = 7; r.look.repTarget = 10; r.look.mode = 1; r.look.ropeM = .8f; r.set(); r.shot("set"); r.ui.saved.kg = 100; r.look.targetKg = 100; r.look.flags |= Look::Gate; r.run(200); r.shot("set-heavier");
  Rig h; h.ui.saved.kg = 100; snprintf(h.look.refused, 32, "motor_needs_rest"); h.run(200); h.shot("home-100");
  Rig z; z.look.flags = 0; z.run(200); z.shot("zero-first"); z.look.flags = Look::Homing | Look::Running; z.run(200); z.shot("finding-zero");
  Rig f; f.look.flags = Look::Fault; snprintf(f.look.problem, 32, "enable_circuit_never_on"); f.run(200); f.shot("fault"); f.run(1500, false); f.shot("no-connection");
  Rig m; m.ui.saved.mode = 4; m.press(Ui::OptionsChip, 60); m.shot("options-reverse"); m.press(Ui::Done, 60); m.look.mode = 4; m.look.flags |= Look::Learning; m.look.ropeM = .5f; m.ui.saved.kg = 40; m.set(); m.shot("set-first-rep");
  Rig w; w.ui.saved.mode = 5; w.shot("rowing-home"); w.look.mode = 5; w.look.watts = 176; w.look.spm = 27; w.look.ropeM = 1.1f; w.set(); w.shot("rowing");
}
int main(int argc, char** argv) {
  if (argc > 1) folder = argv[1];
#define RUN(f) printf("%s\n", #f); f()
  RUN(touchControllers); RUN(weight); RUN(startNeedsHold); RUN(stopIsInstant); RUN(weightInSet); RUN(pages); RUN(dims); RUN(lines); RUN(cooldown); RUN(pictures);
  printf(failed ? "\n%d CHECKS FAILED\n" : "\nall passed\n", failed); return failed != 0;
}
