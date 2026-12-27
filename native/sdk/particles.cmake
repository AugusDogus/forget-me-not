# The particle units use the same HAL interfaces, but the original data-bank
# relocator assumes 32-bit PowerPC addresses. Decode the file tables in the
# native adapter, leaving generator updates and the bytecode interpreter here.
set(ps_root "${CMAKE_CURRENT_LIST_DIR}/../../libs/bloodyroar")
set(ps_src "${ps_root}/src/sysdolphin/baselib")
set(ps_out "${CMAKE_CURRENT_BINARY_DIR}/particles")
file(MAKE_DIRECTORY "${ps_out}")

function(hal_slice result text start end)
    string(FIND "${text}" "${start}" first)
    string(FIND "${text}" "${end}" last)
    if(first LESS 0 OR last LESS first)
        message(FATAL_ERROR "Cannot find HAL block from ${start} to ${end}")
    endif()
    math(EXPR length "${last} - ${first}")
    string(SUBSTRING "${text}" ${first} ${length} value)
    set(${result} "${value}" PARENT_SCOPE)
endfunction()

# The later PC HAL recovery has the same display-list and particle fields.
# Use its sort, billboard geometry and TEV code with the widened HAL records.
set(ps_xd "${CMAKE_CURRENT_LIST_DIR}/../../libs/xd/src/game/maximum/GSAPI/particle")
set(ps_structs "${CMAKE_CURRENT_LIST_DIR}/../../libs/xd/include/hsd_ref/sysdolphin/baselib/psstructs.h")
set(ps_mtx "${CMAKE_CURRENT_LIST_DIR}/../../libs/ttyd/libs/dolsdk2004/src/mtx/mtx.c")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ps_structs}" "${ps_mtx}"
    "${ps_xd}/pslist.cpp" "${ps_xd}/psdisp.cpp" "${ps_xd}/psdisptev.cpp")
file(READ "${ps_xd}/pslist.cpp" list_source)
string(FIND "${list_source}" "HSD_Particle* _psListNew" start)
string(SUBSTRING "${list_source}" ${start} -1 list_code)
string(REPLACE "_psListDelete" "psRemoveParticle" list_code "${list_code}")
string(REPLACE "_psListGetFirst" "psGetParticleList" list_code "${list_code}")
file(CONFIGURE OUTPUT "${ps_out}/list.inc" CONTENT "@list_code@" @ONLY)

file(READ "${ps_xd}/psdisp.cpp" draw_source)
file(READ "${ps_xd}/psdisptev.cpp" tev_source)
file(READ "${ps_structs}" structs)
file(READ "${ps_mtx}" axis_source)
hal_slice(kinds "${structs}" "enum HSD_ParticleKind" "/* size: 0x1C */")
string(REPLACE "1 << 31" "1u << 31" kinds "${kinds}")
hal_slice(status "${structs}" "enum PS_AppStatus" "struct HSD_psAppSRT {")
hal_slice(axis "${axis_source}" "void C_MTXRotAxisRad(" "void C_MTXTrans(")
hal_slice(declarations "${draw_source}" "#undef FLT_MIN" "void psDispStrippedC(")
hal_slice(uv "${draw_source}" "static u8 billboard_tex0_u8" "void psDispStrippedA(")
hal_slice(draw "${draw_source}" "static inline void setVtxDesc(s32 fmt)\n{" "void psDispSetProjection(")
string(FIND "${tev_source}" "static u32 prevTev" start)
string(SUBSTRING "${tev_source}" ${start} -1 tev)
string(REPLACE "u8 psFrameNum = 123;" "" declarations "${declarations}")
string(REPLACE "s32 prevChanCtrl;" "u32 prevChanCtrl;" declarations "${declarations}")
string(REPLACE "u32 prev_kind;" "u32 prev_kind = 0;" draw "${draw}")
string(REPLACE "GXSetArray(GX_VA_TEX0, billboard_tex0_u8, 2);"
               "AWLGXSetArray(GX_VA_TEX0, billboard_tex0_u8, sizeof(billboard_tex0_u8), 2);" draw "${draw}")
string(REPLACE "->frameNum" "->frame" draw "${draw}")
string(REPLACE "->mmtx" "->mtx" draw "${draw}")
string(REPLACE "->xA2" "->billboard" draw "${draw}")
string(REPLACE "->aux.tornado.vel" "->aux.tornado.velZ" draw "${draw}")
string(REPLACE "GXTexFmt fmt;" "u32 fmt;" draw "${draw}")
string(REPLACE "fmt, wrap_s, wrap_t, GX_FALSE," "static_cast<GXCITexFmt>(fmt), wrap_s, wrap_t, GX_FALSE,"
    draw "${draw}")
