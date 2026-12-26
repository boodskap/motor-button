#!/bin/sh
# Checks that need no hardware. Needs g++.
# The radio messages and the payload formatter are tested in the receiver's repository. The two files
# in tests/receiver are copies from there.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
# The sketch itself, with stand-ins for the board and the shared files
cp firmware/motor_button/motor_button.ino firmware/motor_button/button_logic.h firmware/motor_button/config.h \
   firmware/motor_button/sensor_link.h firmware/motor_button/order_link.h "$out"
cp tests/fake_node/*.h tests/test_sketch.cpp "$out"
cp -r tests/receiver "$out"
g++ -std=c++17 -O1 -Wall -Wextra -DMAX_SENSORS=8 -I"$out" "$out/test_sketch.cpp" -o "$out/sketch"
"$out/sketch"
