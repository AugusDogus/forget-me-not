#include "dolphin/gx/GXStruct.h"
#include "game/Animation.h"
#include "game/LinkProtocol.h"
#include "game/LinkWorker.h"
#include "game/RoomDialogue.h"

#ifdef AWL_HOST
#include "game/MotionSequence.h"
#include <new>
#else
struct MotionBlend {
    u32 elapsed, duration;
    Playback* player;
    Playback* previous;
    Playback* older;
    f32 weight;
    s32 depth;
    u8 reserved[0x3C - 0x1C];
    s32* vtable;
};
#endif

struct DigItem {
    s32 id;
    s16 value;
    s16 weight;
    u8 chapters;
    u8 repeatable;
    u8 enabled;
};

#ifdef AWL_HOST
#include "sdk/water.h"
#else
struct WaterShader;

struct WaveLayer {
    struct Wave {
        Vec offset;
        Vec velocity;
        f32 scale;
        Mtx matrix;
    };

    virtual ~WaveLayer();
    WaterShader* shader;
    Wave waves[2];
    s32 mode;
    Mtx projection;
};
#endif

struct ShaderTileEdge;

struct ShaderReceiver {
    s32* vtable;
    bool enabled;
    GXTexObj texture;
    Mtx matrix;
    bool sampleGreen;
    u8 alphaOnly, tileEdge;
    ShaderTileEdge* edge;
};

extern "C" {
void CreateAnimationPlayback(Playback**);
bool AdvancePlayback(Playback*);
extern DigItem lbl_802928C8[];
extern DigItem lbl_802929A0[];
extern s32 lbl_80299338[];
extern s32 lbl_802CB770[];
extern LinkStage lbl_802DF2A4;
extern LinkStage lbl_802DF484;
extern LinkStage lbl_802DF574;
extern s32 lbl_802DFB64[];
extern MtxPtr materialTextureMatrices[8];
extern u32 materialShaderOptions[8];

MotionBlend* ConstructMotionBlend(MotionBlend* self) {
#ifdef AWL_HOST
    new (self) MotionBlend;
#else
    self->vtable = lbl_802CB770;
#endif
    self->elapsed = 0;
    self->duration = 0;
    self->depth = 0;
    CreateAnimationPlayback(&self->older);
    CreateAnimationPlayback(&self->previous);
    CreateAnimationPlayback(&self->player);
    return self;
}

bool AdvanceMotionBlend(MotionBlend* self) {
    ++self->elapsed;
    if (self->elapsed >= self->duration) {
        self->elapsed = self->duration;
        return AdvancePlayback(self->player);
    }
    switch (self->depth) {
    case 0:
        AdvancePlayback(self->player);
        break;
    case 1:
        AdvancePlayback(self->previous);
        AdvancePlayback(self->player);
        break;
    case 2:
        AdvancePlayback(self->player);
        break;
    }
    return false;
}

const RoomDialogue::Variant* GetRoomDialogueVariant(s32 index) {
    return &roomDialogueVariants[index];
}

s16 GetRoomDialogueResponseAction(s32 index) {
    const RoomDialogue::Variant& line = roomDialogueVariants[index];
    return line.response.action;
}

s16 GetRoomDialogueResponseValue(s32 index) {
    const RoomDialogue::Variant& line = roomDialogueVariants[index];
    return line.response.value;
}

s16 GetRoomDialogueOptionValue(s32 index, s32 option) {
    if (option < 0 || option >= RoomDialogue::OptionCount) {
        return 0;
    }
    const RoomDialogue::Variant& line = roomDialogueVariants[index];
    return line.options[option].value;
}

bool IsRoomDialogueEnd(s32 index) {
    const RoomDialogue::Variant& line = roomDialogueVariants[index];
    return line.response.action == RoomDialogue::End;
}

DigItem* GetDigItem(s32 index) {
    return &lbl_802928C8[index];
}

DigItem* GetDigTablet(s32 index) {
    return &lbl_802929A0[index];
}

void UpdateLinkConfirmation(LinkProtocol* self, s32 event) {
    switch (event) {
    case 2:
        self->accepted = true;
        self->next = &lbl_802DF484;
        break;
    case 3:
        self->accepted = false;
        self->next = &lbl_802DF484;
        break;
    }
}

void UpdateLinkErrorStage(LinkProtocol* self, s32 event) {
    switch (event) {
    case 2:
        self->next = &lbl_802DF2A4;
        break;
    case 3:
        self->result = 1;
        self->next = &lbl_802DF574;
        break;
    }
}

s32 GetGbaLinkResponse() {
    const u8* bytes = gGbaLinkWorker->response;
    return bytes[0] | (bytes[1] << 8) | (bytes[2] << 16) | (static_cast<u32>(bytes[3]) << 24);
}

void ApplyWaveLayer(WaveLayer* self) {
    materialTextureMatrices[0] = self->waves[0].matrix;
    materialTextureMatrices[1] = self->waves[1].matrix;
    materialShaderOptions[0] = self->mode;
}

#ifndef AWL_HOST
ShaderReceiver* ConstructShadowShader(ShaderReceiver* self) {
    self->vtable = lbl_80299338;
    self->vtable = lbl_802DFB64;
    self->enabled = false;
    PSMTXIdentity(self->matrix);
    self->sampleGreen = false;
    self->alphaOnly = 0;
    self->edge = NULL;
    return self;
}
#endif
}

LinkProtocol::LinkProtocol() {
    next = &lbl_802DF574;
    current = next;
    next = NULL;
    done = true;
}
