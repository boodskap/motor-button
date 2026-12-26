"""Motor button board for its own case. x and y are the case's own (middle of the case = 0, 0)."""
from boardkit import Board, run
b = Board("motor_button", "Motor button board", version="0.2", date="2026-12-26",
          outline=[(5.2, -18.6), (51.2, -18.6, 2.4), (51.2, 18.6, 2.4), (5.2, 18.6)],
          holes=[(8.2, 15.6, 2.2), (8.2, -15.6, 2.2)],
          notes=["Pins as in motor_button.ino: D0 STOP and D6 START, switches to GND (pull-ups inside the XIAO). D7 takes over what the 74HC595 got on the radio's SPI wires.",
                 "Meant to go dark if the program hangs: the 74HC595's outputs are only on while D7 keeps pulsing. If the program hangs, C5 empties through R4, Q2 lets go of OE, and R3 switches everything off within about 0.4 s."])
b.core(xiao=(39.3, 9.3), wio=(39.3, -9.3), rot=-90, d0="STOP", d6="START", d7="LATCH")
b.battery(plug=(10.0, -8.6), fet=(17.6, -8.8), res=(17.6, -12.2))
b.radio_caps(c10u=(47.2, -7.0), c100n=(47.2, -11.6), rot10=90, rot100=90)
SOT = "Package_TO_SOT_SMD:SOT-23"
B = "Push switches, under the bridges"
b.wires("J2", 2, "STOP", {1: "STOP", 2: "GND"}, (7.4, 9.4), 0, None, B)
b.cap("C3", "100nF", {1: "STOP", 2: "GND"}, (12.0, 9.4), 90, block=B)
b.wires("J3", 2, "START", {1: "START", 2: "GND"}, (7.4, 2.6), 0, None, B)
b.cap("C4", "100nF", {1: "START", 2: "GND"}, (12.0, 2.6), 90, block=B)
B = "Driver for the lights and the buzzer, on the radio's SPI"
b.add("U3", "74xx:74HC595", "Package_SO:SOIC-16_3.9x9.9mm_P1.27mm", "74HC595",
      {8: "GND", 9: None, 10: "+3V3", 11: "LORA_SCK", 12: "LATCH", 13: "OE_N", 14: "LORA_MOSI", 15: "RUNS", 16: "+3V3", 1: "OFF", 2: "CHECK", 3: "SOUND", 4: None, 5: None, 6: None, 7: None},
      (36.8, -9.3), 90, "SN74HC595DR", "Shift register with latch, SOIC-16", B)
b.cap("C7", "100nF", {1: "+3V3", 2: "GND"}, (43.6, -9.3), 90, block=B)
B = "Dark unless D7 keeps pulsing"
b.res("R2", "100k", {1: "LATCH", 2: "GND"}, (25.6, -9.6), 90, block=B)
b.cap("C5", "100nF", {1: "LATCH", 2: "ALIVE_X"}, (25.6, -13.6), 90, block=B)
b.add("D1", "Diode:BAT54S", SOT, "BAT54S", {1: "GND", 2: "ALIVE", 3: "ALIVE_X"}, (21.6, -13.6), 0, "BAT54S", "Two Schottky diodes in series, SOT-23", B)
b.cap("C6", "100nF", {1: "ALIVE", 2: "GND"}, (21.8, -17.0), 0, block=B)
b.res("R4", "1M", {1: "ALIVE", 2: "GND"}, (17.4, -16.8), 0, block=B)
b.add("Q2", "Transistor_FET:AO3400A", SOT, "AO3400A", {1: "ALIVE", 2: "GND", 3: "OE_N"}, (13.0, -15.4), 0, "AO3400A", "N-channel MOSFET, SOT-23", B)
b.res("R3", "100k", {1: "+3V3", 2: "OE_N"}, (26.2, -17.2), 0, block=B)
B = "Lights in the lid"
b.wires("J4", 4, "LIGHTS", {1: "RUNS_OUT", 2: "OFF_OUT", 3: "CHECK_OUT", 4: "GND"}, (26.4, 15.6), 0, {1: "RUN", 2: "OFF", 3: "CHK", 4: "-"}, B)
b.res("R5", "220", {1: "RUNS", 2: "RUNS_OUT"}, (21.6, 13.8), 0, block=B)
b.res("R6", "220", {1: "OFF", 2: "OFF_OUT"}, (21.6, 11.2), 0, block=B)
b.res("R7", "220", {1: "CHECK", 2: "CHECK_OUT"}, (21.6, 8.6), 0, block=B)
B = "Buzzer"
b.add("BZ1", "Device:Buzzer", "Buzzer_Beeper:Buzzer_12x9.5RM7.6", "3V active", {1: "+3V3", 2: "BUZZ-"}, (16.7, 0), 0, "Active 3 V, 12 x 9.5 mm, pins 7.6 mm", "Active buzzer 3 V, 12 mm, at most 30 mA", B, {1: "+"})
b.add("D2", "Diode:1N4148W", "Diode_SMD:D_SOD-123", "1N4148W", {1: "+3V3", 2: "BUZZ-"}, (16.4, 8.4), 90, "1N4148W", "Diode, SOD-123, takes the buzzer coil's kick", B)
b.add("Q3", "Transistor_BJT:MMBT3904", SOT, "MMBT3904", {1: "SOUND_B", 2: "GND", 3: "BUZZ-"}, (15.6, 13.4), 0, "MMBT3904", "NPN transistor, SOT-23", B)
b.res("R8", "1k", {1: "SOUND", 2: "SOUND_B"}, (12.2, 13.8), 90, block=B)
b.res("R9", "10k", {1: "SOUND_B", 2: "GND"}, (15.6, 16.6), 0, block=B)
run(b)
