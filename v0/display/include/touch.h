// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "canvas.h"

// Shared register transactions for the real I2C bus and the native simulator.
template<class Bus>
class TouchController {
public:
  bool found() const { return chip != 0; }
  explicit TouchController(Bus& bus) : bus(bus) {}
  void probe() {
    chip = 0;
    for (uint8_t a : {uint8_t(0x58), uint8_t(0x1A)}) { bus.beginTransmission(a); if (bus.endTransmission() == 0) { chip = a; break; } }
    if (chip == 0x1A) { const uint8_t normal[] = {0xD1, 0x09}; if (!send(normal, 2)) chip = 0; }
    misses = 0;
  }
  // False when the chip did not answer. x, y as on the picture.
  bool read(bool& down, int& x, int& y, bool upsideDown) {
    int px = 0, py = 0; bool d = false; const bool ok = chip == 0x58 ? new3530(d, px, py) : chip == 0x1A && old328(d, px, py);
    if (!ok || (d && (px >= Canvas::H || py >= Canvas::W))) {
      ++misses; down = false; return false;
    }
    misses = 0; down = d; if (!d) return true;
    x = py; y = Canvas::H - 1 - px;
    if (upsideDown) { x = Canvas::W - 1 - x; y = Canvas::H - 1 - y; }
    return true;
  }
  int missed() const { return misses; }
private:
  Bus& bus; uint8_t chip = 0; int misses = 0;
  bool send(const uint8_t* d, int n, bool stop = true) { bus.beginTransmission(chip); bus.write(d, n); return bus.endTransmission(stop) == 0; }
  bool get(const uint8_t* reg, int n, uint8_t* b, int count) {
    if (!send(reg, n, false) || bus.requestFrom(int(chip), count) != count) return false;
    for (int i = 0; i < count; i++) b[i] = uint8_t(bus.read());
    return true;
  }
  bool old328(bool& d, int& x, int& y) {
    const uint8_t count[] = {0xD0, 0x05}, points[] = {0xD0, 0x00}, clear[] = {0xD0, 0x05, 0}; uint8_t b[4];
    if (!get(count, 2, b, 1)) return false;
    d = (b[0] & 15) > 0 && (b[0] & 15) <= 5; if (d) { if (!get(points, 2, b, 4)) return false; x = b[1] << 4 | b[3] >> 4; y = b[2] << 4 | (b[3] & 15); }
    return send(clear, 3);
  }
  bool new3530(bool& d, int& x, int& y) {
    const uint8_t reg[] = {0xD0, 0x07, 0, 0}, end[] = {0xD0, 0, 0x02, 0xAB}; uint8_t b[9];
    if (!get(reg, 4, b, 9)) return false;
    d = (b[3] & 15) > 0 && (b[8] & 0xF0); if (d) { x = (b[7] & 15) << 8 | b[4]; y = (b[7] & 0xF0) << 4 | b[5]; }
    return send(end, 4);
  }
};
