#include "game/Dvd.h"
#include "game/Screen.h"
#include "game/Singleton.h"
#include "game/Texture.h"
#include "game/Camera.h"
#include "game/CameraFrustum.h"
#include "dolphin/types.h"

#include "game/TevSetup.h"
#include "dolphin/gx/GXVert.h"
#include "dolphin/mtx.h"

extern "C" {
void GXSetChanMatColor(GXChannelID channel, GXColor color);
void GXSetChanCtrl(GXChannelID channel, GXBool enable, GXColorSrc ambient,
                   GXColorSrc material, u32 mask, GXDiffuseFn diffuse, GXAttnFn attenuation);
}

void DispatchReset(bool enabled);
extern "C" void DrawDvdErrorScreen(DvdErrorScreen*);

struct DvdErrorScreen : Singleton<DvdErrorScreen, &gDvdErrorScreen> {
    virtual ~DvdErrorScreen();
    s32 status;
    TexturePalette* palette;

    bool HasError() const {
        switch (status) {
        case DVD_STATE_FATAL_ERROR:
        case DVD_STATE_NO_DISK:
        case DVD_STATE_COVER_OPEN:
        case DVD_STATE_WRONG_DISK:
        case DVD_STATE_RETRY:
            return true;
        default:
            return false;
        }
    }

    bool IsFatal() const {
        switch (status) {
        case DVD_STATE_FATAL_ERROR:
            return true;
        default:
            return false;
        }
    }

    bool IsBusy() const {
        switch (status) {
        case DVD_STATE_BUSY:
            return true;
        default:
            return false;
        }
    }
};

DvdErrorScreen::~DvdErrorScreen() {}

static inline void DrawColorBox(s32 left, s32 top, s32 width, s32 height, const GXColor& color) {
    Mtx model;
    PSMTXIdentity(model);
    GXLoadPosMtxImm(model, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);

    TevSetup setup(false);
    GXChannelID channel = setup.Color();
    GXSetChanCtrl(channel, GX_FALSE, GX_SRC_REG, GX_SRC_REG, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetTevOp(setup.Stage(), GX_PASSCLR);
    setup.Append(GX_TEXCOORD_NULL, GX_TEXMAP_NULL, channel);
    setup.Apply();
    GXSetChanMatColor(channel, color);

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2f32(left, top);
    GXPosition2f32(left + width, top);
    GXPosition2f32(left + width, top + height);
    GXPosition2f32(left, top + height);
}

static inline void PrepareScreen() {
    u32 width = gScreen->mode->fbWidth;
    u32 height = gScreen->mode->efbHeight;
    gScreen->GetProjection();
    f32 projection[4][4];
    C_MTXOrtho(projection, 0.0f, height, 0.0f, width, 0.0f, 1.0f);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);

    s32 bgWidth = gScreen->mode->fbWidth;
    GXColor background = {0, 0, 0, 255};
    DrawColorBox(0, 0, bgWidth, gScreen->mode->efbHeight, background);
}

static inline u32 FrameBufferWidth() { return gScreen->mode->fbWidth; }

static inline u32 FrameBufferHeight() { return gScreen->mode->efbHeight; }

