// SPDX-License-Identifier: GPL-3.0-only
// The whole machine without any ESP32 code, so the tests run exactly what the board runs.
#pragma once
#include "a6_drive.h"
#include "rep_counter.h"
#include "rep_stats.h"
#include "row_mode.h"
#include "weight_gate.h"

struct Hal : SerialPort {
  virtual void pumpEdge() = 0;      // one edge on the enable pump; no edges for about 0.1 s = motor off
  virtual bool stopClosed() = 0;    // second contact of the emergency stop
};

struct Command {
  enum class Op : uint8_t { Stop, FindZero, Start, Weight, Reset, Seen } op = Op::Seen;
  float kg = 0, percent = 25;
  kinetiq::Curve curve, back;
  bool split = false;
  uint8_t peak = 50, minCm = 10;
  uint16_t distanceGoal = 0, secondsGoal = 0;
  kinetiq::Mode mode = kinetiq::Mode::Standard;
  bool row = false; uint8_t gear = 5, drag = 3; uint16_t reps = 0;
};

struct Status {
  const char* state = ""; const char* problem = nullptr; const char* refused = nullptr;
  bool referenced = false, homing = false, rowing = false, letGo = false, gate = false, eased = false, learning = false;   // learning: the first rep is measuring your range
  float distance = 0;
  uint32_t elapsedMs = 0;
  uint16_t distanceGoal = 0, secondsGoal = 0;
  RepStats lastRep;
  uint32_t setId = 0;
  uint16_t cooldownS = 0;
  float heat = 0, kg = 0, targetKg = 0, maxKg = 0, posM = 0, mps = 0, watts = 0, spm = 0, volts = 0, driveC = 0, motorC = 0, loadPercent = 0;
  int32_t counts = 0; uint32_t reps = 0, busErrors = 0;
  uint8_t mode = 0, gear = 5; uint16_t repTarget = 0; bool running = false;   // what the current set was started with
};

class Machine {
public:
  kinetiq::Controller core; A6Drive drive; RowMode row; WeightGate gate;
  explicit Machine(Hal& h, kinetiq::Limits l = config::limits()) : core(l), drive(h, core.feedback, core.limits), hal(h) {}

  void command(const Command& c, uint32_t ms) {
    using Op = Command::Op;
    seenAt = ms;
    if (c.op == Op::Seen) return;          // the phone and the screen both send these: they must not wipe each other's answers
    refused = nullptr; refusedAt = ms;
    switch (c.op) {
      case Op::Seen: return;
      case Op::Stop: core.stop(); return;                    // tick() eases the pull off
      case Op::Reset:
        if (drive.writeFault() || !core.reset(ms, hal.stopClosed())) refused = why(ms);
        return;
      case Op::FindZero:
        if (easing || drive.writeFault() || !core.beginHome(ms, hal.stopClosed())) refused = why(ms);
        rowing = false; return;
      case Op::Weight:
        if (core.state != kinetiq::State::Running || core.homing || rowing || !okKg(c.kg)) { refused = "not_in_a_set_or_too_heavy"; return; }
        if (c.kg > gate.level && needsRest(c.kg, core.profile)) { refused = "motor_needs_rest"; return; }
        gate.request(c.kg, core.positionM); if (!gate.pending) setLevel(gate.level); return;
      case Op::Start: {
        if (easing || core.active()) { refused = "busy"; return; }
        if (c.row ? (c.gear < 1 || c.gear > 10 || c.drag < 1 || c.drag > 10) : !okKg(c.kg)) { refused = "bad_setting"; return; }
        kinetiq::Profile p; p.targetLb = c.row ? 0 : c.kg * config::KG_TO_LB; p.mode = c.mode;
        p.intensityPercent = c.percent; p.repTarget = 0; p.curve = c.curve;
        p.split = c.split; p.back = c.back; p.peak = c.peak;
        const bool ski = c.mode == kinetiq::Mode::Ski;
        if (!p.validShape() || c.minCm < 5 || c.minCm > 100 || c.distanceGoal > 10000 || c.secondsGoal > 3600 ||
            (ski && (!c.drag || c.drag > 10 || !c.gear || c.gear > 10))) { refused = "bad_setting"; return; }
        if (!c.row && needsRest(c.kg, p)) { refused = "motor_needs_rest"; return; }
        if (!core.configure(p)) { refused = "bad_setting"; return; }
        // Checked here first: the core turns a refused start into a fault, which is right for a fault and harsh for "find zero first".
        if (const char* no = why(ms)) { refused = no; return; }
        if (!core.referenced) { refused = "find_zero_first"; return; }
        if (!core.arm(ms, hal.stopClosed())) { refused = core.fault; return; }
        rowing = c.row; row.reset(); row.gear = c.gear; row.drag = c.drag; gate.start(c.kg); homeStill = 0; capKg = 1e6f;
        core.thermalLb = core.forceLimitLb();
        if (heat > config::HEAT_START) core.thermalLb = std::min(core.thermalLb, lastingKg() * config::KG_TO_LB);
        core.rampLb = std::max(10.f, c.kg * config::KG_TO_LB / 8);   // lb/s: any weight is there within 8 s
        ++setId; tracker = {};
        distance = 0; distanceGoal = c.distanceGoal; secondsGoal = c.secondsGoal; elapsedMs = 0; lastPos = ropeM();
        counter.start(ropeM(), c.minCm); core.rangeLowM = core.rangeHighM = core.rangeBlend = 0; repTarget = c.row ? 0 : c.reps; return;
      }
    }
  }

