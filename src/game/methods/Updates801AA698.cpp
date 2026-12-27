#include "game/LinkWorker.h"

extern "C" {
void SetLinkGameCodes(u32 localId, u32 firstId, u32 secondId) {
    gGbaLinkWorker->localId = localId;
    gGbaLinkWorker->firstId = firstId;
    gGbaLinkWorker->secondId = secondId;
}

void ResetLinkCommandQueue() {
    gGbaLinkWorker->read = 0;
    gGbaLinkWorker->write = 0;
}
}
