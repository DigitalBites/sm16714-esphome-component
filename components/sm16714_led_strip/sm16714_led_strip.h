#pragma once

#include "esphome/core/component.h"
#include "esphome/components/light/addressable_light.h"
#include "esphome/components/light/light_output.h"
#include "esphome/core/hal.h"

#ifdef USE_ESP32

#include <driver/rmt_tx.h>

namespace esphome {
namespace sm16714_led_strip {

class SM16714LightOutput : public light::AddressableLight {
 public:
  void setup() override;
  void write_state(light::LightState *state) override;
  float get_setup_priority() const override;
  
  int32_t size() const override { return this->num_leds_; }
  light::LightTraits get_traits() override;
  void clear_effect_data() override;
  
  void set_pin(uint8_t pin) { this->pin_ = pin; }
  void set_num_leds(uint16_t num_leds) { this->num_leds_ = num_leds; }
  void set_max_refresh_rate(uint32_t interval_us) { this->max_refresh_rate_ = interval_us; }
  
  // SM16714 specific: set current control for each channel (0-31, 5 bits each)
  void set_current_control(uint8_t red, uint8_t green, uint8_t blue, uint8_t white) {
    this->current_red_ = red & 0x1F;
    this->current_green_ = green & 0x1F;
    this->current_blue_ = blue & 0x1F;
    this->current_white_ = white & 0x1F;
  }

 protected:
  light::ESPColorView get_view_internal(int32_t index) const override;
  
  uint8_t pin_;
  uint16_t num_leds_;
  uint32_t max_refresh_rate_{0};
  uint32_t last_refresh_{0};
  
  // SM16714 current control values (5 bits each, default to max = 31)
  uint8_t current_red_{31};
  uint8_t current_green_{31};
  uint8_t current_blue_{31};
  uint8_t current_white_{31};
  
  rmt_channel_handle_t channel_{nullptr};
  rmt_encoder_handle_t encoder_{nullptr};
  
  uint8_t *buf_{nullptr};
  uint8_t *effect_data_{nullptr};
  
  size_t get_buffer_size_() const { return this->num_leds_ * 4; }  // GRBW = 4 bytes per LED
};

}  // namespace sm16714_led_strip
}  // namespace esphome

#endif  // USE_ESP32
