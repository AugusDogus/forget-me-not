# Exercise the full launcher event loop without using the player's display,
# keyboard or controller. The shipped executable has no test input hooks.
find_program(AWL_XVFB_RUN xvfb-run)
if(AWL_XVFB_RUN)
    add_executable(test-live-input main.cpp trace.cpp tests/live_input.cpp "${out}/game.o")
    add_dependencies(test-live-input awl-bind)
    add_dependencies(awl-tests test-live-input)
    target_compile_definitions(test-live-input PRIVATE AWL_AURORA=1)
    target_link_libraries(test-live-input PRIVATE awl-platform)
    target_link_options(test-live-input PRIVATE "-Wl,--wrap=main,--wrap=SDL_PollEvent,--wrap=SDL_SetWindowFullscreen")
    awl_export_scene_symbols(test-live-input)
    add_test(NAME live_input COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/live_input.py"
             "${AWL_XVFB_RUN}" "$<TARGET_FILE:test-live-input>" "${AWL_TEST_ISO}")
    # Two complete launcher sessions can each need several minutes on software Vulkan.
    set_tests_properties(live_input PROPERTIES TIMEOUT 900 LABELS integration)
endif()
