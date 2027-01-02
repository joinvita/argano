// SPDX-License-Identifier: GPL-3.0-only
// StepperOnline A6-RS servo drive in torque mode. Register facts are from the maker's "A6-RS series servo drive manual".
// Three things about this drive decide the design:
//  * It has no setting that stops the motor when Modbus goes quiet: it would keep the last torque for ever.
//    So the motor is enabled ONLY through terminal DI5 (S-ON), held on by a pulse pump the control loop must keep feeding.
//  * It saves every Modbus write to its flash unless C0A.05 = 0. At 50 torque writes a second that matters.
//  * It can limit speed by itself in torque mode, per direction, and change that while running.
#pragma once
#include "control_core.h"
#include "machine_config.h"
#include "modbus_rtu.h"

class A6Drive {
public:
  enum class Phase { Configure, SelfTestOn, SelfTestOff, Ready };
  Phase phase = Phase::Configure;
  const char* problem = "drive_not_answering";
  int32_t counts = 0; int16_t rpm = 0, torquePermille = 0; float loadPercent = 0;
  uint32_t busErrors = 0;

  A6Drive(SerialPort& p, kinetiq::Feedback& f, const kinetiq::Limits& l) : bus(p), fb(f), lim(l) {}

  // On a two-layer drum the reel-in limits use the larger radius, so the inner layer only ever reels in slower than asked.
  static uint16_t ropeRpm(float mps, float radiusM = config::LARGEST_RADIUS_M) {
    return uint16_t(std::lround(mps / (kinetiq::PI2 * radiusM) * 60 * config::GEAR_RATIO));
  }
  static float permille(float drumNm) { return drumNm / config::GEAR_RATIO / config::MOTOR_RATED_NM * 1000; }

  // What the control loop wants. Torque is at the drum. reelMps = how fast the drive may let the motor reel in.
  // keepPull: change the limit in mid-set without dropping the pull. Without it, a raised limit waits for zero torque.
  void command(float drumNm, float reelMps, bool keep = false) { wantTorque = drumNm; wantReel = ropeRpm(reelMps); keepPull = keep; }
  bool wantsPump() const { return phase == Phase::SelfTestOn; }
  bool torqueIsZero() const { return !needZero && !retryPending && job != Job::RetryTorque && sentTorque == 0; }
  const char* writeFault() const {
    if (reelUnknown) return "reel_limit_write_failed";
    return needZero ? "torque_write_failed" : nullptr;
  }

  // Called after this tick's STOP, fault, feedback and release checks. A retry
  // may reduce the command, but must never increase it or reverse its sign.
  void serviceRetry(uint32_t us, bool allowPull) {
    if (!retryPending || !bus.ready(us)) return;
    retryPending = false;
    const int old = int16_t(writing);
    const int current = allowPull ? int(std::lround(permille(wantTorque))) : 0;
    const int safe = old > 0 ? std::max(0, std::min(old,current)) : std::min(0, std::max(old,current));
    job = Job::RetryTorque;
    writing = uint16_t(safe);
    bus.write(0x0341, writing, us);
  }

  void poll(uint32_t us, uint32_t ms) {
    const auto r = bus.poll(us);
    if (r == ModbusMaster::Result::Ok) { lastOk = ms; failures = 0; accept(ms); }
    else if (r != ModbusMaster::Result::None) {
      busErrors++;
      // Reserve the next RTU slot. No other transaction can reset this budget.
      if (r == ModbusMaster::Result::Unconfirmed && job == Job::Torque &&
          phase == Phase::Ready && !needZero && !reelUnknown && keepPull && writing) {
        retryPending = true;
        return;
      }
      // A timeout can mean the write took effect but its reply was lost.
      // Other successful reads cannot prove either actuator register is safe.
      if (job == Job::Torque || job == Job::RetryTorque || job == Job::ReelLimit) needZero = true;
      if (job == Job::ReelLimit) reelUnknown = true;
      if (++failures >= 5) restart("drive_not_answering");
    }
    selfTest(ms);
    if (!retryPending && bus.ready(us)) next(us);
  }

private:
  struct Setting { uint16_t reg, value; };
  enum class Job { None, WriteSetting, CheckSetting, CheckCounts, Motion, Position, Status, Power, Temperature, Torque, RetryTorque, ReelLimit };
  static constexpr int SETTINGS = 17;

