#include "dap.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

// 在 json 中查找 "key": 后的值起始位置
const char *find_val(const char *json, const char *key) {
  char pat[48];
  std::snprintf(pat, sizeof(pat), "\"%s\"", key);
  const char *p = std::strstr(json, pat);
  if (p == nullptr) {
    return nullptr;
  }
  p += std::strlen(pat);
  while (*p == ' ' || *p == '\t' || *p == ':') {
    ++p;
  }
  return p;
}

}  // namespace

namespace esp_middleware {
namespace comm {
namespace dap {

// ---------------- Encoder ----------------

Encoder::Encoder(char *buf, size_t cap) : buf_(buf), cap_(cap) {}

void Encoder::appendf(const char *fmt, ...) {
  if (buf_ == nullptr || cap_ == 0 || len_ >= cap_ - 1) {
    return;
  }
  const size_t avail = cap_ - len_;
  va_list ap;
  va_start(ap, fmt);
  const int written = std::vsnprintf(buf_ + len_, avail, fmt, ap);
  va_end(ap);
  if (written <= 0) {
    return;
  }
  if (static_cast<size_t>(written) >= avail) {
    len_ = cap_ - 1;
  } else {
    len_ += static_cast<size_t>(written);
  }
}

void Encoder::write_key(const char *key) {
  appendf("%s\"%s\":", comma_ ? "," : "", key);
}

void Encoder::begin(uint32_t uptime_ms) {
  len_ = 0;
  appendf("{\"type\":\"telemetry\",\"up\":%lu",
          static_cast<unsigned long>(uptime_ms));
  comma_ = true;
}

void Encoder::begin_obj(const char *key) {
  write_key(key);
  appendf("{");
  comma_ = false;
}

void Encoder::end_obj() {
  appendf("}");
  comma_ = true;
}

void Encoder::add_float(const char *key, float val, int precision) {
  write_key(key);
  appendf("%.*f", precision, static_cast<double>(val));
  comma_ = true;
}

void Encoder::add_int(const char *key, int64_t val) {
  write_key(key);
  appendf("%lld", static_cast<long long>(val));
  comma_ = true;
}

void Encoder::add_str(const char *key, const char *val) {
  write_key(key);
  appendf("\"%s\"", val);
  comma_ = true;
}

size_t Encoder::finish() {
  appendf("}\n");
  return len_;
}

// ---------------- Dap ----------------

esp_err_t Dap::start(uint16_t port, uint32_t timeout_ms) {
  sock_ = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
  if (sock_ < 0) {
    return ESP_FAIL;
  }

  sockaddr_in addr = {};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_ANY);
  addr.sin_port = htons(port);
  if (bind(sock_, reinterpret_cast<const sockaddr *>(&addr), sizeof(addr)) < 0) {
    close(sock_);
    sock_ = -1;
    return ESP_FAIL;
  }

  timeval tv = {};
  tv.tv_sec = static_cast<long>(timeout_ms / 1000U);
  tv.tv_usec = static_cast<long>((timeout_ms % 1000U) * 1000U);
  setsockopt(sock_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
  return ESP_OK;
}

void Dap::stop() {
  if (sock_ >= 0) {
    close(sock_);
    sock_ = -1;
  }
  has_peer_ = false;
}

int Dap::recv(char *buf, size_t cap) {
  sockaddr_in src = {};
  socklen_t src_len = sizeof(src);
  int n = recvfrom(sock_, buf, cap - 1, 0,
                   reinterpret_cast<sockaddr *>(&src), &src_len);
  if (n <= 0) {
    return 0;
  }

  while (n > 0 && (buf[n - 1] == '\r' || buf[n - 1] == '\n')) {
    --n;
  }
  buf[n] = '\0';
  peer_addr_ = src;
  has_peer_ = true;

  // 握手
  char type[16] = {};
  if (decode_str(buf, "type", type, sizeof(type)) &&
      std::strcmp(type, "ping") == 0) {
    const char *t = find_val(buf, "t");
    size_t k = 0;
    char tok[32];
    if (t != nullptr) {
      while (*t != '\0' && k + 1 < sizeof(tok) &&
             ((*t >= '0' && *t <= '9') || *t == '-' || *t == '+' ||
              *t == '.' || *t == 'e' || *t == 'E')) {
        tok[k++] = *t++;
      }
      tok[k] = '\0';
    }
    if (k > 0) {
      char resp[64];
      const int rn =
          std::snprintf(resp, sizeof(resp), "{\"type\":\"pong\",\"t\":%s}\n", tok);
      if (rn > 0) {
        send(resp, static_cast<size_t>(rn));
      }
    } else {
      constexpr const char *kPong = "{\"type\":\"pong\"}\n";
      send(kPong, std::strlen(kPong));
    }
    return 0;
  }
  return n;
}

esp_err_t Dap::send(const char *data, size_t len) {
  if (sock_ < 0 || !has_peer_) {
    return ESP_ERR_INVALID_STATE;
  }
  const int sent = sendto(sock_, data, len, 0,
                          reinterpret_cast<const sockaddr *>(&peer_addr_),
                          sizeof(peer_addr_));
  return sent >= 0 ? ESP_OK : ESP_FAIL;
}

esp_err_t Dap::send(const Encoder &enc) {
  return send(enc.data(), enc.size());
}

bool Dap::decode_str(const char *json, const char *key, char *out, size_t cap) {
  const char *p = find_val(json, key);
  if (p == nullptr || *p != '"') {
    return false;
  }
  ++p;
  size_t i = 0;
  while (*p != '\0' && *p != '"' && i + 1 < cap) {
    out[i++] = *p++;
  }
  out[i] = '\0';
  return true;
}

bool Dap::decode_float(const char *json, const char *key, float &out) {
  const char *p = find_val(json, key);
  if (p == nullptr) {
    return false;
  }
  char *end = nullptr;
  const double v = std::strtod(p, &end);
  if (end == p) {
    return false;
  }
  out = static_cast<float>(v);
  return true;
}

bool Dap::decode_obj_float(const char *json, const char *obj, const char *key,
                           float &out) {
  const char *sub = find_val(json, obj);
  return sub != nullptr && decode_float(sub, key, out);
}

}  // namespace dap
}  // namespace comm
}  // namespace esp_middleware
