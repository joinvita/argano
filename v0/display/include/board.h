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

#include "touch.h"

class Touch : public TouchController<TwoWire> {
public:
  Touch() : TouchController(Wire1) {}
  void begin() {
    constexpr int RST = 2;
    pinMode(RST, OUTPUT); digitalWrite(RST, HIGH); delay(50); digitalWrite(RST, LOW); delay(100); digitalWrite(RST, HIGH); delay(500);
    Wire1.begin(1, 3, 400000); Wire1.setTimeOut(20);
    probe();
  }
};
