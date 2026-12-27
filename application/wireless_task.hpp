#pragma once

/**
 * @brief 启动 Wi-Fi 热点（SoftAP）与 UDP 无线通讯任务。
 *
 * 本模块仅负责通讯（不包含电机控制、限幅与超时保护）：
 * - ESP32 热点默认 IP：192.168.4.1
 * - UDP 监听端口：5005
 * - 协议：单行 JSON（ping/pong、cmd 转发给 control、10Hz telemetry 上报）
 */
void wireless_con_start();
