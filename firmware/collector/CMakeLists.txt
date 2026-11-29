cmake_minimum_required(VERSION 3.16)

# Reuse components shared by the collector and central-hub applications.
set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/../components/common"
    "${CMAKE_CURRENT_LIST_DIR}/../components/ble_services"
    "${CMAKE_CURRENT_LIST_DIR}/../components/telemetry"
    "${CMAKE_CURRENT_LIST_DIR}/../components/stcc4"
    "${CMAKE_CURRENT_LIST_DIR}/../components/bm22s3221"
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(scesm_collector)
