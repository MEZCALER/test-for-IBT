#pragma once

#include <stdint.h>
#include "state.hpp"

enum class RoboMode : uint8_t {
    Idle,
    Remote,
    test,
};

struct RemoteInput {    
    float raw_ibt1 = 0.0f;
    float raw_ibt2 = 0.0f;
    RoboMode req_mode = RoboMode::Idle;
    bool wifi_connested = false;
    int64_t last_cmd_us = 0;
    
};

struct MotorTarget {
    float ibt1 = 0.0f;
    float ibt2 = 0.0f;
    bool active = false;
};

void state_set_wifi_connected(bool connected);

  
void state_update_remote_cmd(float m1, float m2, RoboMode req_mode, int64_t now_us);

  
void state_get_remote_input(RemoteInput &out);

  
void state_set_control_output(RoboMode working_mode, const MotorTarget &tgt);

  
void state_get_motor_target(MotorTarget &out);

  
RoboMode state_get_working_mode();