set(AWL_TEST_ISO "${root}/orig/GYWEE9/game.iso" CACHE FILEPATH "GYWEE9 revision 0 disc for native tests")

# Tests inspect the synchronous GX command stream, including on renderer builds.
set(test_platform awl-platform)
if(AWL_AURORA)
    get_target_property(test_sources awl-platform SOURCES)
    add_library(awl-headless OBJECT ${test_sources})
    target_link_libraries(awl-headless PUBLIC PkgConfig::THP SDL3::SDL3 ${CMAKE_DL_LIBS})
    if(AWL_NOD)
        target_link_libraries(awl-headless PUBLIC awl-nod)
    endif()
    set(test_platform awl-headless)
endif()

add_custom_target(awl-tests)
add_dependencies(awl-tests hmawl)
add_test(NAME launcher COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/launcher.py"
                               "$<TARGET_FILE:hmawl>")
function(awl_test name)
    cmake_parse_arguments(test "GAME;DISC;WLP1" "" "" ${ARGN})
    set(target "test-${name}")
    if(test_WLP1)
        # The game and WLP1 have independent copies of some scene classes.
        # Select only the WLP1 routines reachable from this test before linking the game.
        set(source "${target}-main")
        add_library(${source} OBJECT "tests/${name}.cpp")
        set(object "${out}/${target}.o")
        add_custom_command(OUTPUT "${object}"
            COMMAND "${tool_ld.lld}" -r --gc-sections -u main $<TARGET_OBJECTS:${source}>
                    "${wlp1_test_object}" -o "${object}"
            DEPENDS ${source} $<TARGET_OBJECTS:${source}> "${wlp1_test_object}" VERBATIM)
        add_executable(${target} "${object}")
        set_target_properties(${target} PROPERTIES LINKER_LANGUAGE CXX)
    else()
        set(source ${target})
        add_executable(${target} "tests/${name}.cpp")
    endif()
    add_dependencies(awl-tests ${target})
    target_compile_options(${source} PRIVATE -UNDEBUG -fno-rtti)
    if(test_GAME)
        target_sources(${target} PRIVATE "${out}/game.o")
    endif()
    if(NOT name STREQUAL "wlp0")
        target_link_libraries(${target} PRIVATE ${test_platform})
    endif()
    if(test_DISC)
        add_test(NAME "${name}" COMMAND ${target} "${AWL_TEST_ISO}")
    else()
        add_test(NAME "${name}" COMMAND ${target})
    endif()
endfunction()

foreach(name aram card gx hints input math mtx musyx os settings tape vi)
    awl_test(${name})
endforeach()
# Exercise layout changes without changing the build machine's keyboard.
target_link_options(test-hints PRIVATE "-Wl,--wrap=SDL_GetKeyFromScancode")
# A missed wakeup at device shutdown would otherwise block the suite.
set_tests_properties(musyx PROPERTIES TIMEOUT 15)
foreach(name animal_actors arena crop_save gba inventory residents room_variants script_vm)
    awl_test(${name} GAME)
endforeach()
target_sources(test-room_variants PRIVATE "${root}/src/shared/methods/Logic80380228.cpp")

# Load the exact same scene libraries with the same exports as the launcher.
awl_test(modules GAME)
function(awl_export_scene_symbols target)
    target_sources(${target} PRIVATE "${exports}")
    target_link_options(${target} PRIVATE "-Wl,--export-dynamic-symbol-list=${exports}")
    set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "${exports}")
endfunction()
awl_export_scene_symbols(test-modules)
awl_export_scene_symbols(test-room_variants)

# The board search test supplies its own deterministic clock and allocator.
awl_test(wlp0)
set(board_inputs "${out}/board.inputs")
add_custom_command(OUTPUT "${board_inputs}"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/wlp0.py" "${out}" "${board_inputs}"
    DEPENDS tests/wlp0.py "${out}/wlp0.o" "${out}/game.o" VERBATIM)
target_sources(test-wlp0 PRIVATE "${board_inputs}")
target_link_options(test-wlp0 PRIVATE "@${board_inputs}")
set_property(TARGET test-wlp0 APPEND PROPERTY LINK_DEPENDS "${board_inputs}")

