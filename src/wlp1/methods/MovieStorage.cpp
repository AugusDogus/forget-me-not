#include "dolphin/thread.h"
#include "dolphin/vi.h"
#include "wlp1/MoviePlayer.h"

struct OSThreadQueue {
    OSThread* head;
    OSThread* tail;
};

struct OSMessageQueue {
    OSThreadQueue send;
    OSThreadQueue receive;
    void** messages;
    s32 count;
    s32 first;
    s32 used;
};

struct DestructorEntry;

extern "C" {
MoviePlayer moviePlayer;
BOOL movieInitialized;
u32 movieReadScratch[16] __attribute__((aligned(32)));
OSMessageQueue movieReadyQueue;
OSMessageQueue usedFrameQueue;
void* movieReadyMessages[1];
MovieFrame* usedFrameMessages[MoviePlayer::VideoBufferCount];
VIRetraceCallback previousRetrace;

MovieDmaBuffer movieDmaBuffers[2] __attribute__((aligned(32)));
s32 movieDmaIndex;
MovieDmaCallback previousDmaCallback;
s16* movieLastDma;
s16* movieDmaSource;
s32 movieAudioMode;

BOOL movieReadPending;
s32 movieReadResult;
MovieReadWaitCallback movieReadWaitCallback;

BOOL movieReadThreadCreated;
OSMessageQueue freeReadQueue;
OSMessageQueue completedReadQueue;
OSMessageQueue videoReadQueue;
MovieReadBuffer* freeReadMessages[MoviePlayer::ReadBufferCount];
MovieReadBuffer* completedReadMessages[MoviePlayer::ReadBufferCount];
MovieReadBuffer* videoReadMessages[MoviePlayer::ReadBufferCount];
OSThread movieReadThread __attribute__((aligned(8)));
u8 movieReadStack[0x1000];

BOOL movieVideoThreadCreated;
OSThread movieVideoThread __attribute__((aligned(8)));
u8 movieVideoStack[0x1000];
OSMessageQueue freeFrameQueue;
OSMessageQueue decodedFrameQueue;
MovieFrame* freeFrameMessages[MoviePlayer::VideoBufferCount];
MovieFrame* decodedFrameMessages[MoviePlayer::VideoBufferCount];
BOOL movieFirstVideoFrame;

BOOL movieAudioThreadCreated __attribute__((aligned(8)));
OSThread movieAudioThread __attribute__((aligned(8)));
u8 movieAudioStack[0x1000];
OSMessageQueue freeAudioQueue;
OSMessageQueue decodedAudioQueue;
MovieAudioBuffer* freeAudioMessages[MoviePlayer::AudioBufferCount];
MovieAudioBuffer* decodedAudioMessages[MoviePlayer::AudioBufferCount];

#ifndef AWL_HOST
DestructorEntry* moduleDestructors;
#endif
}
