// SPDX-License-Identifier: GPL-3.0-only
// The core counts a rep only if the rope comes back to its innermost point since the start, so a set that begins with rope
// already out counts nothing. This one looks at turnarounds: out at least 10 cm, then most of that back in.
#pragma once
#include <algorithm>
#include <cstdint>

class RepCounter {
public:
  uint32_t reps = 0;
  void start(float pos) { reps = 0; low = high = pos; out = false; }
  void step(float pos) {
    if (!out) {
      low = std::min(low, pos);
      if (pos - low >= .10f) { out = true; high = pos; }
    } else {
      high = std::max(high, pos);
      if (high - pos >= .7f * (high - low)) { reps++; out = false; low = pos; }
    }
  }
private:
  float low = 0, high = 0; bool out = false;
};
