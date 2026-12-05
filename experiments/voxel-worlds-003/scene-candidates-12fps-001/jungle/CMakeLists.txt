cmake_minimum_required(VERSION 3.20)
project(jungle_candidate LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
get_filename_component(REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../../../" ABSOLUTE)
add_executable(jungle_preview
  preview.cpp
  jungle_scene.cpp
  "${REPO_ROOT}/src/population/sine.cpp")
target_include_directories(jungle_preview PRIVATE "${REPO_ROOT}/include")
if(MSVC)
  target_compile_options(jungle_preview PRIVATE /W4 /O2 /fp:precise)
else()
  target_compile_options(jungle_preview PRIVATE -O2 -Wall -Wextra -Wpedantic -Wshadow -fno-fast-math -ffp-contract=off)
endif()
