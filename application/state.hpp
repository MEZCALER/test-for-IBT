#pragma once

#include <stdint.h>

namespace state {
enum class RoboMode : uint8_t {
    Idle,
    Remote,
    Test,
};

struct RemoteInput {    
    float raw_ibt1 = 0.0f;
    float raw_ibt2 = 0.0f;
    RoboMode req_mode = RoboMode::Idle;
    bool wifi_connected = false;
    int64_t last_cmd_us = 0;
    
};

struct MotorTarget {
    float ibt1 = 0.0f;
    float ibt2 = 0.0f;
    bool active = false;
};

void set_wifi_connected(bool connected);

  
void update_remote_cmd(float ibt1, float ibt2, RoboMode req_mode, int64_t now_us);

  
void get_remote_input(RemoteInput &out);

  
void set_control_output(RoboMode working_mode, const MotorTarget &tgt);

  
void get_motor_target(MotorTarget &out);

  
RoboMode run_mode();

}//namespace