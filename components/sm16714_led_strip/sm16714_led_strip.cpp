#include "sm16714_led_strip.h"

#ifdef USE_ESP32

#include "esphome/core/log.h"
#include "esphome/core/helpers.h"

namespace esphome {
namespace sm16714_led_strip {

static const char *const TAG = "sm16714";

// SM16714 Timing (matching exact working config values)
static const uint32_t SM16714_T0H_NS = 350;  // 0.350us (was 375)
static const uint32_t SM16714_T0L_NS = 850;  // 0.850us (was 875)
static const uint32_t SM16714_T1H_NS = 850;  // 0.850us (was 875)
static const uint32_t SM16714_T1L_NS = 350;  // 0.350us (was 375)
static const uint32_t SM16714_RESET_NS = 400000;  // 400us (was 280us, matching old config)

// RMT clock configuration
static const uint32_t RMT_CLK_FREQ = 80000000;  // 80MHz
static const uint32_t RMT_CLK_DIV = 4;          // Divider for 20MHz resolution

void SM16714LightOutput::setup() {
  ESP_LOGI(TAG, "Setting up SM16714...");
  
  // Allocate pixel buffer
  ExternalRAMAllocator<uint8_t> allocator(ExternalRAMAllocator<uint8_t>::ALLOW_FAILURE);
  this->buf_ = allocator.allocate(this->get_buffer_size_());
  if (this->buf_ == nullptr) {
    ESP_LOGE(TAG, "Cannot allocate LED buffer!");
    this->mark_failed();
    return;
  }
  memset(this->buf_, 0, this->get_buffer_size_());
  
  // Allocate effect data buffer
  this->effect_data_ = allocator.allocate(this->num_leds_);
  if (this->effect_data_ == nullptr) {
    ESP_LOGE(TAG, "Cannot allocate effect data!");
    this->mark_failed();
    return;
  }
  memset(this->effect_data_, 0, this->num_leds_);
  
  // Configure RMT TX channel
  rmt_tx_channel_config_t tx_config = {};
  tx_config.gpio_num = (gpio_num_t)this->pin_;
  tx_config.clk_src = RMT_CLK_SRC_DEFAULT;
  tx_config.resolution_hz = RMT_CLK_FREQ / RMT_CLK_DIV;  // 20MHz resolution
  tx_config.mem_block_symbols = 64;
  tx_config.trans_queue_depth = 4;
  tx_config.flags.invert_out = false;  // First LED works with this OFF
  tx_config.flags.with_dma = false;
  
  ESP_ERROR_CHECK(rmt_new_tx_channel(&tx_config, &this->channel_));
  
  // Create copy encoder
  rmt_copy_encoder_config_t copy_encoder_config = {};
  ESP_ERROR_CHECK(rmt_new_copy_encoder(&copy_encoder_config, &this->encoder_));
  
  ESP_ERROR_CHECK(rmt_enable(this->channel_));
  
  ESP_LOGI(TAG, "SM16714 RGBW LED Strip:");
  ESP_LOGI(TAG, "  Pin: GPIO%d", this->pin_);
  ESP_LOGI(TAG, "  Number of LEDs: %d", this->num_leds_);
  ESP_LOGI(TAG, "  Current Control: R=%d, G=%d, B=%d, W=%d", 
                this->current_red_, this->current_green_, 
                this->current_blue_, this->current_white_);
}

light::LightTraits SM16714LightOutput::get_traits() {
  auto traits = light::LightTraits();
  traits.set_supported_color_modes({light::ColorMode::RGB_WHITE});
  return traits;
}

light::ESPColorView SM16714LightOutput::get_view_internal(int32_t index) const {
  size_t pos = index * 4;
  // SM16714 with inverted bits uses BGRW order
  // Blue is correct at byte0, but Red and Green are swapped
  // Actual mapping: byte0=Blue, byte1=Red, byte2=Green, byte3=White
  return {this->buf_ + pos + 1,  // Red (byte 1)
          this->buf_ + pos + 2,  // Green (byte 2)
          this->buf_ + pos + 0,  // Blue (byte 0)
          this->buf_ + pos + 3,  // White (byte 3)
          this->effect_data_ + index,
          &this->correction_};
}

void SM16714LightOutput::write_state(light::LightState *state) {
  // Check if we need to rate limit
  uint32_t now = micros();
  if (this->max_refresh_rate_ != 0 && (now - this->last_refresh_) < this->max_refresh_rate_) {
    return;
  }
  this->last_refresh_ = now;
  
  // Build the 20-bit current control value
  uint32_t current_control = 0;
  current_control |= (uint32_t)this->current_red_ << 15;
  current_control |= (uint32_t)this->current_green_ << 10;
  current_control |= (uint32_t)this->current_blue_ << 5;
  current_control |= (uint32_t)this->current_white_;
  // NO inversion
  
  // Convert to RMT format
  std::vector<rmt_symbol_word_t> rmt_data;
  float ratio = (float) (RMT_CLK_FREQ / RMT_CLK_DIV) / 1000000000.0f;
  
  // Calculate durations in ticks
  uint16_t t0h_ticks = (uint16_t)(SM16714_T0H_NS * ratio);
  uint16_t t0l_ticks = (uint16_t)(SM16714_T0L_NS * ratio);
  uint16_t t1h_ticks = (uint16_t)(SM16714_T1H_NS * ratio);
  uint16_t t1l_ticks = (uint16_t)(SM16714_T1L_NS * ratio);
  
  // Encode pixel data (BGRW order in buffer)
  // Pure WS2812 style - no inversions at all
  for (size_t i = 0; i < this->get_buffer_size_(); i++) {
    uint8_t byte = this->buf_[i];  // NO inversion
    for (int bit = 7; bit >= 0; bit--) {
      rmt_symbol_word_t symbol;
      if (byte & (1 << bit)) {
        // Bit is 1 → send 1-bit
        symbol.level0 = 1;
        symbol.duration0 = t1h_ticks;
        symbol.level1 = 0;
        symbol.duration1 = t1l_ticks;
      } else {
        // Bit is 0 → send 0-bit
        symbol.level0 = 1;
        symbol.duration0 = t0h_ticks;
        symbol.level1 = 0;
        symbol.duration1 = t0l_ticks;
      }
      rmt_data.push_back(symbol);
    }
  }
  
  // Current control (no inversion)
  for (int bit = 19; bit >= 0; bit--) {
    rmt_symbol_word_t symbol;
    if (current_control & (1 << bit)) {
      symbol.level0 = 1;
      symbol.duration0 = t1h_ticks;
      symbol.level1 = 0;
      symbol.duration1 = t1l_ticks;
    } else {
      symbol.level0 = 1;
      symbol.duration0 = t0h_ticks;
      symbol.level1 = 0;
      symbol.duration1 = t0l_ticks;
    }
    rmt_data.push_back(symbol);
  }
  
  // Add reset/latch
  rmt_symbol_word_t reset_symbol;
  reset_symbol.level0 = 0;
  reset_symbol.duration0 = (uint16_t)(SM16714_RESET_NS * ratio);
  reset_symbol.level1 = 0;
  reset_symbol.duration1 = 0;
  rmt_data.push_back(reset_symbol);
  
  // Transmit
  rmt_transmit_config_t tx_config = {};
  tx_config.loop_count = 0;
  tx_config.flags.eot_level = 0;
  
  esp_err_t error = rmt_transmit(this->channel_, this->encoder_, 
                                  rmt_data.data(), rmt_data.size() * sizeof(rmt_symbol_word_t), 
                                  &tx_config);
  
  if (error != ESP_OK) {
    ESP_LOGE(TAG, "RMT transmit failed: %s (0x%x)", esp_err_to_name(error), error);
    return;
  }
  
  // Wait for transmission to complete
  error = rmt_tx_wait_all_done(this->channel_, 1000);
  if (error != ESP_OK) {
    ESP_LOGE(TAG, "RMT wait failed: %s (0x%x)", esp_err_to_name(error), error);
  }
}

void SM16714LightOutput::clear_effect_data() {
  for (int i = 0; i < this->size(); i++) {
    this->effect_data_[i] = 0;
  }
}

float SM16714LightOutput::get_setup_priority() const { 
  return setup_priority::HARDWARE; 
}

}  // namespace sm16714_led_strip
}  // namespace esphome

#endif  // USE_ESP32
