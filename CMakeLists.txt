cmake_minimum_required(VERSION 3.16)
project(solaros_meshcore_library NONE)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(SOLAROS_MESHCORE_ENVIRONMENT "thinknode_m9" CACHE STRING "ESP32-S3 SDK build environment")
set(SOLAROS_MESHCORE_SDK_BUILD_DIR "" CACHE PATH "Existing matching SDK compile database directory")
if(NOT SOLAROS_FIRMWARE_PROJECT_DIR)
    get_filename_component(SOLAROS_FIRMWARE_PROJECT_DIR "${CMAKE_CURRENT_LIST_DIR}/../solar_os" ABSOLUTE)
endif()
if(SOLAROS_MESHCORE_SDK_BUILD_DIR)
    set(SOLAROS_MESHCORE_SDK_ARGS --sdk-build-dir "${SOLAROS_MESHCORE_SDK_BUILD_DIR}")
endif()
add_custom_target(typed_elf ALL
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/build.py"
        --firmware-project "${SOLAROS_FIRMWARE_PROJECT_DIR}"
        --environment "${SOLAROS_MESHCORE_ENVIRONMENT}" --output "${CMAKE_CURRENT_BINARY_DIR}"
        ${SOLAROS_MESHCORE_SDK_ARGS}
    VERBATIM)