string(REPLACE "u8* prevTex;" "void* prevTex;" draw "${draw}")
string(REPLACE "form_group->formTable != NULL" "pp->poseNum < form_group->num" draw "${draw}")
string(REPLACE "GXBegin(prim," "GXBegin(static_cast<GXPrimitive>(prim)," draw "${draw}")
file(CONFIGURE OUTPUT "${ps_out}/display.inc" CONTENT
    "@kinds@\n@status@\n@axis@\n@declarations@\n@tev@\n@uv@\n@draw@" @ONLY)

foreach(unit particle generator psappsrt psinterpret mtx_transform)
    set(input "${ps_src}/${unit}.c")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${input}")
    file(READ "${input}" code)
    if(unit STREQUAL particle)
        hal_slice(tables "${code}" "s32 *psRefBanks" "void psInitDataBankLoad")
        hal_slice(init "${code}" "void psInit(s32 n)" "void psExit(void)")
        string(FIND "${code}" "extern HSD_Particle *_psListNew" begin)
        string(SUBSTRING "${code}" ${begin} -1 particles)
        set(code "${tables}${init}${particles}")
        string(REPLACE "psInterpretParticle0" "psInterpretParticle" code "${code}")
        string(REPLACE "if (bank >= 64)" "if (bank < 0 || bank >= 64)" code "${code}")
        string(REPLACE "if (id >= psCmdCounts[bank])" "if (id < 0 || id >= psCmdCounts[bank])" code "${code}")
    elseif(unit STREQUAL generator)
        string(REPLACE "= psDelayedList->data;" "= static_cast<HSD_Generator*>(psDelayedList->data);"
               code "${code}")
        string(REPLACE "if (bank >= 0x40)" "if (bank < 0 || bank >= 0x40)" code "${code}")
        string(REPLACE "if (id >= psCmdCounts[bank])" "if (id < 0 || id >= psCmdCounts[bank])" code "${code}")
        set(random "${CMAKE_CURRENT_LIST_DIR}/../../libs/kar/src/sysdolphin/random.c")
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${random}")
        file(READ "${random}" rng)
        hal_slice(random_functions "${rng}" "u32 HSD_RandDefaultSeed" "void _HSD_RandForgetMemory")
        string(APPEND code "\n${random_functions}")
    elseif(unit STREQUAL psappsrt)
        string(REPLACE "psAppSRTSize = size;" "size += sizeof(HSD_psAppSRT) - 0x74; psAppSRTSize = size;"
               code "${code}")
        string(REPLACE "psAddGeneratorAppSRT(" "psAllocateAppSRT(" code "${code}")
        string(REPLACE "gp->appsrt = psAllocateAppSRT" "return gp->appsrt = psAllocateAppSRT" code "${code}")
    elseif(unit STREQUAL psinterpret)
        # The command stream is big-endian, including its inline floats.
        string(REGEX REPLACE "psReadBuffer.b\\[([0-3])\\] =" "psReadBuffer.b[3 - \\1] =" code "${code}")
        string(REPLACE "psRunParticles(" "psInterpretParticles(" code "${code}")
        string(REPLACE "->texTable != NULL &&" "->num > pp->poseNum &&" code "${code}")
    elseif(unit STREQUAL mtx_transform)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ps_src}/mtx.c")
        file(READ "${ps_src}/mtx.c" matrices)
        hal_slice(scale "${matrices}" "void HSD_MtxGetScale" "void HSD_MkRotationMtx")
        string(APPEND code "\n${scale}")
    endif()
    string(REPLACE "if (linkNo >= 8)" "if (linkNo < 0 || linkNo >= 8)" code "${code}")
    set(output "${ps_out}/${unit}.cpp")
    file(CONFIGURE OUTPUT "${output}" CONTENT [=[
#include "sdk/particles_hal.h"
#include "sdk/math_game.h"
#include "sdk/math_runtime.h"
#include <cstring>
#define __assert AwlGameAssert
#define __fabs __builtin_fabs
#define tanf AwlGameTan
extern "C" {
@code@
}
]=] @ONLY)
    list(APPEND ps_units "${output}")
endforeach()
target_sources(awl-platform PRIVATE ${ps_units})
set_source_files_properties(sdk/particles.cpp sdk/particles_draw.cpp PROPERTIES
    INCLUDE_DIRECTORIES "${CMAKE_CURRENT_BINARY_DIR}")
set_source_files_properties(${ps_units} sdk/particles.cpp sdk/particles_bank.cpp sdk/hsd_camera.cpp
    sdk/particles_draw.cpp tests/particles.cpp PROPERTIES COMPILE_OPTIONS "-idirafter;${ps_root}/include")
