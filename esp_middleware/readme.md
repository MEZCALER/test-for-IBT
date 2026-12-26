# esp_middleware

面向 ESP32 / ESP-IDF 的极简 C++ **纯执行层**中间件。所有中间件**只执行底层操作、不包含任何控制逻辑、尽量保持简单**。命名空间与目录层级严格一致：

- `esp_middleware::io::ibt` — IBT 双路 PWM 驱动板输出
- `esp_middleware::io::led` — 板载 LED GPIO 输出
- `esp_middleware::io::wifi` — SoftAP 热点开启、握手连接与失联反馈
- `esp_middleware::comm::dap` — UDP 消息传输确认（`ping/pong`）与极简 JSON 编解码

## 目录

```text
esp_middleware/
├── CMakeLists.txt
├── README.md
├── io/
│   ├── ibt/          # ibt.hpp / ibt.cpp / readme.md
│   ├── led/          # led.hpp / led.cpp / readme.md
│   └── wifi/         # wifi.hpp / wifi.cpp / readme.md
└── comm/
    └── dap/          # dap.hpp / dap.cpp / readme.md
```

## 接入方式

在宿主工程根目录 `CMakeLists.txt` 中、`include($ENV{IDF_PATH}/tools/cmake/project.cmake)` 之前追加：

```cmake
list(APPEND EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/esp_middleware")
```

在需要调用中间件的组件的 `REQUIRES` 中加入 `esp_middleware`，即可按需包含：

```cpp
#include "io/ibt/ibt.hpp"
#include "io/led/led.hpp"
#include "io/wifi/wifi.hpp"
#include "comm/dap/dap.hpp"
```
