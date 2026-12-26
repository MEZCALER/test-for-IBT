idf_component_register(
    SRCS "io/ibt/ibt.cpp" "io/wifi/wifi.cpp" "io/led/led.cpp" "comm/dap/dap.cpp"
    INCLUDE_DIRS "."
    REQUIRES esp_driver_gpio esp_driver_ledc esp_wifi esp_event esp_netif nvs_flash freertos lwip
)
