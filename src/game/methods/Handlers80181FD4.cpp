#include "dolphin/gx/GXStruct.h"
#ifdef AWL_HOST
#include "dolphin/gx/GXPixel.h"
#endif
#include "dolphin/gx/GXTev.h"
#include "dolphin/mtx.h"
#include "game/Message.h"

class Screen;

extern "C" {
#ifndef AWL_HOST
void GXSetBlendMode(GXBlendMode, GXBlendFactor, GXBlendFactor, GXLogicOp);
// CodeWarrior passes the caller's GXColor copy by address.
void GXSetFog(GXFogType, f32, f32, f32, f32, const GXColor&);
void GXSetZMode(GXBool, GXCompare, GXBool);
#endif
void RestoreTevStageSwaps();
void DisableDisplayLighting();
extern Screen* gScreenAlias;
void UpdateViewport__6ScreenFff(Screen*, f32, f32);
extern GXColor lbl_8034CF78;

s32 BeginTranslucentDrawPass() {
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_OR, GX_GREATER, 0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXColor fogColor = lbl_8034CF78;
    GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, fogColor);
    DisableDisplayLighting();
    return 0;
}

s32 RestoreDrawPassViewport() {
    UpdateViewport__6ScreenFff(gScreenAlias, 0.0f, 1.0f);
    RestoreTevStageSwaps();
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    return 0;
}
}

#include "game/ScreenFade.h"

struct TextRenderer {
    virtual ~TextRenderer();
    virtual void Begin() = 0;
    virtual bool Next(const u8** text) = 0;
    virtual bool HasBreak(const u8* text) = 0;
    virtual bool AtEnd(const u8* text) = 0;
    virtual void NewLine() = 0;

    Vec origin, position;
    f32 spacing;
    GXColor color, outline, foreground;
    u32 column, count, line;
    f32 glyphWidth, glyphHeight;
};

struct MessageStep : Message {
    bool result;
    TextRenderer* layout;
};

struct SoundVector;
struct SoundListener {
    u8 listener[0x90];
    SoundVector* position;
    SoundVector* direction;
    SoundVector* heading;
    SoundVector* up;
    u8 active;
};

extern "C" {
bool ProbeMessageSpace(Message* probe, const u8* token) {
    return probe->OnWide(token);
}

bool AdvanceMessageLayoutLine(MessageStep* step, const u8*) {
    TextRenderer* layout = step->layout;
    ++layout->line;
    layout->column = 0;
    layout->position.x = layout->origin.x;
    layout->position.y += layout->glyphHeight + layout->spacing;
    layout->NewLine();
    return false;
}

void CancelScreenFade(ScreenFade* fade) {
    fade->phase = ScreenFade::Inactive;
    static_cast<ScheduledTask*>(fade)->Unlink();
}

void RemoveSoundListener(SoundListener*);
u8 sndAddListenerEx(SoundListener*, SoundVector*, SoundVector*, SoundVector*, SoundVector*, f32,
                    f32, f32, f32, u32, u8, void*);

void RegisterSoundListener(SoundListener* self, f32 frontSurround, f32 backSurround) {
    RemoveSoundListener(self);
    self->active = 1;
    sndAddListenerEx(self, self->position, self->direction, self->heading, self->up,
                     frontSurround, backSurround, 0.0f, 0.0f, 0, 127, NULL);
}
}
