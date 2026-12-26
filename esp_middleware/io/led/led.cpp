#include "io/led/led.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace esp_middleware {
namespace io {
namespace led {

Led::Led(bool active_high)
    : on_level_(active_high ? 1 : 0),
      off_level_(active_high ? 0 : 1) {}

esp_err_t Led::start() {
  gpio_config_t cfg = {};
  cfg.pin_bit_mask = 1ULL << LED_PIN;
  cfg.mode = GPIO_MODE_OUTPUT;
  esp_err_t err = gpio_config(&cfg);
  return err != ESP_OK ? err : off();
}

esp_err_t Led::on() {
  is_on_ = true;
  return gpio_set_level(LED_PIN, on_level_);
}

esp_err_t Led::off() {
  is_on_ = false;
  return gpio_set_level(LED_PIN, off_level_);
}

esp_err_t Led::toggle() {
  return is_on_ ? off() : on();
}

esp_err_t Led::blink(uint32_t count, uint32_t interval_ms) {
  for (uint32_t i = 0; i < count; ++i) {
    on();
    vTaskDelay(pdMS_TO_TICKS(interval_ms));
    off();
    vTaskDelay(pdMS_TO_TICKS(interval_ms));
  }
  return ESP_OK;
}

}  // namespace led
}  // namespace io
}  // namespace esp_middleware
