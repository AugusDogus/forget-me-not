# MusyX 2.0.0 has a host renderer for the same runtime used by the console.
# Keep its entry points private so the game still calls the SDK adapter.
set(musyx "${root}/libs/musyx")
set(musyx_units
    hardware hw_aramdma hw_dspctrl hw_memory hw_volconv
    hw_pc hw_pc_assets hw_pc_decode hw_pc_output hw_pc_rate hw_pc_samples
    hw_pc_sdl hw_pc_song hw_pc_vsample
    StdReverb/reverb StdReverb/reverb_fx
    s_data seq seq_api snd3d snd_init snd_math snd_midictrl snd_service snd_synthapi stream
    synth synth_ac synth_adsr synth_dbtab synth_vsamples synthdata synthmacros synthvoice)
list(TRANSFORM musyx_units PREPEND "${musyx}/src/musyx/runtime/")
list(TRANSFORM musyx_units APPEND ".c")
target_sources(awl-platform PRIVATE ${musyx_units})

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/musyx.h")
file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/musyx.h" musyx_declarations REGEX "^[a-z0-9]+ snd[A-Z]")
set(musyx_definitions MUSY_TARGET=MUSY_TARGET_PC)
foreach(declaration IN LISTS musyx_declarations)
    string(REGEX MATCH "snd([A-Za-z0-9]+)" symbol "${declaration}")
    set(private "sndPC${CMAKE_MATCH_1}")
    list(APPEND musyx_definitions "${symbol}=${private}")
    string(APPEND musyx_aliases "#define ${symbol} ${private}\n")
    string(APPEND musyx_restore "#undef ${symbol}\n")
endforeach()
set_source_files_properties(${musyx_units} PROPERTIES
    INCLUDE_DIRECTORIES "${musyx}/include" COMPILE_DEFINITIONS "${musyx_definitions}")
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/musyx_pc.inc" CONTENT
    "@musyx_aliases@\n#include <musyx/pc.h>\n@musyx_restore@" @ONLY)
set_source_files_properties(sdk/musyx.cpp PROPERTIES
    INCLUDE_DIRECTORIES "${CMAKE_CURRENT_BINARY_DIR};${musyx}/include"
    COMPILE_DEFINITIONS MUSY_TARGET=MUSY_TARGET_PC)
