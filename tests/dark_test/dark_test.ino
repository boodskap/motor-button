// Tries on the finished board whether the lights go dark when a program hangs. Load it in place of
// the motor button's program, with the case open, and load that one again afterwards.
// All three lights shine for three seconds. Then the program stands still, in the worst moment, with
// D7 up. The lights have to go dark by themselves in less than half a second, and stay dark. After
// five seconds it starts again.
#include <SPI.h>

void show(uint8_t bits) {
  digitalWrite(D7, LOW);
  delayMicroseconds(300);
  SPI.beginTransaction(SPISettings(2000000, MSBFIRST, SPI_MODE0));
  SPI.transfer(bits);
  SPI.endTransaction();
  digitalWrite(D7, HIGH);
}

void setup() {
  pinMode(D4, OUTPUT);
  digitalWrite(D4, HIGH);  // the radio must not listen
  pinMode(D7, OUTPUT);
  SPI.begin();
}

void loop() {
  for (int i = 0; i < 300; i++) {
    show(7);
    delay(10);
  }
  delay(5000);
}
