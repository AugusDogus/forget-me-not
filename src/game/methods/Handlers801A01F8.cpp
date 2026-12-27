#include "game/Field.h"
#include "game/Virtual.h"
#ifdef AWL_HOST
#include "sdk/shadow_receiver.h"
#endif

struct ActorModel;
struct AnimationBank;
struct AnimationClip;
struct Playback;
struct MaterialState;
#include "game/MotionSequence.h"

extern "C" {
void SetPlaybackClip(Playback*, AnimationClip*, f32);
bool HasPlaybackClip(const Playback*);
void CopyPlaybackState(const Playback*, Playback*);
Playback* GetActorModelPlayback(const ActorModel*);
AnimationClip* GetAnimationBankClip(AnimationBank*, u32, u16);
void SetDisplayMaterialCallback(void (*)(MaterialState*));
void SetAlphaLightMode(u32);
void CopyLinkDataBytes(u8*, const u8*, u32);
void WriteLinkIdLittleEndian(u8*, u32);
void EncodeLinkName(u8*, const u8*);

void StartMotionBlend(MotionBlend* blend, ActorModel* model, AnimationBank* bank, u32,
                      u16 clip, f32 time, u32 duration) {
#ifdef AWL_HOST
    if (!HasPlaybackClip(GetActorModelPlayback(model))) {
        blend->depth = 0;
    } else if (blend->elapsed >= blend->duration) {
        CopyPlaybackState(GetActorModelPlayback(model), blend->previous);
        blend->depth = 1;
    } else if (blend->depth == 0) {
        CopyPlaybackState(GetActorModelPlayback(model), blend->previous);
        blend->depth = 1;
    } else {
        CopyPlaybackState(blend->previous, blend->older);
        CopyPlaybackState(blend->player, blend->previous);
        blend->weight = f32(blend->elapsed) / f32(blend->duration);
        blend->depth = 2;
    }
    SetPlaybackClip(blend->player, GetAnimationBankClip(bank, 0, clip), time);
    blend->elapsed = 0;
    blend->duration = duration;
#else
    if (!HasPlaybackClip(GetActorModelPlayback(model))) {
        Field<u32>(blend, 0x18) = 0;
    } else if (Field<u32>(blend, 0) >= Field<u32>(blend, 4)) {
        CopyPlaybackState(GetActorModelPlayback(model), Field<Playback*>(blend, 0xC));
        Field<u32>(blend, 0x18) = 1;
    } else if (Field<u32>(blend, 0x18) == 0) {
        CopyPlaybackState(GetActorModelPlayback(model), Field<Playback*>(blend, 0xC));
        Field<u32>(blend, 0x18) = 1;
    } else {
        CopyPlaybackState(Field<Playback*>(blend, 0xC), Field<Playback*>(blend, 0x10));
        CopyPlaybackState(Field<Playback*>(blend, 8), Field<Playback*>(blend, 0xC));
        Field<f32>(blend, 0x14) = f32(Field<u32>(blend, 0)) / f32(Field<u32>(blend, 4));
        Field<u32>(blend, 0x18) = 2;
    }
    SetPlaybackClip(Field<Playback*>(blend, 8), GetAnimationBankClip(bank, 0, clip), time);
    Field<u32>(blend, 0) = 0;
    Field<u32>(blend, 4) = duration;
#endif
}
}

#include "game/LinkProtocol.h"

#ifdef AWL_HOST
#include "game/LinkManager.h"
#else
struct LinkPacket {
    u8* outgoing;
    u8* incoming;
    u8 header[12];
    LinkSource* source;
};
#endif

extern "C" {
void EnterLinkConnectStage(LinkProtocol* link) {
    link->Begin();
    link->Connect();
}

void EnterLinkFinishedStage(LinkProtocol* link) {
    link->done = true;
    link->End();
}

void PackOutgoingLinkData(LinkPacket* packet) {
    u8* outgoing = packet->outgoing;
    WriteLinkIdLittleEndian(packet->header, packet->source->Id());
    WriteLinkIdLittleEndian(packet->header + 4, packet->source->PeerId());
    EncodeLinkName(outgoing, packet->source->Name());
    EncodeLinkName(outgoing + 13, packet->source->Farm());
    EncodeLinkName(outgoing + 26, packet->source->Pet());
    CopyLinkDataBytes(packet->outgoing + 39, packet->source->Flags(), 8);
}

bool IsCableLinkCompatible(CableLink* link) {
    return link->CheckReply();
}

bool HasCableLinkPeerAccepted(CableLink* link) {
    return link->Response() == 0;
}

void RestoreShadowReceiver(void* receiver) {
    SetDisplayMaterialCallback(NULL);
    SetAlphaLightMode(0);
#ifdef AWL_HOST
    static_cast<ShaderReceiver*>(receiver)->edge->End();
#else
    typedef Method0<0, 0x18, void> TileEdge;
    Field<TileEdge*>(receiver, 0x5C)->Invoke();
#endif
}
}
