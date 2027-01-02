// SPDX-License-Identifier: GPL-3.0-only
// Runs the real firmware logic against a simulated A6 drive (registers, CRC, timing) and a simulated rope.
#include "machine.h"
#include "history.h"
#include "screen_bridge.h"
#include "ui.h"
#include <cstdio>
#include <deque>
#include <map>
#include <vector>

static int failed = 0;
#define CHECK(x) do { if (!(x)) { failed++; printf("  FAIL %s:%d  %s\n", __func__, __LINE__, #x); } } while (0)

constexpr double R = config::DRUM_RADIUS_M, G = config::GEAR_RATIO;
// The simulated drum, written apart from the firmware's own formulas: the radius steps where the second layer ends.
constexpr double R2 = config::SECOND_RADIUS_M, LAYER2 = SECOND_LAYER_TURNS, LAYER2_M = LAYER2 * 2 * M_PI * R2;
struct Sim : Hal {
  uint32_t us = 0; std::map<uint16_t, uint16_t> reg; std::deque<std::pair<uint32_t, uint8_t>> line;
  uint32_t replyDelayUs = 0;
  double brakeScale = 1, driveC = 30;
  bool noMotorRegister = false;
  int dropTorqueReplies = 0, corruptTorqueReplies = 0;
  bool traceTorque = false;
  std::vector<std::pair<uint32_t,int16_t>> writes;
  int loseReplyReg = -1;   // apply the request but discard its reply
  int rejectReg = -1;   // reply with a Modbus exception only for this register
  bool dead = false, estop = true, stuckOn = false, storedTorque = false, fault = false; uint32_t lastEdge = 0; bool pumped = false;
  double x = .3, v = 0, exitAt = 0, friction = 6;   // rope out (m), m/s, where the exit is, N
  double hand = 0; bool held = false; double heldV = 0; double volts = 325, motorC = 30; double torqueNow = 0; int sign; double hit = 0;   // hit: fastest arrival at the exit
  explicit Sim(int s) : sign(s) { reg[0x0A05] = 1; reg[0x0002] = 10000; reg[0x0003] = 0; reg[0x0411] = 1; }
  void pumpEdge() override { lastEdge = us; pumped = true; }
  bool stopClosed() override { return estop; }
  bool on() const { return !fault && (stuckOn || reg.at(0x0411) == 1 || (estop && pumped && us - lastEdge < 100000)); }
  int read() override { if (line.empty() || int32_t(us - line.front().first) < 0) return -1; int b = line.front().second; line.pop_front(); return b; }
  void write(const uint8_t* d, size_t n) override {
    if (dead) return;
    CHECK(n == 8 && modbusCrc(d, 6) == (d[6] | d[7] << 8));
    const uint16_t a = d[2] << 8 | d[3], w = d[4] << 8 | d[5]; std::vector<uint8_t> r;
    if (a == 0x0341 && traceTorque) writes.emplace_back(us, int16_t(w));
    if (a == rejectReg || (noMotorRegister && d[1] == 3 && a <= 0x4031 && a + w > 0x4031)) r = {d[0], uint8_t(d[1] | 0x80), 3};
    else if (d[1] == 6) { reg[a] = w; if (a == 0x0341 && w && reg[0x0A05]) storedTorque = true; r.assign(d, d + 6); }
    else {
      const int32_t c = int32_t(123456 + sign * (LAYER2 > 0 ? turnsOut(x) : x / (2 * M_PI * R)) * G * 10000);
      reg[0x4016] = uint16_t(c); reg[0x4017] = uint16_t(uint32_t(c) >> 16); reg[0x4001] = uint16_t(int16_t(lround(sign * v / (2 * M_PI * radius()) * 60 * G)));
      reg[0x4003] = uint16_t(int16_t(torqueNow)); reg[0x4006] = uint16_t(volts * 10); reg[0x4030] = uint16_t(driveC * 10); reg[0x4031] = uint16_t(motorC * 10);
      reg[0x410A] = fault ? 3 : on() ? 2 : 1;
      r = {d[0], 3, uint8_t(2 * w)}; for (int i = 0; i < w; i++) { r.push_back(reg[a + i] >> 8); r.push_back(uint8_t(reg[a + i])); }
    }
    if (a == 0x0341 && dropTorqueReplies) { --dropTorqueReplies; return; }
    if (a == loseReplyReg) return;
    const uint16_t crc = modbusCrc(r.data(), r.size()); r.push_back(uint8_t(crc)); r.push_back(crc >> 8);
    if (a == 0x0341 && corruptTorqueReplies) { --corruptTorqueReplies; r.back() ^= 1; }
    uint32_t t = us + 695 + 1000 + replyDelayUs; for (uint8_t b : r) { t += 87; line.push_back({t, b}); }
  }
  // Actual winding can differ from the calibration supplied to Machine.
  double outerTurns = LAYER2, compression = 0;
  double outerR() const { return R2-compression; }
  double boundary() const { return outerTurns*2*M_PI*outerR(); }
  double radius() const { return x < boundary() ? outerR() : R; }
  double turnsOut(double pos) const {
    return pos < boundary() ? pos/(2*M_PI*outerR()) : outerTurns+(pos-boundary())/(2*M_PI*R);
  }
  // Rounded tools/drivetrain.py rig estimate. The handle does not rotate.
  double mass() const { return .25 + 12.32*R*R/(radius()*radius()); }
  double pullN() const { return -sign * torqueNow / 1000 * config::MOTOR_RATED_NM * G / radius(); }   // + = reeling in
  void physics(double dt) {
    double t = on() ? int16_t(reg[0x0341]) : 0;
    const double hi = reg[0x0343], lo = reg[0x0344]; t = std::min(hi, std::max(-lo, t));
    const double rpm = sign * v / (2 * M_PI * radius()) * 60 * G;   // torque-mode speed limit
    if (on() && t > 0 && rpm > reg[0x0347]) t = std::max(-lo, -(rpm - reg[0x0347]) * 20);
    if (on() && t < 0 && -rpm > reg[0x0348]) t = std::min(hi, (-rpm - reg[0x0348]) * 20);
    if (sign * t > 0) t *= brakeScale;   // less available payout torque
    torqueNow = t;
    if (held) v = heldV;
    else {
      double f = hand - pullN();
      if (fabs(v) < .002 && fabs(f) < friction) { v = 0; f = 0; } else f -= (v > 0 || (v == 0 && f > 0) ? 1 : -1) * friction;
      const double nv = v + f / mass() * dt; v = (v * nv < 0) ? 0 : nv;
    }
    const double before = mass();
    x += v * dt;
    if (!held && before != mass()) v *= std::sqrt(before/mass()); // conserve kinetic energy across the step
    if (x <= exitAt) { x = exitAt; if (v < 0) { hit = std::max(hit, -v); v = 0; } }
  }
};
struct Rig {
  Sim s; Machine m; double most = 0, fastestIn = 0;
  explicit Rig(int sign = PAYOUT_SIGN, kinetiq::Limits l = config::limits()) : s(sign), m(s, l) {}
  void run(double sec, bool frozen = false) {
    for (int i = 0; i < int(sec * 1000); i++) { s.us += 1000; if (!frozen) m.tick(s.us, s.us / 1000); s.physics(.001); most = std::max(most, s.pullN()); fastestIn = std::max(fastestIn, -s.v); }
  }
  void send(Command c) { m.command(c, s.us / 1000); }
  void op(Command::Op o) { Command c; c.op = o; send(c); }
  void hold(double v) { s.held = true; s.heldV = v; }
  // Include conservative power-up cooldown before tests that request heavy sets.
  void zero() { run(159); s.held = false; op(Command::Op::FindZero); run(14); }
  void start(float kg) { Command c; c.op = Command::Op::Start; c.kg = kg; send(c); }
  void ready(float kg) { zero(); start(kg); run(.3); hold(.25); run(2); hold(0); run(12); }   // 0.5 m out, held still, full pull
};
static float kgOf(double n) { return float(n / 9.80665); }

