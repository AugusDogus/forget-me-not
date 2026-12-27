#include "dolphin/thread.h"

struct OSMessageQueue;

extern "C" {
void OSInitMessageQueue(OSMessageQueue*, void**, s32);
void* DecodeStreamedMovieVideo(void*);
void* DecodePreloadedMovieVideo(void*);
void* DecodeStreamedMovieAudio(void*);
void* DecodePreloadedMovieAudio(void*);

extern BOOL movieVideoThreadCreated;
extern OSThread movieVideoThread;
extern u8 lbl_2_bss_2718[0x1000]; // movieVideoStack
extern OSMessageQueue freeFrameQueue;
extern OSMessageQueue lbl_2_bss_3738; // decodedFrameQueue
extern void* lbl_2_bss_3758[3]; // freeFrameMessages
extern void* lbl_2_bss_3764[3]; // decodedFrameMessages
extern BOOL lbl_2_bss_3770; // movieFirstVideoFrame
extern BOOL movieAudioThreadCreated;
extern OSThread movieAudioThread;
extern u8 lbl_2_bss_3A98[0x1000]; // movieAudioStack
extern OSMessageQueue lbl_2_bss_4A98; // freeAudioQueue
extern OSMessageQueue decodedAudioQueue;
extern void* lbl_2_bss_4AD8[3]; // freeAudioMessages
extern void* lbl_2_bss_4AE4[3]; // decodedAudioMessages

BOOL CreateMovieVideoThread(s32 priority, u8* start) {
    if (start) {
        if (!OSCreateThread(&movieVideoThread, DecodePreloadedMovieVideo, start,
                            lbl_2_bss_2718 + sizeof(lbl_2_bss_2718), sizeof(lbl_2_bss_2718),
                            priority, 1)) {
            return FALSE;
        }
    } else if (!OSCreateThread(&movieVideoThread, DecodeStreamedMovieVideo, NULL,
                               lbl_2_bss_2718 + sizeof(lbl_2_bss_2718), sizeof(lbl_2_bss_2718),
                               priority, 1)) {
        return FALSE;
    }
    OSInitMessageQueue(&freeFrameQueue, lbl_2_bss_3758, 3);
    OSInitMessageQueue(&lbl_2_bss_3738, lbl_2_bss_3764, 3);
    movieVideoThreadCreated = TRUE;
    lbl_2_bss_3770 = TRUE;
    return TRUE;
}

BOOL CreateMovieAudioThread(s32 priority, u8* start) {
    if (start) {
        if (!OSCreateThread(&movieAudioThread, DecodePreloadedMovieAudio, start,
                            lbl_2_bss_3A98 + sizeof(lbl_2_bss_3A98), sizeof(lbl_2_bss_3A98),
                            priority, 1)) {
            return FALSE;
        }
    } else if (!OSCreateThread(&movieAudioThread, DecodeStreamedMovieAudio, NULL,
                               lbl_2_bss_3A98 + sizeof(lbl_2_bss_3A98), sizeof(lbl_2_bss_3A98),
                               priority, 1)) {
        return FALSE;
    }
    OSInitMessageQueue(&lbl_2_bss_4A98, lbl_2_bss_4AD8, 3);
    OSInitMessageQueue(&decodedAudioQueue, lbl_2_bss_4AE4, 3);
    movieAudioThreadCreated = TRUE;
    return TRUE;
}
}