  Setting setting(int i) const {
    const bool reelPositive = lim.payoutSign < 0;
    const uint16_t pull = uint16_t(std::min(3500.f, std::ceil(permille(lim.maxTorqueNm)))), push = config::PAYOUT_TORQUE_PERMILLE;
    const uint16_t fast = uint16_t(ropeRpm(config::MAX_ROPE_MPS, config::DRUM_RADIUS_M) + 200), reel = ropeRpm(config::REEL_IN_MPS);
    const Setting all[SETTINGS] = {
      {0x0411, 0},                            // DI5 logic "normally open": an unwired DI5 is OFF. Undoes the software-enable trick.
      {0x0A05, 0},                            // from here on, nothing is written to flash
      {0x0341, 0},                            // torque 0
      {0x0410, 1},                            // DI5 = S-ON
      {0x0000, 2},                            // torque mode
      {0x0340, 0}, {0x0342, 0},               // torque reference and limits come from the registers
      {0x0343, reelPositive ? pull : push},   // torque limits: strong only in the reel-in direction
      {0x0344, reelPositive ? push : pull},
      {0x0347, reelPositive ? reel : fast},   // speed limits in torque mode
      {0x0348, reelPositive ? fast : reel},
      {0x0500, 0},                            // S-ON off = coast. Nothing holds or drives the rope.
      {0x0603, uint16_t(ropeRpm(config::MAX_ROPE_MPS, config::DRUM_RADIUS_M) + 600)},   // the drive's own overspeed trip
      {0x0010, 1}, {0x0011, config::BRAKE_WATTS}, {0x0012, config::BRAKE_OHMS},   // external brake resistor: see v0/WIRING.md
      {0x0620, 0},                            // "out of control" trip off: a hand pulling the motor backwards is normal here
    };
    return all[i];
  }
  void restart(const char* why) { phase = Phase::Configure; step = 0; problem = why; failures = 0; sentTorque = 0; sentReel = 0; }

  void next(uint32_t us) {
    if (phase == Phase::Configure) {
      if (step >= 2 * SETTINGS) { job = Job::CheckCounts; bus.read(0x0002, 2, us); }
      else if (step % 2 == 0) { const auto s = setting(step / 2); job = Job::WriteSetting; bus.write(s.reg, s.value, us); }
      else { job = Job::CheckSetting; bus.read(setting(step / 2).reg, 1, us); }
      return;
    }
    switch (turn) {
      case 0: turn = 1; job = Job::Motion; bus.read(0x4001, 3, us); return;       // speed, torque reference, torque feedback
      case 1: turn = 2; job = Job::Position; bus.read(0x4016, 2, us); return;
      case 2: {
        turn = 3;
        // Retry zero until acknowledged, then restore any uncertain limit.
        if (needZero) { job = Job::Torque; writing = 0; bus.write(0x0341, 0, us); return; }
        // Raising the reel-in speed limit waits for zero torque; torque waits for a lowered limit. So Find zero is never fast.
        // In a set (keepPull) the limit only follows the rope near the exit: limit and torque then take turns, and the pull stays.
        const bool limitDiffers = reelUnknown || wantReel != sentReel, takeTurns = keepPull && !limitLast;
        limitLast = false;
        const int16_t t = limitDiffers && !keepPull ? 0 : int16_t(std::lround(permille(wantTorque)));
        if (limitDiffers && (sentTorque == 0 || takeTurns)) {
          limitLast = true;
          job = Job::ReelLimit; writing = wantReel; bus.write(lim.payoutSign < 0 ? 0x0347 : 0x0348, wantReel, us); return;
        }
        job = Job::Torque; writing = uint16_t(t); bus.write(0x0341, uint16_t(t), us); return;
      }
      default: turn = 0;
        switch (slow++ % 4) {
          case 0: case 2: job = Job::Status; bus.read(0x410A, 1, us); return;
          case 1: job = Job::Power; bus.read(0x4006, 2, us); return;
          default: job = Job::Temperature; bus.read(0x4030, lim.motorThermistor ? 2 : 1, us); return;
        }
    }
  }

