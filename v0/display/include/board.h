// SPDX-License-Identifier: GPL-3.0-only
// Waveshare ESP32-S3-Touch-LCD-2.8: ST7789 picture over SPI, and its touch chip. Boards sold until mid 2026 have a CST328, later ones a CST3530.
// Both are tried at start. Register values come from the makers' public examples and ESPHome's drivers; nothing was copied.
#pragma once
#include "canvas.h"
#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <esp_rom_crc.h>

class Panel {
public:
  void begin() {
    pinMode(CS, OUTPUT); digitalWrite(CS, HIGH); pinMode(DC, OUTPUT); pinMode(RST, OUTPUT);
    ledcSetup(0, 20000, 8); ledcAttachPin(LIGHT, 0); light(0);
    digitalWrite(RST, HIGH); delay(10); digitalWrite(RST, LOW); delay(20); digitalWrite(RST, HIGH); delay(120);
    spi.begin(40, -1, 45, -1);
    command(0x11); delay(120);                       // wake up
    command(0x3A, 0x55); command(0x21);              // 16 bits a pixel; this glass needs "inverted" colours
    flip(false); command(0x13); command(0x29);
  }
  void light(uint8_t level) { ledcWrite(0, level); }
  void flip(bool upsideDown) { command(0x36, upsideDown ? 0xA0 : 0x60); memset(known, 0, sizeof known); first = true; }   // landscape
  // Sends only the strips that changed.
  void show(const Canvas& c) {
    for (int i = 0; i < STRIPS; i++) {
      const Color* from = c.px + i * ROWS * Canvas::W; const uint32_t sum = esp_rom_crc32_le(0, reinterpret_cast<const uint8_t*>(from), ROWS * Canvas::W * 2);
      if (!first && sum == known[i]) continue;
      known[i] = sum; const int y0 = i * ROWS, y1 = y0 + ROWS - 1;
      const uint8_t xs[] = {0, 0, uint8_t((Canvas::W - 1) >> 8), uint8_t(Canvas::W - 1)}, ys[] = {0, uint8_t(y0), 0, uint8_t(y1)};
      command(0x2A, xs, 4); command(0x2B, ys, 4); command(0x2C, nullptr, 0);
      open(true); spi.writePixels(from, ROWS * Canvas::W * 2); close();
    }
    first = false;
  }
private:
  static constexpr int CS = 42, DC = 41, RST = 39, LIGHT = 5, ROWS = 8, STRIPS = Canvas::H / ROWS;
  SPIClass spi{FSPI}; uint32_t known[STRIPS] = {}; bool first = true;
  void open(bool data) { spi.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE0)); digitalWrite(DC, data); digitalWrite(CS, LOW); }
  void close() { digitalWrite(CS, HIGH); spi.endTransaction(); }
  void command(uint8_t c, const uint8_t* d = nullptr, int n = 0) { open(false); spi.write(c); if (n) { digitalWrite(DC, HIGH); spi.writeBytes(d, n); } close(); }
  void command(uint8_t c, uint8_t d) { command(c, &d, 1); }
};

class Touch {
public:
  bool found() const { return chip != 0; }
  void begin() {
    pinMode(RST, OUTPUT); digitalWrite(RST, HIGH); delay(50); digitalWrite(RST, LOW); delay(100); digitalWrite(RST, HIGH); delay(500);
    Wire1.begin(1, 3, 400000); Wire1.setTimeOut(20);
    for (uint8_t a : {uint8_t(0x58), uint8_t(0x1A)}) { Wire1.beginTransmission(a); if (Wire1.endTransmission() == 0) { chip = a; break; } }
    if (chip == 0x1A) { const uint8_t normal[] = {0xD1, 0x09}; send(normal, 2); }
    misses = 0;
  }
  // False when the chip did not answer. x, y as on the picture.
  bool read(bool& down, int& x, int& y, bool upsideDown) {
    int px = 0, py = 0; bool d = false; const bool ok = chip == 0x58 ? new3530(d, px, py) : chip == 0x1A && old328(d, px, py);
    if (!ok) { if (++misses > 5) down = false; return false; }   // a lost reading or two does not count as lifting the finger
    misses = 0; down = d; if (!d) return true;
    x = constrain(py, 0, Canvas::W - 1); y = constrain(Canvas::H - 1 - px, 0, Canvas::H - 1);
    if (upsideDown) { x = Canvas::W - 1 - x; y = Canvas::H - 1 - y; }
    return true;
  }
  int missed() const { return misses; }
private:
  static constexpr int RST = 2; uint8_t chip = 0; int misses = 0;
  bool send(const uint8_t* d, int n, bool stop = true) { Wire1.beginTransmission(chip); Wire1.write(d, n); return Wire1.endTransmission(stop) == 0; }
  bool get(const uint8_t* reg, int n, uint8_t* b, int count) {
    if (!send(reg, n, false) || Wire1.requestFrom(int(chip), count) != count) return false;
    for (int i = 0; i < count; i++) b[i] = uint8_t(Wire1.read());
    return true;
  }
  bool old328(bool& d, int& x, int& y) {
    const uint8_t count[] = {0xD0, 0x05}, points[] = {0xD0, 0x00}, clear[] = {0xD0, 0x05, 0}; uint8_t b[4];
    if (!get(count, 2, b, 1)) return false;
    d = (b[0] & 15) > 0 && (b[0] & 15) <= 5; if (d) { if (!get(points, 2, b, 4)) return false; x = b[1] << 4 | b[3] >> 4; y = b[2] << 4 | (b[3] & 15); }
    send(clear, 3); return true;
  }
  bool new3530(bool& d, int& x, int& y) {
    const uint8_t reg[] = {0xD0, 0x07, 0, 0}, end[] = {0xD0, 0, 0x02, 0xAB}; uint8_t b[9];
    if (!get(reg, 4, b, 9)) return false;
    d = (b[3] & 15) > 0 && (b[8] & 0xF0); if (d) { x = (b[7] & 15) << 8 | b[4]; y = (b[7] & 0xF0) << 4 | b[5]; }
    send(end, 4); return true;
  }
};