static void boot() {
  Rig r; r.run(3);
  CHECK(r.m.drive.phase == A6Drive::Phase::Ready); CHECK(!r.m.status().problem);
  CHECK(r.s.reg[0x0411] == 0); CHECK(r.s.reg[0x0A05] == 0); CHECK(!r.s.on()); CHECK(r.most < 1);
}
static void stuckEnable() { Rig r; r.s.stuckOn = true; r.run(6); CHECK(r.m.drive.phase != A6Drive::Phase::Ready); r.start(5); r.run(1); CHECK(r.most < 1); }
static void lockedBuild() {
  auto l = config::limits(); l.commissioned = false; Rig r(PAYOUT_SIGN, l); r.run(3); r.op(Command::Op::FindZero); r.run(2); r.start(5); r.run(2);
  CHECK(r.most < 1); CHECK(!r.s.on()); CHECK(!strcmp(r.m.status().problem, "locked_see_commissioning"));
  Rig e(PAYOUT_SIGN, l); e.s.estop = false; e.run(6); CHECK(!strcmp(e.m.status().problem, "enable_circuit_never_on") || !strcmp(e.m.status().problem, "enable_self_test"));
}
static void needsZero() { Rig r; r.run(3); r.start(5); r.run(1); CHECK(r.most < 1); CHECK(r.m.status().refused && !strcmp(r.m.status().refused, "find_zero_first")); }
static void findZero() {
  Rig r; r.zero();
  CHECK(r.m.core.referenced); CHECK(r.s.x < .005); CHECK(r.fastestIn < .12); CHECK(kgOf(r.most) < 5.6); CHECK(!r.s.on());
}
static void rightWeight() {
  for (float kg : {5.f, 20.f, 45.f, 100.f}) { Rig r; r.ready(kg); CHECK(fabs(kgOf(r.s.pullN()) - kg) < .3); CHECK(!r.s.storedTorque); CHECK(!r.m.core.fault); }
  Rig r; r.zero(); r.start(101); r.run(1); CHECK(r.m.status().refused); CHECK(!r.m.core.active());
}
static void reps() {
  Rig r; r.zero(); r.start(20); r.run(.3); r.hold(.4); r.run(.5);          // start position: 0.2 m out
  for (int i = 0; i < 5; i++) { r.hold(.6); r.run(1); r.hold(-.6); r.run(1); r.op(Command::Op::Seen); }
  CHECK(r.m.status().reps == 5); CHECK(r.m.core.active()); CHECK(!r.m.core.fault); CHECK(r.m.core.letGoCount == 0);
}
static void repTargetEndsSet() {
  Rig r; r.zero(); Command c; c.op = Command::Op::Start; c.kg = 10; c.reps = 3; r.send(c); r.run(.3); r.hold(.4); r.run(.5);
  for (int i = 0; i < 3; i++) { CHECK(r.m.core.active()); r.hold(.6); r.run(1); r.hold(-.6); r.run(1); }
  r.hold(0); r.run(.6); CHECK(!r.m.core.active()); CHECK(!r.m.core.fault); CHECK(r.m.status().reps == 3); CHECK(!r.s.on());
}
static void slamHomeEndsSet() {   // inherited from the core: reaching the exit faster than 0.55 m/s counts as a dropped handle
  Rig r; r.ready(20); r.hold(-.7); r.run(1.5); CHECK(r.m.core.letGoCount == 1); CHECK(!r.m.core.fault);
}
static void letGo() {
  for (float kg : {10.f, 45.f, 100.f}) {
    Rig r; r.ready(kg); r.fastestIn = 0; r.s.held = false; r.run(.5); CHECK(r.m.core.letGo || !r.m.core.active());
    r.run(20); CHECK(!r.m.core.active()); CHECK(r.fastestIn < 1.6);
    printf("  let go at %.0f kg: fastest reel-in %.2f m/s\n", kg, r.fastestIn);
  }
}
static void stopEases() {
  Rig r; r.ready(30); r.op(Command::Op::Stop); r.run(.1); const float a = kgOf(r.s.pullN()); r.run(.15); const float b = kgOf(r.s.pullN()); r.run(.5);
  CHECK(a > 15 && a < 30); CHECK(b > 3 && b < a); CHECK(r.s.pullN() < 1); CHECK(!r.s.on());
}
static void faultEases() { Rig r; r.ready(30); r.s.motorC = 95; r.run(.18); CHECK(r.m.core.fault && !strcmp(r.m.core.fault, "temperature")); CHECK(r.s.pullN() > 20); r.run(.6); CHECK(r.s.pullN() < 1); }
static void boardHangs() { Rig r; r.ready(40); CHECK(r.s.on()); r.run(.12, true); CHECK(!r.s.on()); CHECK(r.s.pullN() == 0); }
static void busLost() { Rig r; r.ready(40); r.s.dead = true; r.run(.3); CHECK(!r.s.on()); CHECK(r.m.core.fault); }
static void emergencyStop() { Rig r; r.ready(40); r.s.estop = false; r.run(.002); CHECK(!r.s.on()); CHECK(r.m.core.fault); CHECK(!r.m.isEasing()); }
static void driveFault() { Rig r; r.ready(20); r.s.fault = true; r.run(.3); CHECK(r.m.core.fault); CHECK(!r.m.isEasing()); }
static void phoneLost() {
  Rig r; r.ready(20); r.run(10); CHECK(r.m.core.active()); CHECK(fabs(kgOf(r.s.pullN()) - 20) < .3);   // no cut in mid-rep
  r.hold(-.25); r.run(2.0); r.hold(0); r.run(2); CHECK(!r.m.core.active());                                // ends once the rope is home
}
static void heavierNeedsPull() {
  Rig r; r.ready(10); Command c; c.op = Command::Op::Weight; c.kg = 30; r.send(c); r.run(3);
  CHECK(fabs(kgOf(r.s.pullN()) - 10) < .3);                       // holding still: nothing changes
  r.hold(.2); r.run(2); r.hold(0); r.run(6); CHECK(fabs(kgOf(r.s.pullN()) - 30) < .4);
  c.kg = 8; r.send(c); r.run(6); CHECK(fabs(kgOf(r.s.pullN()) - 8) < .3);   // lighter: at once
}
static void rowing() {
  Rig r; r.zero(); Command c; c.op = Command::Op::Start; c.row = true; r.send(c); r.run(.3); r.most = 0;
  for (int i = 0; i < 6; i++) { r.hold(1.3); r.run(.9); r.hold(-.9); r.run(1.3); r.op(Command::Op::Seen); }
  const auto s = r.m.status(); CHECK(!r.m.core.fault); CHECK(r.most > 50 && r.most < 225); CHECK(fabs(s.spm - 27.3) < 2); CHECK(s.watts > 10);
  printf("  rowing: %.0f N peak, %.0f W, %.1f strokes/min\n", r.most, s.watts, s.spm);
}
static void otherDirection() {
  auto l = config::limits(); l.payoutSign = -PAYOUT_SIGN; Rig r(-PAYOUT_SIGN, l); r.ready(20); CHECK(fabs(kgOf(r.s.pullN()) - 20) < .3);
}
static void busRate() {
  Rig r; r.ready(20); int n = 0; uint32_t last = r.m.core.feedback.encoderAt, worst = 0;
  for (int i = 0; i < 5000; i++) { r.run(.001); const uint32_t e = r.m.core.feedback.encoderAt; if (e != last) { worst = std::max(worst, e - last); last = e; n++; } }
  printf("  control updates: %.0f a second, slowest gap %u ms\n", n / 5., worst); CHECK(n / 5. >= 45); CHECK(worst < 25);
}
static void hundredKilosLasts() {   // the weight comes down by itself long before the drive would trip, and no fault drops it
  Rig r; r.zero(); r.start(100); r.run(.3); r.hold(.25); r.run(2); r.hold(0); double t = 0, lowest = 1e9;
  while (r.m.status().targetKg > 99 && t < 200) { r.run(.1); t += .1; }
  printf("  100 kg held still: eased after %.0f s\n", t); CHECK(t > 15 && t < 60); CHECK(r.m.status().eased);
  const double before = kgOf(r.s.pullN()); r.run(.5); CHECK(before - kgOf(r.s.pullN()) < 10);   // a slide, not a drop
  for (int i = 0; i < 300; i++) { r.run(.1); lowest = std::min(lowest, r.s.pullN()); }
  CHECK(r.m.core.active()); CHECK(!r.m.core.fault); CHECK(kgOf(lowest) > 60 && kgOf(r.s.pullN()) < 70);
  Command c; c.op = Command::Op::Weight; c.kg = 100; r.send(c); r.hold(.2); r.run(1); r.hold(0); r.run(8); CHECK(kgOf(r.s.pullN()) < 70);
  r.op(Command::Op::Stop); r.run(2); r.start(100); CHECK(r.m.status().refused && !strcmp(r.m.status().refused, "motor_needs_rest"));
  r.start(30); r.run(.2); CHECK(r.m.core.active()); r.op(Command::Op::Stop); r.run(150); r.start(100); r.run(.1); CHECK(r.m.core.active());
}
static void heavyStopEases() { Rig r; r.ready(100); r.op(Command::Op::Stop); r.run(.25); CHECK(kgOf(r.s.pullN()) > 50); r.run(.8); CHECK(r.s.pullN() < 1); CHECK(!r.s.on()); }
static void fiveHeavyReps() {
  Rig r; r.zero(); r.start(100); r.run(.3); r.hold(.4); r.run(.5); r.hold(0); r.run(8);
  for (int i = 0; i < 5; i++) { r.hold(.5); r.run(1.2); r.hold(-.5); r.run(1.2); }
  CHECK(r.m.status().reps == 5); CHECK(!r.m.status().eased); CHECK(!r.m.core.fault); CHECK(r.m.core.letGoCount == 0);
  printf("  5 reps at 100 kg: %.0f%% of the overload time used\n", r.m.status().heat * 100);
}
static void letGoArrivesSlowly() {
  for (float kg : {10.f, 45.f, 100.f}) for (float out : {.1f, .2f, .5f}) {
    Rig r; r.zero(); r.start(kg); r.run(.3); r.hold(.25); r.run(out / .25); r.hold(0); r.run(12); r.s.hit = 0; r.s.held = false; r.run(10);
    // Dropped close to the exit it arrives too slowly to count as dropped: no pull there, and the set ends after a while.
    if (out > .4f) CHECK(r.m.core.letGoCount == 1);
    CHECK(!r.m.core.active()); CHECK(r.s.pullN() < 1); CHECK(r.s.hit < .45);
    if (out == .1f) printf("  let go at %.0f kg, 10 cm out: reaches the exit at %.2f m/s\n", kg, r.s.hit);
  }
}
static void pullStaysNearExit() {   // the falling speed limit must not cut the pull of a normal rep
  Rig r; r.ready(40); r.hold(-.45); double least = 1e9; while (r.s.x > .08) { r.run(.001); if (r.s.x < .4) least = std::min(least, r.s.pullN()); }
  CHECK(kgOf(least) > 36); r.hold(.45); r.run(.6); r.hold(0); r.run(1); CHECK(fabs(kgOf(r.s.pullN()) - 40) < 1); CHECK(r.m.core.letGoCount == 0);
}
static void oneTorqueRetry() {
  for (int sign : {1,-1}) for (bool corrupt : {true,false}) {
    auto l = config::limits(); l.payoutSign = sign;
    Rig r(sign,l); r.ready(100); r.s.traceTorque = true;
    if (corrupt) r.s.corruptTorqueReplies = 1; else r.s.dropTorqueReplies = 1;
    double least = 1e6;
    for (int i=0;i<200;++i) { r.run(.001); least = std::min(least,r.s.pullN()); }
    CHECK(kgOf(least)>99 && r.m.core.active() && !r.m.core.fault);
    CHECK(r.m.drive.busErrors==1 && r.s.writes.size()>=2);
    if (r.s.writes.size()<2) continue;
    const auto gap = r.s.writes[1].first - r.s.writes[0].first;
    CHECK(gap == (corrupt ? 5000u : 23000u));
    CHECK(r.s.writes[1].second==r.s.writes[0].second);
    r.s.dropTorqueReplies = 1; r.run(.1); CHECK(r.m.core.active() && r.m.drive.busErrors==2);
  }
}
static void retryExhausted() {
  Rig r; r.ready(100); r.s.traceTorque = true; r.s.dropTorqueReplies = 2;
  for (int i=0;i<100 && !r.m.core.fault;++i) r.run(.001);
  CHECK(r.m.core.fault && !strcmp(r.m.core.fault,"torque_write_failed"));
  CHECK(r.m.drive.busErrors==2 && r.s.writes.size()==2);
  if (!r.s.writes.empty()) CHECK(r.s.us-r.s.writes.front().first==44000u);
  r.run(.15); CHECK(!r.s.on() && r.s.pullN()==0 && r.m.drive.torqueIsZero());
  for (size_t i=2;i<r.s.writes.size();++i) CHECK(r.s.writes[i].second==0);
}
static void stopDuringRetry() {
  for (bool emergency : {false,true}) {
    Rig r; r.ready(100); r.s.traceTorque=true; r.s.dropTorqueReplies=1;
    for (int i=0;i<50 && !r.m.drive.busErrors;++i) r.run(.001);
    CHECK(r.m.drive.busErrors==1 && !r.m.core.fault);
    if (emergency) r.s.estop=false; else r.op(Command::Op::Stop);
    r.run(.01); CHECK(r.s.writes.size()==2);
    if (r.s.writes.size()!=2) continue;
    CHECK(std::abs(r.s.writes[1].second)<std::abs(r.s.writes[0].second));
    if (emergency) CHECK(!r.s.on() && r.s.writes[1].second==0 && r.m.core.fault);
    else CHECK(r.m.isEasing() && !r.m.core.fault && kgOf(r.s.pullN())>90);
    r.run(1); CHECK(!r.s.on() && r.s.pullN()==0);
  }
}
static void releaseDuringRetry() {
  for (double out : {.1,.2,.5}) {
    Rig r; r.zero(); r.start(100); r.run(.3); r.hold(.25); r.run(out/.25); r.hold(0); r.run(12);
    r.s.dropTorqueReplies=1; r.s.hit=0; r.s.held=false; r.run(4);
    CHECK(r.m.drive.busErrors==1 && !r.m.core.fault);
    CHECK(r.s.hit>0 && r.s.hit<.45);
  }
}
static void torqueWriteRejected() {
  Rig r; r.ready(40); r.s.traceTorque=true; r.s.rejectReg = 0x0341;
  Command c; c.op = Command::Op::Weight; c.kg = 5; r.send(c); r.run(.2);
  CHECK(r.m.drive.busErrors > 0); CHECK(r.m.core.fault); CHECK(!r.s.on()); CHECK(r.s.pullN() == 0);
  CHECK(r.s.writes.size()>=2 && r.s.writes[1].second==0);
  r.op(Command::Op::Reset); CHECK(r.m.core.fault);   // old nonzero torque still in the drive
  r.s.rejectReg = -1; r.run(.3); CHECK(r.s.reg[0x0341] == 0); CHECK(r.m.core.fault);
  r.op(Command::Op::Reset); CHECK(!r.m.core.fault); CHECK(!r.m.core.referenced);
}
static void torqueReplyLostWhileEasing() {
  Rig r; r.ready(80); r.op(Command::Op::Stop); r.s.loseReplyReg = 0x0341; r.run(.2);
  CHECK(r.m.core.fault && !strcmp(r.m.core.fault, "torque_write_failed"));
  CHECK(!r.m.isEasing()); CHECK(!r.s.on()); CHECK(!r.m.drive.torqueIsZero());
  r.op(Command::Op::Reset); CHECK(r.m.core.fault);
  r.s.loseReplyReg = -1; r.run(.3); CHECK(r.m.drive.torqueIsZero());
  r.op(Command::Op::Reset); CHECK(!r.m.core.fault);
}
static void stopNearExit() {
  Rig r; r.ready(80); r.hold(-.2); r.run(2); r.hold(0); r.run(.4);
  double previous = r.s.pullN(); CHECK(kgOf(previous) > 79);
  r.op(Command::Op::Stop);
  for (int i = 1; i <= 900; ++i) {
    r.run(.001); const double pull = r.s.pullN();
    CHECK(pull <= previous); previous = pull;
    if (i == 30) CHECK(kgOf(pull) > 70);
  }
  CHECK(previous == 0); CHECK(!r.s.on());
}
static void reelLimitRejected() {
  for (int sign : {1, -1}) {
    auto l = config::limits(); l.payoutSign = sign; Rig r(sign, l); r.ready(40);
    r.s.rejectReg = sign > 0 ? 0x0348 : 0x0347;
    r.hold(-.2); r.run(2); r.hold(0); r.run(.4);
    CHECK(r.m.drive.busErrors > 0); CHECK(r.m.core.fault); CHECK(!r.s.on());
    r.s.hit = 0; r.s.held = false; r.run(1); CHECK(r.s.hit < .45);
    r.op(Command::Op::Reset); CHECK(r.m.core.fault);
    r.s.rejectReg = -1; r.run(.3); r.op(Command::Op::Reset); CHECK(!r.m.core.fault);
  }
}
static void motionFeedbackLost() {
  Rig r; r.ready(40); r.s.rejectReg = 0x4001; r.run(.3);
  CHECK(r.m.drive.busErrors > 0); CHECK(r.s.us / 1000 - r.m.core.feedback.encoderAt < 30);
  CHECK(r.m.core.fault); CHECK(!r.s.on()); CHECK(r.s.pullN() == 0);
  r.op(Command::Op::Reset); CHECK(r.m.core.fault);
}
static void hotWeightIncrease() {
  Rig r; r.ready(100); r.run(8); r.op(Command::Op::Stop); r.run(2);
  r.start(100); CHECK(r.m.status().refused && !strcmp(r.m.status().refused, "motor_needs_rest"));
  r.start(60); r.run(6); CHECK(r.m.core.active());
  Command c; c.op = Command::Op::Weight; c.kg = 100; r.send(c);
  CHECK(r.m.status().refused && !strcmp(r.m.status().refused, "motor_needs_rest"));
  CHECK(!r.m.status().gate); r.hold(.2); r.run(2); r.hold(0); r.run(6);
  CHECK(kgOf(r.s.pullN()) < 61); CHECK(r.m.core.active());
  c.kg = 30; r.send(c); r.run(6); CHECK(fabs(kgOf(r.s.pullN()) - 30) < .3);
}
static void missingMotorTemperature() {
  Rig required; required.s.noMotorRegister = true; required.zero();
  CHECK(!required.m.core.referenced); CHECK(!required.s.on()); CHECK(required.m.drive.busErrors > 0);
  Rig r(PAYOUT_SIGN, config::limits(false)); r.s.noMotorRegister = true; r.ready(9);
  CHECK(r.m.core.active()); CHECK(r.m.drive.busErrors == 0); CHECK(!r.m.core.feedback.motorThermistorEnabled);
  CHECK(fabs(kgOf(r.s.pullN()) - 9) < .3); CHECK(r.m.status().maxKg <= 9.08f);
  Command c; c.op = Command::Op::Weight; c.kg = 10; r.send(c); CHECK(r.m.status().refused);
  r.s.driveC = 85; r.run(.8); CHECK(r.m.core.fault && !strcmp(r.m.core.fault, "temperature")); CHECK(!r.s.on());
}
static void moderateOverload() {
  Rig r; r.ready(80); const float initial = r.m.status().heat; r.run(10);
  CHECK(r.m.status().heat > initial); CHECK(!r.m.status().eased);
  r.run(120); CHECK(r.m.status().eased); CHECK(r.m.core.active());
  CHECK(kgOf(r.s.pullN()) > 66 && kgOf(r.s.pullN()) < 70);
  Rig light; light.ready(65); light.run(140); CHECK(!light.m.status().eased); CHECK(light.m.core.active());
}
static void delayedRelease() {
  double worst = 0;
  for (int sign : {1, -1}) for (double out : {.06, .1, .15, .2, .25, .3, .5})
  for (int offset : {0, 6, 12, 18}) {
    auto l = config::limits(); l.payoutSign = sign; Rig r(sign, l);
    r.zero(); r.start(100); r.run(.3); r.hold(.25); r.run(out / .25); r.hold(0); r.run(12);
    r.s.replyDelayUs = 1000; r.s.brakeScale = .5; r.run(.3 + offset * .001);
    CHECK(kgOf(r.s.pullN()) > 25); r.s.hit = 0; r.s.held = false; r.run(3);
    worst = std::max(worst, r.s.hit);
    CHECK(!r.m.core.fault); CHECK(r.s.hit > 0 && r.s.hit < .45);
  }
  printf("  delayed replies and half braking: worst arrival %.3f m/s\n", worst);
  Rig lost; lost.ready(40); lost.s.replyDelayUs = 22000; lost.s.held = false; lost.run(.35);
  CHECK(lost.m.core.fault); CHECK(!lost.s.on()); CHECK(!lost.m.isEasing());
}
static void historyEvents() {
  CHECK(!storageWindow(true,500,1)); CHECK(!storageWindow(false,399,1));
  CHECK(!storageWindow(false,500,8)); CHECK(storageWindow(false,400,1));
  Recorder log; History h; Record r; Status s;
  s.running = true; s.homing = true; CHECK(!log.observe(s,nullptr,1,r));
  s.homing = false; s.kg = 25; s.mode = 2; CHECK(!log.observe(s,nullptr,0xfffffff0u,r));
  s.reps = 5; s.kg = 10; CHECK(!log.observe(s,nullptr,1,r));
  s.running = false; CHECK(log.observe(s,nullptr,100,r)); h.append(r);
  CHECK(r.durationMs == 116 && r.reps == 5 && r.peakKg == 25 && r.mode == 2);
  CHECK(!log.observe(s,nullptr,101,r));
  CHECK(log.observe(s,"drive_fault",103,r)); h.append(r); CHECK(r.mode == 6);
  CHECK(!log.observe(s,"drive_fault",105,r));
  s.running = s.rowing = true; s.mode = 5; s.kg = 8; s.reps = 2; s.watts = 222; CHECK(!log.observe(s,nullptr,110,r));
  s.running = false; CHECK(log.observe(s,"travel_limit",250,r)); h.append(r);
  char line[192]; r.csv(line); CHECK(strstr(line,"3,250,140,rowing,2,8.0,222,"));
  CHECK(r.peakWatts == 222 && strstr(line,"travel_limit") && !strstr(line,"drive_fault"));
  for (int i=0;i<40;++i) h.append(r);
  History boot;
  for (unsigned i=0;i<History::capacity;++i) boot.restore(i,h.slots[i]);
  CHECK(boot.get(0,r) && r.id==43); CHECK(boot.get(31,r) && r.id==12); CHECK(!boot.get(32,r));
  r.id=44; r.fault[0]='='; boot.restore(12,r); CHECK(boot.newest==43);
}
static void travelReserve() {
  CHECK(config::MAX_TRAVEL_M <= 2.35f);
  for (int sign : {1,-1}) for (float end : {.8f, config::MAX_TRAVEL_M}) {
    auto l = config::limits(); l.maxTravelM = end; l.payoutSign = sign;
    Rig r(sign,l); r.ready(10); r.hold(.5); r.run((end-.55)*2);
    CHECK(r.m.core.active()); r.run(.2); r.hold(0); r.run(1);
    CHECK(r.m.core.fault && !strcmp(r.m.core.fault,"travel_limit"));
    CHECK(!r.s.on() && !r.m.core.referenced);
  }
}
static void restartProtection() {
  CHECK(config::cooldownSeconds(config::HEAT_START) == 0);
  CHECK(config::cooldownSeconds(config::HEAT_START + .001f) == 1);
  Rig idle;
  CHECK(idle.m.status().cooldownS == 156 && lookOf(idle.m.status()).cooldownSeconds() == 156);
  idle.run(60);
  CHECK(idle.m.status().cooldownS >= 96 && idle.m.status().cooldownS <= 97);
  idle.run(98);
  CHECK(!idle.m.status().cooldownS && !lookOf(idle.m.status()).is(screen::Look::Cooling));
  Rig limited(1, config::limits(false));
  CHECK(!limited.m.status().cooldownS);
  Rig r; r.run(3); r.op(Command::Op::FindZero); r.run(14);
  CHECK(r.m.core.referenced); r.start(100);
  CHECK(!r.m.core.active() && r.m.status().refused && !strcmp(r.m.status().refused, "motor_needs_rest"));
  r.start(20); r.run(.5); CHECK(r.m.core.active()); CHECK(r.m.core.thermalLb < 68 * config::KG_TO_LB); r.op(Command::Op::Stop);
  r.run(150); r.start(100); CHECK(r.m.core.active());
  // Recreate the controller on a hot drive, preserving shaft and device state.
  r.hold(.3); r.run(2); r.hold(0); r.run(22); r.op(Command::Op::Stop); r.run(2);
  r.start(100); CHECK(!r.m.core.active() && r.m.status().heat > config::HEAT_START);
  Machine restarted(r.s); r.s.held = false;
  for (int i=0;i<24000;++i) {
    r.s.us += 1000;
    if (i==3000) { Command c; c.op = Command::Op::FindZero; restarted.command(c,r.s.us/1000); }
    restarted.tick(r.s.us,r.s.us/1000); r.s.physics(.001);
  }
  CHECK(restarted.core.referenced);
  Command start; start.op = Command::Op::Start; start.kg = 100;
  restarted.command(start,r.s.us/1000);
  CHECK(!restarted.core.active() && restarted.status().refused && !strcmp(restarted.status().refused,"motor_needs_rest"));
  Rig light; light.run(3); light.op(Command::Op::FindZero); light.run(14);
  light.start(10); light.run(.3); light.hold(.3); light.run(1); light.hold(0); light.run(180);
  CHECK(light.m.core.active() && light.m.core.thermalLb == light.m.core.forceLimitLb());
  Rig disconnected; disconnected.s.dead = true; disconnected.run(170);
  CHECK(disconnected.m.status().heat > .95f && disconnected.m.status().cooldownS == 156);
}
static void variableThermalLimit() {
  using Mode = kinetiq::Mode;
  Rig hot; hot.ready(100); hot.run(8); hot.op(Command::Op::Stop); hot.run(2);
  Command c; c.op = Command::Op::Start; c.kg = 60; c.percent = 100;
  for (auto mode : {Mode::Chain, Mode::Band, Mode::Eccentric}) {
    c.mode = mode; hot.send(c);
    CHECK(hot.m.status().refused && !strcmp(hot.m.status().refused, "motor_needs_rest"));
    CHECK(!hot.m.core.active());
  }
  // Reverse chain never pulls more than the set weight, so only that weight counts.
  c.mode = Mode::ReverseChain; c.kg = 80; hot.send(c); CHECK(hot.m.status().refused && !hot.m.core.active());
  c.kg = 60; hot.send(c); CHECK(hot.m.core.active()); hot.op(Command::Op::Stop); hot.run(2);
  c.mode = Mode::Eccentric; c.kg = 25; hot.send(c); hot.run(.4); CHECK(hot.m.core.active());
  c.op = Command::Op::Weight; c.kg = 60; hot.send(c);
  CHECK(hot.m.status().refused && !hot.m.status().gate);
  Rig r; r.zero(); c.op = Command::Op::Start; c.mode = Mode::Chain; r.send(c);
  r.run(.3); r.hold(.3); r.run(3);
  for (double v : {-.5, .5, -.5, .5}) { r.hold(v); r.run(1); }   // the first rep measures the range; then hold at its top
  r.hold(0); r.run(6);
  CHECK(kgOf(r.s.pullN()) > 99);
  for (int i = 0; i < 80 && !r.m.status().eased; ++i) r.run(1);
  CHECK(r.m.status().eased); r.run(3);
  CHECK(r.m.core.active()); CHECK(kgOf(r.s.pullN()) > 66 && kgOf(r.s.pullN()) < 68);
}
static void answersLast() { Rig r; r.run(3); r.start(5); r.run(.1); r.op(Command::Op::Seen); r.run(.1); CHECK(r.m.status().refused); r.run(4.2); CHECK(!r.m.status().refused); }

