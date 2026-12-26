#include "motor_task.hpp"
#include "pin_config.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "io/ibt/ibt.hpp"
#include "io/led/led.hpp"

#define delay_ms(ms) vTaskDelay(pdMS_TO_TICKS(ms))

using esp_middleware::io::ibt::IBT;
using esp_middleware::io::led::Led;
namespace {

constexpr const char *TAG = "motor_task";

//电机初始化
IBT f_ibt1(
    IBT1_IN1_GPIO, LEDC_CHANNEL_0,IBT1_IN2_GPIO, LEDC_CHANNEL_1, LEDC_TIMER_0);

IBT b_ibt2(
    IBT2_IN1_GPIO, LEDC_CHANNEL_2,IBT2_IN2_GPIO, LEDC_CHANNEL_3, LEDC_TIMER_0);

Led led;
void motor_test_loop(void *arg) {
  (void)arg;
  f_ibt1.start();
  b_ibt2.start();
  led.start();
  ESP_LOGI(TAG, "IBT1 & IBT2 started");

  while (true) {
    f_ibt1.set(0.5f);
    b_ibt2.set(0.5f);
    delay_ms(2000);

    f_ibt1.set(0.0f);
    b_ibt2.set(0.0f);
    delay_ms(500);

    f_ibt1.set(-0.5f);
    b_ibt2.set(-0.5f);
    delay_ms(2000);

    f_ibt1.set(0.0f);
    b_ibt2.set(0.0f);
    delay_ms(500);

    led.blink(2,250);
    led.off();

  }
}

}  // namespace

void motor_task_start() {
  xTaskCreate(motor_test_loop, "motor_task", 4096, nullptr, 5, nullptr);
}