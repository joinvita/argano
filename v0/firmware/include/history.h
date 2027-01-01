// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "machine.h"
#include <cstdio>

// Fixed-size events. No allocation, clock service or storage I/O in observe().
struct Record {
  uint32_t id = 0, endMs = 0, durationMs = 0, reps = 0, errors = 0;
  float peakKg = 0, peakWatts = 0, heat = 0, driveC = 0;
  uint8_t mode = 6; // 0..5 are the screen modes, 6 = fault outside a set, 7..12 phone modes
  char fault[32] = {};
  static const char* header() {
    return "id,end_uptime_ms,duration_ms,mode,reps,peak_command_kg,peak_watts,overload_pct,drive_C,bus_errors,fault\n";
  }
  bool valid() const {
    if (!id || mode > 12 || fault[31]) return false;
    for (char c : fault) {
      if (!c) break;
      if (!(c == '_' || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) return false;
    }
    return std::isfinite(peakKg) && std::isfinite(peakWatts) && std::isfinite(heat) && std::isfinite(driveC);
  }
  void csv(char (&line)[192]) const {
    static const char* names[] = {"constant","eccentric","chain","band","reverse-chain","rowing","idle","custom","damper","mountain","negative","ski","sled"};
    snprintf(line,sizeof line,"%lu,%lu,%lu,%s,%lu,%.1f,%.0f,%.0f,%.1f,%lu,%s\n",
      (unsigned long)id,(unsigned long)endMs,(unsigned long)durationMs,names[mode],
      (unsigned long)reps,peakKg,peakWatts,heat*100,driveC,(unsigned long)errors,fault);
  }
};

// Do not write flash while the drive might still be holding the previous command.
inline bool storageWindow(bool enabled, uint32_t idleMs, uint32_t axisState) {
  return !enabled && idleMs >= 400 && axisState != 8;
}

class Recorder {
  Record current;
  bool active = false, faulted = false;
  uint32_t start = 0;
public:
  bool observe(const Status& s, const char* fault, uint32_t ms, Record& out) {
    const bool newFault = fault && !faulted;
    faulted = fault != nullptr;
    if (s.running && !s.homing) {
      if (!active) { current = {}; current.mode = s.mode; start = ms; active = true; }
      current.peakKg = std::max(current.peakKg, s.kg);
      current.peakWatts = std::max(current.peakWatts, s.rowing ? s.watts : s.lastRep.watts);
      current.reps = s.reps;
      return false;
    }
    if (!active && !newFault) return false;
    out = active ? current : Record{};
    if (active) { out.durationMs = ms - start; out.reps = s.reps; }
    out.endMs = ms; out.heat = s.heat; out.driveC = s.driveC; out.errors = s.busErrors;
    if (fault) snprintf(out.fault,sizeof out.fault,"%s",fault);
    active = false;
    return true;
  }
};

// Store each slot as a separate versioned NVS key. Recover order from record IDs.
class History {
public:
  static constexpr unsigned capacity = 32;
  uint32_t newest = 0;
  Record slots[capacity];
  void restore(unsigned slot, const Record& r) {
    if (r.valid() && r.id % capacity == slot) {
      slots[slot] = r;
      newest = std::max(newest,r.id);
    }
  }
  void append(Record& r) { r.id = ++newest; slots[r.id % capacity] = r; }
  bool get(unsigned age, Record& out) const {
    if (age >= capacity || age >= newest) return false;
    const auto& r = slots[(newest-age) % capacity];
    if (r.id != newest-age) return false;
    out = r; return true;
  }
};
