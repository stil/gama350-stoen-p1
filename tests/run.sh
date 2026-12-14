#!/bin/sh
# Builds and runs the checksum tests on this computer. No ESPHome needed.
set -e
cd "$(dirname "$0")"
${CXX:-c++} -std=c++20 -O2 -Wall -Wextra -I../components/p1_crc_x25 test_telegram_checker.cpp -o test_telegram_checker
./test_telegram_checker
