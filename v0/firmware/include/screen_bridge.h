// SPDX-License-Identifier: GPL-3.0-only
// Between the machine and the lines on the screen's cable.
#pragma once
#include "machine.h"
#include "screen_link.h"

inline screen::Look lookOf(const Status& s) {
  using L = screen::Look; L l;
  const bool fault = !strcmp(s.state, "fault"), arming = !strcmp(s.state, "arming"), easing = !strcmp(s.state, "easing");
  l.flags = uint16_t((s.referenced ? L::Referenced : 0) | (s.homing ? L::Homing : 0) | (s.letGo ? L::LetGo : 0) | (s.gate ? L::Gate : 0) | (s.eased ? L::Eased : 0) |
    (s.running ? L::Running : 0) | (easing ? L::Easing : 0) | (fault ? L::Fault : 0) | (arming ? L::Arming : 0) | (s.learning ? L::Learning : 0) | (s.cooldownS ? L::Cooling : 0));
  // Legacy screens still receive a valid weight set and can always STOP.
  if (s.mode == uint8_t(kinetiq::Mode::Custom)) l.flags |= L::Custom;
  if (s.mode == uint8_t(kinetiq::Mode::Damper)) l.flags |= L::Damper;
  if (s.mode >= 9 && s.mode <= 12) l.flags |= uint16_t((s.mode-8) << 13);
  l.mode = s.mode > screen::ROW ? 0 : s.mode; l.gear = s.gear; l.repTarget = s.repTarget; l.reps = uint16_t(s.reps); l.kg = s.kg; l.targetKg = s.targetKg; l.maxKg = s.maxKg;
  l.ropeM = s.posM; l.mps = s.mps; l.watts = s.watts; l.spm = s.spm; l.heat = s.heat;
  snprintf(l.problem, sizeof l.problem, "%s", s.problem ? s.problem : ""); snprintf(l.refused, sizeof l.refused, "%s", s.refused ? s.refused : "");
  return l;
}
inline Command commandOf(const screen::Ask& a) {
  static const Command::Op ops[] = {Command::Op::Stop, Command::Op::FindZero, Command::Op::Start, Command::Op::Weight, Command::Op::Reset, Command::Op::Seen};
  Command c; c.op = ops[a.op]; c.kg = a.kg; c.percent = a.percent; c.row = a.mode == screen::ROW; c.gear = a.gear; c.drag = a.drag; c.reps = a.reps;
  if (!c.row) c.mode = static_cast<kinetiq::Mode>(a.mode);
  return c;
}
