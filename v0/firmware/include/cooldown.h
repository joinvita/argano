// SPDX-License-Identifier: GPL-3.0-only
// Shared by the controller and screen. Only the controller can allow a heavy start.
#pragma once
#include <cmath>
#include <cstdint>

namespace config {
constexpr float HEAT_START = .35f;
constexpr float COOL_SECONDS = 240;  // Estimated time from full to empty at zero load.
inline uint16_t cooldownSeconds(float heat) {
  return heat > HEAT_START && heat <= 1.f ? uint16_t(std::ceil((heat - HEAT_START) * COOL_SECONDS)) : 0;
}
}
