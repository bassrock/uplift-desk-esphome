#pragma once

#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/uart/uart.h"

namespace esphome {
namespace uplift_jcb3512 {

class UpliftJcb3512 : public uart::UARTDevice, public Component {
 public:
  void set_up_pin(InternalGPIOPin *pin) { up_pin_ = pin; }
  void set_down_pin(InternalGPIOPin *pin) { down_pin_ = pin; }
  void set_height_sensor(sensor::Sensor *s) { height_sensor_ = s; }
  void set_stopping_distance(float d) { stopping_distance_in_ = d; }
  void set_height_min(float h) { height_min_in_ = h; }
  void set_height_max(float h) { height_max_in_ = h; }

  void setup() override;
  void loop() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::HARDWARE; }

  // Action API
  void move_to(float target_inches);
  void start_move_up();
  void start_move_down();
  void stop();

  bool has_height() const { return have_height_; }
  float current_height_in() const { return raw_to_inches_(last_raw_); }

 protected:
  enum class Op : uint8_t { IDLE, RAISING, LOWERING };

  void feed_byte_(uint8_t b);
  void handle_frame_(uint8_t hi, uint8_t lo);
  void release_();
  void press_up_();
  void press_down_();
  float raw_to_inches_(uint16_t raw) const { return raw / 10.0f; }
  uint16_t inches_to_raw_(float in) const { return static_cast<uint16_t>(in * 10.0f + 0.5f); }

  InternalGPIOPin *up_pin_{nullptr};
  InternalGPIOPin *down_pin_{nullptr};
  sensor::Sensor *height_sensor_{nullptr};

  float stopping_distance_in_{0.7f};
  float height_min_in_{24.0f};
  float height_max_in_{50.0f};

  // 4-byte sliding window: [01 01 HI LO]
  uint8_t window_[4]{0, 0, 0, 0};
  uint8_t window_fill_{0};

  uint16_t last_raw_{0};
  bool have_height_{false};
  float last_published_in_{-999.0f};
  uint32_t last_publish_ms_{0};

  Op op_{Op::IDLE};
  uint16_t target_raw_{0};
};

}  // namespace uplift_jcb3512
}  // namespace esphome
