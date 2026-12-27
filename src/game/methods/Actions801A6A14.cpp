#include "game/Field.h"
#include "game/LinkWorker.h"

#ifdef AWL_HOST
#include "game/LinkProtocol.h"
#include "game/SaveGame.h"
#endif

struct Playback;
struct ActorModel;
#include "game/MotionSequence.h"

static inline f32 BlendProgress(const u32& elapsed, const u32& duration) {
    return static_cast<f32>(elapsed) / static_cast<f32>(duration);
}

extern "C" {
void CopyPlaybackState(const Playback*, Playback*);
void LinkPlaybackBlend(Playback*, Playback*, f32);
void UnlinkPlaybackChain(Playback*);
Playback* GetActorModelPlayback(const ActorModel*);
#ifndef AWL_HOST
extern void* gSaveGame;
#endif

void ApplyMotionBlend(MotionBlend* blend, ActorModel* model) {
#ifdef AWL_HOST
    const u32& elapsed = blend->elapsed;
    const u32& duration = blend->duration;
    Playback* const& player = blend->player;
    if (elapsed >= duration) {
        CopyPlaybackState(player, GetActorModelPlayback(model));
        return;
    }
    s32 depth = blend->depth;
    switch (depth) {
    case 0:
        CopyPlaybackState(player, GetActorModelPlayback(model));
        UnlinkPlaybackChain(GetActorModelPlayback(model));
        return;
    case 1:
        CopyPlaybackState(blend->previous, GetActorModelPlayback(model));
        LinkPlaybackBlend(GetActorModelPlayback(model), player, BlendProgress(elapsed, duration));
        return;
    case 2:
        CopyPlaybackState(blend->older, GetActorModelPlayback(model));
        LinkPlaybackBlend(GetActorModelPlayback(model), blend->previous,
                          blend->weight);
        LinkPlaybackBlend(blend->previous, player, BlendProgress(elapsed, duration));
        return;
    }
#else
    const u32& elapsed = Field<u32>(blend, 0);
    const u32& duration = Field<u32>(blend, 4);
    Playback* const& player = Field<Playback*>(blend, 8);
    if (elapsed >= duration) {
        CopyPlaybackState(player, GetActorModelPlayback(model));
        return;
    }
    s32 depth = Field<s32>(blend, 0x18);
    switch (depth) {
    case 0:
        CopyPlaybackState(player, GetActorModelPlayback(model));
        UnlinkPlaybackChain(GetActorModelPlayback(model));
        return;
    case 1:
        CopyPlaybackState(Field<Playback*>(blend, 0xC), GetActorModelPlayback(model));
        LinkPlaybackBlend(GetActorModelPlayback(model), player, BlendProgress(elapsed, duration));
        return;
    case 2:
        CopyPlaybackState(Field<Playback*>(blend, 0x10), GetActorModelPlayback(model));
        LinkPlaybackBlend(GetActorModelPlayback(model), Field<Playback*>(blend, 0xC),
                          Field<f32>(blend, 0x14));
        LinkPlaybackBlend(Field<Playback*>(blend, 0xC), player, BlendProgress(elapsed, duration));
        return;
    }
#endif
}

#ifdef AWL_HOST
u32 GetLinkPeerId(LinkSource*) {
    return gSaveGame->linkPeerId;
}

u32 GetLinkPoints(LinkSource*) {
    return gSaveGame->linkPoints;
}
#else
s32 GetLinkPeerId() {
    return Field<s32>(gSaveGame, 0x299F0);
}

s32 GetLinkPoints() {
    return Field<s32>(gSaveGame, 0x299F8);
}
#endif

void UpdateGbaLinkWorker() {
    LinkWorker* worker = gGbaLinkWorker;
    if (worker->running) {
        worker->transferred = worker->progress;
        DispatchLinkCommands();
        if (!worker->busy && gGbaLinkWorker->mode != 0) {
            gGbaLinkWorker->mode = 0;
            gGbaLinkWorker->lastError = worker->error;
            worker->error = 0;
        }
    }
}

s32 IsGbaLinkIdle() {
    return gGbaLinkWorker->mode == 0 ? TRUE : FALSE;
}

void ResumeGbaLinkThread(OSAlarm* alarm, OSContext*) {
    OSResumeThread(reinterpret_cast<ResumeAlarm*>(alarm)->thread);
}
}
