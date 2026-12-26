#pragma once

#include <cstdint>

#include "driver/gpio.h"
#include "esp_err.h"

#define LED_PIN GPIO_NUM_2
#define LED_BLINK_COUNT 3
#define LED_BLINK_INTERVAL_MS 200

namespace esp_middleware {
namespace io {
namespace led {

/**
 * @brief ESP32 板载 LED GPIO 执行层中间件（固定 GPIO2）。
 */
class Led {
 public:
  explicit Led(bool active_high = true);

  esp_err_t start();
  esp_err_t on();
  esp_err_t off();
  esp_err_t toggle();
  esp_err_t blink(uint32_t count = LED_BLINK_COUNT,
                  uint32_t interval_ms = LED_BLINK_INTERVAL_MS);

 private:
  const int on_level_;
  const int off_level_;
  bool is_on_ = false;
};

}  // namespace led
}  // namespace io
}  // namespace esp_middleware
