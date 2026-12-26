# LED

`esp_middleware::io::led::Led` 是极简的 ESP32 板载 LED（固定 `GPIO2`）GPIO 执行层，使用前先调用 `start()`。

## 宏定义

| 宏 | 默认值 | 说明 |
| --- | --- | --- |
| `LED_PIN` | `GPIO_NUM_2` | 板载 LED 引脚 |
| `LED_BLINK_COUNT` | `3` | 默认闪烁次数 |
| `LED_BLINK_INTERVAL_MS` | `200` | 默认亮/灭间隔（ms） |

## 接口

| 接口 | 说明 |
| --- | --- |
| `Led(active_high = true)` | 低电平点亮时传 `false` |
| `esp_err_t start()` | 配置 `GPIO2` 为输出并熄灭 |
| `esp_err_t on()` / `off()` / `toggle()` | 点亮 / 熄灭 / 翻转 |
| `esp_err_t blink(count = LED_BLINK_COUNT, interval_ms = LED_BLINK_INTERVAL_MS)` | 阻塞闪烁 `count` 次 |
