#include "control.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "state.hpp"
#include "esp_log.h"
#include "esp_timer.h"

namespace {
constexpr const char *TAG = "control_task";
constexpr TickType_t kPeriodTicks = pdMS_TO_TICKS(10);//100Hz
constexpr int64_t kTimeoutUs = 500*1000;  // 500ms
}

float control_duty(float v) {
    if (v > 1.0f) return 1.0f;
    if (v < -1.0f) return -1.0f;
    else return v;
}
//斜坡
float control_tamp(float target, float current,float max_step) {
    float diff = target - current;
    if (diff > max_step) return current + max_step;
    if (diff < -max_step) return current - max_step;
    else return target;
}

state::RoboMode control_run_mode(const state::RemoteInput &in, int64_t now_us) {
    if (!in.wifi_connected || (now_us - in.last_cmd_us) > kTimeoutUs) {
        return state::RoboMode::Idle;
    }
    else return in.req_mode;
}
void control_task_loop(void *arg) {
    (void) arg;
float cur_ibt1 = 0.0f;
float cur_ibt2 = 0.0f;
uint32_t test_tick = 0;
TickType_t last_tick = 0;

    last_tick = xTaskGetTickCount();

    while (true) {
        state::RemoteInput in{};
        state::get_remote_input(in);
        int64_t now_us = esp_timer_get_time();
        state::RoboMode run_mode = control_run_mode(in, now_us);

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
            case state::RoboMode::Remote:
                test_tick = 0;

                in.raw_ibt1 = control_duty(in.raw_ibt1);
                in.raw_ibt2 = control_duty(in.raw_ibt2);
                cur_ibt1 = control_tamp(in.raw_ibt1, cur_ibt1, 0.05f);
                cur_ibt2 = control_tamp(in.raw_ibt2, cur_ibt2, 0.05f);
                out.ibt1 = cur_ibt1;
                out.ibt2 = cur_ibt2;

                out.active = true;
                break;
            //case state::RoboMode::Test:

        };
        state::set_control_output(run_mode, out);
        vTaskDelayUntil(&last_tick, kPeriodTicks);

    };
}
void control_task_start(){ 
    xTaskCreate(control_task_loop, "control_task", 4096, nullptr, 5, nullptr);
}
