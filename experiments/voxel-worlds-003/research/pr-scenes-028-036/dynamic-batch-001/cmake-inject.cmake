set(_DYNAMIC_BATCH_EVIDENCE "${CMAKE_CURRENT_LIST_DIR}")
cmake_language(DEFER CALL include "${_DYNAMIC_BATCH_EVIDENCE}/register-target.cmake")
