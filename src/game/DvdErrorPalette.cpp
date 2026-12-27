#include "dolphin/gx/GXTexture.h"

// TPL offsets are relative to the version word until TexturePalette::Unpack runs.
struct PackedTextureEntry {
    u32 imageOffset;
    u32 clutOffset;
};

struct PackedTextureHeader {
    u16 height;
    u16 width;
    GXTexFmt format;
    u32 dataOffset;
    GXTexWrapMode wrapS;
    GXTexWrapMode wrapT;
    GXTexFilter minFilter;
    GXTexFilter magFilter;
    f32 lodBias;
    GXBool edgeLod;
    u8 minLod;
    u8 maxLod;
    bool unpacked;
};

struct DvdErrorPalette {
    u32 version;
    u32 count;
    u32 entriesOffset;
    PackedTextureEntry entries[5];
    PackedTextureHeader images[5];
    u8 padding[24]; // The first I4 image follows on a 32-byte boundary.
};

extern "C" {
// The GameCube loads this section into RAM. Unpack updates the offsets in place.
#if defined(__MWERKS__)
#pragma section data_type ".rodata"
#endif
DvdErrorPalette dvdErrorPalette __attribute__((aligned(32))) = {
    0x20AF30, 5, 0x0C,
    {{0x34, 0}, {0x58, 0}, {0x7C, 0}, {0xA0, 0}, {0xC4, 0}},
    {
        // Cover open
        {72, 576, GX_TF_I4, 0x100, GX_CLAMP, GX_CLAMP, GX_LINEAR, GX_LINEAR},
        // No disc or wrong disc
        {48, 576, GX_TF_I4, 0x5200, GX_CLAMP, GX_CLAMP, GX_LINEAR, GX_LINEAR},
        // Retry
        {72, 528, GX_TF_I4, 0x8800, GX_CLAMP, GX_CLAMP, GX_LINEAR, GX_LINEAR},
        // Fatal error
        {96, 504, GX_TF_I4, 0xD240, GX_CLAMP, GX_CLAMP, GX_LINEAR, GX_LINEAR},
        // Drive busy
        {24, 288, GX_TF_I4, 0x130C0, GX_CLAMP, GX_CLAMP, GX_LINEAR, GX_LINEAR},
    },
};
}