  // Call about every millisecond.
  void tick(uint32_t us, uint32_t ms) {
    const float dt = started ? uint32_t(us - lastUs) * 1e-6f : .001f;
    started = true; lastUs = us;
    drive.poll(us, ms);
    // Also cover a STOP between ticks and failures during the ramp down.
    if (drive.writeFault() && (core.active() || wasActive || easing)) {
      core.trip(drive.writeFault());
      easing = false; lastTorque = 0;
    }
    warm(dt, ms);
    if (refused && ms - refusedAt > 4000) refused = nullptr;
    const bool was = wasActive, wasHoming = core.homing;   // from the last tick: Stop arrives between ticks
    core.heartbeat(ms);      // the "host" is this board. A phone that drops off Wi-Fi must not cut the pull in mid-rep.
    if (core.state == kinetiq::State::Running && !core.homing) endOfSet(ms, dt);

    float external = -1;
    if (rowing) external = core.state == kinetiq::State::Running ? row.step(dt, ropeM(), ropeMps()) : 0;
    else if (core.state == kinetiq::State::Running && !core.homing && gate.step(core.positionM)) setLevel(gate.level);

    if (core.state == kinetiq::State::Running && !core.homing && !core.letGo && core.profile.mode == kinetiq::Mode::Ski)
      core.skiLb = row.step(dt,ropeM(),ropeMps()) / kinetiq::NEWTONS_PER_LB;
    const kinetiq::Output out = core.tick(ms, dt, hal.stopClosed(), external);
    float torque = out.torqueNm, reel = config::REEL_IN_MPS;
    if (core.active()) {
      if (core.homing || wasHoming) {
        // Find zero: the core asks for a speed. The drive's torque-mode speed limit holds it, with torque capped to Find zero's pull.
        reel = std::fabs(out.velTurns) * kinetiq::PI2 * config::DRUM_RADIUS_M;
        torque = out.velocity ? -core.limits.payoutSign * core.driveTorqueLimit() : 0;
      }
      else {
        reel = reelLimit();
        // Handle gone: hold the drum back with all the drive allows (PAYOUT_TORQUE_PERMILLE), only while it still comes in too fast.
        const float over = -ropeMps() - config::REEL_EXIT_MPS;
        if (core.letGo && over > 0) torque = core.limits.payoutSign * std::min(1.f, over / .2f) * pushNm();
      }
      easing = false; lastTorque = core.homing || core.letGo ? 0 : torque;
    } else {
      if (was) { easeS = std::max(.4f, std::fabs(lastTorque) / config::DRUM_RADIUS_M / 9.80665f / 125);   // 0.4 s, up to 0.8 s at 100 kg
        easing = lastTorque != 0 && gentle(core.fault); easeFor = 0; }
      if (easing) {
        easeFor += dt;
        // Keep the near-exit limit through the fade. Switching to full speed
        // here would insert a zero-torque write before the next fade step.
        reel = reelLimit();
        // A pull that vanishes throws the user (Joulvo V0, November 27). One that keeps reeling in a loose handle is worse.
        if (easeFor >= easeS || ropeMps() < -.9f || !hal.stopClosed() || core.feedback.axisState != 8 ||
            ms - core.feedback.torqueAt > core.limits.feedbackTimeoutMs ||
            ms - core.feedback.encoderAt > core.limits.feedbackTimeoutMs || core.feedback.activeErrors) easing = false;
        torque = easing ? lastTorque * (1 - easeFor / easeS) : 0;
      } else torque = 0;
      if (!easing) lastTorque = 0;
    }
    wasActive = core.active();
    drive.command(torque, reel, easing || (core.active() && !core.homing && !wasHoming));
    drive.serviceRetry(us, (core.active() || easing) && !core.fault && hal.stopClosed());
    if ((core.active() || easing || drive.wantsPump()) && hal.stopClosed()) hal.pumpEdge();
  }

