#pragma once

#include <cstdint>

#include "esp_err.h"

namespace esp_middleware {
namespace io {
namespace wifi {

/**
 * @brief Wi-Fi 热点（SoftAP）执行层中间件。
 *
 * 负责开启热点、管理连接、监听握手成功与失联事件并向外反馈；
 * 不包含任何业务控制逻辑。
 */
class WiFi {
 public:
  // 连接状态回调：connected == true 表示客户端握手连接成功，false 表示全部断开/失联
  using EventCallback = void (*)(bool connected);

  void set_event_callback(EventCallback cb);

  esp_err_t start_ap(const char *ssid, const char *password = "",
                     uint8_t channel = 1, uint8_t max_conn = 4);
  esp_err_t stop();

  bool running() const;
  bool connected() const;
  uint8_t client_count() const;
  const char *ip() const;
  const char *client_ip() const;
};

}  // namespace wifi
}  // namespace io
}  // namespace esp_middleware
