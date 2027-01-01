// SPDX-License-Identifier: GPL-3.0-only
// Small non-blocking Modbus RTU master: the 1 kHz safety loop never waits for the bus.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

struct SerialPort {
  virtual ~SerialPort() = default;
  virtual void write(const uint8_t* bytes, size_t n) = 0;
  virtual int read() = 0;   // -1 = nothing
};

inline uint16_t modbusCrc(const uint8_t* d, size_t n) {
  uint16_t c = 0xFFFF;
  while (n--) { c ^= *d++; for (int i = 0; i < 8; i++) c = (c & 1) ? (c >> 1) ^ 0xA001 : c >> 1; }
  return c;
}

class ModbusMaster {
public:
  enum class Result { None, Ok, Unconfirmed, Rejected };
  static constexpr uint32_t TIMEOUT_US = 20000, GAP_US = 1750;
  explicit ModbusMaster(SerialPort& p, uint8_t station = 1) : port(p), id(station) {}

  bool ready(uint32_t us) const { return !busy && uint32_t(us - idleSince) >= GAP_US; }
  void read(uint16_t reg, uint8_t count, uint32_t us) { send(0x03, reg, count, 5 + 2 * count, us); }
  void write(uint16_t reg, uint16_t value, uint32_t us) { send(0x06, reg, value, 8, us); }

  Result poll(uint32_t us) {
    if (!busy) return Result::None;
    for (int c; length < expected && (c = port.read()) >= 0;) {
      rx[length++] = uint8_t(c);
      if (length == 2 && rx[1] == (tx[1] | 0x80)) expected = 5;   // exception reply
    }
    if (length == expected) {
      const bool crc = modbusCrc(rx, length - 2) == uint16_t(rx[length - 2] | rx[length - 1] << 8);
      const bool shape = rx[0] == id && rx[1] == tx[1] &&
        (rx[1] == 0x03 ? rx[2] == length - 5 : !memcmp(rx, tx, 6));
      // Only a missing or damaged frame permits retry. A valid exception or
      // unexpected echo must never be treated as line noise.
      return finish(us, !crc ? Result::Unconfirmed : shape ? Result::Ok : Result::Rejected);
    }
    if (uint32_t(us - startedAt) > TIMEOUT_US) return finish(us, Result::Unconfirmed);
    return Result::None;
  }
  uint16_t word(int i) const { return uint16_t(rx[3 + 2 * i] << 8 | rx[4 + 2 * i]); }
  int32_t lowWordFirst32(int i) const { return int32_t(uint32_t(word(i + 1)) << 16 | word(i)); }  // C0A.06 = 0

private:
  void send(uint8_t fn, uint16_t reg, uint16_t v, int expect, uint32_t us) {
    while (port.read() >= 0) {}
    const uint8_t body[6] = {id, fn, uint8_t(reg >> 8), uint8_t(reg), uint8_t(v >> 8), uint8_t(v)};
    memcpy(tx, body, 6);
    const uint16_t crc = modbusCrc(tx, 6); tx[6] = uint8_t(crc); tx[7] = uint8_t(crc >> 8);
    port.write(tx, 8); busy = true; startedAt = us; length = 0; expected = expect;
  }
  Result finish(uint32_t us, Result result) { busy = false; idleSince = us; return result; }
  SerialPort& port; uint8_t id; bool busy = false;
  uint8_t tx[8] = {}, rx[64] = {}; int length = 0, expected = 0;
  uint32_t startedAt = 0, idleSince = 0;
};
