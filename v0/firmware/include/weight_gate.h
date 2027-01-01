// SPDX-License-Identifier: MIT
// "Pull into it", idea from openworkoutsystem/digital_weight_device firmware/v5h MotorControl.cpp, Copyright (c) 2024 Lunar Mass, MIT.
// A heavier setting during a set arrives only as you pull the rope out. Backing out first cancels it. Lighter is immediate.
#pragma once
#include <algorithm>

class WeightGate {
public:
  float target = 0, level = 0; bool pending = false;
  void start(float kg) { target = level = from = kg; pending = false; }
  void request(float kg, float pos) {
    if (kg <= level) { start(kg); return; }
    from = level; target = kg; pending = true; best = anchor = pos;
  }
  // true when level changed
  bool step(float pos) {
    if (!pending) return false;
    if (pos < anchor && best <= anchor) { anchor = best = pos; return false; }   // still on the way back in: begin at the bottom
    best = std::max(best, pos);
    if (best - pos > CANCEL_M && best - anchor > CANCEL_M) { start(from); return true; }
    const float next = from + (target - from) * std::min(1.f, (best - anchor) / RAMP_M);
    if (next <= level) return false;
    level = next; if (level >= target) { level = from = target; pending = false; }
    return true;
  }
private:
  static constexpr float RAMP_M = .30f, CANCEL_M = .08f;
  float from = 0, anchor = 0, best = 0;
};
