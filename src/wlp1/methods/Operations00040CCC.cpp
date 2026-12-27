#include "dolphin/thread.h"
#include "game/Memory.h"
#include "game/Virtual.h"
#include "wlp1/MoviePlayer.h"
#include "wlp1/SaveSlot.h"

// Virtual handlers shared by ConsoleMovie::Movie and the specialized movie tasks.
#ifdef AWL_HOST
#include "game/ConsoleMovie.h"
typedef ConsoleMovie::Movie MovieStateHandlers;
#else
struct MovieStateHandlers : VirtualSlots<0x10, 0x54> {
    virtual s32 BeginFadeIn() = 0;
    virtual s32 StartPlayback() = 0;
    virtual s32 WaitFadeIn() = 0;
    virtual s32 BeginPlayback() = 0;
    virtual s32 WaitPlayback() = 0;
    virtual s32 BeginFadeOut() = 0;
    virtual s32 WaitFadeOut() = 0;
    virtual s32 Finish() = 0;
};
#endif

extern "C" s32 DispatchConsoleMovieState(MovieStateHandlers* self, u32 state) {
    switch (state) {
    case 0:
        return self->BeginFadeIn();
    case 1:
        return self->StartPlayback();
    case 2:
        return self->WaitFadeIn();
    case 3:
        return self->BeginPlayback();
    case 4:
        return self->WaitPlayback();
    case 5:
        return self->BeginFadeOut();
    case 6:
        return self->WaitFadeOut();
    case 7:
    default:
        return self->Finish();
    }
}

extern "C" bool IsSaveSlotOccupied(const SaveDataManager* self, s32 slot) {
    return static_cast<u8>((self->header.usedSlots & (1U << GetSaveSlotIndex(self, slot))) != 0);
}

extern "C" {
void AIInitDMA(void*, u32);
MovieDmaCallback AIRegisterDMACallback(MovieDmaCallback);
void AIStartDMA();
void DCFlushRange(void*, u32);
void LCEnable();
void OSInitMessageQueue(OSMessageQueue*, void*, s32);
BOOL THPInit();
void* memcpy(void*, const void*, size_t);
void* memset(void*, int, size_t);

extern MovieReadBuffer* lbl_2_bss_1064[MoviePlayer::ReadBufferCount];
extern MovieReadBuffer* lbl_2_bss_108C[MoviePlayer::ReadBufferCount];
extern MovieReadBuffer* lbl_2_bss_10B4[MoviePlayer::ReadBufferCount];
extern u8 lbl_2_bss_13F8[0x1000];
extern MovieFrame* lbl_2_bss_AC4[MoviePlayer::VideoBufferCount];
extern MovieDmaBuffer lbl_2_bss_AE0[2];
extern s32 lbl_2_bss_FE0; // movieDmaIndex
extern MovieDmaCallback lbl_2_bss_FE4; // previousDmaCallback
extern s16* lbl_2_bss_FE8; // movieLastDma
extern s16* lbl_2_bss_FEC; // movieDmaSource
extern s32 lbl_2_bss_FF0; // movieAudioMode
extern BOOL movieReadPending;

BOOL InitializeMoviePlayer(s32 audioMode) {
#ifdef AWL_HOST
    if (moviePlayer.open) return FALSE;
#endif
    memset(&moviePlayer, 0, sizeof(moviePlayer));
    LCEnable();
    OSInitMessageQueue(&usedFrameQueue, lbl_2_bss_AC4, MoviePlayer::VideoBufferCount);
    if (!THPInit()) {
        return FALSE;
    }
#ifndef AWL_HOST
    BOOL enabled = OSDisableInterrupts();
    lbl_2_bss_FF0 = audioMode;
    lbl_2_bss_FE0 = 0;
    lbl_2_bss_FE8 = NULL;
    lbl_2_bss_FEC = NULL;
    MovieDmaCallback previous = AIRegisterDMACallback(HandleMovieAudioDma);
    lbl_2_bss_FE4 = previous;
    if (!previous && lbl_2_bss_FF0 != 0) {
        AIRegisterDMACallback(NULL);
        OSRestoreInterrupts(enabled);
        return FALSE;
    }
    OSRestoreInterrupts(enabled);
    if (lbl_2_bss_FF0 == 0) {
        memset(lbl_2_bss_AE0, 0, sizeof(lbl_2_bss_AE0));
        DCFlushRange(lbl_2_bss_AE0, sizeof(lbl_2_bss_AE0));
        AIInitDMA(lbl_2_bss_AE0[lbl_2_bss_FE0], sizeof(MovieDmaBuffer));
        AIStartDMA();
    }
#endif
    movieReadPending = FALSE;
    movieReadWaitCallback = NULL;
    movieInitialized = TRUE;
    return TRUE;
}

s32 StartMoviePlayback() {
    if (moviePlayer.open &&
        (moviePlayer.state == MoviePlayer::Ready || moviePlayer.state == MoviePlayer::Paused)) {
        moviePlayer.state = MoviePlayer::Playing;
        moviePlayer.lastCount = 0;
        moviePlayer.count = 0;
        moviePlayer.retraces = -1;
        return TRUE;
    }
    return FALSE;
}

BOOL GetMovieVideoInfo(MovieVideoInfo* info) {
    if (moviePlayer.open) {
        memcpy(info, &moviePlayer.video, sizeof(MovieVideoInfo));
        return TRUE;
    }
    return FALSE;
}

BOOL CreateMovieReadThread(s32 priority) {
    if (!OSCreateThread(&movieReadThread, RunMovieReadThread, NULL,
                        lbl_2_bss_13F8 + sizeof(lbl_2_bss_13F8), sizeof(lbl_2_bss_13F8), priority, 1)) {
        return FALSE;
    }
    OSInitMessageQueue(&freeReadQueue, lbl_2_bss_1064, MoviePlayer::ReadBufferCount);
    OSInitMessageQueue(&completedReadQueue, lbl_2_bss_108C, MoviePlayer::ReadBufferCount);
    OSInitMessageQueue(&videoReadQueue, lbl_2_bss_10B4, MoviePlayer::ReadBufferCount);
    movieReadThreadCreated = TRUE;
    return TRUE;
}
}
