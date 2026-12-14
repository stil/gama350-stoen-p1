#pragma once

#include "esphome/components/uart/uart.h"
#include "esphome/core/component.h"
#include "telegram_checker.h"

#include <vector>

namespace esphome::p1_crc_x25 {

/// Read-only UART that only delivers telegrams with a correct CRC-16/X-25 checksum.
class P1CrcX25 : public uart::UARTComponent, public Component, public uart::UARTDevice {
 public:
  explicit P1CrcX25(size_t max_telegram_length) : checker_(max_telegram_length) {
    this->output_.reserve(max_telegram_length);
  }

  void loop() override;
  void dump_config() override;

  // UARTComponent, used by the component that reads the checked telegrams.
  // Nothing is ever written to the meter.
  using uart::UARTComponent::write_array;
  void write_array(const uint8_t *data, size_t len) override {}
  bool peek_byte(uint8_t *data) override;
  bool read_array(uint8_t *data, size_t len) override;
  size_t available() override { return this->output_.size() - this->output_pos_; }
  uart::UARTFlushResult flush() override { return uart::UARTFlushResult::UART_FLUSH_RESULT_ASSUMED_SUCCESS; }
#if defined(USE_ESP8266) || defined(USE_ESP32)
  void load_settings(bool dump_config) override {}
#endif

 protected:
  void check_logger_conflict() override {}
  void handle_byte_(uint8_t byte);

  TelegramChecker checker_;
  std::vector<uint8_t> output_;
  size_t output_pos_{0};
  uint32_t valid_{0};
  uint32_t rejected_{0};
};

}  // namespace esphome::p1_crc_x25
