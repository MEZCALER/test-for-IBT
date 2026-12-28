#include "control_task.hpp"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "state.hpp"

namespace {

constexpr const char *TAG = "control_task";
constexpr TickType_t kPeriodTicks = pdMS_TO_TICKS(10);  // 100Hz
constexpr int64_t kTimeoutUs = 500 * 1000;              // 500ms
constexpr float kMaxStep = 0.05f;     //最大加速度（用于lamp函数）

float control_duty(float v) {
  if (v > 1.0f) return 1.0f;
  if (v < -1.0f) return -1.0f;
  return v;
}

// 斜坡平滑
float control_ramp(float target, float current, float max_step) {
  float diff = target - current;
  if (diff > max_step) return current + max_step;
  if (diff < -max_step) return current - max_step;
  return target;
}

//当前状态确认
state::RoboMode control_run_mode(const state::RemoteInput &in, int64_t now_us) {
  if (!in.wifi_connected || in.last_cmd_us == 0 ||
      (now_us - in.last_cmd_us) > kTimeoutUs) {
    return state::RoboMode::Idle;
  }
  return in.req_mode;
}

void control_task_loop(void *arg) {
  (void)arg;
  float cur_ibt1 = 0.0f;
  float cur_ibt2 = 0.0f;
  uint32_t test_tick = 0;
  TickType_t last_tick = xTaskGetTickCount();

  ESP_LOGI(TAG, "control_task started");

  while (true) {
    state::RemoteInput in{};
    state::get_remote_input(in);
    const int64_t now_us = esp_timer_get_time();
    const state::RoboMode run_mode = control_run_mode(in, now_us);

    state::MotorTarget out{};
    switch (run_mode) {
      case state::RoboMode::Idle:
        cur_ibt1 = 0.0f;
        cur_ibt2 = 0.0f;
        test_tick = 0;
        out.active = false;
        out.ibt1 = 0.0f;
        out.ibt2 = 0.0f;
        break;

      case state::RoboMode::Remote: {
        test_tick = 0;
        const float target_ibt1 = control_duty(in.raw_ibt1);
        const float target_ibt2 = control_duty(in.raw_ibt2);
        cur_ibt1 = control_ramp(target_ibt1, cur_ibt1, kMaxStep);
        cur_ibt2 = control_ramp(target_ibt2, cur_ibt2, kMaxStep);
        out.ibt1 = cur_ibt1;
        out.ibt2 = cur_ibt2;
        out.active = true;
        break;
      }
      
      //ai写的，为了正常编译 禁用test模式
      case state::RoboMode::Test: {
        // 非阻塞 500 拍（5s @ 100Hz）循环测试：正转 2s -> 停 0.5s -> 反转 2s -> 停 0.5s
        if (test_tick < 200) {
          out.ibt1 = 0.5f;
          out.ibt2 = 0.5f;
        } else if (test_tick < 250) {
          out.ibt1 = 0.0f;
          out.ibt2 = 0.0f;
        } else if (test_tick < 450) {
          out.ibt1 = -0.5f;
          out.ibt2 = -0.5f;
        } else {
          out.ibt1 = 0.0f;
          out.ibt2 = 0.0f;
        }
        test_tick = (test_tick + 1) % 500;
        cur_ibt1 = out.ibt1;
        cur_ibt2 = out.ibt2;
        out.active = true;
        break;
      }
      default:
        cur_ibt1 = 0.0f;
        cur_ibt2 = 0.0f;
        test_tick = 0;
        out.active = false;
        out.ibt1 = 0.0f;
        out.ibt2 = 0.0f;
        break;
    }

    state::set_control_output(run_mode, out);
    vTaskDelayUntil(&last_tick, kPeriodTicks);
  }
}

}  // namespace

void control_task_start() {
  xTaskCreate(control_task_loop, "control_task", 4096, nullptr, 5, nullptr);
}
