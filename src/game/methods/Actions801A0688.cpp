#include "dolphin/gx/GXTev.h"
#include "game/Light.h"
#include "game/LinkProtocol.h"
#include "game/LinkWorker.h"
#include "game/PackedArray.h"
#ifdef AWL_HOST
#include "game/LinkManager.h"
#include "game/SaveGame.h"
#endif

struct ActorModel;
struct FrameArchive;
struct LightHandle;

#ifndef AWL_HOST
struct NameSave {
    virtual ~NameSave();
};

struct Names : virtual NameSave {
    enum { Count = 58, NameSize = 15 };

    virtual ~Names();
    virtual void Read(void*);
    u8 names[Count][NameSize];
};

struct LinkSave {
    enum { NamesOffset = 0x11D00, FlagsOffset = 0x12394 };

    u8 data[NamesOffset];
    Names names;
    u8 dataAfterNames[FlagsOffset - NamesOffset - sizeof(Names)];
    PackedArray flags;
};
#endif

struct MotionBlend {
    u32 elapsed, duration;
    Playback* player;
    Playback* previous;
    Playback* older;
    f32 weight;
    u32 depth;
    u8 reserved[0x3C - 0x1C];
    virtual ~MotionBlend();
};

#ifndef AWL_HOST
struct LinkPacket {
    u8* outgoing;
    u8* incoming;
    u8 header[12];
    LinkSource* source;
};
#endif

extern "C" {
#ifndef AWL_HOST
u32 GetSaveLinkId(const void*);
void SetSavedName(Names*, s32, const u8*);
const u8* GetSavedName(const Names*, s32);
extern LinkSave* gSaveGame;
#endif
u8* GetPackedArrayData(PackedArray*);
void RewindPlayback(Playback*);
void SetPlaybackRate(Playback*, f32);
void SetPlaybackLoop(Playback*, u8);
void* LoadDisplayResourceFile(const char*);
void ReleaseDisplayResourceFile(void*);
void FreeDisplayMemory(void*);
void ApplyMotionBlend(MotionBlend*, ActorModel*);
bool AdvanceMotionBlend(MotionBlend*);
FrameArchive* RelocateFrameArchive(void*);

void ReleaseDisplayLight(LightHandle** light) {
    FreeDisplayMemory(*light);
    *light = NULL;
}

bool UpdateMotionBlend(MotionBlend* blend, ActorModel* model) {
    bool finished = AdvanceMotionBlend(blend);
    ApplyMotionBlend(blend, model);
    return finished;
}

void SetMotionBlendRate(MotionBlend* blend, f32 rate) {
    SetPlaybackRate(blend->player, rate);
}

void SetMotionBlendLoop(MotionBlend* blend, u8 loop) {
    SetPlaybackLoop(blend->player, loop);
}

void RewindMotionBlend(MotionBlend* blend) {
    RewindPlayback(blend->player);
}

void ResetTevKonstSelectors() {
    s32 stage = 0;
    do {
        GXSetTevKColorSel(static_cast<GXTevStageID>(stage), GX_TEV_KCSEL_1_4);
        GXSetTevKAlphaSel(static_cast<GXTevStageID>(stage), GX_TEV_KASEL_1);
        ++stage;
    } while (stage < GX_MAX_TEVSTAGE);
}

void ClearDisplayLights() {
    lightCount = 0;
    diffuseLightMask = 0;
    specularLightMask = 0;
    alphaLightMask = 0;
    lbl_80349558 = 0;
}

FrameArchive* LoadFrameArchive(FrameArchive** archive, const char* path) {
    *archive = static_cast<FrameArchive*>(LoadDisplayResourceFile(path));
    return RelocateFrameArchive(*archive);
}

void ReleaseFrameArchive(FrameArchive** archive) {
    if (*archive) {
        ReleaseDisplayResourceFile(*archive);
        *archive = NULL;
    }
}

LinkPacket* DestroyLinkPacket(LinkPacket* packet, s16 deleteFlag) {
    if (packet) {
        delete[] packet->outgoing;
        delete[] packet->incoming;
        if (deleteFlag > 0) {
            ::operator delete(packet);
        }
    }
    return packet;
}

const u8* GetLocalLinkFlags(LinkSource*) {
#ifdef AWL_HOST
    return GetPackedArrayData(&gSaveGame->eventFlags.greetings);
#else
    return GetPackedArrayData(&gSaveGame->flags);
#endif
}

const u8* GetLocalLinkChildName(LinkSource*) {
    return GetSavedName(&gSaveGame->names, 2);
}

const u8* GetLocalLinkPlayerName(LinkSource*) {
    return GetSavedName(&gSaveGame->names, 0);
}

const u8* GetLocalLinkFarmName(LinkSource*) {
    return GetSavedName(&gSaveGame->names, 3);
}

u32 GetLocalLinkId(LinkSource*) {
#ifdef AWL_HOST
    return gSaveGame->seed;
#else
    return GetSaveLinkId(gSaveGame);
#endif
}

enum { PeerFarmName = 55, PeerPetName = 56, PeerName = 57 };

void SetLinkPeerPetName(LinkSource*, const u8* name) {
    SetSavedName(&gSaveGame->names, PeerPetName, name);
}

void SetLinkPeerFarmName(LinkSource*, const u8* name) {
    SetSavedName(&gSaveGame->names, PeerFarmName, name);
}

void SetLinkPeerName(LinkSource*, const u8* name) {
    SetSavedName(&gSaveGame->names, PeerName, name);
}

void StartGbaLinkWorker() {
    enum { Channel = 1, Priority = 8 };
    if (!gGbaLinkWorker->running) {
        gGbaLinkWorker->running = 1;
        gGbaLinkWorker->mode = 0;
        gGbaLinkWorker->lastError = 0;
        gGbaLinkWorker->transferred = 0;
        gGbaLinkWorker->total = 1;
        CreateGbaLinkThread(Channel, gGbaLinkWorker, &gGbaLinkWorker->thread,
                            gGbaLinkWorker->stack + sizeof(gGbaLinkWorker->stack),
                            sizeof(gGbaLinkWorker->stack), Priority);
    }
}
}
