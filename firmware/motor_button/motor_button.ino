// Motor button: a wireless STOP and START for one motor unit, by way of the home receiver. Its lights
// show whether the motor really runs, not that a button was pressed.
// For a Seeed XIAO nRF52840 with a Wio-SX1262 radio, on this repository's circuit board.
//
// This is not an emergency stop. Radio can fail, and then neither button does anything.
#include "own_key.h"

#include "button_logic.h"

constexpr uint8_t PIN_STOP = D0;   // the switch to GND, with 100 nF across it
constexpr uint8_t PIN_START = D6;  // the same
// Takes over what was sent to the 74HC595, which hangs on the radio's SPI wires and drives the lights
// and the buzzer. Its pulses also keep the lights alive: without them the board switches all of them
// off within about 0.4 s. So a program that hangs can't go on showing an old state.
constexpr uint8_t PIN_LATCH = D7;

constexpr uint32_t STEP_MS = 10;
constexpr uint32_t REPLY_WAIT_MS = 900;    // the receiver's reply takes about 300 ms
constexpr uint32_t REPORT_AFTER_MS = 30000;  // the usual report waits until nobody uses the buttons

Key stopKey(false);   // held at power-up, it counts as a press
Key startKey(true);   // held at power-up, it does not
Remote remote;
uint32_t usedAt = 0, toldPresses = 0, sentPresses = 0;
bool toldFault = false, sentFault = false, told = false;
bool batteryLow = false;

// ---------- Buttons, lights and buzzer ----------

// Whether the pin was low at any time since the last call. The chip keeps this by itself, also while
// the radio is busy, and it costs no battery.
bool pinLatched(uint8_t pin) {
  const uint32_t p = g_ADigitalPinMap[pin];
  const bool latched = nrf_gpio_pin_latch_get(p);
  nrf_gpio_pin_latch_clear(p);
  return latched;
}

void lookAtKeys() {
  stopKey.look(pinLatched(PIN_STOP), digitalRead(PIN_STOP) == LOW, millis());
  startKey.look(pinLatched(PIN_START), digitalRead(PIN_START) == LOW, millis());
  remote.keys(stopKey, startKey, millis());
}

void showLights(uint8_t bits) {
  digitalWrite(PIN_LATCH, LOW);
  delayMicroseconds(300);  // so long the pin has to rest, or the pulse carries too little
  SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
  SPI.transfer(bits);
  SPI.endTransaction();
  digitalWrite(PIN_LATCH, HIGH);  // stays up until the next time, which fills the board's small store
}

// ---------- One use of the buttons ----------

// A moment of it. Also called while the radio works, so that a press is never missed.
void step(bool sending) {
  stillRunning();
  lookAtKeys();
  remote.tick(millis());
  if (!radioReady || settings.link != kHomeReceiver) remote.cannotSend(millis());
  uint8_t bits = remote.show(millis(), batteryLow, !setting(sensorlink::kBuzzer));
  if (sending) bits &= ~kSound;  // the radio and the buzzer together are a lot for a small battery
  showLights(bits);
  delay(STEP_MS);
}

bool waitForRadio(uint32_t ms, bool sending) {
  for (const uint32_t start = millis(); millis() - start < ms;) {
    if (digitalRead(PIN_LORA_IRQ) == HIGH) return true;
    step(sending);
  }
  return false;
}

// Sends a message. False if the radio did not do it.
bool transmit(const uint8_t* data, size_t size) {
  radio.standby();  // it sleeps between uses, and asleep it neither takes settings nor sends
  if (radio.setOutputPower(POWER_MAX_DBM) != RADIOLIB_ERR_NONE) return false;
  if (radio.startTransmit(data, size) != RADIOLIB_ERR_NONE) return false;
  const bool sent = waitForRadio(1500, true);
  radio.finishTransmit();
  return sent;
}

// Sends a message to the receiver and waits for its reply.
bool exchange(sensorlink::UnitOrder& ask, sensorlink::UnitReply& reply) {
  ask.nodeId = settings.nodeId;
  ask.with.add(sensorlink::kMotorNumber, setting(sensorlink::kMotorNumber));
  uint8_t out[sensorlink::kMaxOrderSize], in[sensorlink::kReplySize];
  const size_t size = sensorlink::encode(ask, ownKey(), out);
  if (size == 0) return false;
  if (!transmit(out, size)) {
    radioReady = startRadio();  // if that fails too, step() shows CHECK
    return false;
  }
  for (const uint32_t start = millis(); millis() - start < REPLY_WAIT_MS;) {
    if (radio.startReceive() != RADIOLIB_ERR_NONE) return false;
    if (!waitForRadio(REPLY_WAIT_MS - (millis() - start), false)) break;
    const size_t length = radio.getPacketLength();
    if (length != sizeof(in) || radio.readData(in, length) != RADIOLIB_ERR_NONE) continue;  // somebody else's
    if (sensorlink::decode(in, length, ownKey(), reply) && reply.nodeId == ask.nodeId && reply.nonce == ask.nonce) return true;
  }
  radio.standby();
  return false;
}

void useButtons() {
  if (!radioReady) radioReady = startRadio();
  batteryLow = readBatteryMv() < BATTERY_SAVE_MV;
  while (!remote.idle()) {
    sensorlink::UnitOrder ask;
    sensorlink::UnitReply reply;
    step(false);
    if (!remote.due(millis(), trueRandom(), ask)) continue;
    if (exchange(ask, reply)) {
      LOG("State %u. %s\n", reply.state, sensorlink::whyText(reply.why));
      remote.heard(reply, millis());
    } else {
      LOG("No reply from the receiver\n");
      remote.missed(millis(), trueRandom());
    }
  }
  showLights(0);
  digitalWrite(PIN_LATCH, LOW);
  if (radioReady) radio.sleep();
  usedAt = millis();
}

// ---------- The usual report ----------

void prepareSensor() {
  // Charge at 100 mA in place of 50
  pinMode(PIN_CHARGING_CURRENT, OUTPUT);
  digitalWrite(PIN_CHARGING_CURRENT, LOW);
  pinMode(PIN_LATCH, OUTPUT);
  digitalWrite(PIN_LATCH, LOW);
  nrf_gpio_cfg_sense_input(g_ADigitalPinMap[PIN_STOP], NRF_GPIO_PIN_PULLUP, NRF_GPIO_PIN_SENSE_LOW);
  nrf_gpio_cfg_sense_input(g_ADigitalPinMap[PIN_START], NRF_GPIO_PIN_PULLUP, NRF_GPIO_PIN_SENSE_LOW);
  delay(5);  // until the capacitors are charged
  pinLatched(PIN_STOP);
  pinLatched(PIN_START);
}

// sensor_node.h asks this every SLEEP_STEP_MS while the remote sleeps.
bool reportNow() {
  lookAtKeys();
  if (!remote.idle()) useButtons();
  const bool news = !told || toldPresses != remote.asked() || toldFault != (stopKey.stuck || startKey.stuck);
  // If nobody has answered ten times, the news waits for the usual report
  return news && failuresInARow < 10 && millis() - usedAt >= REPORT_AFTER_MS;
}

void measure(sensorlink::Report& report, float) {
  sentPresses = remote.asked();
  sentFault = stopKey.stuck || startKey.stuck;
  report.values.add(sensorlink::kCount, sentPresses);
  report.values.add(sensorlink::kSensorFault, sentFault);
}

void reported(bool delivered) {
  if (!delivered) return;
  told = true;
  toldPresses = sentPresses;
  toldFault = sentFault;
}

void setup() { beginNode(); }
void loop() { runNode(); }
