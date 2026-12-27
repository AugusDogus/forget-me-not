# Keep the recovered HAL sources unmodified. The original controller_2 unit
# imports the game's adc.c conversion instead of the local stick-only helper.
set(hal_root "${CMAKE_CURRENT_LIST_DIR}/../../libs/bloodyroar")
set(hal_src "${hal_root}/src/sysdolphin/baselib")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${hal_src}/controller.c" "${hal_src}/rumble.c")
file(READ "${hal_src}/controller.c" controller)
string(REPLACE "HSD_PadADConvert(slot);" "HSD_PadADConvertAWL(slot);" controller "${controller}")

# The game builds the rumble scripts as native u16 bitfields. Linux packs
# the 3-bit operation at the low end, unlike the big-endian console.
file(READ "${hal_src}/rumble.c" rumble)
string(REPLACE "= list;" "= static_cast<u16*>(list);" rumble "${rumble}")
string(REPLACE "(*(u8 *) s->listp >> 5) & 7" "rumbleOp(*s->listp)" rumble "${rumble}")
string(REPLACE "*s->listp & 0x1FFF" "rumbleFrames(*s->listp)" rumble "${rumble}")
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/hsd.inc" CONTENT "@controller@\n@rumble@" @ONLY)
set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/sdk/hsd.cpp" PROPERTIES
    INCLUDE_DIRECTORIES "${CMAKE_CURRENT_BINARY_DIR}"
    COMPILE_OPTIONS "-idirafter;${hal_root}/include")
