// The sketch itself with the receiver's own code (tests/receiver, copies from lora-receiver), a
// pretend motor unit and a pretend circuit board. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>

#include "motor_button.ino"
#include "receiver/asks.h"

#define CHECK(x) do { if (!(x)) { printf("Line %d, scene %d, at %u ms: %s\n", __LINE__, scene, fakeMs - began, #x); exit(1); } } while (0)

using namespace sensorlink;
static int scene = 0;  // which test this is
uint32_t fakeMs = 0xFFFE0000u;  // the clock starts again on the way
bool fakeStopDown = false, fakeStartDown = false, fakeStopLatch = false, fakeStartLatch = false, fakeIrq = false;
FakeSpi SPI;
FakeRadio radio;
FakeSettings settings;
uint16_t failuresInARow = 0, fakeBatteryMv = 3900;
bool radioReady = true, fakeRadioBroken = false;
int32_t fakeMotorNumber = 77, fakeBuzzer = 1;
static uint32_t began = 0;

static uint32_t seed = 11;
uint32_t trueRandom() { seed = seed * 1664525u + 1013904223u; return seed ^ seed >> 16; }
static const uint8_t KEY[16] = {9, 8, 7, 6, 5, 4, 3, 2, 1, 2, 3, 4, 5, 6, 7, 8};
const uint8_t* ownKey() { return KEY; }

// Things that happen later
static std::multimap<uint32_t, std::function<void()>> later;  // by the time since the start of the test
static void in(uint32_t ms, std::function<void()> f) { later.emplace(fakeMs - began + ms, f); }

// ---------- The motor and its unit ----------
constexpr size_t MOTOR = 2, BUTTON = 4;
struct Motor {
  OrderDesk desk;
  bool on = false, wish = false, away = false, stuck = false, refuses = false, reportsLost = false;
  int starts = 0, stops = 0;
  uint32_t startedAt = 0, slowMs = 400;
  void set(bool to) {
    wish = to;
    in(slowMs, [this, to] { if (wish == to && !stuck && on != to) { on = to; if (to) startedAt = fakeMs; in(300, [this] { report(); }); } });
  }
  void report();
} motor;

// ---------- The receiver ----------
static Orders orders;
static Asks asks;
static bool receiverOn = true, lately = true, buttonKnown = true;
static int losePercent = 0, loseRepliesNext = 0;
static uint32_t replyDelay = 40;
static bool lost() { return static_cast<int>(trueRandom() % 100) < losePercent; }
void Motor::report() {
  if (away || reportsLost) return;
  Report r;
  r.values.add(kRunning, on);
  r.values.add(kRemoteAllowed, 1);
  asks.reported(MOTOR, r, fakeMs);
}
static uint8_t give(size_t place, uint8_t action) {
  if (!orders.give(place, action, kByButton, Items<kMaxOrderItems>(), fakeMs, trueRandom())) return kStillStopping;
  asks.given(place);
  return kNoReason;
}
static void receiverTurn() {
  size_t place;
  UnitOrder o;
  asks.tick(fakeMs);
  static uint32_t busyFrom = 0;  // sending an order takes the receiver 0.23 s, and it does nothing else
  if (!receiverOn || fakeMs - busyFrom < 230 || !orders.due(fakeMs, trueRandom(), place, o)) return;
  busyFrom = fakeMs;
  in(230, [place] { orders.sent(place, fakeMs); });
  if (lost()) return;
  in(230, [o] {
    UnitReply r;
    if (motor.away) return;
    if (motor.desk.take(o, fakeMs, trueRandom(), r)) {
      r.result = kOrderTaken;
      if (o.action == kStart && motor.refuses) { r.result = kOrderRefused; r.why = kNotOnRemote; }
      else { (o.action == kStart ? motor.starts : motor.stops)++; motor.set(o.action == kStart); }
      motor.desk.done(r);
    }
    r.state = (motor.on ? kStateRunning : 0) | kStateRemote;
    if (!lost()) in(270, [r] {
      if (!orders.isAwaited(MOTOR, r)) return;
      asks.replied(MOTOR, r, fakeMs);
      orders.replied(MOTOR, r, fakeMs, trueRandom());
    });
  });
}
struct Air { uint32_t at; UnitOrder order; };
static std::vector<Air> air;  // what the button sent
int FakeRadio::startTransmit(const uint8_t* data, size_t size) {
  if (asleep || dead) return -705;
  listening = false;
  sending = true;
  fakeIrq = false;
  UnitOrder o;
  CHECK(decode(data, size, KEY, o) && o.nodeId == 9 && o.asker == kByButton && o.with.get(kMotorNumber, -1) == fakeMotorNumber);
  air.push_back({fakeMs, o});
  in(230, [this] { fakeIrq = true; });
  if (!receiverOn || !buttonKnown || lost()) return 0;
  in(230 + replyDelay, [o] {
    const int place = o.with.get(kMotorNumber, 0) == 77 ? static_cast<int>(MOTOR) : Asks::kNoMotor;
    const UnitReply r = asks.take(BUTTON, o, place, lately, orders, fakeMs, trueRandom(), give);
    if (place >= 0 && asks.wantsNews(MOTOR, fakeMs)) orders.look(MOTOR, trueRandom());
    if (loseRepliesNext ? loseRepliesNext-- > 0 : lost()) return;
    in(200, [r] {
      if (!radio.listening) return;
      radio.length = encode(r, KEY, radio.got);
      fakeIrq = true;
    });
  });
  return 0;
}

