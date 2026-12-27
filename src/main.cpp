#include "control_task.hpp"
#include "esp_log.h"
#include "esp_system.h"
#include "io/led/led.hpp"
#include "motor_task.hpp"
#include "wireless_task.hpp"

static constexpr const char *TAG = "main";

static esp_middleware::io::led::Led g_led;

extern "C" void app_main(void) {
  ESP_LOGI(TAG, "Reset reason: %d", static_cast<int>(esp_reset_reason()));
  ESP_ERROR_CHECK(g_led.start());
  ESP_ERROR_CHECK(g_led.blink());  // 使用 led.hpp 中的宏：默认闪烁 3 次，间隔 200 ms

  ESP_LOGI(TAG, "Starting application tasks");
  motor_task_start();
  control_task_start();
  wireless_task_start();
}
