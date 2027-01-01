// SPDX-License-Identifier: GPL-3.0-only
// The cable between the machine's ESP32 and the screen's ESP32: lines of text, 115200 baud, each with a CRC. Both programs include this file.
//   machine to screen, 10 times a second:  $S,<version>,...*CRC
//   screen to machine, on a touch and 5 times a second:  $C,<version>,...*CRC
// A line that is cut, garbled, too long or from another version is dropped, never guessed at.
#pragma once
#include "modbus_rtu.h"
#include "cooldown.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace screen {
constexpr int VERSION = 1, BAUD = 115200, MAX_LINE = 200;
constexpr uint8_t ROW = 5;   // modes 0-4 are kinetiq::Mode, 5 is rowing

struct Look {                // what the screen knows about the machine
  enum : uint16_t { Referenced = 1, Homing = 2, LetGo = 4, Gate = 8, Eased = 16, Running = 32, Easing = 64, Fault = 128, Arming = 256, Learning = 512, Cooling = 1024, Custom = 2048, Damper = 4096 };
  uint16_t flags = 0; uint8_t mode = 0, gear = 5; uint16_t repTarget = 0, reps = 0;
  float kg = 0, targetKg = 0, maxKg = 0, ropeM = 0, mps = 0, watts = 0, spm = 0, heat = 0;
  char problem[32] = "", refused[32] = "";
  bool is(uint16_t f) const { return flags & f; }
  uint16_t cooldownSeconds() const {
    if (!is(Cooling)) return 0;
    const auto seconds = config::cooldownSeconds(heat);
    return seconds ? seconds : 1;  // Heat can round down to HEAT_START on the wire.
  }
  bool running() const { return is(Running) && !is(Homing); }
  bool busy() const { return flags & (Running | Homing | Easing | Arming); }
};
struct Ask {                 // what the screen asks for. The machine checks every value again.
  enum Op : uint8_t { Stop, FindZero, Start, Weight, Reset, Seen, OPS } op = Seen;
  float kg = 0; uint8_t mode = 0, percent = 25, gear = 5, drag = 3; uint16_t reps = 0;
};

inline int seal(char* line, int n) {   // adds "*CRC\n"
  const uint16_t c = modbusCrc(reinterpret_cast<const uint8_t*>(line), size_t(n));
  return n + snprintf(line + n, 8, "*%04X\n", c);
}
inline int write(char (&b)[MAX_LINE], const Look& l) {
  const int n = snprintf(b, sizeof b - 8, "$S,%d,%u,%u,%u,%u,%u,%.1f,%.1f,%.1f,%.2f,%.2f,%.0f,%.1f,%.5f,%.31s,%.31s", VERSION, l.flags, l.mode, l.gear,
    l.repTarget, l.reps, l.kg, l.targetKg, l.maxKg, l.ropeM, l.mps, l.watts, l.spm, l.heat, l.problem, l.refused);
  return n < 0 || n >= int(sizeof b) - 8 ? 0 : seal(b, n);
}
inline int write(char (&b)[MAX_LINE], const Ask& a) {
  const int n = snprintf(b, sizeof b - 8, "$C,%d,%u,%.1f,%u,%u,%u,%u,%u", VERSION, a.op, a.kg, a.mode, a.percent, a.gear, a.drag, a.reps);
  return n < 0 || n >= int(sizeof b) - 8 ? 0 : seal(b, n);
}

class Reader {
public:
  // Feed every byte. True when a whole, intact line of this version is in: then read it with the matching parse().
  bool feed(int c) {
    if (c == '$') { n = 0; on = true; }
    if (!on) return false;
    if (c == '\n') { on = false; b[n] = 0; return check(); }
    if (c < 32 || c > 126 || n >= MAX_LINE - 1) { on = false; return false; }
    b[n++] = char(c); return false;
  }
  bool parse(Look& out) {
    Look l; double v[14];
    if (b[1] != 'S' || !numbers(v, 13)) return false;
    l.flags = uint16_t(v[0]); l.mode = uint8_t(v[1]); l.gear = uint8_t(v[2]); l.repTarget = uint16_t(v[3]); l.reps = uint16_t(v[4]);
    l.kg = float(v[5]); l.targetKg = float(v[6]); l.maxKg = float(v[7]); l.ropeM = float(v[8]); l.mps = float(v[9]); l.watts = float(v[10]);
    l.spm = float(v[11]); l.heat = float(v[12]);
    if (*p != ',' || l.mode > ROW) return false;
    const char* comma = strchr(p + 1, ','); if (!comma) return false;
    snprintf(l.problem, sizeof l.problem, "%.*s", int(comma - p - 1), p + 1); snprintf(l.refused, sizeof l.refused, "%.31s", comma + 1);
    out = l; return true;
  }
  bool parse(Ask& out) {
    double v[7];
    if (b[1] != 'C' || !numbers(v, 7) || *p || v[0] >= Ask::OPS || v[2] > ROW || v[3] > 255 || v[4] > 255 || v[5] > 255 || v[6] > 65535) return false;
    out.op = Ask::Op(int(v[0])); out.kg = float(v[1]); out.mode = uint8_t(v[2]); out.percent = uint8_t(v[3]); out.gear = uint8_t(v[4]);
    out.drag = uint8_t(v[5]); out.reps = uint16_t(v[6]); return true;
  }
private:
  bool check() {
    if (n < 8 || b[n - 5] != '*') return false;
    const long got = strtol(b + n - 4, nullptr, 16); b[n -= 5] = 0;
    if (got != modbusCrc(reinterpret_cast<const uint8_t*>(b), size_t(n)) || b[2] != ',') return false;
    char* end; const long version = strtol(b + 3, &end, 10); p = end; otherVersion = version != VERSION; return !otherVersion;
  }
  bool numbers(double* v, int count) {
    for (int i = 0; i < count; i++) {
      if (*p != ',') return false;
      char* end; v[i] = strtod(p + 1, &end); if (end == p + 1 || !std::isfinite(v[i]) || (v[i] < 0 && i != 8 && i != 9) || v[i] > 1e6) return false;
      p = end;
    }
    return true;
  }
  char b[MAX_LINE] = ""; const char* p = b; int n = 0; bool on = false;
public:
  bool otherVersion = false;
};
}  // namespace screen