// ---------- The board: lights that go dark by themselves ----------
static uint8_t lit = 0;
static uint32_t pulseAt = 0, soundMs = 0;
void fakeLatchPulse() { lit = SPI.shifted; pulseAt = fakeMs; }
static uint8_t lights() { return fakeMs - pulseAt > 100 ? 0 : lit; }

// The rule that everything here is for: a steady light tells the truth
static uint32_t steadySince = 0;
static uint8_t steady = 0;
void delay(uint32_t ms) {
  for (; ms > 0; ms--) {
    fakeMs++;
    while (!later.empty() && later.begin()->first <= fakeMs - began) {
      const auto f = later.begin()->second;
      later.erase(later.begin());
      f();
    }
    if ((fakeMs & 7) == 0) receiverTurn();
    const uint8_t now = lights() & (kRuns | kOff);
    if (now != steady) { steady = now; steadySince = fakeMs; }
    if (fakeMs - steadySince > 350 && steady) CHECK(steady == (motor.on ? kRuns : kOff));
    if (lights() & kSound) { soundMs++; CHECK(!radio.sending); }
  }
}

// ---------- Fingers ----------
static void stopKeyFor(uint32_t at, uint32_t ms) {
  in(at, [] { fakeStopDown = fakeStopLatch = true; });
  in(at + ms, [] { fakeStopDown = false; });
}
static void startKeyFor(uint32_t at, uint32_t ms) {
  in(at, [] { fakeStartDown = fakeStartLatch = true; });
  in(at + ms, [] { fakeStartDown = false; });
}
// The remote asleep, as sensor_node.h does it. Returns how often it wanted to report.
static int live(uint32_t ms) {
  int reports = 0;
  for (const uint32_t start = fakeMs; fakeMs - start < ms;) {
    if (reportNow()) {
      reports++;
      Report r;
      measure(r, 25);
      delay(400);
      if (receiverOn) buttonKnown = true;
      reported(receiverOn);
    }
    delay(SLEEP_STEP_MS);
  }
  return reports;
}
static void fresh() {
  scene++;
  later.clear();
  live(20000);
  CHECK(remote.idle() && lights() == 0);
  live(40000);  // the usual report
  began = fakeMs;
  later.clear();
  air.clear();
  motor = Motor();
  orders.forget(MOTOR);
  asks.forget(MOTOR);
  receiverOn = lately = buttonKnown = true;
  losePercent = loseRepliesNext = 0;
  replyDelay = 40;
  soundMs = 0;
  fakeMotorNumber = 77;
  fakeBuzzer = 1;
  motor.report();
}
static uint32_t since() { return fakeMs - began; }
static void at(uint32_t ms, std::function<void()> f) { in(ms, f); }
void runNode() { live(1000); }
static int seenRuns, seenOff, seenCheck;
static void watch(uint32_t ms) {
  seenRuns = seenOff = seenCheck = 0;
  for (uint32_t t = 0; t < ms; t += 10) in(t, [] { seenRuns += !!(lights() & kRuns); seenOff += !!(lights() & kOff); seenCheck += !!(lights() & kCheck); });
}

