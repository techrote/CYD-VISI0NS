cmake_minimum_required(VERSION 3.20)
project(saltglass_dunes_native LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
get_filename_component(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../.." ABSOLUTE)

add_executable(saltglass_native
  saltglass_native.cpp
  ../saltglass_dunes_voxel.cpp
  "${REPO_ROOT}/src/population/sine.cpp")
target_include_directories(saltglass_native PRIVATE
  "${REPO_ROOT}/include"
  "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_compile_definitions(saltglass_native PRIVATE VISIONS_SALTGLASS_COUNT_WORK=1)