// The real screen program, a cable that carries its bytes, and the real machine firmware.
struct WithScreen : Rig {
  Ui ui; screen::Reader toUi, toMachine; bool down = false; int x = 0, y = 0;
  void live(double sec) {
    for (int i = 0; i < int(sec * 100); i++) {
      run(.01); const uint32_t ms = s.us / 1000; char b[screen::MAX_LINE]; screen::Look l; screen::Ask a;
      if (ms % 100 == 0) { const int n = screen::write(b, lookOf(m.status())); for (int k = 0; k < n; k++) if (toUi.feed(b[k]) && toUi.parse(l)) ui.hear(l, ms); }
      ui.touch(down, x, y, ms);
      if (ui.next(a, ms)) { const int n = screen::write(b, a); for (int k = 0; k < n; k++) if (toMachine.feed(b[k]) && toMachine.parse(a)) m.command(commandOf(a), ms); }
    }
  }
  void press(Ui::Id id, double sec) { const Rect r = Ui::rect(id, ui.page(s.us / 1000)); x = r.cx(); y = r.cy(); down = true; live(sec); down = false; live(.1); }
  Ui::Page page() { return ui.page(s.us / 1000); }
};
static void setFromTheScreen() {
  WithScreen r; r.live(3); CHECK(r.page() == Ui::Page::Home);
  r.press(Ui::Go, 1); CHECK(r.page() == Ui::Page::FindingZero); r.live(14); CHECK(r.page() == Ui::Page::Home); CHECK(r.m.core.referenced);
  r.press(Ui::Preset2, .1); r.press(Ui::Go, 1); CHECK(r.page() == Ui::Page::Set); CHECK(r.m.status().targetKg == 20);
  r.hold(.25); r.live(2); r.hold(0); r.live(8); CHECK(fabs(kgOf(r.s.pullN()) - 20) < .3);
  r.press(Ui::Less, .1); r.live(1); CHECK(fabs(kgOf(r.s.pullN()) - 19) < .3);
  Command c; c.op = Command::Op::Weight; c.kg = 12; r.send(c); r.live(2); CHECK(r.ui.saved.kg == 12);           // changed on the phone
  r.press(Ui::Stop, .05); r.live(1); CHECK(!r.m.core.active()); CHECK(r.s.pullN() < 1); CHECK(r.page() == Ui::Page::Home);
  r.s.estop = false; r.live(.5); r.press(Ui::Go, 1); CHECK(!r.m.core.active());
}
static void modesFollowYourRange() {   // stand 0.5 m out, reps of 0.5 m: at the bottom the set weight, at the top the full effect
  struct Want { kinetiq::Mode m; float out, top, back, bottom; };
  for (const Want w : {Want{kinetiq::Mode::Chain, 45, 50, 45, 40}, Want{kinetiq::Mode::Band, 42.18f, 50, 42.18f, 40},
                       Want{kinetiq::Mode::Custom, 36, 44, 36, 40}, Want{kinetiq::Mode::ReverseChain, 35, 30, 35, 40}, Want{kinetiq::Mode::Eccentric, 40, 40, 50, 50}})
  for (bool walk : {false, true}) {       // start pressed there, or at the machine before walking out
    Rig r; r.zero(); Command c; c.op = Command::Op::Start; c.kg = 40; c.percent = 25; c.mode = w.m; c.curve = {{100,95,90,100,110}};
    if (!walk) { r.hold(.5); r.run(1); r.hold(0); r.run(.5); }
    r.send(c); r.run(.3); if (walk) { r.hold(.5); r.run(1); } r.hold(0); r.run(8);
    CHECK(r.m.status().learning == (w.m != kinetiq::Mode::Eccentric));
    double last = r.s.pullN(), jump = 0;
    const auto go = [&](double v, double sec) { r.hold(v); for (int i = 0; i < int(sec * 50); i++) { r.run(.02); jump = std::max(jump, fabs(r.s.pullN() - last)); last = r.s.pullN(); } r.op(Command::Op::Seen); };
    go(.5, .9); CHECK(fabs(kgOf(r.s.pullN()) - 40) < .6); go(.5, .1); go(-.5, 1);      // first rep: the plain weight on the way out
    go(.5, 1); go(-.5, 1);
    go(.5, .5); CHECK(fabs(kgOf(r.s.pullN()) - w.out) < 1.2); go(.5, .5); go(0, .3); CHECK(fabs(kgOf(r.s.pullN()) - w.top) < .8);
    go(-.5, .5); CHECK(fabs(kgOf(r.s.pullN()) - w.back) < 1.2); go(-.5, .5); CHECK(fabs(kgOf(r.s.pullN()) - w.bottom) < 1.2);
    CHECK(!r.m.status().learning); CHECK(r.m.status().reps == 3); CHECK(!r.m.core.fault); CHECK(r.m.core.letGoCount == 0); CHECK(kgOf(jump) < 1.5);
  }
}
static void customCurve() {
  using namespace kinetiq;
  Mode m; CHECK(parseMode("custom",m) && m == Mode::Custom);
  Curve curve{{20,60,200,90,30}};
  CHECK(curve.valid() && fabs(curve.factor(.125f)-.4f)<.001 && curve.factor(.5f)==2);
  Rig r; r.run(3); r.op(Command::Op::FindZero); r.run(14);
  Command c; c.op=Command::Op::Start; c.kg=40; c.mode=m; c.curve=curve; r.send(c);
  CHECK(!r.m.core.active() && !strcmp(r.m.status().refused,"motor_needs_rest"));
  for (int bad : {19,201}) {
    c.curve.point[2]=bad; r.send(c);
    CHECK(!r.m.core.active() && !strcmp(r.m.status().refused,"bad_setting"));
  }
  c.curve=curve; c.kg=20; r.send(c); r.run(.4);
  CHECK(r.m.status().learning && lookOf(r.m.status()).is(screen::Look::Custom));
  c.op=Command::Op::Weight; c.kg=40; r.send(c);
  CHECK(r.m.status().refused && !strcmp(r.m.status().refused,"motor_needs_rest"));
}
static void damper() {
  Rig r; r.zero(); Command c; c.op=Command::Op::Start; c.kg=20;
  CHECK(kinetiq::parseMode("damper",c.mode)); r.send(c); r.run(.4);
  r.hold(.2); r.run(2); r.hold(0); r.run(4);
  CHECK(lookOf(r.m.status()).is(screen::Look::Damper));
  CHECK(fabs(r.m.status().kg-2)<.3);
  r.hold(.5); r.run(.7); CHECK(fabs(r.m.status().kg-11)<.4);
  r.hold(1.2); r.run(.45); CHECK(fabs(r.m.status().kg-20)<.4);
  r.hold(-.25); r.run(.7); CHECK(fabs(r.m.status().kg-2)<.3);
  CHECK(!r.m.core.fault); r.op(Command::Op::Stop); r.run(1); CHECK(!r.s.on());
}
static void directionalModes() {
  using namespace kinetiq;
  Profile p; p.mode=Mode::Mountain; p.peak=30; p.intensityPercent=50;
  CHECK(p.shape(0,false,1)==1 && p.shape(1,true,1)==1 && p.shape(.3f,false,0)==1);
  CHECK(fabs(p.shape(.3f,true,1)-1.5f)<.001 && p.peakFactor()==1.5f);
  p.peak=19; CHECK(!p.validShape()); p.peak=50;
  p.mode=Mode::Negative; CHECK(p.peakFactor()==1 && multiplier(p.mode,.7f,true,50)==.5f);
  p.intensityPercent=81; CHECK(!p.validShape());
  Rig hot; hot.run(3); hot.op(Command::Op::FindZero); hot.run(14);
  Command c; c.op=Command::Op::Start; c.kg=40; c.mode=Mode::Custom; c.split=true; c.back.point[1]=200;
  hot.send(c); CHECK(!hot.m.core.active() && !strcmp(hot.m.status().refused,"motor_needs_rest"));
  c.back.point[1]=19; hot.send(c); CHECK(!hot.m.core.active() && !strcmp(hot.m.status().refused,"bad_setting"));
  for (auto m : {Mode::Mountain,Mode::Negative,Mode::Custom}) {
    Rig r; r.zero(); r.hold(.5); r.run(1); r.hold(0); r.run(.4);
    c.mode=m; c.split=m==Mode::Custom; c.back={{75,75,75,75,75}}; c.kg=20; r.send(c); r.run(6);
    CHECK(r.m.status().learning==(m!=Mode::Negative));
    r.hold(.5); r.run(.5); CHECK(fabs(r.m.status().kg-20)<.3); r.run(.5);
    r.hold(-.5); r.run(1); r.hold(0); r.run(1.2);
    r.hold(.5); r.run(.5); CHECK(fabs(r.m.status().kg-(m==Mode::Mountain?25:20))<.8);
    r.run(.5); r.hold(-.5); r.run(.5);
    CHECK(fabs(r.m.status().kg-(m==Mode::Mountain?25:15))<.8 && !r.m.core.fault);
  }
}
static void steadyHandSteadyLoad() {   // held still at the top, a trembling hand must not shake the load; a real turn must still change it
  using M = kinetiq::Mode;
  for (auto m : {M::Eccentric, M::Negative, M::Sled, M::Custom}) {
    Rig r; r.zero(); r.hold(.5); r.run(1); r.hold(0); r.run(.4);
    Command c; c.op = Command::Op::Start; c.kg = 40; c.mode = m; c.percent = 50; c.split = m == M::Custom;
    c.curve = {{150,150,150,150,150}}; c.back = {{50,50,50,50,50}}; r.send(c); r.run(8);
    for (int i = 0; i < 2; i++) { r.hold(.5); r.run(1); r.hold(-.5); r.run(1); }
    r.hold(.5); r.run(1); r.hold(0); r.run(2);
    double lo = 1e9, hi = 0; const double out = m == M::Custom ? 60 : 40;
    for (int i = 0; i < 3000; i++) {
      r.hold(.003 * 2 * M_PI * 3 * cos(i * .001 * 2 * M_PI * 3)); r.run(.001);
      if (i > 500) { const double now = kgOf(r.s.pullN()); lo = std::min(lo, now); hi = std::max(hi, now); }
    }
    CHECK(hi - lo < 1); CHECK(fabs(lo - out) < 1.5);
    r.hold(-.2); r.run(1.5); const double back = m == M::Eccentric ? 60 : m == M::Sled ? 4 : 20;
    CHECK(fabs(r.m.status().kg - back) < 1); CHECK(!r.m.core.fault && !r.m.core.letGo);
  }
}
static void sportModes() {
  for (const char* sport : {"ski","sled"}) {
    Rig r; r.zero(); Command c; c.op=Command::Op::Start; c.kg=15; c.distanceGoal=1; c.secondsGoal=5;
    CHECK(kinetiq::parseMode(sport,c.mode)); const bool ski=c.mode==kinetiq::Mode::Ski;
    if (ski) { c.drag=0; r.send(c); CHECK(!r.m.core.active()); c.drag=4; }
    r.send(c); r.run(.4);
    for (int i=0;i<3;i++) {
      r.hold(.6); r.run(1); CHECK(r.m.status().kg>2 && r.m.status().kg<=15.01);
      const float outward=r.m.status().distance;
      r.hold(-.5); r.run(1); CHECK(fabs(r.m.status().distance-outward)<.03);
      CHECK(r.m.status().kg<2 && !r.m.core.fault);
    }
    const Status s=r.m.status();
    CHECK(fabs(s.distance-1.8)<.06 && s.distanceGoal==1 && s.elapsedMs>=6000 && s.secondsGoal==5 && s.running);
    if (ski) CHECK(s.watts>0 && s.spm>0);
    r.op(Command::Op::Stop); r.run(1); CHECK(!r.s.on() && r.m.status().distance==s.distance);
  }
}
static void repThreshold() {
  for (int cm : {5,10,20}) {
    RepCounter reps; reps.start(0,cm); reps.step(.12f); reps.step(0);
    CHECK(reps.reps==unsigned(cm<=10));
  }
  Rig r; r.zero(); Command c; c.op=Command::Op::Start; c.kg=5; c.minCm=4;
  r.send(c); CHECK(!r.m.core.active()); c.minCm=101; r.send(c); CHECK(!r.m.core.active());
  c.minCm=25; r.send(c); r.run(.5); r.hold(.2); r.run(1); r.hold(-.2); r.run(1);
  CHECK(!r.m.status().reps);
}
static void newModeRelease() {
  using M = kinetiq::Mode;
  for (auto mode : {M::Custom,M::Damper,M::Mountain,M::Negative,M::Ski,M::Sled}) {
    Rig r; r.zero(); Command c; c.op=Command::Op::Start; c.kg=20; c.mode=mode;
    c.curve={{100,130,160,180,200}}; r.send(c); r.run(.4);
    r.hold(.5); r.run(1); r.hold(-.5); r.run(.9); r.hold(.5); r.run(1); r.hold(0); r.run(5);
    CHECK(r.m.status().reps==1 && r.m.core.active());
    const auto look = lookOf(r.m.status()); char line[screen::MAX_LINE];
    int n = screen::write(line,look); screen::Reader reader; screen::Look decoded;
    for (int i=0;i<n;++i) reader.feed(line[i]);
    CHECK(n>0 && reader.parse(decoded) && decoded.running() && decoded.mode==0);
    if (mode==M::Custom || mode==M::Damper) CHECK(decoded.is(mode==M::Custom ? screen::Look::Custom : screen::Look::Damper));
    else CHECK((decoded.flags>>13)==int(mode)-8);
    Record log; log.id=1; log.mode=r.m.status().mode; char csv[192]; CHECK(log.valid()); log.csv(csv);
    const char* names[]={",custom,",",damper,",",mountain,",",negative,",",ski,",",sled,"};
    CHECK(strstr(csv,names[int(mode)-7]));
    r.s.hit=0; r.s.held=false; r.run(4);
    CHECK(r.s.hit>0 && r.s.hit<.45 && !r.m.core.fault);
  }
}
static void repAnalytics() {
  Rig r; r.zero(); r.hold(.5); r.run(1); r.hold(0); r.run(.5); r.start(20); r.run(6);
  for (float v : {.5f,.25f}) {
    r.hold(v); r.run(.5/v); r.hold(-.5); r.run(1); r.hold(0); r.run(.2);
    const auto stats = r.m.status().lastRep;
    printf("  rep %.2f %.2f %.2f %.2f\n",stats.rangeM,stats.speed,stats.watts,stats.loss);
    CHECK(fabs(stats.rangeM-.5)<.03 && fabs(stats.speed-v)<.02);
    CHECK(fabs(stats.watts-20*9.80665*v)<3);
    CHECK(fabs(stats.loss-(v==.5f?0:50))<2);
  }
  CHECK(r.m.status().reps==2); r.op(Command::Op::Stop); r.run(1);
  CHECK(r.m.status().lastRep.speed>0); r.start(15); CHECK(!r.m.status().lastRep.speed && !r.m.status().reps);
}
static void repsAfterWalkingOut() {
  Rig r; r.ready(20); r.hold(.5); r.run(1); r.hold(-.5); r.run(1);
  r.hold(.75); r.run(.22);
  CHECK(r.m.status().reps==1 && fabs(r.m.status().lastRep.speed-.5)<.02);
  CHECK(fabs(r.m.status().lastRep.rangeM-.5)<.03);
  r.run(.45); r.hold(-.5); r.run(1);
  CHECK(r.m.status().reps==2 && fabs(r.m.status().lastRep.speed-.75)<.02);
  RepCounter c; c.start(0); double x = 0; const auto go = [&](double to) { while (fabs(to - x) > .004) { x += to > x ? .005 : -.005; c.step(float(x)); } };
  go(.6); for (int i = 0; i < 5; i++) { go(1.1); go(.6); } CHECK(c.reps == 5); CHECK(fabs(c.bottom - .6) < .02 && fabs(c.top - 1.1) < .02);
  go(1.1); go(1.0); go(1.1); go(.95); go(1.1); go(.6); CHECK(c.reps == 6);     // small bounces at the top are not reps
}
// Built with -DSECOND_LAYER_TURNS for the 5 kg rig.
static void handForce() {
  Rig r; r.ready(5);
  r.s.held=false; r.s.hand=5*9.80665+25; r.run(.15);
  CHECK(r.s.v>.1 && r.s.v<.5 && r.s.x>.5);
  const double speed=r.s.v, pos=r.s.x;
  r.s.hand=5*9.80665; r.run(.1);
  CHECK(r.s.x>pos && r.s.v>0 && r.s.v<speed && !r.m.core.fault);
}
static void windingErrors() {
  auto l=config::limits(); l.outerTurns=1; CHECK(!l.valid());
  l=config::limits(); l.maxTravelM=2.35f; CHECK(!l.valid());
  CHECK(kinetiq::rigTravelFits(R,R2,9.5,2.21));
  CHECK(!kinetiq::rigTravelFits(R,R2,9.5,2.22));
  Sim model(1); model.x=0; CHECK(fabs(model.mass()-10.14)<.02);
  model.x=2; CHECK(fabs(model.mass()-12.57)<.001);
  for (int sign : {1,-1}) {
    l=config::limits(); l.payoutSign=sign;
    Rig r(sign,l); r.zero(); r.start(5); r.run(.5);
    for (double offset : {-1.,.5,-.5,1.,0.}) {
      // Rewind differently each cycle, changing geometry only at home.
      r.s.outerTurns=LAYER2+offset;
      r.s.compression=offset<=0 ? .0005 : 0;
      const double crossover = (r.s.boundary()+LAYER2_M)/2;
      const Sim nominal(sign);
      if (offset<0) CHECK(r.s.turnsOut(crossover)>nominal.turnsOut(crossover));
      if (offset>0) CHECK(r.s.turnsOut(crossover)<nominal.turnsOut(crossover));
      if (r.s.compression) CHECK(r.s.turnsOut(.5)>.5/(2*M_PI*R2));
      double error=0,peak=0;
      for (double speed : {.25,-.25}) {
        r.hold(speed);
        for (int i=0;i<760;i++) {
          r.run(.01);
          error=std::max(error,fabs(r.s.x-r.m.core.positionM));
          peak=std::max(peak,double(kgOf(r.s.pullN())));
        }
      }
      CHECK(r.m.core.active() && !r.m.core.fault);
      CHECK(error<.065 && peak<5.9 && peak>4);
      CHECK(r.s.x<.005);
    }
  }
}
static void twoLayers() {
  auto l = config::limits(); CHECK(l.valid()); l.outerRadiusM = .03f; CHECK(!l.valid()); l.outerRadiusM = 0; CHECK(!l.valid());
  for (int sign : {1,-1}) {
    l = config::limits(); l.payoutSign = sign;
    Rig r(sign, l); r.ready(5); CHECK(r.s.x < LAYER2_M - .2);
    CHECK(fabs(kgOf(r.s.pullN()) - 5) < .15); CHECK(fabs(r.m.core.positionM - r.s.x) < .003);   // second layer
    double least = 99, most = 0, off = 0;
    for (double v : {.25, -.25, .25}) { r.hold(v); for (int i = 0; i < 1400 * 4; i++) { r.run(.001); const double kg = kgOf(r.s.pullN()); least = std::min(least, kg); most = std::max(most, kg); off = std::max(off, fabs(r.m.core.positionM - r.s.x)); } }
    CHECK(!r.m.core.fault); CHECK(r.m.core.active()); CHECK(r.s.x > LAYER2_M + .3);
    CHECK(least > 4.2); CHECK(most < 5.7); CHECK(off < .025);          // half a turn of the blend, the friction share and 20 ms of delay
    r.hold(0); r.run(2); CHECK(fabs(kgOf(r.s.pullN()) - 5) < .15); CHECK(fabs(r.m.core.positionM - r.s.x) < .003);   // first layer
    printf("  across both layers: %.2f to %.2f kg, rope read within %.0f mm\n", least, most, off * 1000);
    r.fastestIn = 0; r.s.held = false; r.run(20); CHECK(!r.m.core.active()); CHECK(r.fastestIn < 1.6); CHECK(r.s.x < .05);
    r.hold(0); r.s.x = config::MAX_TRAVEL_M - .05; r.m.core.referenced = false; r.run(1); r.s.held = false; r.op(Command::Op::FindZero); r.run(75);
    CHECK(r.m.core.referenced); CHECK(!r.m.core.fault); CHECK(r.s.x < .005);      // Find zero from the far end, after a restart
    Rig t(sign, l); t.ready(5); t.hold(.5); t.run(4); t.hold(0); t.run(1); CHECK(t.m.core.fault && !strcmp(t.m.core.fault, "travel_limit")); CHECK(!t.s.on());
  }
}
int main() {
  if (LAYER2 > 0) { printf("twoLayers\n"); boot(); findZero(); twoLayers(); windingErrors(); handForce(); printf(failed ? "%d CHECKS FAILED\n" : "all passed\n", failed); return failed != 0; }
#define RUN(f) printf("%s\n", #f); f()
  RUN(historyEvents); RUN(travelReserve); RUN(restartProtection); RUN(variableThermalLimit); RUN(boot); RUN(stuckEnable); RUN(lockedBuild); RUN(needsZero); RUN(findZero); RUN(rightWeight); RUN(reps); RUN(repTargetEndsSet); RUN(slamHomeEndsSet); RUN(letGo); RUN(stopEases); RUN(faultEases);
  RUN(boardHangs); RUN(busLost); RUN(emergencyStop); RUN(driveFault); RUN(phoneLost); RUN(heavierNeedsPull); RUN(rowing); RUN(otherDirection); RUN(busRate);
  RUN(oneTorqueRetry); RUN(retryExhausted); RUN(stopDuringRetry); RUN(releaseDuringRetry);
  RUN(torqueWriteRejected); RUN(torqueReplyLostWhileEasing); RUN(stopNearExit); RUN(reelLimitRejected); RUN(motionFeedbackLost); RUN(hotWeightIncrease);
  RUN(missingMotorTemperature); RUN(moderateOverload); RUN(delayedRelease);
  RUN(hundredKilosLasts); RUN(heavyStopEases); RUN(fiveHeavyReps);
  RUN(directionalModes); RUN(steadyHandSteadyLoad); RUN(sportModes); RUN(repThreshold);
  RUN(handForce); RUN(customCurve); RUN(damper); RUN(newModeRelease); RUN(repAnalytics);
  RUN(letGoArrivesSlowly); RUN(pullStaysNearExit); RUN(answersLast); RUN(setFromTheScreen); RUN(modesFollowYourRange); RUN(repsAfterWalkingOut);
  if (failed) printf("\n%d CHECKS FAILED\n", failed); else printf("\nall passed\n");
  return failed != 0;
}
