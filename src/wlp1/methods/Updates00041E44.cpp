#include "dolphin/thread.h"
#include "dolphin/vi.h"
#include "game/Field.h"
#include "wlp1/MoviePlayer.h"
#include "wlp1/SaveSlot.h"
#ifdef AWL_HOST
#include "sdk/thp.h"
#endif

extern "C" {
MovieDmaCallback AIRegisterDMACallback(MovieDmaCallback);
s32 DVDCancel(DVDCommandBlock*);
void GXDrawDone();
void LCDisable();
void OSCancelThread(OSThread*);
BOOL OSReceiveMessage(OSMessageQueue*, void**, s32);
void CancelMovieReadThread();
void CancelMovieVideoThread();
void CancelMovieAudioThread();
extern VIRetraceCallback lbl_2_bss_AD0;
extern MovieDmaCallback lbl_2_bss_FE4;

u8 VerifySaveFileChecksum(SaveDataManager* file) {
    u32 stored;
    u32 previous = file->checksum;
    ReadSaveFileChecksum(file);
    stored = file->checksum;
    ComputeSaveFileChecksum(file);
    u32 difference = file->checksum - stored;
    file->checksum = previous;
    return difference == 0;
}

void StoreSaveFileChecksum(SaveDataManager* file) {
    Field<u32>(file->buffer, 0) = file->checksum;
}

void ShutdownMoviePlayer() {
#ifdef AWL_HOST
    if (!movieInitialized) return;
    StopMoviePlayback();
    CloseMovieFile();
#endif
    LCDisable();
    BOOL interrupts = OSDisableInterrupts();
    if (lbl_2_bss_FE4) {
        AIRegisterDMACallback(lbl_2_bss_FE4);
    }
    OSRestoreInterrupts(interrupts);
    movieInitialized = FALSE;
}

#ifdef AWL_HOST
// Preparation can fail before the player installs a retrace callback.
void AwlCancelMovieThreads() {
    if (movieReadThreadCreated) {
        DVDCancel(&moviePlayer.file.cb);
        CancelMovieReadThread();
    }
    CancelMovieVideoThread();
    CancelMovieAudioThread();
    if (moviePlayer.hasAudio) THPStopAudio();
}
#endif

void StopMoviePlayback() {
    if (moviePlayer.open && moviePlayer.state != MoviePlayer::Stopped) {
        moviePlayer.state = moviePlayer.internalState = MoviePlayer::Stopped;
#ifdef AWL_HOST
        VISetPostRetraceCallback(lbl_2_bss_AD0);
        AwlCancelMovieThreads();
        moviePlayer.display = NULL;
        moviePlayer.playing = NULL;
        moviePlayer.audioError = FALSE;
#else
        // This module imports the post-retrace setter under the pre-retrace name.
        VISetPreRetraceCallback(lbl_2_bss_AD0);
        if (!moviePlayer.preload) {
            DVDCancel(&moviePlayer.file.cb);
            CancelMovieReadThread();
        }
        CancelMovieVideoThread();
        if (moviePlayer.hasAudio) {
            CancelMovieAudioThread();
        }
#endif
        while (PopUsedMovieFrame()) {
        }
        moviePlayer.volumeFrames = 0;
        moviePlayer.volume = moviePlayer.targetVolume;
        moviePlayer.readError = 0;
        moviePlayer.videoError = 0;
    }
}

void RecycleUsedMovieFrames() {
    GXDrawDone();
    if (movieInitialized) {
        for (;;) {
            void* message;
            MovieFrame* frame = OSReceiveMessage(&usedFrameQueue, &message, 0) == TRUE
                                    ? static_cast<MovieFrame*>(message)
                                    : NULL;
            if (!frame) {
                break;
            }
            PushFreeMovieFrame(frame);
        }
    }
}

void CancelMovieReadThread() {
    if (movieReadThreadCreated) {
        OSCancelThread(&movieReadThread);
        movieReadThreadCreated = FALSE;
    }
}

void CancelMovieVideoThread() {
    if (movieVideoThreadCreated) {
        OSCancelThread(&movieVideoThread);
        movieVideoThreadCreated = FALSE;
    }
}

void CancelMovieAudioThread() {
    if (movieAudioThreadCreated) {
        OSCancelThread(&movieAudioThread);
        movieAudioThreadCreated = FALSE;
    }
}
}
