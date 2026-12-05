cmake_minimum_required(VERSION 3.20)
project(voxel_update_batch LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Threads REQUIRED)
get_filename_component(REPO "${CMAKE_CURRENT_SOURCE_DIR}/../../.." ABSOLUTE)
file(GLOB_RECURSE CORE "${REPO}/src/app/*.cpp" "${REPO}/src/population/*.cpp"
  "${REPO}/src/display/*.cpp" "${REPO}/src/kernels/*.cpp" "${REPO}/src/kernel_scenes/*.cpp")
list(FILTER CORE EXCLUDE REGEX "esp32")
list(FILTER CORE EXCLUDE REGEX "/app/app.cpp$")
list(FILTER CORE EXCLUDE REGEX "/population/stormglass_lmn_[lmn].cpp$")
add_library(batch_core STATIC ${CORE}
  candidate/src/app/app.cpp candidate/src/population/stormglass_lmn_l.cpp
  candidate/src/population/stormglass_lmn_m.cpp candidate/src/population/stormglass_lmn_n.cpp)
target_include_directories(batch_core BEFORE PUBLIC candidate/include "${REPO}/include")
target_compile_definitions(batch_core PUBLIC VISIONS_STORMGLASS_LMN_EXPERIMENT=1 VISIONS_BATCH_INSTRUMENT=1)
target_link_libraries(batch_core PUBLIC Threads::Threads)
if(MSVC)
  target_compile_options(batch_core PRIVATE /W4 /fp:precise)
else()
  target_compile_options(batch_core PRIVATE -Wall -Wextra -fno-fast-math -ffp-contract=off)
endif()
add_executable(batch_tests tests/test_batch.cpp)
target_link_libraries(batch_tests PRIVATE batch_core)
enable_testing()
add_test(NAME batch_exact_output COMMAND batch_tests)
set_tests_properties(batch_exact_output PROPERTIES TIMEOUT 180)
foreach(MODE 0 1)
  add_executable(batch_scheduler_${MODE} tests/test_scheduler.cpp
    "${REPO}/tests/firmware/model.cpp" "${REPO}/tests/firmware/rtos_model.cpp"
    "${REPO}/src/display/esp32.cpp")
  target_include_directories(batch_scheduler_${MODE} BEFORE PRIVATE candidate/include
    "${REPO}/tests/firmware" "${REPO}/tests/display/esp32_mock" "${REPO}/src/platform/esp32")
  target_compile_definitions(batch_scheduler_${MODE} PRIVATE ARDUINO=1 ARDUINO_ARCH_ESP32=1
    VISIONS_LCD_HZ=40000000 VISIONS_DEFAULT_STRIP_ROWS=16 VISIONS_VOXEL_UPDATE_BATCH=${MODE})
  target_link_libraries(batch_scheduler_${MODE} PRIVATE batch_core)
  add_test(NAME batch_scheduler_${MODE} COMMAND batch_scheduler_${MODE})
  set_tests_properties(batch_scheduler_${MODE} PROPERTIES TIMEOUT 180)
endforeach()
