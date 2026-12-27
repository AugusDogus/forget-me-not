#include "dolphin/types.h"
#include "dolphin/os.h"
#include "game/LinkWorker.h"

struct FrameKey {
    u32 value;
    f32 time;
};

struct FrameTrack {
    u32 count;
    f32 duration;
    FrameKey keys[1];
};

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
FrameArchive* RelocateFrameArchive(void* data) {
    FrameArchive* archive = static_cast<FrameArchive*>(data);
    if (archive->version == 0xFFFFFFFF) {
        return archive;
    }
    archive->version = 0xFFFFFFFF;
    const uaddr base = reinterpret_cast<uaddr>(archive);
    for (u32 i = 0; i < archive->count; ++i) {
        u32 j;
        FrameGroup* group = &archive->groups[i];
        group->tracks = reinterpret_cast<FrameTrack**>(reinterpret_cast<uaddr>(group->tracks) + base);
        for (j = 0; j < group->count; ++j) {
            group->tracks[j] =
                reinterpret_cast<FrameTrack*>(base + reinterpret_cast<uaddr>(group->tracks[j]));
        }
    }
    return archive;
}

FrameTrack* GetFrameTrack(FrameGroup* group, u32 index) {
    return group->tracks[index];
}

void FindFrameKeyPair(FrameTrack* track, FrameKey** first, FrameKey** second, f32 time) {
    u32 i;
    for (i = 0; i < track->count - 1; ++i) {
        if (time < track->keys[i + 1].time) {
            *first = &track->keys[i];
            *second = &track->keys[(i + 1) % track->count];
            return;
        }
    }
    *first = *second = &track->keys[i];
}
}

enum {
    LinkTimeout = 121500000,
    RetryDelay = 607500,
    TimedOut = 9,
    Cancelled = 10,
    InProgress = 11,
    RetryLater = 12
};

extern "C" {
BOOL OSIsThreadTerminated(OSThread*);
BOOL OSReceiveMessage(LinkWorker*, LinkCommand**, s32);
OSTime OSGetTime();
void ResumeGbaLinkThread(OSAlarm*, OSContext*);

void StopGbaLinkWorker() {
    if (gGbaLinkWorker->running) {
        gGbaLinkWorker->running = 0;
        RequestLinkWorkerCancellation(gGbaLinkWorker);
        LinkCommand command;
        command.operation = LinkCommand::Stop;
        command.timeout = 0;
        QueueLinkCommand(&command);
        DispatchLinkCommands();
        while (!OSIsThreadTerminated(&gGbaLinkWorker->thread)) {
        }
    }
}

static inline void ResetLink(LinkCommand& command) {
    command.operation = LinkCommand::Connect;
    command.timeout = 0;
    QueueLinkCommand(&command);
}

static inline void Transfer(LinkCommand& command, u32 operation, void* buffer, u32 count) {
    command.operation = operation;
    command.timeout = LinkTimeout;
    command.data = static_cast<u8*>(buffer);
    command.words = count;
    command.checksum = 0;
    QueueLinkCommand(&command);
}

void QueueGbaLinkHandshake() {
    gGbaLinkWorker->mode = 1;
    gGbaLinkWorker->tick = OSGetTick();
    LinkCommand command;
    ResetLink(command);
    Transfer(command, LinkCommand::Send, &gGbaLinkWorker->tick, 2);
}

void QueueGbaLinkTransfer(void* source, u32 sourceSize, void* dest, u32 destSize) {
    gGbaLinkWorker->mode = 4;
    LinkCommand command;
    Transfer(command, LinkCommand::Verify, &gGbaLinkWorker->tick, 2);
    // Each buffer is transferred in 16-bit words.
    Transfer(command, LinkCommand::Send, source, (sourceSize + 1) / 2);
    Transfer(command, LinkCommand::Receive, dest, (destSize + 1) / 2);
    gGbaLinkWorker->transferred = 0;
    gGbaLinkWorker->total = (sourceSize + 1) / 2 + (destSize + 1) / 2;
    gGbaLinkWorker->progress = 0;
}

void QueueGbaLinkResponse(u32 value, s32 reset) {
    gGbaLinkWorker->mode = 5;
    LinkCommand command;
    if (reset) {
        ResetLink(command);
    }
    Transfer(command, LinkCommand::Verify, &gGbaLinkWorker->tick, 2);
    Transfer(command, LinkCommand::Send, gGbaLinkWorker->value, 2);
    Transfer(command, LinkCommand::Receive, gGbaLinkWorker->response, 2);
    gGbaLinkWorker->value[0] = value;
    gGbaLinkWorker->value[1] = value >> 8;
    gGbaLinkWorker->value[2] = value >> 16;
    gGbaLinkWorker->value[3] = value >> 24;
}

static inline void WaitForRetry() {
    ResumeAlarm retry;
    OSCreateAlarm(&retry.alarm);
    retry.thread = OSGetCurrentThread();
    BOOL enabled = OSDisableInterrupts();
    OSSetAlarm(&retry.alarm, RetryDelay, ResumeGbaLinkThread);
    OSSuspendThread(retry.thread);
    OSRestoreInterrupts(enabled);
}

void* RunGbaLinkWorker(void* arg) {
    LinkWorker* worker = static_cast<LinkWorker*>(arg);
    for (;;) {
        LinkCommand* message;
        if (!OSReceiveMessage(worker, &message, 0)) {
            worker->busy = false;
            OSReceiveMessage(worker, &message, 1);
            worker->cancel = false;
        }
        if (message->operation == LinkCommand::Stop) {
            return NULL;
        }
        if (worker->error) {
            continue;
        }
        worker->busy = true;
        LinkProgress progress;
        progress.phase = 0;
        progress.index = 0;
        worker->started = OSGetTime();
        for (;;) {
            if (worker->cancel) {
                worker->error = Cancelled;
                break;
            }
            OSTime elapsed = OSGetTime() - worker->started;
            if (message->timeout && elapsed > message->timeout) {
                worker->error = TimedOut;
                break;
            }
            s32 result = StepGbaLinkCommand(worker, message, &progress);
            if (result == InProgress) {
                continue;
            }
            if (result == RetryLater) {
                WaitForRetry();
            } else if (result) {
                worker->error = result;
                break;
            } else {
                worker->error = 0;
                break;
            }
        }
    }
}
}
