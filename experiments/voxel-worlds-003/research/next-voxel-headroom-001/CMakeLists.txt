cmake_minimum_required(VERSION 3.20)
project(next_voxel_headroom_review LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Threads REQUIRED)
get_filename_component(REPO "${CMAKE_CURRENT_SOURCE_DIR}/../../../.." ABSOLUTE)
set(AMBER "${REPO}/experiments/voxel-worlds-003/prototype-amber-kernel-003")
add_executable(amber_oracle test_amber_oracle.cpp
  "${AMBER}/candidate/amber003.cpp" "${AMBER}/reference/amber_reference.cpp"
  "${REPO}/src/app/palette.cpp" "${REPO}/src/population/sine.cpp"
  "${REPO}/src/display/native_rows.cpp" "${REPO}/src/display/pipeline.cpp")
target_include_directories(amber_oracle PRIVATE "${AMBER}/include" "${AMBER}/frozen" "${REPO}/include")
target_link_libraries(amber_oracle PRIVATE Threads::Threads)
if(MSVC)
  target_compile_options(amber_oracle PRIVATE /W4 /fp:precise)
else()
  target_compile_options(amber_oracle PRIVATE -Wall -Wextra -fno-fast-math -ffp-contract=off)
endif()
enable_testing()
add_test(NAME amber_independent_pixels_state_and_workers COMMAND amber_oracle)
set_tests_properties(amber_independent_pixels_state_and_workers PROPERTIES TIMEOUT 180)

# Reuse the producer's published ownership/error harness, replacing its frozen
# reference factory with the actual integrated source. No hardware or timings.
set(DOUBLE_INDEX "${REPO}/experiments/voxel-worlds-003/prototype-voxel-double-index-001")
add_executable(double_index_actual_root
  "${DOUBLE_INDEX}/test_double_index.cpp" "${DOUBLE_INDEX}/double_index.cpp"
  double_index_root_reference.cpp
  "${REPO}/src/population/stormglass_lmn_m.cpp"
  "${REPO}/src/display/pipeline.cpp" "${REPO}/src/app/palette.cpp"
  "${REPO}/src/population/sine.cpp")
target_include_directories(double_index_actual_root PRIVATE
  "${REPO}/include" "${DOUBLE_INDEX}" "${DOUBLE_INDEX}/frozen")
target_compile_definitions(double_index_actual_root PRIVATE VISIONS_STORMGLASS_LMN_EXPERIMENT=1)
target_link_libraries(double_index_actual_root PRIVATE Threads::Threads)
if(MSVC)
  target_compile_options(double_index_actual_root PRIVATE /W4 /fp:precise)
else()
  target_compile_options(double_index_actual_root PRIVATE -Wall -Wextra -fno-fast-math -ffp-contract=off)
endif()
add_test(NAME double_index_actual_shared_reference COMMAND double_index_actual_root)
set_tests_properties(double_index_actual_shared_reference PROPERTIES TIMEOUT 180)
