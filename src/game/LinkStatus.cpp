#include "game/LinkWorker.h"

#ifdef __MWERKS__
extern "C" void* __memcpy(void*, const void*, u32);
#else
#include <cstring>
#endif

extern "C" {
BOOL OSSendMessage(void* queue, void* message, s32 flags);

void QueueLinkCommand(const LinkCommand* message) {
    gGbaLinkWorker->write = (gGbaLinkWorker->write + 1) % LinkWorker::CommandCount;
    LinkWorker* queue = gGbaLinkWorker;
    LinkCommand* pending = queue->messages;
#ifdef __MWERKS__
    __memcpy(&pending[queue->write], message, sizeof(LinkCommand));
#else
    std::memcpy(&pending[queue->write], message, sizeof(LinkCommand));
#endif
}

void DispatchLinkCommands() {
    while (gGbaLinkWorker->read != gGbaLinkWorker->write) {
        gGbaLinkWorker->read = (gGbaLinkWorker->read + 1) % LinkWorker::CommandCount;
        OSSendMessage(gGbaLinkWorker, &gGbaLinkWorker->messages[gGbaLinkWorker->read], 1);
    }
}
}
