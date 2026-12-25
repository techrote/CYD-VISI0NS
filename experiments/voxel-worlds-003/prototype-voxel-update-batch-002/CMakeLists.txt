cmake_minimum_required(VERSION 3.20)
project(voxel_update_batch_live LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Threads REQUIRED)
get_filename_component(REPO "${CMAKE_CURRENT_SOURCE_DIR}/../../.." ABSOLUTE)
file(GLOB_RECURSE CORE "${REPO}/src/app/*.cpp" "${REPO}/src/population/*.cpp"
  "${REPO}/src/display/*.cpp" "${REPO}/src/kernels/*.cpp" "${REPO}/src/kernel_scenes/*.cpp")
list(FILTER CORE EXCLUDE REGEX "esp32")
list(FILTER CORE EXCLUDE REGEX "/app/(app|command).cpp$")
list(FILTER CORE EXCLUDE REGEX "/population/stormglass_lmn_[lmn].cpp$")
add_library(batch_live_core STATIC ${CORE} candidate/src/app/app.cpp candidate/src/app/command.cpp
  candidate/src/population/stormglass_lmn_l.cpp candidate/src/population/stormglass_lmn_m.cpp
  candidate/src/population/stormglass_lmn_n.cpp)
target_include_directories(batch_live_core BEFORE PUBLIC candidate/include "${REPO}/include")
target_compile_definitions(batch_live_core PUBLIC VISIONS_STORMGLASS_LMN_EXPERIMENT=1 VISIONS_BATCH_INSTRUMENT=1)
target_link_libraries(batch_live_core PUBLIC Threads::Threads)
if(MSVC)
  target_compile_options(batch_live_core PRIVATE /W4 /fp:precise)
else()
  target_compile_options(batch_live_core PRIVATE -Wall -Wextra -fno-fast-math -ffp-contract=off)
endif()
enable_testing()
add_executable(batch_api_exact ../prototype-voxel-update-batch-001/tests/test_batch.cpp)
target_link_libraries(batch_api_exact PRIVATE batch_live_core)
add_test(NAME batch_api_exact COMMAND batch_api_exact)
# Expand only the model's build marker to its real OTA length. OTA code is not
# enabled/mocked here; it remains unchanged in the generated actual source.
file(READ "${REPO}/include/visions/build.h" MODEL_BUILD_HEADER)
string(REPLACE "#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)"
  "#if defined(VISIONS_SERIAL_OTA_EXPERIMENT) || defined(VISIONS_BATCH_MODEL_OTA_MARKER)"
  MODEL_BUILD_HEADER "${MODEL_BUILD_HEADER}")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/model_include/visions")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/model_include/visions/build.h" "${MODEL_BUILD_HEADER}")
function(add_firmware_model NAME SOURCE)
  add_executable(${NAME} ${SOURCE} tests/instrumentation.cpp "${REPO}/tests/firmware/model.cpp"
    "${REPO}/tests/firmware/rtos_model.cpp" "${REPO}/src/display/esp32.cpp")
  target_include_directories(${NAME} BEFORE PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/model_include"
    candidate/include "${REPO}/tests/firmware" "${REPO}/tests/display/esp32_mock" "${REPO}/src/platform/esp32")
  target_compile_definitions(${NAME} PRIVATE ARDUINO=1 ARDUINO_ARCH_ESP32=1
    VISIONS_LCD_HZ=40000000 VISIONS_DEFAULT_STRIP_ROWS=16 VISIONS_BATCH_MODEL_OTA_MARKER=1
    VISIONS_SOURCE_SHA="91b704ffffff" VISIONS_SOURCE_STATE="dirty" VISIONS_SOURCE_DIRTY=1
    VISIONS_SOURCE_TREE_SHA256="ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff")
  target_link_libraries(${NAME} PRIVATE batch_live_core)
endfunction()
add_firmware_model(batch_live_protocol tests/test_live.cpp)
add_test(NAME batch_live_protocol COMMAND batch_live_protocol)
file(READ "${REPO}/tests/firmware/test_main.cpp" LEGACY_TEST)
string(REPLACE "../../src/platform/esp32/main.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/candidate/src/platform/esp32/main.cpp" LEGACY_TEST "${LEGACY_TEST}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/legacy_main.cpp" "${LEGACY_TEST}")
add_firmware_model(batch_legacy_main "${CMAKE_CURRENT_BINARY_DIR}/legacy_main.cpp")
add_test(NAME batch_legacy_main COMMAND batch_legacy_main normal)
set_tests_properties(batch_api_exact batch_live_protocol batch_legacy_main PROPERTIES TIMEOUT 300)
