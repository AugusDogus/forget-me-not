#include "game/LinkWorker.h"
#ifdef AWL_HOST
#include "game/LinkProtocol.h"
#include "game/SaveGame.h"
#endif

extern "C" {
#ifndef AWL_HOST
s32 GetSavedName(s32, s32);
extern s32 gSaveGame;
#endif
s32 IsGbaLinkIdle();

void CancelGbaLinkTransfer() {
    RequestLinkWorkerCancellation(gGbaLinkWorker);
}

bool IsCableLinkReady() {
    return IsGbaLinkIdle() != 0;
}

#ifdef AWL_HOST
const u8* GetLinkPeerName(LinkSource*) {
    return GetSavedName(&gSaveGame->names, 57);
}

const u8* GetLinkPeerFarmName(LinkSource*) {
    return GetSavedName(&gSaveGame->names, 55);
}

const u8* GetLinkPeerPetName(LinkSource*) {
    return GetSavedName(&gSaveGame->names, 56);
}
#else
s32 GetLinkPeerName() {
    return GetSavedName(gSaveGame + 0x11D00, 0x39);
}

s32 GetLinkPeerFarmName() {
    return GetSavedName(gSaveGame + 0x11D00, 0x37);
}

s32 GetLinkPeerPetName() {
    return GetSavedName(gSaveGame + 0x11D00, 0x38);
}
#endif
}
