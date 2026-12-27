#include "dolphin/thread.h"
#include "wlp1/MoviePlayer.h"
#ifdef AWL_HOST
#include "sdk/thp.h"
#endif

extern "C" {
extern BOOL movieFirstVideoFrame;
s32 DVDReadPrio(DVDFileInfo*, void*, s32, s32, s32);
#ifndef AWL_HOST
s32 THPVideoDecode(void*, void*, void*, void*, void*);
u32 THPAudioDecode(s16*, u8*, s32);
#endif
MovieReadBuffer* PopFreeMovieReadBuffer();
MovieReadBuffer* PopMovieReadBufferAfterAudio();
void DecodeMovieVideoFrame(MovieReadBuffer*);
MovieFrame* PopFreeMovieFrame();
void DecodeMovieAudioFrame(MovieReadBuffer*);
MovieAudioBuffer* PopFreeMovieAudioBuffer();
void PushDecodedMovieAudioBuffer(MovieAudioBuffer*);

static inline bool IsLastMovieFrame(s32 frame) {
    u32 index = (frame + moviePlayer.startFrame) % moviePlayer.header.frameCount;
    return index == moviePlayer.header.frameCount - 1;
}

static inline void CountMovieFrame() {
    BOOL enabled = OSDisableInterrupts();
    ++moviePlayer.decodedFrames;
    OSRestoreInterrupts(enabled);
}

void* RunMovieReadThread(void*) {
    s32 offset = moviePlayer.startOffset;
    s32 length = moviePlayer.startSize;
    s32 frame = 0;
    for (;;) {
        MovieReadBuffer* read = PopFreeMovieReadBuffer();
#ifdef AWL_HOST
        const u32 end = moviePlayer.header.dataOffset + moviePlayer.header.dataSize;
        s32 result = DVD_RESULT_FATAL_ERROR;
        if (length > 0 && length <= moviePlayer.header.maxFrameSize &&
            offset >= moviePlayer.header.dataOffset && offset <= end && length <= end - offset) {
            result = DVDReadPrio(&moviePlayer.file, read->data, length, offset, 2);
            if (result == length && !AwlReadMovieFrameHeader(read->data, length)) {
                result = DVD_RESULT_FATAL_ERROR;
            }
        }
        if (result < 0 || result != length) {
            moviePlayer.readError = result < 0 ? result : DVD_RESULT_FATAL_ERROR;
#else
        s32 result = DVDReadPrio(&moviePlayer.file, read->data, length, offset, 2);
        if (result != length) {
            if (result == DVD_RESULT_FATAL_ERROR) {
                moviePlayer.readError = DVD_RESULT_FATAL_ERROR;
            }
#endif
            if (frame == 0) {
                SignalMoviePrepareResult(FALSE);
            }
            OSSuspendThread(&movieReadThread);
        }
        read->frame = frame;
        PushFilledMovieReadBuffer(read);
        offset += length;
        length = MovieFrameHeader::From(read->data).nextSize;
        if (IsLastMovieFrame(frame)) {
            if (moviePlayer.flags & MoviePlayer::Loop) {
                offset = moviePlayer.header.dataOffset;
            } else {
                OSSuspendThread(&movieReadThread);
            }
        }
        ++frame;
    }
}

void* DecodeStreamedMovieVideo(void*) {
    for (;;) {
        MovieReadBuffer* read;
        if (moviePlayer.hasAudio) {
            while (moviePlayer.decodedFrames < 0) {
                read = PopMovieReadBufferAfterAudio();
                if (IsLastMovieFrame(read->frame) && !(moviePlayer.flags & MoviePlayer::Loop)) {
                    DecodeMovieVideoFrame(read);
                }
                PushFreeMovieReadBuffer(read);
                CountMovieFrame();
            }
        }
        if (moviePlayer.hasAudio) {
            read = PopMovieReadBufferAfterAudio();
        } else {
            read = PopFilledMovieReadBuffer();
        }
        DecodeMovieVideoFrame(read);
        PushFreeMovieReadBuffer(read);
    }
}

static inline void AdvanceMovieFrame(MovieReadBuffer& read, s32& size, s32 frame,
                                     OSThread* thread) {
    if (IsLastMovieFrame(frame)) {
        if (moviePlayer.flags & MoviePlayer::Loop) {
            size = MovieFrameHeader::From(read.data).nextSize;
            read.data = moviePlayer.movie;
        } else {
            OSSuspendThread(thread);
        }
    } else {
        s32 nextSize = MovieFrameHeader::From(read.data).nextSize;
        read.data += size;
        size = nextSize;
    }
}

void* DecodePreloadedMovieVideo(void* data) {
    MovieReadBuffer read;
    read.data = static_cast<u8*>(data);
    s32 size = moviePlayer.startSize;
    s32 frame = 0;
    for (;;) {
        if (moviePlayer.hasAudio) {
            while (moviePlayer.decodedFrames < 0) {
                CountMovieFrame();
                if (IsLastMovieFrame(frame)) {
                    if (moviePlayer.flags & MoviePlayer::Loop) {
                        size = MovieFrameHeader::From(read.data).nextSize;
                        read.data = moviePlayer.movie;
                    } else {
                        break;
                    }
                } else {
                    s32 nextSize = MovieFrameHeader::From(read.data).nextSize;
                    read.data += size;
                    size = nextSize;
                }
                ++frame;
            }
        }
        read.frame = frame;
        DecodeMovieVideoFrame(&read);
        AdvanceMovieFrame(read, size, frame, &movieVideoThread);
        ++frame;
    }
}

void DecodeMovieVideoFrame(MovieReadBuffer* read) {
    MovieFrame* frame;
    u32 i;
    const u32* sizes = read->ComponentSizes();
    u8* data = read->data + sizeof(MovieFrameHeader) + moviePlayer.components.count * sizeof(u32);
    frame = PopFreeMovieFrame();
    for (i = 0; i < moviePlayer.components.count; ++i) {
#ifdef AWL_HOST
        if (moviePlayer.components.type[i] == MovieComponents::Audio) {
            data += *sizes++ * moviePlayer.audio.tracks;
            continue;
        }
#endif
        switch (moviePlayer.components.type[i]) {
        case MovieComponents::Video:
#ifdef AWL_HOST
            THPVideoWork bounds = {*sizes, moviePlayer.video.width, moviePlayer.video.height};
            moviePlayer.videoError = THPVideoDecode(data, frame->y, frame->u, frame->v, &bounds);
#else
            moviePlayer.videoError =
                THPVideoDecode(data, frame->y, frame->u, frame->v, moviePlayer.work);
#endif
            if (moviePlayer.videoError != 0) {
                if (movieFirstVideoFrame) {
                    SignalMoviePrepareResult(FALSE);
                    movieFirstVideoFrame = FALSE;
                }
                OSSuspendThread(&movieVideoThread);
            }
            frame->number = read->frame;
            PushDecodedMovieFrame(frame);
            CountMovieFrame();
            break;
        }
        data += *sizes;
        ++sizes;
    }
    if (movieFirstVideoFrame) {
        SignalMoviePrepareResult(TRUE);
        movieFirstVideoFrame = FALSE;
    }
}

void* DecodePreloadedMovieAudio(void* data) {
    MovieReadBuffer read;
    read.data = static_cast<u8*>(data);
    s32 size = moviePlayer.startSize;
    s32 frame = 0;
    for (;;) {
        read.frame = frame;
        DecodeMovieAudioFrame(&read);
        AdvanceMovieFrame(read, size, frame, &movieAudioThread);
        ++frame;
    }
}

void DecodeMovieAudioFrame(MovieReadBuffer* read) {
    const u32* sizes = read->ComponentSizes();
    u8* data = read->data + sizeof(MovieFrameHeader) + moviePlayer.components.count * sizeof(u32);
    MovieAudioBuffer* audio = PopFreeMovieAudioBuffer();
    for (u32 i = 0; i < moviePlayer.components.count; ++i) {
        switch (moviePlayer.components.type[i]) {
        case MovieComponents::Audio:
#ifdef AWL_HOST
            THPAudioWork work = {*sizes, moviePlayer.header.maxSamples, moviePlayer.audio.channels,
                                 moviePlayer.audio.frequency};
            audio->samples = THPAudioDecode(audio->data, data + *sizes * moviePlayer.track, &work);
            if (!audio->samples) {
                moviePlayer.audioError = TRUE;
                if (!read->frame) SignalMoviePrepareResult(FALSE);
                OSSuspendThread(&movieAudioThread);
                return;
            }
            audio->number = read->frame;
#else
            audio->samples = THPAudioDecode(audio->data, data + *sizes * moviePlayer.track, 0);
#endif
            audio->cursor = audio->data;
            PushDecodedMovieAudioBuffer(audio);
            return;
        }
        data += *sizes;
        ++sizes;
    }
}
}
