option(AWL_AURORA "Render the game's GX command stream with Aurora" OFF)

function(awl_enable_aurora target)
    if(AWL_AURORA)
        target_compile_definitions(${target} PRIVATE AWL_AURORA=1)
        target_link_libraries(${target} PUBLIC awl-renderer)
    endif()
endfunction()

# Aurora reads this file next to the launcher and compiles for the local GPU.
function(awl_prepare_pipelines target)
    if(NOT AWL_AURORA)
        return()
    endif()
    set(tools "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/tools")
    set(aurora "${CMAKE_CURRENT_BINARY_DIR}/aurora-src")
    set(directory "${CMAKE_CURRENT_BINARY_DIR}")
    if(CMAKE_RUNTIME_OUTPUT_DIRECTORY)
        set(directory "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
    endif()
    if(CMAKE_CONFIGURATION_TYPES AND NOT directory MATCHES "[$]<")
        string(APPEND directory "/$<CONFIG>")
    endif()
    set(seed "${directory}/initial_pipeline_cache.db")
    add_custom_command(OUTPUT "${seed}"
        COMMAND "${Python3_EXECUTABLE}" -B "${tools}/pipelines.py" make "${seed}" "${aurora}"
        DEPENDS "${tools}/pipelines.py" "${tools}/pipelines.txt" "${aurora}/lib/gfx/pipeline_cache.cpp"
                "${aurora}/lib/gfx/clear.hpp" "${aurora}/lib/gx/pipeline.hpp" VERBATIM)
    add_custom_target(${target}-pipelines DEPENDS "${seed}")
    add_dependencies(${target} ${target}-pipelines)
    if(BUILD_TESTING)
        add_test(NAME pipelines COMMAND "${Python3_EXECUTABLE}" -B -m unittest native.tools.test_pipelines
                 WORKING_DIRECTORY "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/..")
    endif()
endfunction()

if(NOT AWL_AURORA)
    return()
endif()

if(CMAKE_VERSION VERSION_LESS 3.25)
    message(FATAL_ERROR "Aurora requires CMake 3.25 or newer.")
endif()

# Keep downloaded or shared offline sources pristine. Apply each patch to
# fresh inputs, then update only files that changed in the compiled tree.
function(awl_stage_aurora source destination)
    find_program(AWL_PATCH patch REQUIRED)
    set(work "${destination}-work")
    file(GLOB_RECURSE files RELATIVE "${source}" CONFIGURE_DEPENDS
         "${source}/cmake/*" "${source}/lib/*" "${source}/include/*")
    list(APPEND files CMakeLists.txt extern/CMakeLists.txt LICENSE)
    foreach(path IN LISTS files)
        configure_file("${source}/${path}" "${work}/${path}" COPYONLY)
    endforeach()
    foreach(name IN ITEMS aurora-lighting.patch aurora-filtering.patch aurora-idle.patch)
        set(patch "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/patches/${name}")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${patch}")
        execute_process(COMMAND "${AWL_PATCH}" -s -f -F 0 -p1 -i "${patch}"
                        WORKING_DIRECTORY "${work}" COMMAND_ERROR_IS_FATAL ANY)
    endforeach()
    foreach(path IN LISTS files)
        configure_file("${work}/${path}" "${destination}/${path}" COPYONLY)
    endforeach()
endfunction()

# Configure before adding the game's Dolphin headers to the include path.
# A local source tree can be selected with FETCHCONTENT_SOURCE_DIR_AURORA.
function(awl_build_renderer)
    include(FetchContent)
    set(AURORA_ENABLE_GX ON)
    set(AURORA_ENABLE_DVD OFF)
    set(AURORA_ENABLE_THP OFF)
    set(AURORA_ENABLE_CARD OFF)
    set(AURORA_ENABLE_EXAMPLES OFF)
    set(AURORA_ENABLE_TESTS OFF)
    set(AURORA_SDL3_PROVIDER system)
    if(WIN32)
        set(AURORA_DAWN_PROVIDER system)
    else()
        set(AURORA_DAWN_PROVIDER package)
    endif()
    set(TRACY_ENABLE OFF)
    foreach(library absl fmt Tracy xxHash nlohmann_json)
        set(CMAKE_DISABLE_FIND_PACKAGE_${library} ON)
    endforeach()

    set(AWL_AURORA_DEPS "" CACHE PATH "Directory of unpacked Aurora dependencies for offline builds")
    if(AWL_AURORA_DEPS)
        foreach(dependency aurora abseil-cpp dawn_prebuilt fmt imgui nlohmann_json tracy xxhash)
            if(WIN32 AND dependency STREQUAL "dawn_prebuilt")
                continue()
            endif()
            string(TOUPPER "${dependency}" key)
            if(NOT DEFINED FETCHCONTENT_SOURCE_DIR_${key})
                file(GLOB candidates "${AWL_AURORA_DEPS}/${dependency}" "${AWL_AURORA_DEPS}/${dependency}-*")
                list(FILTER candidates EXCLUDE REGEX "[.]lock$")
                list(LENGTH candidates count)
                if(NOT count EQUAL 1)
                    message(FATAL_ERROR "Set FETCHCONTENT_SOURCE_DIR_${key} to the unpacked ${dependency} directory.")
                endif()
                set(FETCHCONTENT_SOURCE_DIR_${key} "${candidates}")
            endif()
        endforeach()
    endif()

    FetchContent_Declare(aurora
        URL https://github.com/encounter/aurora/archive/f77492f74b0a81895511220bafa6bdc7e8bb9734.tar.gz
        URL_HASH SHA256=516201035e9ba621f4e363461e0f85f5d212100d8f17061aef2d0f1cc76e4c7d
        DOWNLOAD_EXTRACT_TIMESTAMP FALSE
        SOURCE_SUBDIR cmake)
    FetchContent_MakeAvailable(aurora)
    set(staged "${CMAKE_CURRENT_BINARY_DIR}/aurora-src")
    awl_stage_aurora("${aurora_SOURCE_DIR}" "${staged}")
    set(aurora_SOURCE_DIR "${staged}")
    add_subdirectory("${aurora_SOURCE_DIR}" "${aurora_BINARY_DIR}" EXCLUDE_FROM_ALL SYSTEM)
    if(WIN32)
        awl_aurora_for_mingw()
    endif()

    # The game's SDK owns callbacks, FIFO capture, texture object layout and
    # synchronous frame tokens. Keep Aurora's internal versions private.
    set(private_symbols
        OSInit OSGetTime OSGetTick OSGetSystemTime OSGetArenaLo OSGetArenaHi OSSetArenaLo OSSetArenaHi
        OSTicksToCalendarTime OSCalendarTimeToTicks OSInitAlloc OSCreateHeap OSDestroyHeap OSSetCurrentHeap
        OSAddToHeap OSAllocFromHeap OSAllocFixed OSFreeToHeap OSAllocFromArenaLo OSAllocFromArenaHi
        OSCheckHeap OSDumpHeap OSReferentSize OSVisitAllocated OSGetPhysicalMemSize OSReport OSPanic
        DCFlushRange DCFlushRangeNoSync DCInvalidateRange DCStoreRange DCStoreRangeNoSync DCTouchRange
        DCZeroRange ICInvalidateRange ARInit ARAlloc ARFree ARCheckInit ARGetSize ARGetStorageAddress
        ARQInit ARQPostRequest VIInit VIConfigure VIConfigurePan VIFlush VIGetTvFormat
        GXInit GXSetDrawSync GXReadDrawSync GXAbortFrame GXCopyDisp GXCopyTex
        GXSetDispCopySrc GXSetDispCopyYScale GXGetNumXfbLines
        GXBegin GXEnd GXSetArray GXCallDisplayList GXClearVtxDesc GXGetVtxAttrFmt
        GXSetVtxAttrFmt GXSetVtxDesc GXSetVtxDescv
        GXGetTexBufferSize GXGetTexObjBiasClamp GXGetTexObjData GXGetTexObjEdgeLOD GXGetTexObjFmt
        GXGetTexObjHeight GXGetTexObjLODBias GXGetTexObjMagFilt GXGetTexObjMaxAniso GXGetTexObjMaxLOD
        GXGetTexObjMinFilt GXGetTexObjMinLOD GXGetTexObjMipMap GXGetTexObjUserData GXGetTexObjWidth
        GXGetTexObjWrapS GXGetTexObjWrapT GXInitTexCacheRegion GXInitTexObj GXInitTexObjCI
        GXInitTexObjData GXInitTexObjFilter GXInitTexObjLOD GXInitTexObjUserData GXInitTexObjWrapMode
        GXInitTexPreLoadRegion GXInitTlutObj GXInitTlutRegion GXInvalidateTexRegion GXLoadTexObj
        GXLoadTexObjPreLoaded GXLoadTlut GXPreLoadEntireTexture GXSetTexRegionCallback GXSetTlutRegionCallback)
    foreach(symbol IN LISTS private_symbols)
        foreach(target aurora_gx aurora_core aurora_os aurora_vi)
            target_compile_definitions(${target} PRIVATE ${symbol}=Aurora_${symbol})
        endforeach()
    endforeach()
    set(renderer "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/sdk/gx_aurora.cc")
    set(between "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/sdk/gx_between.cc")
    target_sources(aurora_gx PRIVATE "${renderer}" "${between}")
    set_property(SOURCE "${between}" TARGET_DIRECTORY aurora_gx APPEND
                 PROPERTY INCLUDE_DIRECTORIES "${aurora_SOURCE_DIR}/lib")
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        # SDL needs RGBA pixels. Embed the PNG so the window icon works from any directory.
        set(icon "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../assets/Forget-Me-Not-256.png")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${icon}")
        file(READ "${icon}" pixels HEX)
        string(REGEX REPLACE "(..)" "0x\\1," pixels "${pixels}")
        file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/awl_icon.inc" CONTENT "${pixels}\n")
        set_property(SOURCE "${renderer}" TARGET_DIRECTORY aurora_gx APPEND
                     PROPERTY INCLUDE_DIRECTORIES "${CMAKE_CURRENT_BINARY_DIR}")
    endif()
    add_library(awl-renderer INTERFACE)
    target_link_libraries(awl-renderer INTERFACE
        "$<LINK_ONLY:aurora::gx>" "$<LINK_ONLY:aurora::vi>" "$<LINK_ONLY:aurora::os>"
        "$<LINK_ONLY:aurora::core>")
endfunction()

set(awl_testing "${BUILD_TESTING}")
awl_build_renderer()
set(BUILD_TESTING "${awl_testing}" CACHE BOOL "Build native tests" FORCE)
