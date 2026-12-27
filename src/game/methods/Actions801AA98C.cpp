#include "game/LinkWorker.h"

extern "C" {
s32 GetSavedName(s32, s32);
s32 IsGbaLinkIdle();
extern s32 gSaveGame;

void CancelGbaLinkTransfer() {
    RequestLinkWorkerCancellation(gGbaLinkWorker);
}

bool IsCableLinkReady() {
    return IsGbaLinkIdle() != 0;
}

s32 GetLinkPeerName() {
    return GetSavedName(gSaveGame + 0x11D00, 0x39);
}

s32 GetLinkPeerFarmName() {
    return GetSavedName(gSaveGame + 0x11D00, 0x37);
}

s32 GetLinkPeerPetName() {
    return GetSavedName(gSaveGame + 0x11D00, 0x38);
}
}
