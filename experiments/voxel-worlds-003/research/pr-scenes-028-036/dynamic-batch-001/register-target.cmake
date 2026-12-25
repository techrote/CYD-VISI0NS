add_executable(dynamic_batch_exact
  "${_DYNAMIC_BATCH_EVIDENCE}/test_dynamic_batch.cpp"
  "${_DYNAMIC_BATCH_EVIDENCE}/reference_kinetic.cpp"
  "${_DYNAMIC_BATCH_EVIDENCE}/reference_aether.cpp"
  "${_DYNAMIC_BATCH_EVIDENCE}/reference_hydro.cpp"
  "${_DYNAMIC_BATCH_EVIDENCE}/reference_nimbus.cpp"
  "${_DYNAMIC_BATCH_EVIDENCE}/reference_radiance.cpp")
target_link_libraries(dynamic_batch_exact PRIVATE visions_core)
if(MSVC)
  target_compile_options(dynamic_batch_exact PRIVATE /W4 /fp:precise)
else()
  target_compile_options(dynamic_batch_exact PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -ffp-contract=off)
endif()
