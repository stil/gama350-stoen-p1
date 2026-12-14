// Tests for components/p1_crc_x25/telegram_checker.h. Run with tests/run.sh.
// The telegram is made up: no real meter ID or readings.

#include "telegram_checker.h"

#include <cstdio>
#include <cstring>
#include <string>

using namespace esphome::p1_crc_x25;

static int failures = 0;

static void expect(const char *name, bool ok) {
  printf("%s  %s\n", ok ? "ok  " : "FAIL", name);
  if (!ok)
    failures++;
}

static uint16_t x25(const std::string &s) {
  return crc16_reflected(reinterpret_cast<const uint8_t *>(s.data()), s.size(), 0x8408, 0xFFFF, 0xFFFF);
}

static uint16_t dsmr(const std::string &s) {
  return crc16_reflected(reinterpret_cast<const uint8_t *>(s.data()), s.size(), 0xA001, 0, 0);
}

struct Counts {
  int valid = 0, bad = 0, incomplete = 0, too_long = 0;
  std::string last;
};

static Counts run(const std::string &data, size_t max_length = 1700) {
  Counts c;
  TelegramChecker checker(max_length);
  for (char byte : data) {
    switch (checker.process(static_cast<uint8_t>(byte))) {
      case CheckResult::VALID:
        c.valid++;
        c.last.assign(checker.telegram().begin(), checker.telegram().end());
        break;
      case CheckResult::BAD_CHECKSUM:
        c.bad++;
        break;
      case CheckResult::INCOMPLETE:
        c.incomplete++;
        break;
      case CheckResult::TOO_LONG:
        c.too_long++;
        break;
      case CheckResult::PENDING:
        break;
    }
  }
  return c;
}

int main() {
  // Published check values for both checksums.
  expect("CRC-16/X-25 check value", x25("123456789") == 0x906E);
  expect("CRC-16/ARC (DSMR) check value", dsmr("123456789") == 0xBB3D);

  const std::string body = "/EGM5SM310\r\n\r\n"
                           "0-0:1.0.0(260101120000W)\r\n"
                           "1-0:1.8.0(001234.567*kWh)\r\n"
                           "1-0:1.8.1(001234.567*kWh)\r\n"
                           "1-0:2.8.0(000000.000*kWh)\r\n"
                           "1-0:1.7.0(00.500*kW)\r\n"
                           "1-0:2.7.0(00.000*kW)\r\n"
                           "0-0:96.1.0(00000000000000)\r\n"
                           "!";
  const uint16_t crc = x25(body);
  char text[5];
  // The meter sends the low byte first.
  snprintf(text, sizeof(text), "%02X%02X", crc & 0xFF, crc >> 8);
  const std::string good = body + text + "\r\n";

  Counts c = run(good);
  expect("good telegram accepted", c.valid == 1 && c.bad == 0);
  snprintf(text, sizeof(text), "%04X", dsmr(body));
  expect("forwarded unchanged, with a DSMR checksum", c.last == body + text);

  snprintf(text, sizeof(text), "%04X", crc);
  expect("high byte first is rejected", run(body + text + "\r\n").bad == 1);
  expect("non-hex checksum is rejected", run(body + "12G4\r\n").bad == 1);

  int accepted = 0;
  for (size_t i = 0; i < body.size(); i++) {
    for (int bit = 0; bit < 8; bit++) {
      std::string t = good;
      t[i] ^= 1 << bit;
      accepted += run(t).valid;
    }
  }
  expect("every single bit error is rejected", accepted == 0);

  accepted = 0;
  for (size_t i = 0; i < body.size(); i++) {
    if (body[i] < '0' || body[i] > '9')
      continue;
    for (char digit = '0'; digit <= '9'; digit++) {
      std::string t = good;
      t[i] = digit;
      if (digit != body[i])
        accepted += run(t).valid;
    }
  }
  expect("every single wrong digit is rejected", accepted == 0);

  c = run(good.substr(40) + good + good);
  expect("starting mid-telegram: next ones accepted", c.valid == 2 && c.bad == 0);
  c = run(good.substr(0, 80) + good);
  expect("interrupted telegram reported, next accepted", c.incomplete == 1 && c.valid == 1);
  c = run(good + good, 100);
  expect("telegram over the length limit is dropped", c.too_long == 2 && c.valid == 0);

  printf("%s\n", failures == 0 ? "All tests passed" : "TESTS FAILED");
  return failures == 0 ? 0 : 1;
}
