#include "game/Field.h"
#include "game/LinkProtocol.h"
#include "game/Light.h"
#include "game/LinkWorker.h"
#include "game/RoomDialogue.h"

struct FrameTrack;

struct FrameGroup {
    u32 count;
    FrameTrack** tracks;
};

struct FrameArchive {
    u32 version;
    u32 count;
    FrameGroup groups[1];
};

extern "C" {
s64 OSGetTime();
void OSInitMessageQueue(void*, void*, s32);

void InitializeDisplayLighting() {
    lightingEnabled = true;
    ambientLight.a = 0xFF;
    ambientLight.b = 0xFF;
    ambientLight.g = 0xFF;
    ambientLight.r = 0xFF;
    lightCount = 0;
    diffuseLightMask = 0;
    specularLightMask = 0;
    alphaLightMask = 0;
    lbl_80349558 = 0;
    alphaLightMode = 0;
    specularOverride = false;
    specularIntensity = 0;
    specularAmount = 0.0f;
}

FrameGroup* GetFrameGroup(FrameArchive* archive, u32 index) {
    return &archive->groups[index];
}

s16 GetRoomDialogueOptionAction(s32 index, s32 option) {
    if (option < 0 || option >= RoomDialogue::OptionCount) {
        return RoomDialogue::End;
    }
    return roomDialogueVariants[index].options[option].action;
}

void EnterLinkDataExchange(LinkProtocol* self) {
#ifdef AWL_HOST
    self->started = false;
    self->startTime = OSGetTime();
#else
    Field<bool>(self, 0x30) = false;
    Field<s64>(self, 0x38) = OSGetTime();
#endif
}

void CreateGbaLinkThread(u8 channel, LinkWorker* worker, OSThread* thread, void* stack,
                 u32 stackSize, s32 priority) {
    worker->busy = false;
    worker->cancel = false;
    worker->progress = 0;
    worker->error = 0;
    worker->channel = channel;
    OSInitMessageQueue(worker->queue, worker->pending, 4);
    OSCreateThread(thread, RunGbaLinkWorker, worker, stack, stackSize, priority, 1);
    OSResumeThread(thread);
}
}
