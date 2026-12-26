// Stands in for the shared own_key.h and sensor_node.h, with a pretend radio.
#pragma once
#include "Arduino.h"
#include "config.h"
#include "order_link.h"

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);

#define LOG(...) do { if (false) printf(__VA_ARGS__); } while (0)
enum Link : uint8_t { kHomeReceiver = 0, kLorawan = 1 };
struct FakeSettings { uint8_t link = kHomeReceiver; uint16_t nodeId = 9; };
extern FakeSettings settings;
extern uint16_t failuresInARow, fakeBatteryMv;
extern bool radioReady, fakeRadioBroken;
extern int32_t fakeMotorNumber, fakeBuzzer;
constexpr uint8_t PIN_LORA_IRQ = D1;
constexpr int RADIOLIB_ERR_NONE = 0;
const uint8_t* ownKey();
uint32_t trueRandom();
inline int32_t setting(uint8_t code) { return code == sensorlink::kBuzzer ? fakeBuzzer : code == sensorlink::kMotorNumber ? fakeMotorNumber : 0; }
inline uint16_t readBatteryMv() { return fakeBatteryMv; }
inline void stillRunning() {}
inline void beginNode() { prepareSensor(); }
void runNode();

struct FakeRadio {
  bool dead = false, asleep = true, sending = false, listening = false;
  uint8_t got[64];
  size_t length = 0;
  int setOutputPower(int8_t) { return asleep || dead ? -705 : 0; }  // as RadioLib does
  int startTransmit(const uint8_t* data, size_t size);
  int finishTransmit() { fakeIrq = sending = false; return 0; }
  int startReceive() { fakeIrq = false; listening = !asleep; return asleep ? -705 : 0; }
  size_t getPacketLength() { return length; }
  int readData(uint8_t* out, size_t n) { memcpy(out, got, n); return 0; }
  int standby() { fakeIrq = listening = asleep = false; return 0; }
  int sleep() { standby(); asleep = true; return 0; }
};
extern FakeRadio radio;
inline bool startRadio() { if (fakeRadioBroken) return false; radio.standby(); radio.dead = false; return true; }
