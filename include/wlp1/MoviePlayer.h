#ifndef WLP1_MOVIE_PLAYER_H
#define WLP1_MOVIE_PLAYER_H

#include "dolphin/dvd.h"

// THP 1.1 file records.
struct MovieHeader {
    char magic[4];
    u32 version;
    u32 maxFrameSize;
    u32 maxSamples;
    f32 frameRate;
    u32 frameCount;
    u32 firstFrameSize;
    u32 dataSize;
    u32 componentsOffset;
    u32 offsetsTable;
    u32 dataOffset;
    u32 lastFrameOffset;
};

struct MovieComponents {
    enum Type { Video, Audio };

    u32 count;
    u8 type[16];
};

struct MovieVideoInfo {
    u32 width, height, fields;
};

struct MovieAudioInfo {
    u32 channels, frequency, samples, tracks;
};

// Each encoded frame starts with two sizes, then one u32 size per component.
struct MovieFrameHeader {
    u32 nextSize;
    u32 previousSize;

    static const MovieFrameHeader& From(const u8* data) {
        return *reinterpret_cast<const MovieFrameHeader*>(data);
    }
};

struct MovieReadBuffer {
    u8* data;
    s32 frame;
    BOOL valid;

    const u32* ComponentSizes() const {
        return reinterpret_cast<const u32*>(data + sizeof(MovieFrameHeader));
    }
};

struct MovieFrame {
    u8* y;
    u8* u;
    u8* v;
    s32 number;
};

struct MovieAudioBuffer {
    s16* data;
    s16* cursor;
    u32 samples;
#ifdef AWL_HOST
    s32 number;
#endif
};

struct MoviePlayer {
    enum State { Stopped, Ready, Playing, Finished, Paused, Error };
    enum Flags { Loop = 1 };
    enum BufferCount { ReadBufferCount = 10, VideoBufferCount = 3, AudioBufferCount = 3 };

    DVDFileInfo file;
    MovieHeader header;
    MovieComponents components;
    MovieVideoInfo video;
    MovieAudioInfo audio;
    u8* work;
    BOOL open;

    // The public and audio playback states are stored as separate bytes.
    u8 state;
    u8 internalState;
    u8 flags;
    u8 hasAudio;
    s32 readError;
    s32 videoError;
    BOOL preload;
    u8* movie;
    s32 startOffset;
    s32 startSize;
    s32 startFrame;
    u32 currentField;
    s64 retraces;
    s32 lastCount;
    s32 count;
    s32 decodedFrames;
    f32 volume;
    f32 targetVolume;
    f32 volumeStep;
    s32 volumeFrames;
    s32 track;
    s32 videoFrame;
    s32 audioFrame;
    MovieFrame* display;
    MovieAudioBuffer* playing;
    MovieReadBuffer reads[ReadBufferCount];
    MovieFrame frames[VideoBufferCount];
    MovieAudioBuffer buffers[AudioBufferCount];
#ifdef AWL_HOST
    u64 audioSamples;
    BOOL audioError;
#endif
};

const u32 MovieDmaSamples = 160;
typedef s16 MovieDmaBuffer[MovieDmaSamples * 2];
typedef void (*MovieDmaCallback)();
typedef void (*MovieReadWaitCallback)();

struct OSMessageQueue;
struct OSThread;

extern "C" {
extern MoviePlayer moviePlayer;
extern BOOL movieInitialized;
extern MovieReadWaitCallback movieReadWaitCallback;
#ifdef AWL_HOST
BOOL AwlReadMovieFrameHeader(u8* data, u32 size);
void AwlCancelMovieThreads();
BOOL AwlPlayMovieAudioFrame(s32 frame);
#endif

extern BOOL movieReadThreadCreated;
extern OSThread movieReadThread;
extern OSMessageQueue freeReadQueue;
extern OSMessageQueue completedReadQueue;
extern OSMessageQueue videoReadQueue;

extern BOOL movieVideoThreadCreated;
extern OSThread movieVideoThread;
extern OSMessageQueue freeFrameQueue;
extern OSMessageQueue usedFrameQueue;
extern OSMessageQueue movieReadyQueue;

extern BOOL movieAudioThreadCreated;
extern OSThread movieAudioThread;

BOOL InitializeMoviePlayer(s32 audioMode);
void ShutdownMoviePlayer();
BOOL OpenMovieFile(const char* path, BOOL preload);
BOOL CloseMovieFile();
u32 CalculateMovieBufferSize();
BOOL SetMovieBuffer(u8* buffer);
BOOL PrepareMoviePlayback(s32 firstFrame, u32 flags, s32 audioTrack);
void StopMoviePlayback();
BOOL GetMovieVideoInfo(MovieVideoInfo* info);
MoviePlayer::State GetMoviePlayerState();
void SetMovieReadWaitCallback(MovieReadWaitCallback callback);

BOOL CreateMovieReadThread(s32 priority);
void StartMovieReadThread();
void* RunMovieReadThread(void*);
void PushFreeMovieReadBuffer(MovieReadBuffer* buffer);
void PushFilledMovieReadBuffer(MovieReadBuffer* buffer);
MovieReadBuffer* PopFilledMovieReadBuffer();

void StartMovieVideoThread();
void SignalMoviePrepareResult(BOOL ready);
void PushFreeMovieFrame(MovieFrame* frame);
void PushDecodedMovieFrame(MovieFrame* frame);
MovieFrame* PopDecodedMovieFrame(BOOL block);
void PushUsedMovieFrame(MovieFrame* frame);
MovieFrame* PopUsedMovieFrame();
void RestoreMovieGxState();

void HandleMovieAudioDma();
void PushFreeMovieAudioBuffer(MovieAudioBuffer* buffer);
}

#endif
