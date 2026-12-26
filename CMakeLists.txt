cmake_minimum_required(VERSION 3.16.0)
list(APPEND EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/esp_middleware"
    "${CMAKE_CURRENT_LIST_DIR}/application"
)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(test-for-IBT)
