# WiFi

`esp_middleware::io::wifi::WiFi` 是极简的 ESP32 SoftAP（热点）执行层中间件。仅负责开启热点、管理连接、监听握手成功与失联断开事件并向外反馈，不包含任何业务控制逻辑。

## 基本用法

```cpp
#include "esp_log.h"
#include "io/wifi/wifi.hpp"

void on_wifi_event(bool connected) {
  ESP_LOGI("wifi", connected ? "client connected" : "client disconnected");
}

void demo() {
  esp_middleware::io::wifi::WiFi wifi;
  wifi.set_event_callback(on_wifi_event);
  ESP_ERROR_CHECK(wifi.start_ap("PipelineRobot", "12345678"));
  ESP_LOGI("wifi", "AP IP: %s", wifi.ip());  // 默认 192.168.4.1
}
```

## 接口

| 接口 | 说明 |
| --- | --- |
| `set_event_callback(cb)` | 注册握手连接（`true`）/ 全部失联（`false`）反馈回调 |
| `start_ap(ssid, password = "", channel = 1, max_conn = 4)` | 启动 SoftAP 热点；密码为空时为开放热点，否则使用 WPA2 |
| `stop()` | 停止热点并清零连接数与 IP |
| `running()` | 热点是否已开启 |
| `connected()` | 是否有客户端已完成握手连接（`client_count() > 0`） |
| `client_count()` | 当前已连接客户端数量 |
| `ip()` | 热点自身 IPv4 字符串（默认 `"192.168.4.1"`） |
| `client_ip()` | 最近接入客户端获得的 IP（未连接时 `"0.0.0.0"`） |
