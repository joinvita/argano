// SPDX-License-Identifier: GPL-3.0-only
// Counts reps and measures their range. The core counts a rep only if the rope comes back to its innermost point since the start, so a
// set that begins with rope already out counts nothing. This one looks at turnarounds: out at least 10 cm by default, then most of that back in.
// Walking out to your place first looks like the start of a long pull. Then the first rep is recognised when the second one begins.
#pragma once
#include <algorithm>
#include <cstdint>

class RepCounter {
public:
  float lastRange = 0;
  uint32_t reps = 0; float bottom = 0, top = 0;   // bottom, top: of your reps, in metres of rope. The top is averaged, so one short rep changes it by half
  void start(float pos, unsigned cm = 10) { minimum = cm / 100.f; reps = 0; lastRange = 0; low = high = trough = pos; out = false; bottom = top = 0; }
  void step(float pos) {
    if (!out) {
      low = std::min(low, pos);
      if (pos - low >= minimum) { if (reps) bottom = low; out = true; high = trough = pos; }
      return;
    }
    if (pos > high) { high = pos; trough = pos; }
    trough = std::min(trough, pos);
    if (high - pos >= .7f * (high - low)) { done(low); out = false; low = pos; }
    else if (pos - trough >= minimum && high - trough >= std::max(minimum, .5f * (top - bottom))) { done(trough); low = trough; high = trough = pos; }
  }
private:
  float minimum = .10f;
  void done(float from) { lastRange = high - from; top = reps ? (top + high) / 2 : high; bottom = from; reps++; }
  float low = 0, high = 0, trough = 0; bool out = false;
};
