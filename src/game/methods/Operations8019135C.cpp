#include "game/Field.h"
#include "game/Screen.h"
#include "game/Task.h"
#include "game/Texture.h"
#ifdef AWL_HOST
#include "game/DvdErrorScreen.h"
#include "game/FieldView.h"
#include "game/TextureRenderer.h"
#include "sdk/dvd_error.h"
#else
struct TextureRenderer : DrawTask {
    bool active;
    f32 projection[4][4];
    u16 screenWidth, screenHeight;
    u32 width, height;
    GXTexFmt format;
    u8* pixels;
};
#endif

#ifndef AWL_HOST
struct FieldView;
struct DvdErrorPalette;
struct DvdErrorScreen {
    s32* vtable;
    s32 status;
    TexturePalette* palette;
};

struct ScreenRequest;
struct ScreenQueue {
    s32* vtable;
    IntrusiveList<ScreenRequest> requests;
};
#endif

extern "C" {
#ifdef AWL_HOST
// The native Task vtable precedes the OrbitView subobject.
void ApplyOrbitCameraProjection(OrbitView*);
s32 PollDvdDriveStatus(DvdErrorScreen*);
#else
void ApplyOrbitCameraProjection(FieldView*);
void PollDvdDriveStatus(DvdErrorScreen*);
void InsertScreenRequestAfter(ListNode<ScreenRequest>*, ListNode<ScreenRequest>*);
TexturePalette* UnpackTexturePalette(DvdErrorPalette*);
extern DvdErrorPalette dvdErrorPalette;
extern s32 lbl_802CB2D4[];
extern s32 lbl_802CB2E0[];
extern s32 lbl_802CB2EC[];
extern s32 lbl_802CB308[];
#endif
extern GXRenderModeObj ntsc480iRenderMode;
extern DvdErrorScreen* lbl_8034915C;
extern Screen* gScreenAlias;
#ifndef AWL_HOST
extern FieldView* gFieldView;
#endif

void FinishTextureRender(TextureRenderer* renderer) {
    GXRenderModeObj& mode = ntsc480iRenderMode;
    GXSetCopyFilter(mode.aa, mode.sample_pattern, GX_FALSE, mode.vfilter);
    GXSetTexCopySrc(0, 0, renderer->width, renderer->height);
    GXSetTexCopyDst(renderer->width, renderer->height, renderer->format, GX_FALSE);
    GXCopyTex(renderer->pixels, GX_TRUE);
    GXPixModeSync();
    GXSetCopyFilter(mode.aa, mode.sample_pattern, GX_TRUE, mode.vfilter);
    gScreenAlias->UpdateViewport();
    gScreenAlias->Scissor();
    ApplyOrbitCameraProjection(gFieldView);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
}

#ifndef AWL_HOST
DvdErrorScreen* ConstructDvdErrorScreen(DvdErrorScreen* screen) {
    lbl_8034915C = screen;
    screen->vtable = lbl_802CB2D4;
    PollDvdDriveStatus(screen);
    screen->palette = UnpackTexturePalette(&dvdErrorPalette);
    return screen;
}

ScreenQueue* ConstructScreenRequestQueue(ScreenQueue* queue) {
    queue->vtable = lbl_802CB2E0;
    IntrusiveList<ScreenRequest>& requests = queue->requests;
    Field<s32*>(&requests, 0x28) = lbl_802CB2EC;
    Field<s32*>(&requests.head, 0x10) = lbl_802CB308;
    requests.head.prev = NULL;
    requests.head.next = NULL;
    requests.head.owner = &requests;
    requests.head.value = NULL;
    Field<s32*>(&requests.tail, 0x10) = lbl_802CB308;
    requests.tail.prev = NULL;
    requests.tail.next = NULL;
    requests.tail.owner = NULL;
    requests.tail.value = NULL;
    InsertScreenRequestAfter(&requests.tail, &requests.head);
    return queue;
}
#endif
}

#ifdef AWL_HOST
DvdErrorScreen::DvdErrorScreen() : Singleton<DvdErrorScreen, &gDvdErrorScreen>(this) {
    PollDvdDriveStatus(this);
    palette = awl::dvd::errorPalette();
}
#endif
