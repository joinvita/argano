// SPDX-License-Identifier: GPL-3.0-only
#include "board.h"
#include "ui.h"
#include <Preferences.h>

constexpr int PIN_TX = 43, PIN_RX = 44, PIN_KEEP_POWER = 7;
static Panel panel; static Touch touch; static Ui ui; static Preferences store; static screen::Reader reader; static Canvas* canvas;

static void load() {
  store.begin("screen", false); Saved s;
  if (store.getBytesLength("saved") == sizeof s) store.getBytes("saved", &s, sizeof s);
  const auto kg = [](float v) { return std::isfinite(v) ? std::round(std::max(0.f, std::min(100.f, v))) : 5.f; };
  s.kg = std::min(20.f, kg(s.kg));                 // after a power cut, never wake up at a heavy weight
  for (float& p : s.preset) p = kg(p);
  if (s.mode > screen::ROW) s.mode = 0;
  s.gear = constrain(s.gear, 1, 10); s.drag = constrain(s.drag, 1, 10); s.percent = std::min<int>(100, s.percent); s.reps = std::min<int>(50, s.reps);
  ui.saved = s;
}

void setup() {
  pinMode(PIN_KEEP_POWER, OUTPUT); digitalWrite(PIN_KEEP_POWER, HIGH);
  Serial.begin(115200);
  Serial0.setRxBufferSize(1024); Serial0.begin(screen::BAUD, SERIAL_8N1, PIN_RX, PIN_TX);
  Color* memory = static_cast<Color*>(heap_caps_malloc(Canvas::W * Canvas::H * 2, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  if (!memory) { Serial.println("No memory for the picture"); delay(3000); ESP.restart(); }
  canvas = new Canvas(memory); load();
  panel.begin(); panel.flip(ui.saved.flipped); touch.begin();
  Serial.printf("Argano screen. Touch chip: %s\n", touch.found() ? "found" : "NOT FOUND");
  enableLoopWDT();                                 // if this program hangs, the board restarts. The machine does not depend on it.
}

void loop() {
  static bool down = false, flipped = ui.saved.flipped; static int x = 0, y = 0; static uint32_t drawn = 0, changed = 0, reset = 0;
  const uint32_t ms = millis();
  while (Serial0.available()) {
    screen::Look l; if (reader.feed(Serial0.read()) && reader.parse(l)) ui.hear(l, ms);
    else if (reader.otherVersion) { reader.otherVersion = false; ui.hearOtherVersion(ms); }
  }
  const bool valid = touch.read(down, x, y, flipped);
  if (touch.missed() > 100 && ms - reset > 5000) { down = false; touch.begin(); reset = millis(); }
  ui.sample(valid, down, x, y, ms);
  screen::Ask ask; char line[screen::MAX_LINE];
  if (ui.next(ask, ms)) if (const int n = screen::write(line, ask)) Serial0.write(reinterpret_cast<uint8_t*>(line), n);
  if (ui.saved.flipped != flipped && !down) { flipped = ui.saved.flipped; panel.flip(flipped); }
  if (ui.dirty) { ui.dirty = false; changed = ms | 1; }
  if (changed && ms - changed > 3000) { changed = 0; store.putBytes("saved", &ui.saved, sizeof ui.saved); }   // not on every tap: flash wears
  if (ms - drawn >= 40) { drawn = ms; ui.draw(*canvas, ms); panel.show(*canvas); panel.light(ui.dimmed(ms) ? 20 : 220); }
  delay(5);
}
