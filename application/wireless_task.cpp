#include "wireless_task.hpp"

#include <cstring>

#include "comm/dap/dap.hpp"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "io/wifi/wifi.hpp"
#include "state.hpp"

namespace {

using esp_middleware::comm::dap::Dap;
using esp_middleware::comm::dap::Encoder;
using esp_middleware::io::wifi::WiFi;

constexpr const char *TAG = "wireless_task";

// Wi-Fi 热点参数（WPA2 密码至少 8 位）
constexpr const char *kApSsid = "PipelineRobot";
constexpr const char *kApPassword = "12345678";
constexpr uint8_t kApChannel = 1;
constexpr uint8_t kApMaxConn = 4;

// 上位机 UDP 协议参数
constexpr uint16_t kUdpPort = 5005;
constexpr uint32_t kRecvTimeoutMs = 50;
constexpr int64_t kTelemetryIntervalUs = 100 * 1000;  // 10Hz

WiFi g_wifi;
Dap g_dap;
char g_rx_buf[512] = {};
char g_tx_buf[192] = {};

// 处理 Wi-Fi 连接事件
void on_wifi_event(bool connected) {
  if (connected) {
    ESP_LOGI(TAG, "Client connected (count=%u)", g_wifi.client_count());
  } else {
    ESP_LOGW(TAG, "All clients disconnected");
  }
  state::set_wifi_connected(connected);
}


const char *mode_to_str(state::RoboMode mode) {
  switch (mode) {
    case state::RoboMode::Remote:
      return "remote";
    case state::RoboMode::Test:
      return "test";
    case state::RoboMode::Idle:
    default:
      return "idle";
  }
}

// 处理上位机发送的 JSON 命令
void handle_rx(const char *json) {
  char type[16] = {};
  if (!Dap::decode_str(json, "type", type, sizeof(type))) {
    return;
  }

  // 处理命令类型
  const int64_t now_us = esp_timer_get_time();
  if (std::strcmp(type, "cmd") == 0) {
    char cmd[16] = {};
    Dap::decode_str(json, "cmd", cmd, sizeof(cmd));

    if (std::strcmp(cmd, "stop") == 0) {
      state::update_remote_cmd(0.0f, 0.0f, state::RoboMode::Idle, now_us);
    } else if (std::strcmp(cmd, "test") == 0) {
      state::update_remote_cmd(0.0f, 0.0f, state::RoboMode::Test, now_us);
    } else {
      float m1 = 0.0f;
      float m2 = 0.0f;
      const bool ok_values = Dap::decode_obj_float(json, "values", "m1", m1) &&
                             Dap::decode_obj_float(json, "values", "m2", m2);
      const bool ok_motors = !ok_values &&
                             Dap::decode_obj_float(json, "motors", "m1", m1) &&
                             Dap::decode_obj_float(json, "motors", "m2", m2);
      const bool ok_flat = !ok_values && !ok_motors &&
                           Dap::decode_float(json, "m1", m1) &&
                           Dap::decode_float(json, "m2", m2);
      if (ok_values || ok_motors || ok_flat) {
        state::update_remote_cmd(m1, m2, state::RoboMode::Remote, now_us);
      }
    }
  } else if (std::strcmp(type, "stop") == 0) {
    state::update_remote_cmd(0.0f, 0.0f, state::RoboMode::Idle, now_us);
  } else if (std::strcmp(type, "test") == 0) {
    state::update_remote_cmd(0.0f, 0.0f, state::RoboMode::Test, now_us);
  }
}

// 处理电机占空比命令，限制在 [-1.0, 1.0]
void wireless_task_loop(void *arg) {
  (void)arg;

  g_wifi.set_event_callback(on_wifi_event);
  esp_err_t err = g_wifi.start_ap(kApSsid, kApPassword, kApChannel, kApMaxConn);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "AP start failed: %s", esp_err_to_name(err));
    vTaskDelete(nullptr);
    return;
  }

  err = g_dap.start(kUdpPort, kRecvTimeoutMs);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "DAP start failed: %s", esp_err_to_name(err));
    vTaskDelete(nullptr);
    return;
  }
  ESP_LOGI(TAG, "AP=%s, IP=%s, UDP=%u ready", kApSsid, g_wifi.ip(), kUdpPort);

  int64_t last_telemetry_us = 0;

  while (true) {
    if (g_dap.recv(g_rx_buf, sizeof(g_rx_buf)) > 0) {
      state::set_wifi_connected(true);
      handle_rx(g_rx_buf);
    }

    const int64_t now_us = esp_timer_get_time();
    if (g_dap.has_peer() && (now_us - last_telemetry_us) >= kTelemetryIntervalUs) {
      last_telemetry_us = now_us;
      state::MotorTarget tgt{};
      state::get_motor_target(tgt);
      const state::RoboMode mode = state::run_mode();

      Encoder enc(g_tx_buf, sizeof(g_tx_buf));
      enc.begin(static_cast<uint32_t>(now_us / 1000));
      enc.begin_obj("motors");
      enc.add_float("m1", tgt.ibt1, 2);
      enc.add_float("m2", tgt.ibt2, 2);
      enc.end_obj();
      enc.begin_obj("extra");
      enc.add_str("mode", mode_to_str(mode));
      enc.end_obj();
      enc.finish();
      g_dap.send(enc);
    }
  }
}

}  // namespace

void wireless_task_start() {
  xTaskCreate(wireless_task_loop, "wireless_task", 8192, nullptr, 4, nullptr);
}
