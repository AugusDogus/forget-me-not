option(AWL_AURORA "Render the game's GX command stream with Aurora" OFF)

function(awl_enable_aurora target)
    if(AWL_AURORA)
        target_compile_definitions(${target} PRIVATE AWL_AURORA=1)
        target_link_libraries(${target} PUBLIC awl-renderer)
    endif()
endfunction()

if(NOT AWL_AURORA)
    return()
endif()

if(CMAKE_VERSION VERSION_LESS 3.25)
    message(FATAL_ERROR "Aurora requires CMake 3.25 or newer.")
endif()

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
        SYSTEM EXCLUDE_FROM_ALL)
    FetchContent_MakeAvailable(aurora)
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
        set(icon "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../assets/Forget-Me-Not.png")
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
