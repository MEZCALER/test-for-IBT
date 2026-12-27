idf_component_register(
    SRCS "motor_task.cpp" "wireless_task.cpp" "control_task.cpp" "state.cpp"
    INCLUDE_DIRS "."
    PRIV_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/config"
    REQUIRES esp_middleware freertos log esp_timer
)
