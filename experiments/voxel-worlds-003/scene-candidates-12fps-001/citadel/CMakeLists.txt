cmake_minimum_required(VERSION 3.20)
project(citadel_voxel_candidate LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
get_filename_component(VISIONS_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../" ABSOLUTE)

add_executable(citadel_capture citadel_scene.cpp capture.cpp)
target_include_directories(citadel_capture PRIVATE
  "${VISIONS_ROOT}/include"
  "${CMAKE_CURRENT_SOURCE_DIR}"
)

if(MSVC)
  target_compile_options(citadel_capture PRIVATE /W4 /fp:precise /O2)
else()
  target_compile_options(citadel_capture PRIVATE -Wall -Wextra -Wpedantic -O3 -fno-fast-math)
endif()

if(DEFINED VISIONS_CITADEL_MAX_DEPTH)
  target_compile_definitions(citadel_capture PRIVATE VISIONS_CITADEL_MAX_DEPTH=${VISIONS_CITADEL_MAX_DEPTH}u)
endif()