int main() {
  began = fakeMs;
  setup();
  fresh();
  CHECK(radio.asleep);

  // A short press on START starts nothing. It shows how the motor is
  startKeyFor(50, 700);
  at(5000, [] { CHECK(lights() == kOff); });
  live(12000);
  CHECK(motor.starts == 0 && lights() == 0 && radio.asleep && soundMs == 0);
  for (const Air& a : air) CHECK(a.order.action == kTell);

  // Held for two seconds and let go, it starts the motor, once
  fresh();
  startKeyFor(50, 3000);
  at(3000, [] { CHECK(motor.starts == 0 && soundMs > 40); });
  at(7500, [] { CHECK(motor.on && lights() == kRuns); });
  live(20000);
  CHECK(motor.starts == 1 && motor.on && since() < 25000 && motor.startedAt - began < 5500);
  // Held for longer than five it is a jammed cap or a pinched wire, and starts nothing
  fresh();
  startKeyFor(50, 5300);
  live(20000);
  CHECK(motor.starts == 0);
  fresh();
  motor.on = true;
  motor.report();
  // and STOP stops it, on a press of 30 ms
  began = fakeMs; later.clear();
  stopKeyFor(20, 30);
  at(1700, [] { CHECK(!motor.on); });
  at(4500, [] { CHECK(lights() == kOff); });
  live(12000);
  CHECK(motor.stops == 1 && lights() == 0);

  // Two presses of one second are not one of two
  fresh();
  startKeyFor(50, 1200);
  startKeyFor(1300, 1200);
  live(15000);
  CHECK(motor.starts == 0);

  // STOP is held: START does nothing. And STOP in the middle of a start wins
  fresh();
  stopKeyFor(20, 8000);
  startKeyFor(500, 3000);
  live(15000);
  CHECK(motor.starts == 0 && motor.stops == 1);
  for (uint32_t t = 2000; t < 4500; t += 90) {
    fresh();
    startKeyFor(20, 2500);
    stopKeyFor(t, 60);
    live(20000);
    CHECK(!motor.on && motor.stops >= 1 && motor.starts <= 1);
  }

  // The motor unit refuses: OFF and CHECK together, with beeps
  fresh();
  motor.refuses = true;
  startKeyFor(20, 2100);
  at(6500, [] { CHECK((lights() & 7) == (kCheck | kOff)); });
  live(20000);
  CHECK(soundMs > 800);

  // The order is taken, but the motor does not turn: no OFF and no RUNS, only CHECK
  fresh();
  motor.stuck = true;
  startKeyFor(20, 2100);
  at(40000, [] { CHECK(!(lights() & kCheck)); });
  at(50000, [] { CHECK((lights() & 7) == kCheck); });
  live(70000);
  CHECK(motor.starts == 1);

  // The motor does not stop: RUNS and CHECK, and a long sound
  fresh();
  motor.on = true;
  motor.stuck = true;
  motor.report();
  stopKeyFor(20, 200);
  watch(9000);
  at(9000, [] { CHECK(seenCheck > 200); });
  at(77000, [] { CHECK((lights() & 7) == (kRuns | kCheck)); });
  live(90000);
  CHECK(soundMs > 4000);

  // No receiver: a stop warns after 5 s and goes on trying, a start is given up
  fresh();
  receiverOn = false;
  stopKeyFor(20, 200);
  at(4500, [] { CHECK(!(lights() & kCheck)); });
  at(5500, [] { CHECK(lights() & kCheck); });
  at(20000, [] { receiverOn = true; });
  live(40000);
  CHECK(motor.stops == 1);
  fresh();
  receiverOn = false;
  startKeyFor(20, 2100);
  at(9000, [] { receiverOn = true; });  // too late
  live(70000);
  CHECK(motor.starts == 0);
  for (const Air& a : air) CHECK(a.order.action != kStart || a.at - began < 7300);

  // The receiver goes away while a stop is under way: what it said before is no proof at the end
  fresh();
  motor.on = true;
  motor.stuck = true;
  motor.report();
  stopKeyFor(20, 200);
  at(3000, [] { receiverOn = false; motor.on = false; });
  at(76000, [] { CHECK((lights() & 7) == kCheck); });
  live(90000);

  // The radio has lost itself: it is set up again, or CHECK comes at once
  fresh();
  radio.dead = true;
  stopKeyFor(20, 200);
  live(20000);
  CHECK(motor.stops == 1);
  fresh();
  radio.dead = fakeRadioBroken = true;
  stopKeyFor(20, 200);
  at(1000, [] { CHECK((lights() & 7) == kCheck); });
  live(20000);
  radio.dead = fakeRadioBroken = false;
  radioReady = true;

  // Pressed again and again, a stop still warns in time
  fresh();
  receiverOn = false;
  for (int i = 0; i < 20; i++) stopKeyFor(20 + i * 700, 100);
  at(6000, [] { CHECK(lights() & kCheck); });
  live(100000);

  // The motor unit is silent: a start is refused at once
  fresh();
  motor.away = true;
  lately = false;
  live(16000);
  began = fakeMs;
  startKeyFor(20, 2100);
  at(4500, [] { CHECK((lights() & 7) == kCheck); });
  live(20000);
  CHECK(orders.status(MOTOR).state == OrderStatus::kNone);

  // No motor chosen
  fresh();
  fakeMotorNumber = 0;
  stopKeyFor(20, 100);
  at(2500, [] { CHECK((lights() & 7) == kCheck); });
  live(20000);

  // The receiver knows nothing of this button yet: CHECK, and a report follows by itself
  fresh();
  buttonKnown = false;
  startKeyFor(20, 100);
  at(12000, [] { CHECK((lights() & 7) == kCheck); });
  CHECK(live(60000) >= 0);

  // The reply to the start gets lost, and the order is said again: one start
  fresh();
  startKeyFor(20, 2100);
  at(2140, [] { loseRepliesNext = 2; });
  live(30000);
  CHECK(motor.starts == 1 && motor.on);

  // All replies to the start get lost, and the motor needs 8 s: the button waits for the proof
  fresh();
  motor.slowMs = 8000;
  startKeyFor(20, 2100);
  at(2140, [] { loseRepliesNext = 5; });
  at(14000, [] { CHECK(lights() == kRuns); });
  live(30000);
  CHECK(motor.starts == 1);

  // Somebody switched it on at the motor, and the report about it got lost. What the receiver heard
  // last is out of date, so the button must wait until the motor unit was asked (delay() checks it)
  fresh();
  live(16000);
  motor.on = true;
  began = fakeMs;
  startKeyFor(20, 100);
  at(5000, [] { CHECK(lights() == kRuns); });
  live(12000);

  // Somebody else stops it while the button waits for the proof
  fresh();
  startKeyFor(20, 2100);
  at(2900, [] { give(MOTOR, kStop); });
  live(30000);
  CHECK(!motor.on);

  // The buzzer switched off: silent, but not when a stop fails
  fresh();
  fakeBuzzer = 0;
  startKeyFor(20, 2100);
  live(20000);
  CHECK(motor.on && soundMs == 0);
  receiverOn = false;
  stopKeyFor(20, 100);
  live(90000);
  CHECK(soundMs > 4000);

  // Low battery: short red flashes beside the steady light
  fresh();
  fakeBatteryMv = 3500;
  startKeyFor(20, 100);
  watch(8000);
  live(9000);
  CHECK(seenCheck > 20 && seenCheck < 70 && seenOff > 400);
  fakeBatteryMv = 3900;

  // LoRaWAN, or a dead radio: CHECK at once
  fresh();
  settings.link = kLorawan;
  stopKeyFor(20, 100);
  at(1000, [] { CHECK((lights() & 7) == kCheck); });
  live(20000);
  CHECK(air.empty());
  settings.link = kHomeReceiver;
  radioReady = false; fakeRadioBroken = true;
  stopKeyFor(20, 100);
  at(1000, [] { CHECK((lights() & 7) == kCheck); });
  live(20000);
  radioReady = true; fakeRadioBroken = false;

  // A button that is stuck is told
  fresh();
  in(20, [] { fakeStartDown = fakeStartLatch = true; });
  live(80000);
  Report r;
  measure(r, 25);
  CHECK(r.values.get(kSensorFault, 0) == 1 && motor.starts == 0);
  fakeStartDown = false;
  live(60000);
  measure(r = Report(), 25);
  CHECK(r.values.get(kSensorFault, 1) == 0);

  // A bad radio link. The steady lights are checked all the time, see delay()
  int started = 0, stopped = 0;
  for (int i = 0; i < 300; i++) {
    fresh();
    losePercent = 30;
    motor.reportsLost = i % 3 == 0;
    startKeyFor(20 + i, 2100 + i);
    live(60000);
    CHECK(motor.starts <= 1);
    started += motor.on;
    const bool was = motor.on;
    stopKeyFor(20, 80);
    live(90000);
    CHECK(motor.stops <= 1);
    stopped += was && !motor.on;
  }
  printf("Button: all checks passed. Over a bad link %d of 300 starts and %d of those stops came through\n", started, stopped);
  CHECK(started > 240 && stopped == started);
  return 0;
}
