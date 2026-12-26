// Just enough of Arduino, the nRF52840 and the circuit board to run the sketch on a computer. Time
// passes only in delay().
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum { LOW, HIGH, INPUT, OUTPUT, D0 = 0, D1 = 1, D6 = 6, D7 = 7, PIN_CHARGING_CURRENT = 22 };
enum { NRF_GPIO_PIN_PULLUP, NRF_GPIO_PIN_SENSE_LOW, MSBFIRST, SPI_MODE0 };
extern uint32_t fakeMs;
extern bool fakeStopDown, fakeStartDown, fakeStopLatch, fakeStartLatch, fakeIrq;
void delay(uint32_t ms);
void fakeLatchPulse();
inline uint32_t millis() { return fakeMs; }
inline void delayMicroseconds(uint32_t) {}
inline void pinMode(uint8_t, uint8_t) {}
inline void digitalWrite(uint8_t pin, uint8_t level) { if (pin == D7 && level) fakeLatchPulse(); }
inline int digitalRead(uint8_t pin) { return pin == D0 ? !fakeStopDown : pin == D6 ? !fakeStartDown : fakeIrq; }

static const uint32_t g_ADigitalPinMap[] = {0, 1, 2, 3, 4, 5, 6, 7};
inline void nrf_gpio_cfg_sense_input(uint32_t, int, int) {}
inline uint32_t nrf_gpio_pin_latch_get(uint32_t p) { return p == D0 ? fakeStopLatch : fakeStartLatch; }
// As in the real chip, it stays set while the button is still down.
inline void nrf_gpio_pin_latch_clear(uint32_t p) { p == D0 ? fakeStopLatch = fakeStopDown : fakeStartLatch = fakeStartDown; }

struct SPISettings { SPISettings(uint32_t, int, int) {} };
struct FakeSpi {
  uint8_t shifted = 0;
  void beginTransaction(const SPISettings&) {}
  void transfer(uint8_t b) { shifted = b; }
  void endTransaction() {}
};
extern FakeSpi SPI;
