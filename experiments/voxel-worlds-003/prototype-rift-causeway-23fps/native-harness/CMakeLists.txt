cmake_minimum_required(VERSION 3.18)
project(rift_voxel_native LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../../")
add_executable(rift_voxel_native
  "${CMAKE_CURRENT_LIST_DIR}/native_harness.cpp"
  "${REPO_ROOT}/src/population/rift_voxel.cpp"
  "${REPO_ROOT}/src/population/sine.cpp")
target_include_directories(rift_voxel_native PRIVATE
  "${REPO_ROOT}/include"
  "${REPO_ROOT}/src/population")
