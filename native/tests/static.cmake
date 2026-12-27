# Exercise the exact scene objects and host loader used by the executable.
add_executable(test-static-modules tests/static_modules.cpp)
target_compile_options(test-static-modules PRIVATE -UNDEBUG)
awl_link_static_images(test-static-modules)
add_custom_target(awl-tests DEPENDS hmawl test-static-modules)
add_test(NAME modules COMMAND test-static-modules)
add_test(NAME static-bindings COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/static_bindings.py"
                                      "${CMAKE_CURRENT_BINARY_DIR}/bound")
add_test(NAME static-abi COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/static_abi.py"
                                 "${CMAKE_CURRENT_BINARY_DIR}")
