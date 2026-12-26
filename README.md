# test for IBT · ESP32 Dev Module · ESP-IDF 开发环境

已为 VS Code 的 PlatformIO IDE 配置好名为 **test for IBT** 的 ESP32 工程。

## 已配置内容

| 项目 | 值 |
| --- | --- |
| 开发板（Board） | Espressif ESP32 Dev Module（`esp32dev`） |
| 芯片架构 | ESP32，双核 Xtensa，240 MHz，4 MB Flash |
| 开发框架 | ESP-IDF 6.1.1（`framework = espidf`） |
| PlatformIO 平台 | pioarduino `platform-espressif32` 61.04.00 |
| 串口监视器波特率 | 115200 |
| 默认环境 | `esp32dev` |

> 你写的“esp-if”按 ESP-IDF（`espidf`）配置。工程中 **没有启用 Arduino 框架**。

## 重要：请通过无空格路径打开

PlatformIO 的 ESP-IDF 构建器会拒绝含空格的工程路径。实际工程仍保存在本文件夹中，同时创建了指向它的目录联接：

```text
C:\Users\Zc200\Desktop\test-for-IBT  →  C:\Users\Zc200\Desktop\test for IBT
```

在 VS Code 中请打开工程里的 **`test for IBT.code-workspace`** 工作区文件。它把工程名显示为 **test for IBT**，同时在后台通过无空格的目录联接调用 PlatformIO；工程并没有被重命名。此目录联接是持久的，重启后仍然有效。

## 使用

1. 用 VS Code 打开 `test for IBT.code-workspace` 后，左侧 PlatformIO 图标应该能识别 **test for IBT** 工程和 `esp32dev` 环境。
2. 点击底部状态栏的 **√ Build** 编译；也可以用命令面板运行 `PlatformIO: Build`。
3. 用 USB 数据线连接 ESP32 Dev Module，选择对应的 COM 口，然后点击 **→ Upload** 烧录。
4. 点击 **插头 Monitor** 查看串口输出（115200 波特率）。程序启动后会打印启动日志并进入双电机测试循环。

命令行等价操作（在无空格路径对应的终端中）：

```powershell
pio run
pio run --target upload --upload-port COMx
pio device monitor --port COMx --baud 115200
```

没有连接开发板时仍可编译。烧录前请把 `COMx` 换成设备管理器中 ESP32 的端口（常见为 CP210x 或 CH340）。

## IBT 引脚与电机控制

`config/pin_config.h` 只定义实际接线的四个 GPIO。工程内 `esp_middleware/` 保留了桌面中间件的代码副本，负责 LEDC 定时器、通道和占空比输出；`application/motor_task.*` 负责启动双电机测试循环任务。

| IBT 模块 | 驱动板输入 | 引脚宏（`config/pin_config.h`） | ESP32 GPIO | LEDC 通道（`application/motor_task.cpp`） |
| --- | --- | --- | --- | --- |
| IBT1 | IN1 | `IBT1_IN1_GPIO` | GPIO18 | 0 |
| IBT1 | IN2 | `IBT1_IN2_GPIO` | GPIO19 | 1 |
| IBT2 | IN1 | `IBT2_IN1_GPIO` | GPIO21 | 2 |
| IBT2 | IN2 | `IBT2_IN2_GPIO` | GPIO22 | 3 |

### 应用层电机测试任务

`application/motor_task.*` 提供 `motor_task_start()`，使用两个 `esp_middleware::io::ibt::IBT` 对象（共用 `LEDC_TIMER_0`，默认 16 kHz、8 位 PWM）：

- `app_main()` 只打印启动日志并调用 `motor_task_start()`。
- `motor_task_start()` 创建一个名为 `motor_task` 的 FreeRTOS 任务（栈大小 4096 字节，优先级 5）。
- 任务启动 IBT1、IBT2 后循环执行：正转 50%（2000 ms）→ 停止（500 ms）→ 反转 50%（2000 ms）。

两个 IBT 的逻辑 GND 必须与 ESP32 的 GND 相连。GPIO18/19/21/22 只输出 3.3V 控制信号，不要接电机电源或 5V；电机应由独立电源供电，并与 ESP32 共地。Type-C 经板载 CH340 连接到 ESP32 的 UART0（GPIO1/GPIO3），不要把这组 UART 引脚用作 PWM。

## 主要文件

- `platformio.ini`：由 PlatformIO 读取的板卡、框架和串口设置。
- `config/pin_config.h`：仅定义 IBT1、IBT2 的四个 GPIO 宏。
- `esp_middleware/`：桌面中间件的工程内副本；采用与目录层级一致的命名空间 `esp_middleware::io::ibt`，`io/ibt/ibt.hpp`、`io/ibt/ibt.cpp` 实现并文档化电机控制接口。
- `application/motor_task.hpp`、`application/motor_task.cpp`：应用层电机测试任务；持有两块 IBT 并通过 `motor_task_start()` 启动循环测试任务。
- `application/CMakeLists.txt`：把应用层注册为独立的 ESP-IDF 组件，依赖 `esp_middleware`；`config` 仅作为其私有头文件目录。
- `src/main.cpp`：ESP-IDF 入口 `app_main()`；打印启动日志并调用 `motor_task_start()`。
- 根 `CMakeLists.txt`、`src/CMakeLists.txt`：注册 `esp_middleware` 与 `application` 两个组件；主组件依赖 `application` 和 `log`。
- `test for IBT.code-workspace`：VS Code 工作区设置，保持显示名为 **test for IBT**。
