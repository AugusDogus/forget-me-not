#ifndef GAME_LINK_WORKER_H
#define GAME_LINK_WORKER_H

#include "dolphin/thread.h"

struct LinkCommand {
    enum { Stop = 0, Connect = 2, Send = 3, Receive = 4, Verify = 5 };

    u32 operation;
    u32 timeout;
    u8* data;
    u32 field0C;
    u32 words;
    u16 checksum;
    u8 field16[10];
};

struct LinkProgress {
    enum { Start, Data, Checksum };

    u32 phase;
    u32 index;

    void Advance(const LinkCommand& request) {
        ++index;
        if (index == request.words) {
            ++phase;
        }
    }
};

struct ResumeAlarm {
    OSAlarm alarm;
    OSThread* thread;
};

struct LinkWorker {
    enum { ReplyReady = 8, CommandCount = 10 };

    u8 queue[0x20];
    LinkCommand* pending[4];
    u32 remoteId;
    s32 result;
    s8 channel;
    u8 status;
    OSTime started;
    bool busy, cancel;
    u8 field4A[6];
    u32 progress;
    u8 error;
    OSThread thread;
    u8 stack[0x1000];

    s32 running;
    u32 localId, firstId, secondId;
    u32 mode, lastError;
    u32 transferred, total;
    u32 tick;
    u8 value[4];
    u8 response[4];
    u8 field139C[8];

    // Commands are staged here before their addresses are sent to the OS queue.
    u32 read, write;
    LinkCommand messages[CommandCount];

    inline BOOL ReadId();
    inline BOOL WriteId();
    inline s32 Connect();
    inline BOOL Failed() const;
    inline BOOL PollFailed();
    inline BOOL WriteFailed(u8* data);
    inline BOOL ReadFailed(u8* data);
};

extern "C" {
extern LinkWorker* gGbaLinkWorker;
void* RunGbaLinkWorker(void* arg);
void RequestLinkWorkerCancellation(LinkWorker* worker);
void CreateGbaLinkThread(u8 channel, LinkWorker* worker, OSThread* thread, void* stack,
                 u32 stackSize, s32 priority);
void QueueLinkCommand(const LinkCommand* command);
void DispatchLinkCommands();
s32 StepGbaLinkCommand(LinkWorker* worker, LinkCommand* command, LinkProgress* progress);
}

#endif