  void accept(uint32_t ms) {
    const float turn1 = float(config::COUNTS_PER_REV) * config::GEAR_RATIO;
    switch (job) {
      case Job::WriteSetting: step++; break;
      case Job::CheckSetting:
        if (bus.word(0) == setting(step / 2).value) step++;
        else { problem = "drive_setting_refused"; step--; }
        break;
      case Job::CheckCounts:
        if (bus.lowWordFirst32(0) != config::COUNTS_PER_REV) { problem = "drive_counts_per_rev"; break; }
        phase = Phase::SelfTestOn; problem = "enable_self_test"; testAt = ms; turn = slow = 0;
        needZero = reelUnknown = false;  // configuration read back both registers
        sentTorque = 0; sentReel = ropeRpm(config::REEL_IN_MPS); haveOrigin = false;
        break;
      case Job::Motion:
        rpm = int16_t(bus.word(0)); torquePermille = int16_t(bus.word(2));
        fb.turnsPerSecond = rpm / 60.f / config::GEAR_RATIO;
        fb.torqueEstimate = torquePermille / 1000.f * config::MOTOR_RATED_NM * config::GEAR_RATIO;
        fb.torqueAt = ms; fb.seenTorque = true; break;
      case Job::Position:
        counts = bus.lowWordFirst32(0);
        if (!haveOrigin) { origin = counts; haveOrigin = true; }
        fb.turns = float(int32_t(uint32_t(counts) - uint32_t(origin))) / turn1; fb.encoderAt = ms; fb.seenEncoder = true; break;
      case Job::Status: {
        const uint16_t s = bus.word(0);
        fb.axisState = s == 2 ? 8 : s == 1 ? 1 : 0;      // the core's names: 8 = running, 1 = idle
        fb.activeErrors = s == 3; fb.heartbeatAt = fb.errorAt = ms; fb.seenHeartbeat = fb.seenError = true; break;
      }
      case Job::Power:
        fb.voltage = bus.word(0) / 10.f; loadPercent = bus.word(1) / 10.f; fb.busAt = ms; fb.seenBus = true; break;
      case Job::Temperature:
        fb.fetC = int16_t(bus.word(0)) / 10.f; fb.motorC = lim.motorThermistor ? int16_t(bus.word(1)) / 10.f : 0; fb.tempAt = ms; fb.seenTemp = true;
        fb.motorThermistorEnabled = fb.motorC > 2 && fb.motorC < 150; fb.thermistorEnableAt = ms; break;
      case Job::Torque: case Job::RetryTorque: job = Job::None; sentTorque = int16_t(writing); if (!sentTorque) needZero = false; break;
      case Job::ReelLimit: sentReel = writing; reelUnknown = false; break;
      case Job::None: break;
    }
    if (phase == Phase::Ready) {   // the core's drive checks: settings verified, enable circuit proven to drop out
      fb.versionOk = fb.watchdogEnabled = true;
      fb.versionAt = fb.watchdogEnableAt = fb.watchdogTimeoutAt = ms; fb.watchdogSeconds = dropSeconds;
    } else fb.versionOk = fb.watchdogEnabled = false;
  }

  // At every boot, with zero torque: feed the pump, see the drive run, stop feeding, see it drop out by itself.
  void selfTest(uint32_t ms) {
    const bool fresh = fb.seenHeartbeat && int32_t(fb.heartbeatAt - testAt) > 0;
    if (phase == Phase::SelfTestOn) {
      if (fresh && fb.axisState == 8 && ms - testAt > 300) { phase = Phase::SelfTestOff; testAt = ms; }
      else if (ms - testAt > 2000) restart("enable_circuit_never_on");   // also: E-stop pressed
    } else if (phase == Phase::SelfTestOff) {
      if (fresh && fb.axisState == 1) {
        dropSeconds = std::max(.05f, (ms - testAt) / 1000.f);            // polling adds to it, so this reads high, never low
        if (dropSeconds > .3f) restart("enable_circuit_drops_too_late");
        else { phase = Phase::Ready; problem = nullptr; }
      } else if (ms - testAt > 500) restart("enable_circuit_stuck_on");
    }
  }

  ModbusMaster bus; kinetiq::Feedback& fb; const kinetiq::Limits& lim;
  Job job = Job::None; int step = 0, turn = 0, failures = 0; unsigned slow = 0;
  bool retryPending = false, needZero = false, reelUnknown = false;
  float wantTorque = 0, dropSeconds = 0; uint16_t wantReel = 0, sentReel = 0, writing = 0; int16_t sentTorque = 0;
  int32_t origin = 0; bool haveOrigin = false, keepPull = false, limitLast = false; uint32_t testAt = 0, lastOk = 0;
};
