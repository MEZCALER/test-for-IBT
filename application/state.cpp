#include "state.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace state {
    
    //private data
namespace {
    portMUX_TYPE g_mux = portMUX_INITIALIZER_UNLOCKED;
    RemoteInput g_remote;
    MotorTarget g_motor;
    RoboMode g_mode= RoboMode::Idle;
}// namespace state

//检查wifi状态
void set_wifi_connected(bool connected) {
    taskENTER_CRITICAL(&g_mux);
    g_remote.wifi_connected = connected;
    taskEXIT_CRITICAL(&g_mux);
}
//更新遥控命令
void update_remote_cmd(float raw_ibt1, float raw_ibt2, RoboMode req_mode, int64_t last_cmd_us) {
    taskENTER_CRITICAL(&g_mux);
    g_remote.raw_ibt1 = raw_ibt1;
    g_remote.raw_ibt2 = raw_ibt2;
    g_remote.req_mode = req_mode;
    g_remote.last_cmd_us = last_cmd_us;
    taskEXIT_CRITICAL(&g_mux);
}
//获取遥控输入
void get_remote_input(RemoteInput &out) {
    taskENTER_CRITICAL(&g_mux);
    out = g_remote;
    taskEXIT_CRITICAL(&g_mux);
}
//设置控制输出
void set_control_output(RoboMode working_mode, const MotorTarget &tgt) {
    taskENTER_CRITICAL(&g_mux);
    g_mode = working_mode;
    g_motor = tgt;
    taskEXIT_CRITICAL(&g_mux);
}
//获取电机目标速度
void get_motor_target(MotorTarget &out) {
    taskENTER_CRITICAL(&g_mux);
    out = g_motor;
    taskEXIT_CRITICAL(&g_mux);
}   
//获取运行模式
RoboMode run_mode() {
    taskENTER_CRITICAL(&g_mux);
    RoboMode mode = g_mode;
    taskEXIT_CRITICAL(&g_mux);
    return mode;
}

}//namespace state

