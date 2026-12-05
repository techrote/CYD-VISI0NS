cmake_minimum_required(VERSION 3.20)
project(cyd_prepare_live_model LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
get_filename_component(REPO "${CMAKE_CURRENT_SOURCE_DIR}/../../.." ABSOLUTE)
set(CANDIDATE "${CMAKE_CURRENT_SOURCE_DIR}/runtime-candidate")
find_package(Threads REQUIRED)
file(GLOB_RECURSE CORE CONFIGURE_DEPENDS
  "${REPO}/src/app/*.cpp" "${REPO}/src/kernels/*.cpp"
  "${REPO}/src/kernel_scenes/*.cpp" "${REPO}/src/population/*.cpp" "${REPO}/src/display/*.cpp")
list(FILTER CORE EXCLUDE REGEX "esp32|src/app/command.cpp|src/display/pipeline.cpp")
add_library(candidate_core ${CORE} "${CANDIDATE}/src/app/command.cpp" "${CANDIDATE}/src/display/pipeline.cpp")
target_include_directories(candidate_core BEFORE PUBLIC "${CANDIDATE}/include" "${REPO}/include")
target_link_libraries(candidate_core PUBLIC Threads::Threads)
if(MSVC)
  target_compile_options(candidate_core PRIVATE /W4 /fp:precise)
endif()
add_custom_target(source_identity
  COMMAND ${CMAKE_COMMAND} -DSOURCE_DIR=${REPO} -DOUTPUT_DIR=${CMAKE_BINARY_DIR}/generated
    -P ${REPO}/cmake/SourceIdentity.cmake
  BYPRODUCTS ${CMAKE_BINARY_DIR}/generated/visions_generated_build.h VERBATIM)
add_dependencies(candidate_core source_identity)
target_include_directories(candidate_core PUBLIC ${CMAKE_BINARY_DIR}/generated)
target_compile_definitions(candidate_core PUBLIC VISIONS_CMAKE_BUILD=1)
add_executable(command_live_tests "${CANDIDATE}/tests/command_tests.cpp")
target_link_libraries(command_live_tests PRIVATE candidate_core)
add_executable(firmware_live_tests "${CANDIDATE}/tests/firmware/test_main.cpp"
  "${REPO}/tests/firmware/model.cpp" "${REPO}/tests/firmware/rtos_model.cpp"
  "${CANDIDATE}/src/display/esp32.cpp")
target_include_directories(firmware_live_tests BEFORE PRIVATE "${REPO}/tests/firmware" "${REPO}/tests/display/esp32_mock")
target_compile_definitions(firmware_live_tests PRIVATE ARDUINO=1 ARDUINO_ARCH_ESP32=1
  VISIONS_LCD_HZ=40000000 VISIONS_DEFAULT_STRIP_ROWS=8)
target_link_libraries(firmware_live_tests PRIVATE candidate_core)
enable_testing()
add_test(NAME command_live_protocol COMMAND command_live_tests)
foreach(scenario normal lcd-fail heap-fail touch-fail)
  add_test(NAME prepare_live_${scenario} COMMAND firmware_live_tests ${scenario}
    ${CMAKE_BINARY_DIR}/firmware-${scenario}.json)
  set_tests_properties(prepare_live_${scenario} PROPERTIES TIMEOUT 180)
endforeach()
