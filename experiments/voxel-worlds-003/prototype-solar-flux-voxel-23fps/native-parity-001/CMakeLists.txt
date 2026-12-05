cmake_minimum_required(VERSION 3.18)
project(solar_flux_path_clip_parity LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../../")
add_executable(solar_flux_path_clip_parity
  "${CMAKE_CURRENT_LIST_DIR}/parity_harness.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/solar_flux_voxel_baseline.cpp"
  "${REPO_ROOT}/src/population/solar_flux_voxel.cpp"
  "${REPO_ROOT}/src/population/sine.cpp")
target_include_directories(solar_flux_path_clip_parity PRIVATE
  "${REPO_ROOT}/include"
  "${REPO_ROOT}/src/population")
