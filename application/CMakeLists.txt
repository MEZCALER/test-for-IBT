idf_component_register(
    SRCS "motor_task.cpp" "wireless.cpp" "control.cpp" "state.cpp"
    INCLUDE_DIRS "."
    PRIV_INCLUDE_DIRS "${CMAKE_SOURCE_DIR}/config"
    REQUIRES esp_middleware freertos log esp_timer
)
