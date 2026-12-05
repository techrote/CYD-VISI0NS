cmake_minimum_required(VERSION 3.20)
project(stormglass_v2b_candidate LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
get_filename_component(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../.." ABSOLUTE)

add_executable(stormglass_v2b_native
  native_preview.cpp
  stormglass_v2b.cpp
  "${REPO_ROOT}/src/population/sine.cpp"
  "${REPO_ROOT}/src/app/palette.cpp")
target_include_directories(stormglass_v2b_native PRIVATE "${REPO_ROOT}/include")
target_compile_definitions(stormglass_v2b_native PRIVATE VISIONS_STORMGLASS_V2B_COUNT_WORK=1)
if(MSVC)
  target_compile_options(stormglass_v2b_native PRIVATE /W4 /fp:precise)
else()
  target_compile_options(stormglass_v2b_native PRIVATE -Wall -Wextra -Wpedantic -Wshadow -fno-fast-math -ffp-contract=off)
endif()
