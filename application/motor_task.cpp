#include "motor_task.hpp"
#include "pin_config.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "io/ibt/ibt.hpp"
#include "state.hpp"


using esp_middleware::io::ibt::IBT;
namespace {

constexpr const char *TAG = "motor_task";

//电机初始化
IBT f_ibt1(
    IBT1_IN1_GPIO, LEDC_CHANNEL_0,IBT1_IN2_GPIO, LEDC_CHANNEL_1, LEDC_TIMER_0);

IBT b_ibt2(
    IBT2_IN1_GPIO, LEDC_CHANNEL_2,IBT2_IN2_GPIO, LEDC_CHANNEL_3, LEDC_TIMER_0);
//周期10ms
constexpr TickType_t kPeriodTicks = pdMS_TO_TICKS(10);

//保护
 float duty(float v) { 
    if(v>1.0f) return 1.0f; 
    if(v<-1.0f) return -1.0f;
    else return v;
    }

void motor_task_loop(void *arg) {
  (void)arg;
  f_ibt1.start();
  b_ibt2.start();
 
  ESP_LOGI(TAG, "IBT1 & IBT2 started");
  f_ibt1.set(0.0f);
  b_ibt2.set(0.0f);
  TickType_t last = xTaskGetTickCount();

  state::MotorTarget tgt{};

  while (true) {
    
    state::get_motor_target (tgt);
  
    if( !tgt.active){
    f_ibt1.set(0.0f);
    b_ibt2.set(0.0f);}
    else {
    f_ibt1.set(duty(tgt.ibt1));
    b_ibt2.set(duty(tgt.ibt2));
    }
  
 vTaskDelayUntil(&last, kPeriodTicks);
  }
}  // motor_task_loop
}  // namespace

void motor_task_start() {
  xTaskCreate(motor_task_loop, "motor_task", 4096, nullptr, 6, nullptr);
}