if(NOT EXISTS "${AWL_TEST_ISO}" OR IS_DIRECTORY "${AWL_TEST_ISO}")
    message(STATUS "Skipping disc tests. Set AWL_TEST_ISO to the path of a GYWEE9 revision 0 ISO.")
    return()
endif()

foreach(name disc dvd particles)
    awl_test(${name} DISC)
endforeach()
if(AWL_NOD)
    set(AWL_TEST_RVZ "${root}/orig/GYWEE9/game.rvz" CACHE FILEPATH "Optional lossless GYWEE9 RVZ test image")
    if(EXISTS "${AWL_TEST_RVZ}" AND NOT IS_DIRECTORY "${AWL_TEST_RVZ}")
        add_test(NAME rvz COMMAND test-disc "${AWL_TEST_RVZ}")
    endif()
endif()
foreach(name act anm boot choice cooking courtship desktop_messages disc_stream event_actors event_flags farm_orders files fishing formats gpl lighting map_items
             map_objects musyx_effects musyx_game musyx_streams number_picker object_tree options pets player_commands preload resident_actors routes
             rucksack script shortcut skn slot_display tam wild_plants)
    awl_test(${name} GAME DISC)
endforeach()
# Observe the player icon's sound position at the SDK boundary.
target_link_options(test-anm PRIVATE "-Wl,--wrap=sndAddEmitterEx")

# Drop the scene startup list without removing ASan registrations.
set(wlp1_test_object "${out}/wlp1-test.o")
add_custom_command(OUTPUT "${wlp1_test_object}"
    COMMAND "${tool_llvm-objcopy}" --remove-section=.init_array "${out}/wlp1.o" "${wlp1_test_object}"
    DEPENDS "${out}/wlp1.o" VERBATIM)
foreach(name breeding digsite room_menus seed_maker)
    awl_test(${name} GAME DISC)
    awl_export_scene_symbols(test-${name})
endforeach()
awl_test(calendar GAME DISC WLP1)
awl_test(name_entry GAME DISC WLP1)
awl_test(save GAME DISC WLP1)
awl_test(save_menu GAME DISC WLP1)
awl_test(thp DISC WLP1)

# Exercise the shipped executable, scene loader, disc and controller together.
add_test(NAME new_game COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/new_game.py"
                           "$<TARGET_FILE:hmawl>" "${AWL_TEST_ISO}")
set_tests_properties(new_game PROPERTIES ENVIRONMENT "LD_BIND_NOW=1" TIMEOUT 120)
set(launcher_routes opening barn morning attract hoe harvest chapter)
foreach(route IN LISTS launcher_routes)
    add_test(NAME ${route} COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/${route}.py"
                                    "$<TARGET_FILE:hmawl>" "${AWL_TEST_ISO}")
    set_tests_properties(${route} PROPERTIES ENVIRONMENT "LD_BIND_NOW=1" TIMEOUT 900 LABELS integration)
endforeach()
# These two routes each run hundreds of thousands of frames. Allow for
# instrumented builds and Vulkan drivers rendering well below real time.
set_tests_properties(morning chapter PROPERTIES TIMEOUT 7200)
if(AWL_AURORA)
    set(widescreen_args --aurora)
endif()
add_test(NAME widescreen COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/widescreen.py"
         "$<TARGET_FILE:hmawl>" "${AWL_TEST_ISO}" ${widescreen_args})
set_tests_properties(widescreen PROPERTIES ENVIRONMENT "LD_BIND_NOW=1" TIMEOUT 1800 LABELS integration)
if(AWL_AURORA)
    include(tests/live_input.cmake)
    include(tests/live_options.cmake)
    foreach(route between picture)
        add_test(NAME ${route} COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/${route}.py"
                 "$<TARGET_FILE:hmawl>" "${AWL_TEST_ISO}")
        set_tests_properties(${route} PROPERTIES TIMEOUT 900 LABELS integration)
    endforeach()
    # Aurora writes its pipeline cache throughout a session. Keep parallel
    # launcher tests independent of each other and of the player's cache.
    foreach(route new_game widescreen ${launcher_routes})
        set_property(TEST ${route} APPEND PROPERTY ENVIRONMENT "XDG_CACHE_HOME=${out}/test-cache/${route}")
    endforeach()
    # The new-game check starts four separate renderer sessions.
    set_tests_properties(new_game PROPERTIES TIMEOUT 900)
endif()
