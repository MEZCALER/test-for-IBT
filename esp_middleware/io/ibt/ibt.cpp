#include "ibt.hpp"

namespace {

bool g_timer_configured[LEDC_TIMER_MAX] = {};

esp_err_t write_channel(ledc_channel_t ch, uint32_t duty) {
  esp_err_t err = ledc_set_duty(LEDC_LOW_SPEED_MODE, ch, duty);
  return err != ESP_OK ? err : ledc_update_duty(LEDC_LOW_SPEED_MODE, ch);
}

esp_err_t config_channel(gpio_num_t gpio, ledc_channel_t ch,
                         ledc_timer_t timer) {
  ledc_channel_config_t cfg = {};
  cfg.gpio_num = gpio;
  cfg.speed_mode = LEDC_LOW_SPEED_MODE;
  cfg.channel = ch;
  cfg.timer_sel = timer;
  return ledc_channel_config(&cfg);
}

}  // namespace

namespace esp_middleware {
namespace io {
namespace ibt {

IBT::IBT(gpio_num_t in1_gpio, ledc_channel_t in1_channel,
         gpio_num_t in2_gpio, ledc_channel_t in2_channel,
         ledc_timer_t timer, uint32_t frequency_hz,
         ledc_timer_bit_t resolution)
    : in1_gpio_(in1_gpio),
      in1_channel_(in1_channel),
      in2_gpio_(in2_gpio),
      in2_channel_(in2_channel),
      timer_(timer),
      frequency_hz_(frequency_hz),
      resolution_(resolution) {}

esp_err_t IBT::start() {
  if (!g_timer_configured[timer_]) {
    ledc_timer_config_t cfg = {};
    cfg.speed_mode = LEDC_LOW_SPEED_MODE;
    cfg.duty_resolution = resolution_;
    cfg.timer_num = timer_;
    cfg.freq_hz = frequency_hz_;
    cfg.clk_cfg = LEDC_AUTO_CLK;
    esp_err_t err = ledc_timer_config(&cfg);
    if (err != ESP_OK) {
      return err;
    }
    g_timer_configured[timer_] = true;
  }

  esp_err_t err = config_channel(in1_gpio_, in1_channel_, timer_);
  return err != ESP_OK ? err : config_channel(in2_gpio_, in2_channel_, timer_);
}

esp_err_t IBT::stop() {
  esp_err_t err1 = ledc_stop(LEDC_LOW_SPEED_MODE, in1_channel_, 0);
  esp_err_t err2 = ledc_stop(LEDC_LOW_SPEED_MODE, in2_channel_, 0);
  return err1 != ESP_OK ? err1 : err2;
}

esp_err_t IBT::set(float speed) {
  const float max_val = static_cast<float>((uint32_t{1} << resolution_) - 1);

  // 先清零另一路，再写入有效路
  if (speed > 0.0f) {
    const uint32_t duty = static_cast<uint32_t>(speed * max_val + 0.5f);
    esp_err_t err = write_channel(in2_channel_, 0);
    return err != ESP_OK ? err : write_channel(in1_channel_, duty);
  }
  if (speed < 0.0f) {
    const uint32_t duty = static_cast<uint32_t>(-speed * max_val + 0.5f);
    esp_err_t err = write_channel(in1_channel_, 0);
    return err != ESP_OK ? err : write_channel(in2_channel_, duty);
  }
  esp_err_t err1 = write_channel(in1_channel_, 0);
  esp_err_t err2 = write_channel(in2_channel_, 0);
  return err1 != ESP_OK ? err1 : err2;
}

}  // namespace ibt
}  // namespace io
}  // namespace esp_middleware
