#include "game/LinkProtocol.h"

extern "C" {
void StartGbaLinkWorker();
void StopGbaLinkWorker();
void UpdateGbaLinkWorker();
void SetLinkGameCodes(u32, u32, u32);
void QueueGbaLinkHandshake();
void QueueGbaLinkTransfer(const void*, u32, void*, u32);

void ConfigureCableLink(CableLink*, s32 localId, s32 firstId, s32 secondId) {
    SetLinkGameCodes(localId, firstId, secondId);
}

void UpdateCableLink(CableLink*) {
    UpdateGbaLinkWorker();
}

void BeginCableLink(CableLink*) {
    StartGbaLinkWorker();
}

void EndCableLink(CableLink*) {
    StopGbaLinkWorker();
}

void ConnectCableLink(CableLink*) {
    QueueGbaLinkHandshake();
}

void TransferCableLinkData(CableLink*, const void* source, u32 sourceSize, void* dest, u32 destSize) {
    QueueGbaLinkTransfer(source, sourceSize, dest, destSize);
}
}
