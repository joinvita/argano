// SPDX-License-Identifier: GPL-3.0-only
// Everything you change for YOUR build is here.
#pragma once
#include "control_core.h"
#include "cooldown.h"
#include <cstdint>

#ifndef COMMISSIONING_STAGE
#define COMMISSIONING_STAGE 0   // 0 locked, 1 = 5 kg, 2 = 20 kg, 3 = 45 kg, 4 = 100 kg. See v0/COMMISSIONING.md
#endif
#ifndef PAYOUT_SIGN
#define PAYOUT_SIGN 0           // +1 or -1: the sign of "counts" on the web page while you pull rope OUT by hand
#endif

// Shorten this after measuring wraps and overrun. Never extend the v0 limit.
#ifndef ROPE_TRAVEL_MM
#define ROPE_TRAVEL_MM 2350
#endif
// Only for the 5 kg test rig (v0/test-rig): how many turns lie in the SECOND layer with the rope home, such as 9.5. 0 = the machine's one-layer drum.
#ifndef SECOND_LAYER_TURNS
#define SECOND_LAYER_TURNS 0
#endif
static_assert(SECOND_LAYER_TURNS == 0 || (SECOND_LAYER_TURNS >= 1 && SECOND_LAYER_TURNS <= 11), "The rig's second layer holds 1 to 11 turns");
static_assert(SECOND_LAYER_TURNS == 0 || COMMISSIONING_STAGE <= 1, "The two-layer drum is for the 5 kg stage only");
static_assert(COMMISSIONING_STAGE >= 0 && COMMISSIONING_STAGE <= 4, "Unknown commissioning stage");
static_assert(ROPE_TRAVEL_MM >= 800 && ROPE_TRAVEL_MM <= 2350, "v0 travel must be 800..2350 mm");
namespace config {
// Mechanics
constexpr float GEAR_RATIO     = 5.0f;     // in-line planetary gearbox
constexpr float DRUM_RADIUS_M  = 0.0215f;  // bottom of the groove (20 mm) + half of a 3 mm rope, SINGLE LAYER
constexpr float SECOND_RADIUS_M = 0.0240f; // the second layer, lying in the valleys of a first one wound at 3.3 mm pitch
constexpr float LARGEST_RADIUS_M = SECOND_LAYER_TURNS > 0 ? SECOND_RADIUS_M : DRUM_RADIUS_M;
constexpr float MAX_TRAVEL_M   = ROPE_TRAVEL_MM / 1000.f;
static_assert(SECOND_LAYER_TURNS == 0 || kinetiq::rigTravelFits(DRUM_RADIUS_M, SECOND_RADIUS_M, SECOND_LAYER_TURNS, MAX_TRAVEL_M),
              "Rig travel exceeds rope capacity with retained wraps and overrun. Reduce ROPE_TRAVEL_MM.");
// A6M80-1000H2A1-M17 (drive manual, motor data table)
constexpr float MOTOR_RATED_NM = 3.18f;
constexpr int32_t COUNTS_PER_REV = 10000;  // C00.02 factory value; read back at boot
// External brake resistor. The drive allows 20 ohm or more.
constexpr uint16_t BRAKE_WATTS = 300, BRAKE_OHMS = 40;
// Speeds, at the rope
constexpr float MAX_ROPE_MPS   = 2.2f;     // faster trips. 4886 rpm at the motor, which is rated 3000 and allows 6000
constexpr float REEL_IN_MPS    = 1.2f;     // limit held by the DRIVE, so it still works if the ESP32 dies
// Close to the exit the drive's limit comes down, so a dropped handle arrives slowly: REEL_EXIT_MPS at the exit, REEL_SLOPE more per metre out.
constexpr float REEL_EXIT_MPS  = 0.3f, REEL_SLOPE = 2.5f;
// Torque the motor may use to push the rope OUT (braking a released handle). Small on purpose.
constexpr uint16_t PAYOUT_TORQUE_PERMILLE = 100;
// Does U40.31 read a believable motor temperature on your motor? If not: false, and the core holds the machine to 9 kg (20 lb).
constexpr bool MOTOR_TEMP_FITTED = true;
// Above the motor's rated torque it may only work for a while. Seconds until the drive trips (Er41.0), read by eye off figure 10-4 of its manual.
// At a trip the pull is simply gone, so Machine keeps its own, more careful count and eases the weight down first.
constexpr float OVERLOAD[][2] = {{1.15f, 300}, {1.2f, 230}, {1.3f, 80}, {1.4f, 40}, {1.5f, 30}, {1.6f, 20}, {1.8f, 14}, {2.0f, 10}, {2.5f, 5}, {3.0f, 3}, {3.5f, 2}};
constexpr float HEAT_EASE = .65f, HEAT_STOP = .85f;   // share of that time used: ease to a lasting weight / end the set
constexpr float KG_TO_LB = 2.2046226f;

inline kinetiq::Limits limits(bool motorTempFitted = MOTOR_TEMP_FITTED) {
  kinetiq::Limits l;
  constexpr float stageKg[] = {5, 5, 20, 45, 100};
  const float kg = stageKg[COMMISSIONING_STAGE];
  l.commissioned = COMMISSIONING_STAGE > 0;
  l.homingEnabled = true;
  l.payoutSign = PAYOUT_SIGN;
  l.radiusM = DRUM_RADIUS_M;
  if (SECOND_LAYER_TURNS > 0) { l.outerRadiusM = SECOND_RADIUS_M; l.outerTurns = float(SECOND_LAYER_TURNS); }
  l.maxForceLb = l.testingMaxForceLb = kg * KG_TO_LB;
  if (!motorTempFitted) l.maxForceLb = std::min(l.maxForceLb, kinetiq::Limits::UNFITTED_MAX_LB);
  l.motorThermistor = motorTempFitted;
  l.stopLoop = true;
  l.maxTorqueNm = l.maxForceLb * kinetiq::NEWTONS_PER_LB * LARGEST_RADIUS_M * 1.06f;
  l.maxTravelM = MAX_TRAVEL_M;
  l.maxSpeedMps = MAX_ROPE_MPS;
  l.minVoltage = 250; l.maxVoltage = 400;  // 230 V AC rectified is about 325 V. Check yours while lowering a load.
  l.maxMotorC = 90; l.maxFetC = 80;
  l.rampLbPerSecond = 200;                 // only rowing uses this one (it shapes its own force); Machine sets the ramp of a set
  l.quickLbPerSecond = 100;
  l.letGoStartMps = 0.9f; l.letGoEndMps = 1.5f;
  l.letGoMassKg = 12.5f;                   // rotor through 5:1 is 12.1 kg, plus gearbox, drum, handle: ESTIMATE, measure it
  l.frictionShare = 0.5f;
  l.insideZeroM = 0.04f;
  l.homeByVelocity = true; l.homeForceMaxLb = 12; l.homeSpeedMps = 0.04f; l.homeStartStillMps = 0.02f;
  l.hostTimeoutMs = 500; l.feedbackTimeoutMs = 150;
  return l;
}
} // namespace config
