find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_program(MESHCORE_CC NAMES xtensa-esp32s3-elf-gcc REQUIRED)
get_filename_component(MESHCORE_REPO "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
if(NOT SOLAROS_FIRMWARE_PROJECT_DIR)
    set(SOLAROS_FIRMWARE_PROJECT_DIR "${MESHCORE_REPO}/../solar_os")
endif()
add_custom_target(${MESHCORE_TARGET} ALL
    COMMAND "${Python3_EXECUTABLE}" "${MESHCORE_REPO}/build_entry.py"
        --firmware-project "${SOLAROS_FIRMWARE_PROJECT_DIR}" --cc "${MESHCORE_CC}"
        --source "${CMAKE_CURRENT_SOURCE_DIR}/${MESHCORE_SOURCE}"
        --id "${MESHCORE_ID}" --type "${MESHCORE_TYPE}" --output "${CMAKE_CURRENT_BINARY_DIR}"
    VERBATIM)
