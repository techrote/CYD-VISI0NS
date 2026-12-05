cmake_minimum_required(VERSION 3.20)
project(skyreef_native LANGUAGES CXX)
find_package(Threads REQUIRED)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

get_filename_component(REPO_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
add_executable(skyreef_native
  skyreef_voxel.cpp
  native_harness.cpp
  "${REPO_ROOT}/src/population/sine.cpp"
  "${REPO_ROOT}/src/app/palette.cpp")
target_include_directories(skyreef_native PRIVATE "${REPO_ROOT}/include")
target_link_libraries(skyreef_native PRIVATE Threads::Threads)
target_compile_definitions(skyreef_native PRIVATE VISIONS_SKYREEF_COUNT_WORK=1)
if(MSVC)
  target_compile_options(skyreef_native PRIVATE /W4 /fp:precise)
else()
  target_compile_options(skyreef_native PRIVATE -Wall -Wextra -Wpedantic -Wshadow -fno-fast-math -ffp-contract=off)
endif()
