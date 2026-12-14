#pragma once

// Plain C++ without ESPHome dependencies, so it can be tested on a computer.

#include <cstddef>
#include <cstdint>
#include <vector>

namespace esphome::p1_crc_x25 {

/// CRC-16, reflected. X-25: poly 0x8408, init and xorout 0xFFFF. DSMR: poly 0xA001, both 0.
inline uint16_t crc16_reflected(const uint8_t *data, size_t len, uint16_t poly, uint16_t init, uint16_t xorout) {
  uint16_t crc = init;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; bit++)
      crc = (crc & 1) ? (crc >> 1) ^ poly : crc >> 1;
  }
  return crc ^ xorout;
}

enum class CheckResult : uint8_t {
  PENDING,       ///< telegram not complete yet
  VALID,         ///< checksum correct; telegram() now ends in a DSMR checksum
  BAD_CHECKSUM,  ///< complete telegram, wrong checksum
  INCOMPLETE,    ///< a new telegram started before the previous one ended
  TOO_LONG,      ///< no end found within the maximum length
};

/// Collects "/ ... !XXXX" and checks XXXX over everything from '/' to '!' inclusive.
class TelegramChecker {
 public:
  explicit TelegramChecker(size_t max_length) : max_length_(max_length) { this->buffer_.reserve(max_length); }

  CheckResult process(uint8_t byte) {
    if (byte == '/') {
      const bool interrupted = this->receiving_;
      this->buffer_.clear();
      this->buffer_.push_back(byte);
      this->receiving_ = true;
      this->end_ = 0;
      return interrupted ? CheckResult::INCOMPLETE : CheckResult::PENDING;
    }
    if (!this->receiving_)
      return CheckResult::PENDING;
    if (this->buffer_.size() >= this->max_length_) {
      this->receiving_ = false;
      return CheckResult::TOO_LONG;
    }
    this->buffer_.push_back(byte);
    if (this->end_ == 0) {
      if (byte == '!')
        this->end_ = this->buffer_.size();
      return CheckResult::PENDING;
    }
    if (this->buffer_.size() < this->end_ + 4)
      return CheckResult::PENDING;

    this->receiving_ = false;
    uint16_t received = 0;
    for (size_t i = 0; i < 4; i++) {
      const int digit = hex_digit(this->buffer_[this->end_ + i]);
      if (digit < 0)
        return CheckResult::BAD_CHECKSUM;
      received = (received << 4) | digit;
    }
    // The meter sends the low byte first.
    received = (received >> 8) | (received << 8);
    if (crc16_reflected(this->buffer_.data(), this->end_, 0x8408, 0xFFFF, 0xFFFF) != received)
      return CheckResult::BAD_CHECKSUM;

    const uint16_t dsmr = crc16_reflected(this->buffer_.data(), this->end_, 0xA001, 0, 0);
    for (size_t i = 0; i < 4; i++)
      this->buffer_[this->end_ + i] = "0123456789ABCDEF"[(dsmr >> (12 - 4 * i)) & 0xF];
    return CheckResult::VALID;
  }

  /// Only meaningful directly after process() returned VALID.
  const std::vector<uint8_t> &telegram() const { return this->buffer_; }

 protected:
  static int hex_digit(uint8_t c) {
    if (c >= '0' && c <= '9')
      return c - '0';
    if (c >= 'A' && c <= 'F')
      return c - 'A' + 10;
    if (c >= 'a' && c <= 'f')
      return c - 'a' + 10;
    return -1;
  }

  size_t max_length_;
  std::vector<uint8_t> buffer_;
  size_t end_{0};  ///< number of bytes up to and including '!', 0 while not seen
  bool receiving_{false};
};

}  // namespace esphome::p1_crc_x25
