cmake_minimum_required(VERSION 3.20)
project(canopy_exact_output_comparison LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

get_filename_component(CANOPY_REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../.." ABSOLUTE)
set(CANOPY_SINE "${CANOPY_REPO_ROOT}/src/population/sine.cpp")
set(CANOPY_REFERENCE "${CMAKE_CURRENT_LIST_DIR}/../reference/canopy_voxel_reference.cpp")
set(CANOPY_OPTIMIZED "${CANOPY_REPO_ROOT}/src/population/canopy_voxel.cpp")

foreach(target canopy_reference canopy_optimized)
  if(target STREQUAL "canopy_reference")
    set(scene_source "${CANOPY_REFERENCE}")
  else()
    set(scene_source "${CANOPY_OPTIMIZED}")
  endif()
  add_executable(${target} capture.cpp "${scene_source}" "${CANOPY_SINE}")
  target_include_directories(${target} PRIVATE
    "${CANOPY_REPO_ROOT}/include"
    "${CANOPY_REPO_ROOT}/src/population")
  target_compile_definitions(${target} PRIVATE VISIONS_CANOPY_COUNT_WORK=1)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /fp:precise)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math)
  endif()
endforeach()

add_executable(canopy_paused_horizon paused_horizon.cpp "${CANOPY_OPTIMIZED}" "${CANOPY_SINE}")
target_include_directories(canopy_paused_horizon PRIVATE
  "${CANOPY_REPO_ROOT}/include"
  "${CANOPY_REPO_ROOT}/src/population")
if(MSVC)
  target_compile_options(canopy_paused_horizon PRIVATE /W4 /fp:precise)
else()
  target_compile_options(canopy_paused_horizon PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math)
endif()
