# DAP

`esp_middleware::comm::dap::Dap` 是极简的 UDP 消息传输确认与 JSON 解编码中间件，不含任何业务控制逻辑。

## 基本用法

```cpp
#include "comm/dap/dap.hpp"

using esp_middleware::comm::dap::Dap;
using esp_middleware::comm::dap::Encoder;

void demo() {
  Dap dap;
  ESP_ERROR_CHECK(dap.start(5005, 50));

  char rx[256];
  if (dap.recv(rx, sizeof(rx)) > 0) {
    char type[16] = {};
    Dap::decode_str(rx, "type", type, sizeof(type));
    // 若收到 {"type":"ping","t":...}，recv() 内部已自动回复 pong
  }

  if (dap.has_peer()) {
    char tx[128];
    Encoder enc(tx, sizeof(tx));
    enc.begin(1000);
    enc.begin_obj("data");
    enc.add_float("v", 1.23f);
    enc.end_obj();
    enc.finish();
    dap.send(enc);
  }
}
```

## 接口

| 接口 | 说明 |
| --- | --- |
| `start(port = 5005, timeout_ms = 50)` | 创建并绑定 UDP 端口，设置接收超时 |
| `stop()` | 关闭 socket 并清除对端状态 |
| `recv(buf, cap)` | 接收一包 UDP 文本并记录对端地址；收到 `ping` 自动回复 `pong`；超时返回 `0` |
| `send(data, len)` / `send(enc)` | 向最近通信的对端发送数据 |
| `has_peer()` | 是否已记录过对端地址 |
| `decode_str` / `decode_float` / `decode_obj_float` | 极简静态 JSON 解码函数 |
| `Encoder` | 极简单行 JSON 编码器（`begin` / `begin_obj` / `end_obj` / `add_*` / `finish`） |
