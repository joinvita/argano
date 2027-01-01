// SPDX-License-Identifier: MIT
// Rowing flywheel, from openworkoutsystem/digital_weight_device firmware/v5h (commit b646225), Copyright (c) 2024 Lunar Mass, MIT:
// see LICENSES/MIT-openworkoutsystem.txt. Rewritten in SI units at the rope; constants converted with that machine's own notes
// (about 0.30 m of strap a turn, about 22 N per Nm), so treat them as a starting point to tune.
#pragma once
#include <algorithm>

class RowMode {
public:
  float wheelMps = 0, watts = 0, strokesPerMinute = 0; int gear = 5, drag = 3;
  void reset() { wheelMps = smooth = watts = strokesPerMinute = joules = sinceStroke = 0; driving = counted = false; }
  // v > 0 = pulling out. Returns the pull in newtons.
  float step(float dt, float pos, float v) {
    sinceStroke += dt;
    const bool engaged = v > 0 && v > wheelMps + (driving ? -.045f : .075f);
    float f = RETURN_N;
    if (engaged) {
      const float over = std::max(0.f, v - wheelMps);
      f = std::min(MAX_N, (.4f + .12f * gear) * COUPLING * over + RETURN_N);
      wheelMps += COUPLING * over / WHEEL_KG * dt;
    }
    wheelMps = std::max(0.f, wheelMps - DRAG * drag * wheelMps * wheelMps / WHEEL_KG * dt);
    smooth = f >= smooth ? f : smooth + (f - smooth) * std::min(1.f, dt / .15f);   // instant catch, soft release
    if (engaged && !driving) {
      if (counted && sinceStroke > .8f && sinceStroke < 20) {
        const float w = joules / sinceStroke, s = 60 / sinceStroke;
        watts = watts > 0 ? .6f * watts + .4f * w : w;
        strokesPerMinute = strokesPerMinute > 0 ? .6f * strokesPerMinute + .4f * s : s;
      }
      counted = true; sinceStroke = joules = 0;
    }
    driving = engaged;
    // Added here: nothing at the exit, and no pull on a rope that is flying in.
    const float out = smooth * std::clamp(pos / .10f, 0.f, 1.f) * std::clamp((1.5f + v) / .6f, 0.f, 1.f);
    if (v > 0) joules += out * v * dt;
    return out;
  }
private:
  static constexpr float COUPLING = 185, WHEEL_KG = 370, DRAG = 37, RETURN_N = 13, MAX_N = 220;
  float smooth = 0, joules = 0, sinceStroke = 0; bool driving = false, counted = false;
};
