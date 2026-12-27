#include "wifi.hpp"

#include <cstring>

#include "esp_event.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

namespace {

esp_netif_t *g_ap_netif = nullptr;
bool g_inited = false;
bool g_running = false;
uint8_t g_client_count = 0;
char g_ip[16] = "0.0.0.0";
char g_client_ip[16] = "0.0.0.0";
esp_middleware::io::wifi::WiFi::EventCallback g_event_cb = nullptr;

// 处理客户端握手连接、DHCP 分配 IP、断开失联事件
void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id,
                        void *data) {
  (void)arg;
  if (base == WIFI_EVENT && id == WIFI_EVENT_AP_STACONNECTED) {
    ++g_client_count;
    if (g_event_cb != nullptr) {
      g_event_cb(true);
    }
  } else if (base == IP_EVENT && id == IP_EVENT_AP_STAIPASSIGNED) {
    auto *event = static_cast<ip_event_ap_staipassigned_t *>(data);
    esp_ip4addr_ntoa(&event->ip, g_client_ip, sizeof(g_client_ip));
  } else if (base == WIFI_EVENT && id == WIFI_EVENT_AP_STADISCONNECTED) {
    if (g_client_count > 0) {
      --g_client_count;
    }
    if (g_client_count == 0) {
      std::strcpy(g_client_ip, "0.0.0.0");
      if (g_event_cb != nullptr) {
        g_event_cb(false);
      }
    }
  }
}

esp_err_t init_common() {
  if (g_inited) {
    return ESP_OK;
  }

  // 1. NVS：Wi-Fi 驱动存放射频校准参数
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
      err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    nvs_flash_erase();
    err = nvs_flash_init();
  }
  if (err != ESP_OK) {
    return err;
  }

  // 2. netif 与事件循环
  esp_netif_init();
  esp_event_loop_create_default();

  // 3. Wi-Fi 驱动与 AP 虚拟网卡
  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  err = esp_wifi_init(&cfg);
  if (err != ESP_OK) {
    return err;
  }
  g_ap_netif = esp_netif_create_default_wifi_ap();

  // 4. 注册握手连接、IP 分配、失联断开事件监听
  esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                      &wifi_event_handler, nullptr, nullptr);
  esp_event_handler_instance_register(IP_EVENT, IP_EVENT_AP_STAIPASSIGNED,
                                      &wifi_event_handler, nullptr, nullptr);

  g_inited = true;
  return ESP_OK;
}

}  // namespace

namespace esp_middleware {
namespace io {
namespace wifi {

void WiFi::set_event_callback(EventCallback cb) {
  g_event_cb = cb;
}

esp_err_t WiFi::start_ap(const char *ssid, const char *password,
                         uint8_t channel, uint8_t max_conn) {
  esp_err_t err = init_common();
  if (err != ESP_OK) {
    return err;
  }

  wifi_config_t cfg = {};
  const size_t ssid_len = std::strlen(ssid);
  std::memcpy(cfg.ap.ssid, ssid, ssid_len);
  cfg.ap.ssid_len = static_cast<uint8_t>(ssid_len);

  const bool has_pwd = (password != nullptr && password[0] != '\0');
  if (has_pwd) {
    std::strcpy(reinterpret_cast<char *>(cfg.ap.password), password);
  }
  cfg.ap.channel = channel;
  cfg.ap.max_connection = max_conn;
  cfg.ap.authmode = has_pwd ? WIFI_AUTH_WPA2_PSK : WIFI_AUTH_OPEN;

  err = esp_wifi_set_mode(WIFI_MODE_AP);
  if (err != ESP_OK) {
    return err;
  }
  err = esp_wifi_set_config(WIFI_IF_AP, &cfg);
  if (err != ESP_OK) {
    return err;
  }
  err = esp_wifi_start();
  if (err != ESP_OK) {
    return err;
  }
  // 关闭 Wi-Fi 调制解调器休眠，降低 SoftAP 延迟并减少断连
  esp_wifi_set_ps(WIFI_PS_NONE);

  esp_netif_ip_info_t ip_info = {};
  if (esp_netif_get_ip_info(g_ap_netif, &ip_info) == ESP_OK) {
    esp_ip4addr_ntoa(&ip_info.ip, g_ip, sizeof(g_ip));
  }
  g_running = true;
  return ESP_OK;
}

esp_err_t WiFi::stop() {
  g_running = false;
  g_client_count = 0;
  std::strcpy(g_ip, "0.0.0.0");
  std::strcpy(g_client_ip, "0.0.0.0");
  return g_inited ? esp_wifi_stop() : ESP_OK;
}

bool WiFi::running() const {
  return g_running;
}

bool WiFi::connected() const {
  return g_client_count > 0;
}

uint8_t WiFi::client_count() const {
  return g_client_count;
}

const char *WiFi::ip() const {
  return g_ip;
}

const char *WiFi::client_ip() const {
  return g_client_ip;
}

}  // namespace wifi
}  // namespace io
}  // namespace esp_middleware
