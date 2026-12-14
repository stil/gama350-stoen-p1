#include "p1_crc_x25.h"
#include "esphome/core/log.h"

#include <algorithm>
#include <cinttypes>
#include <cstring>

namespace esphome::p1_crc_x25 {

static const char *const TAG = "p1_crc_x25";
static constexpr uint32_t SUMMARY_INTERVAL = 60;  // telegrams, about one minute

void P1CrcX25::loop() {
  uint8_t chunk[128];
  uart::UARTComponent *source = this->uart::UARTDevice::parent_;
  for (size_t waiting = source->available(); waiting > 0;) {
    const size_t len = std::min(waiting, sizeof(chunk));
    if (!source->read_array(chunk, len))
      return;
    for (size_t i = 0; i < len; i++)
      this->handle_byte_(chunk[i]);
    waiting -= len;
  }
}

void P1CrcX25::handle_byte_(uint8_t byte) {
  const char *reason;
  switch (this->checker_.process(byte)) {
    case CheckResult::PENDING:
      return;
    case CheckResult::VALID:
      this->output_ = this->checker_.telegram();
      this->output_pos_ = 0;
      this->valid_++;
      this->status_clear_warning();
      if (this->valid_ == 1) {
        ESP_LOGI(TAG, "First telegram with a correct checksum received");
      } else if (this->valid_ % SUMMARY_INTERVAL == 0) {
        ESP_LOGD(TAG, "Checksums since start: %" PRIu32 " correct, %" PRIu32 " rejected", this->valid_,
                 this->rejected_);
      }
      return;
    case CheckResult::BAD_CHECKSUM:
      reason = "wrong checksum";
      break;
    case CheckResult::INCOMPLETE:
      reason = "incomplete";
      break;
    case CheckResult::TOO_LONG:
    default:
      reason = "too long";
      break;
  }
  this->rejected_++;
  this->status_set_warning();
  ESP_LOGW(TAG, "Telegram rejected: %s (%" PRIu32 " rejected, %" PRIu32 " correct since start)", reason,
           this->rejected_, this->valid_);
}

bool P1CrcX25::peek_byte(uint8_t *data) {
  if (this->available() == 0)
    return false;
  *data = this->output_[this->output_pos_];
  return true;
}

bool P1CrcX25::read_array(uint8_t *data, size_t len) {
  if (len > this->available())
    return false;
  memcpy(data, this->output_.data() + this->output_pos_, len);
  this->output_pos_ += len;
  return true;
}

void P1CrcX25::dump_config() {
  ESP_LOGCONFIG(TAG,
                "P1 checksum check (CRC-16/X-25):\n"
                "  Correct: %" PRIu32 "\n"
                "  Rejected: %" PRIu32,
                this->valid_, this->rejected_);
}

}  // namespace esphome::p1_crc_x25
