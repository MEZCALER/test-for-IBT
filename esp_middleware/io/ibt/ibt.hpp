#pragma once

#include <cstdint>

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_err.h"

namespace esp_middleware {
namespace io {
namespace ibt {

/**
 * @brief IBT 双路 PWM 驱动板执行层中间件。
 *
 * speed > 0：in1 输出 PWM，in2 为 0；
 * speed < 0：in1 为 0，in2 输出 PWM；
 * speed = 0：两路均为 0。
 * 不做限幅或控制逻辑，调用方保证 speed 在 [-1.0, 1.0]。
 */
class IBT {
 public:
  IBT(gpio_num_t in1_gpio, ledc_channel_t in1_channel,
      gpio_num_t in2_gpio, ledc_channel_t in2_channel,
      ledc_timer_t timer, uint32_t frequency_hz = 16000,
      ledc_timer_bit_t resolution = LEDC_TIMER_8_BIT);

  esp_err_t start();
  esp_err_t stop();
  esp_err_t set(float speed);

 private:
  const gpio_num_t in1_gpio_;
  const ledc_channel_t in1_channel_;
  const gpio_num_t in2_gpio_;
  const ledc_channel_t in2_channel_;
  const ledc_timer_t timer_;
  const uint32_t frequency_hz_;
  const ledc_timer_bit_t resolution_;
};

}  // namespace ibt
}  // namespace io
}  // namespace esp_middleware
