// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algorithm>
#include <cstdint>

struct RepStats {
  float baseKg = 0, rangeM = 0, speed = 0, watts = 0, loss = 0;
};

// Count only outward motion. The first rep after walking out may be confirmed
// 10 cm into the next pull, so keep that pull separate from the previous one.
class RepTracker {
  RepStats pull, previous;
  float best = 0, high = 0;
  bool returning = false;
public:
  RepStats last;
  void sample(float position, float velocity, float newtons) {
    if (!returning && pull.speed > 0 && high-position > .04f) {
      previous = pull; pull = {}; returning = true;
    }
    if (velocity > 0) {
      pull.speed = std::max(pull.speed,velocity);
      pull.watts = std::max(pull.watts,velocity*newtons);
    }
    if (!returning) high = pull.speed > 0 ? std::max(high,position) : position;
    else if (position > high) { // partial dip followed by a longer pull
      pull.speed = std::max(pull.speed,previous.speed);
      pull.watts = std::max(pull.watts,previous.watts);
      high = position; returning = false;
    }
  }
  void finish(float range, float position, float baseKg) {
    last = returning ? previous : pull;
    last.rangeM = range; last.baseKg = baseKg;
    best = std::max(best,last.speed);
    last.loss = best > 0 ? 100*(1-last.speed/best) : 0;
    if (!returning) pull = {};
    high = position; returning = false;
  }
};
