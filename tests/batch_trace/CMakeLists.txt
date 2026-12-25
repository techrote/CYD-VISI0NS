cmake_minimum_required(VERSION 3.20)
project(visions_shared_batch_trace LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(VISIONS_SANITIZERS "Enable native ASan/UBSan for shared batch/trace regression" OFF)
find_package(Threads REQUIRED)
get_filename_component(REPO "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(PROTOTYPES "${REPO}/experiments/voxel-worlds-003")
set(FIXTURE "${PROTOTYPES}/prototype-voxel-update-batch-002")

# Compile current shared production code, not frozen/generated candidate copies.
# The isolated test core enables the optional LMN registry and projection
# counters. It does not change the normal top-level production build.
file(GLOB_RECURSE CORE CONFIGURE_DEPENDS
  "${REPO}/src/app/*.cpp" "${REPO}/src/population/*.cpp"
  "${REPO}/src/display/*.cpp" "${REPO}/src/kernels/*.cpp" "${REPO}/src/kernel_scenes/*.cpp")
list(FILTER CORE EXCLUDE REGEX "esp32")
add_library(batch_trace_core STATIC ${CORE})
target_include_directories(batch_trace_core PUBLIC "${REPO}/include")
target_compile_definitions(batch_trace_core PUBLIC
  VISIONS_STORMGLASS_LMN_EXPERIMENT=1 VISIONS_BATCH_INSTRUMENT=1)
target_link_libraries(batch_trace_core PUBLIC Threads::Threads)
if(MSVC)
  target_compile_options(batch_trace_core PRIVATE /W4 /fp:precise)
else()
  target_compile_options(batch_trace_core PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -ffp-contract=off)
endif()
if(VISIONS_SANITIZERS AND NOT MSVC)
  target_compile_options(batch_trace_core PUBLIC
    -fsanitize=address,undefined,float-cast-overflow -fno-omit-frame-pointer)
  target_link_options(batch_trace_core PUBLIC -fsanitize=address,undefined,float-cast-overflow)
endif()

enable_testing()
add_executable(batch_api_exact "${PROTOTYPES}/prototype-voxel-update-batch-001/tests/test_batch.cpp")
target_link_libraries(batch_api_exact PRIVATE batch_trace_core)
add_test(NAME batch_api_exact COMMAND batch_api_exact)

# Expand only the model's marker to real OTA length, without enabling/mocking
# OTA itself. Any additional native identity condition in build.h is retained.
file(READ "${REPO}/include/visions/build.h" MODEL_BUILD_HEADER)
string(REPLACE "#if defined(VISIONS_SERIAL_OTA_EXPERIMENT)"
  "#if defined(VISIONS_SERIAL_OTA_EXPERIMENT) || defined(VISIONS_BATCH_MODEL_OTA_MARKER)"
  MODEL_BUILD_HEADER "${MODEL_BUILD_HEADER}")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/model_include/visions")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/model_include/visions/build.h" "${MODEL_BUILD_HEADER}")

function(add_actual_firmware_model NAME SOURCE)
  add_executable(${NAME} ${SOURCE} "${FIXTURE}/tests/instrumentation.cpp"
    "${REPO}/tests/firmware/model.cpp" "${REPO}/tests/firmware/rtos_model.cpp"
    "${REPO}/src/display/esp32.cpp")
  target_include_directories(${NAME} BEFORE PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}/model_include" "${REPO}/include"
    "${REPO}/tests/firmware" "${REPO}/tests/display/esp32_mock" "${REPO}/src/platform/esp32")
  target_compile_definitions(${NAME} PRIVATE ARDUINO=1 ARDUINO_ARCH_ESP32=1
    VISIONS_LCD_HZ=40000000 VISIONS_DEFAULT_STRIP_ROWS=16 VISIONS_BATCH_MODEL_OTA_MARKER=1
    VISIONS_SOURCE_SHA="91b704ffffff" VISIONS_SOURCE_STATE="dirty" VISIONS_SOURCE_DIRTY=1
    VISIONS_SOURCE_TREE_SHA256="ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff")
  target_link_libraries(${NAME} PRIVATE batch_trace_core)
endfunction()

# Keep the reviewed assertions frozen; redirect only their main.cpp includes.
file(READ "${FIXTURE}/tests/test_live.cpp" LIVE_TEST)
string(REPLACE "../candidate/src/platform/esp32/main.cpp"
  "${REPO}/src/platform/esp32/main.cpp" LIVE_TEST "${LIVE_TEST}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/shared_live.cpp" "${LIVE_TEST}")
add_actual_firmware_model(batch_live_protocol "${CMAKE_CURRENT_BINARY_DIR}/shared_live.cpp")
add_test(NAME batch_live_protocol COMMAND batch_live_protocol)

file(READ "${REPO}/tests/firmware/test_main.cpp" LEGACY_TEST)
string(REPLACE "../../src/platform/esp32/main.cpp"
  "${REPO}/src/platform/esp32/main.cpp" LEGACY_TEST "${LEGACY_TEST}")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/shared_legacy.cpp" "${LEGACY_TEST}")
add_actual_firmware_model(batch_legacy_main "${CMAKE_CURRENT_BINARY_DIR}/shared_legacy.cpp")
add_test(NAME batch_legacy_main COMMAND batch_legacy_main normal)
set_tests_properties(batch_api_exact batch_live_protocol batch_legacy_main PROPERTIES TIMEOUT 300)
