# live_input.cmake locates xvfb-run. Keep scripted SDL input out of hmawl.
if(AWL_XVFB_RUN)
    add_executable(test-live-options main.cpp trace.cpp tests/live_options.cpp "${out}/game.o")
    add_dependencies(test-live-options awl-bind)
    add_dependencies(awl-tests test-live-options)
    target_compile_definitions(test-live-options PRIVATE AWL_AURORA=1)
    target_link_libraries(test-live-options PRIVATE awl-platform)
    target_link_options(test-live-options PRIVATE "-Wl,--wrap=main,--wrap=SDL_PollEvent")
    awl_export_scene_symbols(test-live-options)
    add_test(NAME live_options COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/live_options.py"
             "${AWL_XVFB_RUN}" "$<TARGET_FILE:test-live-options>" "${AWL_TEST_ISO}")
    add_test(NAME live_picker COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/live_options_picker.py"
             "${AWL_XVFB_RUN}" "$<TARGET_FILE:hmawl>" "${AWL_TEST_ISO}")
    set_tests_properties(live_options live_picker PROPERTIES TIMEOUT 600 SKIP_RETURN_CODE 77 LABELS integration)
endif()