static inline void DrawMessage(TextureEntry* entry) {
    Mtx model;
    PSMTXIdentity(model);
    GXLoadPosMtxImm(model, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

    TevSetup setup(false);
    GXTexCoordID coord = setup.Coord();
    GXTexMapID map = setup.Texture();
    GXSetTexCoordGen(coord, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
    GXTexObj texture;
    InitTexture(&texture, entry);
    GXLoadTexObj(&texture, map);
    GXTevStageID stage = setup.Stage();
    GXSetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
    GXSetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    setup.Append(coord, map, GX_COLOR_NULL);
    setup.Apply();

    s32 imageWidth = entry->image->width;
    s32 imageHeight = entry->image->height;
    s32 left = FrameBufferWidth();
    s32 top = FrameBufferHeight();
    s32 halfWidth = imageWidth / 2;
    s32 halfHeight = imageHeight / 2;
    top = u16(top) / 2 - halfHeight;
    left = u16(left) / 2 - halfWidth;
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2f32(left, top);
    GXTexCoord2f32(0, 0);
    GXPosition2f32(left + imageWidth, top);
    GXTexCoord2f32(1, 0);
    GXPosition2f32(left + imageWidth, top + imageHeight);
    GXTexCoord2f32(1, 1);
    GXPosition2f32(left, top + imageHeight);
    GXTexCoord2f32(0, 1);
}

static inline void CenterFrame(s32& left, s32& top, s32 imageWidth, s32 imageHeight,
                               s32 centerX, s32 centerY) {
    top = centerY - imageHeight / 2;
    left = centerX - imageWidth / 2;
}

static inline void DrawFrame(TextureHeader* image) {
    s32 imageWidth = image->width;
    s32 imageHeight = image->height;
    u32 screenWidth = gScreen->mode->fbWidth;
    u32 screenHeight = gScreen->mode->efbHeight;
    s32 centerX = screenWidth / 2;
    s32 centerY = screenHeight / 2;
    s32 left;
    s32 top;
    GXColor frame = {0x40, 0x50, 0x97, 0xba};
    CenterFrame(left, top, imageWidth, imageHeight, centerX, centerY);
    imageHeight += 32;
    imageWidth += 32;
    DrawColorBox(left - 16, top - 16, imageWidth, imageHeight, frame);
}

extern "C" void DrawDvdErrorScreen(DvdErrorScreen* error) {
    s32 slot;
    switch (error->status) {
    case DVD_STATE_COVER_OPEN: slot = 0; break;
    case DVD_STATE_BUSY: slot = 4; break;
    case DVD_STATE_NO_DISK: slot = 1; break;
    case DVD_STATE_WRONG_DISK: slot = 1; break;
    case DVD_STATE_RETRY: slot = 2; break;
    case DVD_STATE_FATAL_ERROR: slot = 3; break;
    default: slot = -1; break;
    }

    PrepareScreen();
    if (slot != -1) {
        DrawFrame(error->palette->Entry(slot)->image);
        DrawMessage(error->palette->Entry(slot));
    }
    gScreen->SetProjection();
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
}

extern "C" void CheckDvdErrors(DvdErrorScreen* error, bool update) {
    if (update)
        DispatchReset(false);
    error->status = DVDGetDriveStatus();
    if (error->HasError()) {
        Screen* screen = gScreen;
        while (error->HasError() || error->IsBusy()) {
            VIGetRetraceCount();
            if (!error->IsFatal())
                DispatchReset(false);
            DrawDvdErrorScreen(error);
            screen->ReadDrawSync(0);
            screen->BeginFrame();
            screen->SetDrawSync();
            VIGetRetraceCount();
            screen->UpdateFrameBuffer();
            error->status = DVDGetDriveStatus();
        }
    }
}

extern "C" {
CameraFrustum lbl_80315768;
f64 tan(f64);

static inline f32 tanf(f32 angle) {
    return (f32)tan(angle);
}

void BuildCameraFrustum(CameraFrustum* frustum, f32 fov, f32 aspect, f32 nearZ, f32 farZ) {
    f32 height = tanf(0.017453292f * (fov / 2.0f));
    f32 width = height * aspect;
    for (s32 i = 0; i < 8; ++i) {
        f32 x = i % 2 == 0 ? -1.0f : 1.0f;
        f32 y = (i / 2) % 2 == 0 ? 1.0f : -1.0f;
        f32 z = (i / 4) % 2 == 0 ? nearZ : farZ;
        frustum->corners[i].x = width * (x * z);
        frustum->corners[i].y = height * (y * z);
        frustum->corners[i].z = -z;
    }
    frustum->center.x = 0.0f;
    frustum->center.y = 0.0f;
    frustum->center.z = -(nearZ + farZ) / 2.0f;
    frustum->radius = PSVECDistance(frustum->corners, &frustum->center);
}

void GetCameraFrustumWorldBounds(const CameraFrustum* frustum, Vec* minimum, Vec* maximum) {
    Mtx inverse;
    Vec center;
    PSMTXInverse(gCamera->View(), inverse);
    PSMTXMultVec(inverse, &frustum->center, &center);
    minimum->x = center.x - frustum->radius;
    minimum->y = center.y - frustum->radius;
    minimum->z = center.z - frustum->radius;
    maximum->x = center.x + frustum->radius;
    maximum->y = center.y + frustum->radius;
    maximum->z = center.z + frustum->radius;
}

u32 lbl_803158C8[76];

void SetAsciiKeyFlag(u8 character, u32 value) {
    if (character < '0' || character > 'z')
        return;
    lbl_803158C8[character - '0'] = value;
}
}
