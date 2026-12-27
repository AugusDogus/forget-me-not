#include "dolphin/thread.h"

struct OSMessageQueue;
struct MovieReadBuffer;
struct MovieFrame;
struct MovieAudioBuffer;

enum { OS_MESSAGE_NOBLOCK = 0, OS_MESSAGE_BLOCK = 1 };

extern "C" {
BOOL OSReceiveMessage(OSMessageQueue*, void**, s32);
BOOL OSSendMessage(OSMessageQueue*, void*, s32);
MovieReadBuffer* PopFilledMovieReadBuffer();
void PushMovieReadBufferAfterAudio(MovieReadBuffer*);
void DecodeMovieAudioFrame(MovieReadBuffer*);
extern OSMessageQueue freeReadQueue;
extern OSMessageQueue videoReadQueue;
extern OSMessageQueue freeFrameQueue;
extern BOOL movieAudioThreadCreated;
extern OSThread movieAudioThread;
extern OSMessageQueue lbl_2_bss_4A98;
extern OSMessageQueue decodedAudioQueue;

MovieReadBuffer* PopFreeMovieReadBuffer() {
    void* buffer;
    OSReceiveMessage(&freeReadQueue, &buffer, OS_MESSAGE_BLOCK);
    return static_cast<MovieReadBuffer*>(buffer);
}

MovieReadBuffer* PopMovieReadBufferAfterAudio() {
    void* buffer;
    OSReceiveMessage(&videoReadQueue, &buffer, OS_MESSAGE_BLOCK);
    return static_cast<MovieReadBuffer*>(buffer);
}

MovieFrame* PopFreeMovieFrame() {
    void* frame;
    OSReceiveMessage(&freeFrameQueue, &frame, OS_MESSAGE_BLOCK);
    return static_cast<MovieFrame*>(frame);
}

void StartMovieAudioThread() {
    if (movieAudioThreadCreated) {
        OSResumeThread(&movieAudioThread);
    }
}

void* DecodeStreamedMovieAudio(void*) {
    for (;;) {
        MovieReadBuffer* buffer = PopFilledMovieReadBuffer();
        DecodeMovieAudioFrame(buffer);
        PushMovieReadBufferAfterAudio(buffer);
    }
}

MovieAudioBuffer* PopFreeMovieAudioBuffer() {
    void* buffer;
    OSReceiveMessage(&lbl_2_bss_4A98, &buffer, OS_MESSAGE_BLOCK);
    return static_cast<MovieAudioBuffer*>(buffer);
}

void PushFreeMovieAudioBuffer(MovieAudioBuffer* buffer) {
    OSSendMessage(&lbl_2_bss_4A98, buffer, OS_MESSAGE_NOBLOCK);
}

void PushDecodedMovieAudioBuffer(MovieAudioBuffer* buffer) {
    OSSendMessage(&decodedAudioQueue, buffer, OS_MESSAGE_BLOCK);
}
}
