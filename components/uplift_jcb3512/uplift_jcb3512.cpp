#include "uplift_jcb3512.h"

namespace esphome {
namespace uplift_jcb3512 {

static const char *const TAG = "uplift_jcb3512";

void UpliftJcb3512::setup() {
  // Safety-critical: pins must boot in INPUT (high-Z) mode so we never
  // accidentally hold a button during boot/flash.
  release_();
  ESP_LOGI(TAG, "Uplift JCB3512 ready. up=%d down=%d  stop_dist=%.1f\"",
           up_pin_->get_pin(), down_pin_->get_pin(), stopping_distance_in_);
}

void UpliftJcb3512::dump_config() {
  ESP_LOGCONFIG(TAG, "Uplift JCB3512:");
  LOG_PIN("  Up Pin:   ", up_pin_);
  LOG_PIN("  Down Pin: ", down_pin_);
  ESP_LOGCONFIG(TAG, "  Stopping distance: %.1f in", stopping_distance_in_);
  ESP_LOGCONFIG(TAG, "  Min/Max height:    %.1f / %.1f in", height_min_in_, height_max_in_);
  this->check_uart_settings(9600);
}

void UpliftJcb3512::loop() {
  // Drain UART and update parser state.
  while (this->available()) {
    uint8_t b;
    if (this->read_byte(&b)) feed_byte_(b);
  }

  // Drive target-tracking state machine.
  if (op_ != Op::IDLE && have_height_) {
    int32_t diff = static_cast<int32_t>(target_raw_) - static_cast<int32_t>(last_raw_);
    int32_t stop_threshold = static_cast<int32_t>(stopping_distance_in_ * 10.0f);
    if (op_ == Op::RAISING) {
      if (diff <= stop_threshold) {
        ESP_LOGI(TAG, "move_to: arrived (target=%.1f cur=%.1f)",
                 raw_to_inches_(target_raw_), raw_to_inches_(last_raw_));
        release_();
        op_ = Op::IDLE;
      }
    } else {  // LOWERING
      if (diff >= -stop_threshold) {
        ESP_LOGI(TAG, "move_to: arrived (target=%.1f cur=%.1f)",
                 raw_to_inches_(target_raw_), raw_to_inches_(last_raw_));
        release_();
        op_ = Op::IDLE;
      }
    }
  }
}

void UpliftJcb3512::feed_byte_(uint8_t b) {
  // Maintain a 4-byte ring of the most recent bytes.
  window_[0] = window_[1];
  window_[1] = window_[2];
  window_[2] = window_[3];
  window_[3] = b;
  if (window_fill_ < 4) window_fill_++;

  if (window_fill_ == 4 && window_[0] == 0x01 && window_[1] == 0x01) {
    handle_frame_(window_[2], window_[3]);
    // Consume the frame so we don't re-match overlapping windows.
    window_fill_ = 0;
  }
}

void UpliftJcb3512::handle_frame_(uint8_t hi, uint8_t lo) {
  uint16_t raw = (uint16_t(hi) << 8) | lo;
  float in = raw_to_inches_(raw);

  // Sanity: the controller can briefly emit garbage on boot. Filter to
  // physically plausible range so HA history isn't polluted.
  if (in < height_min_in_ - 2.0f || in > height_max_in_ + 2.0f) {
    return;
  }

  last_raw_ = raw;
  have_height_ = true;

  // Publish at most every 250 ms or on > 0.05" change to avoid spam.
  uint32_t now = millis();
  bool moved = std::abs(in - last_published_in_) > 0.05f;
  if (height_sensor_ && (moved || now - last_publish_ms_ >= 1000)) {
    height_sensor_->publish_state(in);
    last_published_in_ = in;
    last_publish_ms_ = now;
  }
}

void UpliftJcb3512::release_() {
  if (up_pin_)   up_pin_->pin_mode(gpio::FLAG_INPUT);
  if (down_pin_) down_pin_->pin_mode(gpio::FLAG_INPUT);
}

void UpliftJcb3512::press_up_() {
  // Always release the opposite first to avoid simultaneous press.
  if (down_pin_) down_pin_->pin_mode(gpio::FLAG_INPUT);
  if (up_pin_) {
    up_pin_->pin_mode(gpio::FLAG_OUTPUT);
    up_pin_->digital_write(false);  // active-LOW press
  }
}

void UpliftJcb3512::press_down_() {
  if (up_pin_) up_pin_->pin_mode(gpio::FLAG_INPUT);
  if (down_pin_) {
    down_pin_->pin_mode(gpio::FLAG_OUTPUT);
    down_pin_->digital_write(false);
  }
}

void UpliftJcb3512::start_move_up() {
  ESP_LOGD(TAG, "manual UP");
  op_ = Op::IDLE;  // cancel any pending target
  press_up_();
}

void UpliftJcb3512::start_move_down() {
  ESP_LOGD(TAG, "manual DOWN");
  op_ = Op::IDLE;
  press_down_();
}

void UpliftJcb3512::stop() {
  ESP_LOGD(TAG, "STOP");
  op_ = Op::IDLE;
  release_();
}

void UpliftJcb3512::move_to(float target_inches) {
  if (!have_height_) {
    ESP_LOGW(TAG, "move_to(%.1f) ignored: no height telemetry yet", target_inches);
    return;
  }
  if (target_inches < height_min_in_) target_inches = height_min_in_;
  if (target_inches > height_max_in_) target_inches = height_max_in_;

  target_raw_ = inches_to_raw_(target_inches);
  float cur = current_height_in();
  if (std::abs(target_inches - cur) < 0.2f) {
    ESP_LOGI(TAG, "move_to(%.1f) already there (cur=%.1f)", target_inches, cur);
    op_ = Op::IDLE;
    release_();
    return;
  }
  if (target_inches > cur) {
    ESP_LOGI(TAG, "move_to(%.1f) raising from %.1f", target_inches, cur);
    op_ = Op::RAISING;
    press_up_();
  } else {
    ESP_LOGI(TAG, "move_to(%.1f) lowering from %.1f", target_inches, cur);
    op_ = Op::LOWERING;
    press_down_();
  }
}

}  // namespace uplift_jcb3512
}  // namespace esphome
