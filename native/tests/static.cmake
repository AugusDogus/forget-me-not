# Exercise the exact scene objects and host loader used by the executable.
add_executable(test-static-modules tests/static_modules.cpp)
target_compile_options(test-static-modules PRIVATE -UNDEBUG)
awl_link_static_images(test-static-modules)
add_custom_target(awl-tests DEPENDS hmawl test-static-modules)
add_test(NAME modules COMMAND test-static-modules)
