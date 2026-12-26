# IBT

`esp_middleware::io::ibt::IBT` 是极简的 ESP32 LEDC 双路 PWM 驱动板执行层。不含限幅、斜坡或控制逻辑，由上层保证传入 `speed` 在 `[-1.0, 1.0]`。

## 基本用法

```cpp
#include "io/ibt/ibt.hpp"

esp_middleware::io::ibt::IBT motor(
    GPIO_NUM_18, LEDC_CHANNEL_0,
    GPIO_NUM_19, LEDC_CHANNEL_1,
    LEDC_TIMER_0);

void demo() {
  ESP_ERROR_CHECK(motor.start());
  ESP_ERROR_CHECK(motor.set(0.5f));   // IN1 输出约 50%，IN2 为 0
  ESP_ERROR_CHECK(motor.set(-0.5f));  // IN1 为 0，IN2 输出约 50%
  ESP_ERROR_CHECK(motor.stop());      // 两路停止并输出低电平
}
```

## 接口

| 接口 | 说明 |
| --- | --- |
| `IBT(in1_gpio, in1_channel, in2_gpio, in2_channel, timer, frequency_hz = 16000, resolution = LEDC_TIMER_8_BIT)` | 绑定两路 GPIO / LEDC 通道及定时器参数 |
| `esp_err_t start()` | 配置定时器（同一 `timer` 仅首次配置）和两路 PWM 通道，初始占空比 0 |
| `esp_err_t stop()` | 停止两路 PWM 并输出低电平 |
| `esp_err_t set(float speed)` | 按正负写入 `IN1` / `IN2` 占空比（硬件要求先清零另一路再写入目标路） |