  Status status() const {
    Status s; const auto& f = core.feedback;
    s.state = easing ? "easing" : core.homing ? "finding zero" : kinetiq::stateName(core.state);
    s.problem = core.fault ? core.fault : drive.writeFault();
    if (!s.problem) s.problem = drive.problem ? drive.problem : core.limits.valid() ? nullptr : "locked_see_commissioning";
    s.refused = refused; s.referenced = core.referenced; s.homing = core.homing; s.rowing = rowing; s.letGo = core.letGo; s.gate = gate.pending;
    s.kg = core.forceLb / config::KG_TO_LB; s.targetKg = std::min(gate.target, capKg); s.heat = heat; s.eased = capKg < 1e5f; s.maxKg = core.limits.valid() ? core.forceLimitLb() / config::KG_TO_LB : 0;
    if (s.maxKg > lastingKg()) s.cooldownS = config::cooldownSeconds(heat);
    s.posM = core.referenced ? core.positionM : 0; s.mps = core.velocityMps; s.watts = row.watts; s.spm = row.strokesPerMinute;
    s.volts = f.voltage; s.driveC = f.fetC; s.motorC = f.motorC; s.loadPercent = drive.loadPercent;
    s.distance = distance; s.elapsedMs = elapsedMs; s.distanceGoal = distanceGoal; s.secondsGoal = secondsGoal;
    if (core.profile.mode == kinetiq::Mode::Ski) s.watts = tracker.last.watts;
    s.setId = setId; s.lastRep = tracker.last;
    s.counts = drive.counts; s.reps = counter.reps; s.busErrors = drive.busErrors;
    s.mode = rowing ? 5 : uint8_t(core.profile.mode) /* 5 = rowing, as in screen_link.h */; s.gear = row.gear; s.repTarget = repTarget; s.running = core.state == kinetiq::State::Running;
    s.learning = s.running && !core.homing && !rowing && followsRange() && !counter.reps;
    return s;
  }
  bool isEasing() const { return easing; }

private:
  static constexpr uint32_t PHONE_LOST_MS = 5000;
  // Faults where the drive still does what it is told: ease off. Anything else: enable off at once.
  static bool gentle(const char* fault) {
    if (!fault) return true;
    for (const char* f : {"travel_limit", "temperature", "overspeed", "control_deadline", "torque_limit", "host_timeout", "bus_voltage"})
      if (!strcmp(f, fault)) return true;
    return false;
  }
  bool okKg(float kg) const { return std::isfinite(kg) && kg >= 0 && kg * config::KG_TO_LB <= core.forceLimitLb() + 1e-3f; }
  const char* why(uint32_t ms) const {
    if (core.state == kinetiq::State::Fault) return core.fault;
    if (drive.writeFault()) return drive.writeFault();
    if (drive.problem && core.limits.valid()) return drive.problem;
    if (const char* p = core.preflight(ms, hal.stopClosed())) return p;
    if (core.feedback.axisState != 1) return "drive_not_idle";
    if (std::fabs(ropeMps()) > .02f) return "rope_moving";
    return nullptr;
  }
  static float pushNm() { return config::PAYOUT_TORQUE_PERMILLE / 1000.f * config::MOTOR_RATED_NM * config::GEAR_RATIO; }
  // Steps of 0.1 m/s, so the drive is not sent a new limit on every look.
  float reelLimit() const {
    const float v = config::REEL_EXIT_MPS + config::REEL_SLOPE * std::max(0.f, ropeM());
    return std::min(config::REEL_IN_MPS, std::floor(v * 10 + 1e-3f) / 10);
  }
  void setLevel(float kg) { auto p = core.profile; p.targetLb = std::min(std::min(kg, capKg) * config::KG_TO_LB, core.forceLimitLb()); core.adjust(p); }
  // The weight the motor can hold for as long as you like, with 10% to spare.
  static float lastingKg() { return config::MOTOR_RATED_NM * config::GEAR_RATIO / config::DRUM_RADIUS_M / 9.80665f * .9f; }
  bool needsRest(float kg, const kinetiq::Profile& profile) const {
    const float peak = kg * profile.peakFactor();
    return std::min(peak, core.forceLimitLb() / config::KG_TO_LB) > lastingKg() && heat > config::HEAT_START;
  }
  static float overloadRate(float load) {      // share of the allowed time used per second
    const auto& t = config::OVERLOAD; const int n = sizeof t / sizeof *t;
    if (load <= 1.f) return 0;
    // No trip data between rated torque and the first point. Charge the
    // first point's rate throughout that gap instead of cooling under overload.
    if (load <= t[0][0]) return 1 / t[0][1];
    for (int i = 1; i < n; i++) if (load <= t[i][0]) {
      const float a = (load - t[i-1][0]) / (t[i][0] - t[i-1][0]); return 1 / t[i-1][1] + a * (1 / t[i][1] - 1 / t[i-1][1]);
    }
    return 1 / t[n-1][1];
  }
  void warm(float dt, uint32_t ms) {
    // A restart loses all thermal history. Only credit cooling during observed operation.
    if (!core.feedback.seenTorque || ms - core.feedback.torqueAt > core.limits.feedbackTimeoutMs || dt > .02f) return;
    const float load = std::fabs(drive.torquePermille) / 1000.f, rate = overloadRate(load);
    heat = std::max(0.f, std::min(1.f, heat + dt * (rate > 0 ? rate : -std::max(0.f, 1.f - load) / config::COOL_SECONDS)));
    if (heat <= config::HEAT_STOP) recovering = false;
    if (core.state != kinetiq::State::Running || core.homing || rowing) return;
    if (heat <= config::HEAT_START && capKg > lastingKg()) core.thermalLb = core.forceLimitLb();
    if (heat > config::HEAT_STOP && (!recovering || load > 1.f)) core.stop();
    else if (heat > config::HEAT_EASE && capKg > lastingKg() &&
             needsRest(gate.target, core.profile)) {
      capKg = lastingKg();
      core.thermalLb = core.forceLb;
      setLevel(gate.level);
    }
    if (capKg <= lastingKg()) {
      // Reduce the ceiling by at most 12.5 kg/s, even with a curve multiplier.
      core.thermalLb = std::max(capKg * config::KG_TO_LB,
                                std::min(core.thermalLb, core.forceLb) - 12.5f * config::KG_TO_LB * dt);
    }
  }
  float ropeMps() const { return core.feedback.turnsPerSecond * kinetiq::PI2 * config::DRUM_RADIUS_M * core.limits.payoutSign; }
  float ropeM() const { return (core.feedback.turns - core.zeroTurns) * kinetiq::PI2 * config::DRUM_RADIUS_M * core.limits.payoutSign; }
  bool followsRange() const { using M = kinetiq::Mode; const M m = core.profile.mode; return m == M::Chain || m == M::Band || m == M::ReverseChain || m == M::Custom || m == M::Mountain; }
  void endOfSet(uint32_t ms, float dt) {
    if (!elapsedMs) sportStart = ms;
    elapsedMs = ms - sportStart + 1;
    if (!core.letGo && (core.profile.mode == kinetiq::Mode::Ski || core.profile.mode == kinetiq::Mode::Sled)) {
      const float pos = ropeM();
      if (pos > lastPos) { distance += pos-lastPos; lastPos = pos; }
      else if (pos < lastPos-.003f) lastPos = pos;  // ignore encoder chatter
    }
    const auto before = counter.reps;
    if (!rowing && !core.letGo) tracker.sample(ropeM(),ropeMps(),core.forceLb*kinetiq::NEWTONS_PER_LB);
    counter.step(ropeM());
    if (!rowing && counter.reps != before) tracker.finish(counter.lastRange,ropeM(),core.profile.targetLb/config::KG_TO_LB);
    if (counter.reps) {       // slide to a changed range, so the pull never jumps
      const auto slide = [dt](float& v, float to) { const float d = .3f * dt; v += std::max(-d, std::min(d, to - v)); };
      if (core.rangeBlend == 0) { core.rangeLowM = counter.bottom; core.rangeHighM = counter.top; }
      slide(core.rangeLowM, counter.bottom); slide(core.rangeHighM, counter.top); core.rangeBlend = std::min(1.f, core.rangeBlend + dt);
    }
    if (repTarget && counter.reps >= repTarget && ropeMps() > -.05f) { core.stop(); return; }   // at the bottom of the last rep
    homeStill = ropeM() < .05f && std::fabs(ropeMps()) < .02f ? homeStill + dt : 0;
    if (homeStill > 60 || (homeStill > 1 && ms - seenAt > PHONE_LOST_MS)) core.stop();
  }
  float distance = 0, lastPos = 0;
  uint32_t sportStart = 0, elapsedMs = 0; uint16_t distanceGoal = 0, secondsGoal = 0;
  RepTracker tracker; uint32_t setId = 0;
  RepCounter counter; uint16_t repTarget = 0;
  Hal& hal; bool rowing = false, easing = false, started = false, wasActive = false;
  bool recovering = true;
  float heat = 1.f /* unknown after a restart: assume full */, capKg = 1e6f, easeS = .4f, lastTorque = 0, easeFor = 0, homeStill = 0; uint32_t lastUs = 0, seenAt = 0, refusedAt = 0; const char* refused = nullptr;
};
