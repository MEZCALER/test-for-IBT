#pragma once

#include <cstddef>
#include <cstdint>

#include "esp_err.h"
#include "lwip/sockets.h"

namespace esp_middleware {
namespace comm {
namespace dap {

/**
 * @brief 极简 JSON 单行遥测编码器。
 *
 * 只负责把键值对拼装成单行 JSON 字符串，不关心字段业务含义。
 */
class Encoder {
 public:
  Encoder(char *buf, size_t cap);

  void begin(uint32_t uptime_ms);
  void begin_obj(const char *key);
  void end_obj();
  void add_float(const char *key, float val, int precision = 2);
  void add_int(const char *key, int64_t val);
  void add_str(const char *key, const char *val);
  size_t finish();

  const char *data() const { return buf_; }
  size_t size() const { return len_; }

 private:
  void appendf(const char *fmt, ...);
  void write_key(const char *key);

  char *buf_;
  size_t cap_;
  size_t len_ = 0;
  bool comma_ = false;
};

/**
 * @brief UDP 消息传输确认与 JSON 解编码中间件（dap）。
 *
 * 职责：
 * - 绑定 UDP 端口并收发文本帧，记录最近通信对端地址；
 * - 收到 "type":"ping" 时自动回复 pong，用于确认消息可正常传输；
 * - 提供极简 JSON 解码辅助函数与 Encoder 编码器；
 * - 不包含任何控制逻辑。
 */
class Dap {
 public:
  esp_err_t start(uint16_t port = 5005, uint32_t timeout_ms = 50);
  void stop();

  /**
   * @brief 接收一包 UDP 文本并自动响应 ping -> pong。
   *
   * ping 握手帧在内部消费并直接回复 pong，返回 0；
   * 仅非 ping 业务帧返回有效字节数。
   *
   * @return 接收到的业务帧字节数；ping、超时或出错返回 0
   */
  int recv(char *buf, size_t cap);

  esp_err_t send(const char *data, size_t len);
  esp_err_t send(const Encoder &enc);

  bool has_peer() const { return has_peer_; }

  // 极简 JSON 解码辅助函数
  static bool decode_str(const char *json, const char *key, char *out,
                         size_t cap);
  static bool decode_float(const char *json, const char *key, float &out);
  static bool decode_obj_float(const char *json, const char *obj,
                               const char *key, float &out);

 private:
  int sock_ = -1;
  sockaddr_in peer_addr_ = {};
  bool has_peer_ = false;
};

}  // namespace dap
}  // namespace comm
}  // namespace esp_middleware
