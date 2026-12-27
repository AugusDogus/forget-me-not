#include "dolphin/vi.h"
#include "wlp1/MoviePlayer.h"
#ifdef AWL_HOST
#include "sdk/thp.h"
#endif

enum { MovieVersion = 0x11000, MovieDecoderWorkSize = 0x1000 };

static inline u32 AlignMovieBuffer(u32 size) {
    return (size + 31) & ~31U;
}

extern "C" {
extern u32 movieReadScratch[];
extern VIRetraceCallback previousRetrace;
void* memset(void*, int, u32);
void* memcpy(void*, const void*, u32);
int strcmp(const char*, const char*);
s32 ReadMovieFile(DVDFileInfo*, void*, s32, s32);
void DCInvalidateRange(void*, u32);
void SetupMovieYuvConversion(void*);
void DrawMovieYuvQuad(u8*, u8*, u8*, s32, s32, s16, s16, s32, s32);

#ifdef AWL_HOST
static void MovieWords(u32* words, u32 count) {
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    for (u32 i = 0; i < count; ++i) {
        words[i] = __builtin_bswap32(words[i]);
    }
#endif
}

// Convert only the container records. Both playback paths pass the original
// compressed components, with their exact byte counts, to the THP decoders.
BOOL AwlReadMovieFrameHeader(u8* data, u32 size) {
    const u32 words = 2 + moviePlayer.components.count;
    if (size < words * sizeof(u32) || size > moviePlayer.header.maxFrameSize || size % 4) {
        return FALSE;
    }
    u32* header = reinterpret_cast<u32*>(data);
    MovieWords(header, words);
    u32 remaining = size - words * sizeof(u32);
    for (u32 i = 2; i < words; ++i) {
        const bool audio = moviePlayer.components.type[i - 2] == MovieComponents::Audio;
        const u32 tracks = audio ? moviePlayer.audio.tracks : 1;
        if (!tracks || !header[i] || header[i] > remaining / tracks) return FALSE;
        remaining -= header[i] * tracks;
    }
    return TRUE;
}

static bool ValidMovieHeader() {
    const MovieHeader& h = moviePlayer.header;
    const u32 length = moviePlayer.file.length;
    return h.magic[3] == 0 && h.frameCount && h.frameRate > 0 && h.frameRate <= 60 &&
           h.componentsOffset <= length && h.dataOffset <= length && length <= 0x7fffffff &&
           h.dataSize <= length - h.dataOffset && !(h.dataSize % 4) && h.frameCount <= h.dataSize / 12 &&
           h.firstFrameSize <= h.dataSize && h.firstFrameSize <= h.maxFrameSize &&
           h.maxFrameSize <= 0x7fffffff / (MoviePlayer::ReadBufferCount + 1);
}
#endif

BOOL OpenMovieFile(const char* path, BOOL preload) {
    if (!movieInitialized) {
        return FALSE;
    }
    if (moviePlayer.open) {
        return FALSE;
    }
    memset(&moviePlayer.video, 0, sizeof(MovieVideoInfo));
    memset(&moviePlayer.audio, 0, sizeof(MovieAudioInfo));
    if (!DVDOpen(path, &moviePlayer.file)) {
        return FALSE;
    }
    if (ReadMovieFile(&moviePlayer.file, movieReadScratch, 64, 0) < 0) {
        DVDClose(&moviePlayer.file);
        return FALSE;
    }
#ifdef AWL_HOST
    MovieWords(movieReadScratch + 1, sizeof(MovieHeader) / sizeof(u32) - 1);
#endif
    memcpy(&moviePlayer.header, movieReadScratch, sizeof(MovieHeader));
#ifdef AWL_HOST
    if (!ValidMovieHeader()) {
        DVDClose(&moviePlayer.file);
        return FALSE;
    }
#endif
    if (strcmp(moviePlayer.header.magic, "THP") != 0) {
        DVDClose(&moviePlayer.file);
        return FALSE;
    }
    if (moviePlayer.header.version != MovieVersion) {
        DVDClose(&moviePlayer.file);
        return FALSE;
    }
    u32 offset = moviePlayer.header.componentsOffset;
    if (ReadMovieFile(&moviePlayer.file, movieReadScratch, 32, offset) < 0) {
        DVDClose(&moviePlayer.file);
        return FALSE;
    }
#ifdef AWL_HOST
    MovieWords(movieReadScratch, 1);
    if (movieReadScratch[0] > 2) {
        DVDClose(&moviePlayer.file);
        return FALSE;
    }
#endif
    memcpy(&moviePlayer.components, movieReadScratch, sizeof(MovieComponents));
    offset += sizeof(MovieComponents);
    moviePlayer.hasAudio = 0;
    for (u32 i = 0; i < moviePlayer.components.count; ++i) {
        switch (moviePlayer.components.type[i]) {
        case MovieComponents::Video:
#ifdef AWL_HOST
            if (moviePlayer.video.width) {
                DVDClose(&moviePlayer.file);
                return FALSE;
            }
#endif
            if (ReadMovieFile(&moviePlayer.file, movieReadScratch, 32, offset) < 0) {
                DVDClose(&moviePlayer.file);
                return FALSE;
            }
#ifdef AWL_HOST
            MovieWords(movieReadScratch, sizeof(MovieVideoInfo) / sizeof(u32));
#endif
            memcpy(&moviePlayer.video, movieReadScratch, sizeof(MovieVideoInfo));
            offset += sizeof(MovieVideoInfo);
            break;
        case MovieComponents::Audio:
            if (ReadMovieFile(&moviePlayer.file, movieReadScratch, 32, offset) < 0) {
                DVDClose(&moviePlayer.file);
                return FALSE;
            }
#ifdef AWL_HOST
            MovieWords(movieReadScratch, sizeof(MovieAudioInfo) / sizeof(u32));
#endif
            memcpy(&moviePlayer.audio, movieReadScratch, sizeof(MovieAudioInfo));
            offset += sizeof(MovieAudioInfo);
#ifdef AWL_HOST
            if (moviePlayer.hasAudio || !moviePlayer.audio.tracks || !moviePlayer.audio.samples ||
                (moviePlayer.audio.channels != 1 && moviePlayer.audio.channels != 2) ||
                moviePlayer.audio.frequency < 8000 || moviePlayer.audio.frequency > 96000 ||
                !moviePlayer.header.maxSamples || moviePlayer.header.maxSamples > moviePlayer.audio.frequency) {
                DVDClose(&moviePlayer.file);
                return FALSE;
            }
#endif
            moviePlayer.hasAudio = 1;
            break;
        default:
#ifdef AWL_HOST
            DVDClose(&moviePlayer.file);
#endif
            return FALSE;
        }
    }

#ifdef AWL_HOST
    const MovieVideoInfo& video = moviePlayer.video;
    if (!video.width || video.width > 1024 || video.width % 16 ||
        !video.height || video.height > 1024 || video.height % 8) {
        DVDClose(&moviePlayer.file);
        return FALSE;
    }
#endif
    moviePlayer.state = moviePlayer.internalState = MoviePlayer::Stopped;
    moviePlayer.preload = preload;
    moviePlayer.flags = 0;
    moviePlayer.open = TRUE;
    moviePlayer.volume = 127.0f;
    moviePlayer.targetVolume = 127.0f;
    moviePlayer.volumeFrames = 0;
    return TRUE;
}

u32 CalculateMovieBufferSize() {
    if (moviePlayer.open) {
        u32 size;
        if (moviePlayer.preload) {
            size = AlignMovieBuffer(moviePlayer.header.dataSize);
        } else {
            size = AlignMovieBuffer(moviePlayer.header.maxFrameSize) * MoviePlayer::ReadBufferCount;
        }
        u32 pixels = moviePlayer.video.width * moviePlayer.video.height;
        size += AlignMovieBuffer(pixels) * MoviePlayer::VideoBufferCount;
        size += AlignMovieBuffer(pixels / 4) * MoviePlayer::VideoBufferCount;
        size += AlignMovieBuffer(pixels / 4) * MoviePlayer::VideoBufferCount;
        if (moviePlayer.hasAudio) {
            size += AlignMovieBuffer(moviePlayer.header.maxSamples * 4) *
                    MoviePlayer::AudioBufferCount;
        }
        return size + MovieDecoderWorkSize;
    }
    return 0;
}

static inline void SetFramePlanes(u8*& cursor, u32 n, u32 ySize, u32 uvSize) {
    moviePlayer.frames[n].y = cursor;
    DCInvalidateRange(cursor, ySize);
    cursor += ySize;
    moviePlayer.frames[n].u = cursor;
    DCInvalidateRange(cursor, uvSize);
    cursor += uvSize;
    moviePlayer.frames[n].v = cursor;
    DCInvalidateRange(cursor, uvSize);
    cursor += uvSize;
}

BOOL SetMovieBuffer(u8* buffer) {
    u32 i;
#ifdef AWL_HOST
    if (!buffer || reinterpret_cast<uaddr>(buffer) % sizeof(u32)) return FALSE;
#endif
    if (moviePlayer.open && moviePlayer.state == MoviePlayer::Stopped) {
        u8* cursor = buffer;
        if (moviePlayer.preload) {
            moviePlayer.movie = buffer;
            cursor += moviePlayer.header.dataSize;
        } else {
            for (i = 0; i < MoviePlayer::ReadBufferCount; ++i) {
                moviePlayer.reads[i].data = cursor;
                cursor += AlignMovieBuffer(moviePlayer.header.maxFrameSize);
            }
        }

        u32 pixels = moviePlayer.video.width * moviePlayer.video.height;
        u32 ySize = (pixels + 31) & ~31U;
        u32 uvSize = (pixels / 4 + 31) & ~31U;
        for (i = 0; i < MoviePlayer::VideoBufferCount; ++i) {
            SetFramePlanes(cursor, i, ySize, uvSize);
        }
        if (moviePlayer.hasAudio) {
            for (i = 0; i < MoviePlayer::AudioBufferCount; ++i) {
                moviePlayer.buffers[i].data = reinterpret_cast<s16*>(cursor);
                moviePlayer.buffers[i].cursor = reinterpret_cast<s16*>(cursor);
                moviePlayer.buffers[i].samples = 0;
                cursor += AlignMovieBuffer(moviePlayer.header.maxSamples * 4);
            }
        }
        moviePlayer.work = cursor;
        return TRUE;
    }
    return FALSE;
}

extern void* movieReadyMessages[];
void OSInitMessageQueue(OSMessageQueue*, void*, s32);
BOOL OSReceiveMessage(OSMessageQueue*, void**, s32);
BOOL IsFirstMovieFieldReady();
BOOL IsNextMovieFrameDue();
BOOL CreateMovieVideoThread(s32, u8*);
BOOL CreateMovieAudioThread(s32, u8*);
void StartMovieAudioThread();
void HandleMovieRetrace(u32);

static inline void QueueMovieReads() {
    s32 i;
    if (!moviePlayer.preload) {
        for (i = 0; i < MoviePlayer::ReadBufferCount; ++i) {
            PushFreeMovieReadBuffer(&moviePlayer.reads[i]);
        }
    }
}

BOOL PrepareMoviePlayback(s32 first, u32 flags, s32 track) {
    if (moviePlayer.open && moviePlayer.state == MoviePlayer::Stopped) {
#ifdef AWL_HOST
        if (first < 0 || !moviePlayer.work) return FALSE;
        moviePlayer.audioSamples = 0;
        moviePlayer.audioError = FALSE;
        moviePlayer.readError = moviePlayer.videoError = 0;
        u8* start = NULL;
#endif
        if (first > 0) {
            if (!moviePlayer.header.offsetsTable) {
                return FALSE;
            }
            if (moviePlayer.header.frameCount > first) {
#ifdef AWL_HOST
                if (u64(moviePlayer.header.offsetsTable) + u64(first + 1) * 4 > moviePlayer.file.length) {
                    return FALSE;
                }
#endif
                if (ReadMovieFile(&moviePlayer.file, movieReadScratch, 32,
                               moviePlayer.header.offsetsTable + (first - 1) * 4) < 0) {
                    return FALSE;
                }
#ifdef AWL_HOST
                MovieWords(movieReadScratch, 2);
                if (movieReadScratch[0] >= movieReadScratch[1] ||
                    movieReadScratch[1] > moviePlayer.header.dataSize) return FALSE;
#endif
                moviePlayer.startOffset = moviePlayer.header.dataOffset + movieReadScratch[0];
                moviePlayer.startSize = movieReadScratch[1] - movieReadScratch[0];
                moviePlayer.startFrame = first;
            } else {
                return FALSE;
            }
        } else {
            moviePlayer.startOffset = moviePlayer.header.dataOffset;
            moviePlayer.startSize = moviePlayer.header.firstFrameSize;
            moviePlayer.startFrame = first;
        }
        if (moviePlayer.hasAudio) {
            if (track < 0 || track >= moviePlayer.audio.tracks) {
                return FALSE;
            }
            moviePlayer.track = track;
        }

        moviePlayer.flags = flags & MoviePlayer::Loop;
        moviePlayer.decodedFrames = 0;
        if (moviePlayer.preload) {
            if (ReadMovieFile(&moviePlayer.file, moviePlayer.movie, moviePlayer.header.dataSize,
                           moviePlayer.header.dataOffset) < 0) {
                return FALSE;
            }
#ifdef AWL_HOST
            u32 offset = 0;
            u32 size = moviePlayer.header.firstFrameSize;
            for (u32 i = 0; i < moviePlayer.header.frameCount; ++i) {
                u8* data = moviePlayer.movie + offset;
                if (size > moviePlayer.header.dataSize - offset || !AwlReadMovieFrameHeader(data, size)) {
                    return FALSE;
                }
                if (i == first && (moviePlayer.startOffset != moviePlayer.header.dataOffset + offset ||
                                   moviePlayer.startSize != size)) return FALSE;
                offset += size;
                size = MovieFrameHeader::From(data).nextSize;
            }
            if (size != moviePlayer.header.firstFrameSize) return FALSE;
            start = moviePlayer.movie + (moviePlayer.startOffset - moviePlayer.header.dataOffset);
#else
            u8* start = moviePlayer.movie + moviePlayer.startOffset - moviePlayer.header.dataOffset;
            CreateMovieVideoThread(20, start);
            if (moviePlayer.hasAudio) {
                CreateMovieAudioThread(12, start);
            }
        } else {
            CreateMovieVideoThread(20, NULL);
            if (moviePlayer.hasAudio) {
                CreateMovieAudioThread(12, NULL);
            }
            CreateMovieReadThread(8);
#endif
        }
#ifdef AWL_HOST
        if (!CreateMovieVideoThread(20, start) ||
            (moviePlayer.hasAudio && !CreateMovieAudioThread(12, start)) ||
            (!moviePlayer.preload && !CreateMovieReadThread(8))) {
            AwlCancelMovieThreads();
            return FALSE;
        }
#endif

        int i;
        QueueMovieReads();
        for (i = 0; i < MoviePlayer::VideoBufferCount; ++i) {
            PushFreeMovieFrame(&moviePlayer.frames[i]);
        }
        if (moviePlayer.hasAudio) {
            for (i = 0; i < MoviePlayer::AudioBufferCount; ++i) {
                PushFreeMovieAudioBuffer(&moviePlayer.buffers[i]);
            }
        }
        OSInitMessageQueue(&movieReadyQueue, movieReadyMessages, 1);
        StartMovieVideoThread();
        if (moviePlayer.hasAudio) {
            StartMovieAudioThread();
        }
        if (!moviePlayer.preload) {
            StartMovieReadThread();
        }

        void* message;
        OSReceiveMessage(&movieReadyQueue, &message, 1);
        // SignalMoviePrepareResult sends a BOOL in the message word.
#ifdef AWL_HOST
        if (!message || moviePlayer.audioError || moviePlayer.readError || moviePlayer.videoError) {
            AwlCancelMovieThreads();
#else
        if (!reinterpret_cast<BOOL>(message)) {
#endif
            return FALSE;
        }
        moviePlayer.state = MoviePlayer::Ready;
        moviePlayer.internalState = MoviePlayer::Stopped;
        moviePlayer.display = NULL;
        moviePlayer.playing = NULL;
        moviePlayer.videoFrame = 0;
        moviePlayer.audioFrame = 0;
        previousRetrace = VISetPostRetraceCallback(HandleMovieRetrace);
        return TRUE;
    }
    return FALSE;
}

void HandleMovieRetrace(u32 retrace) {
    if (previousRetrace) {
        previousRetrace(retrace);
    }
    // A null frame means the queue was empty. The sentinel means no dequeue was due.
    MovieFrame* next = reinterpret_cast<MovieFrame*>(-1);
    if (moviePlayer.open && moviePlayer.state == MoviePlayer::Playing) {
#ifdef AWL_HOST
        if (!moviePlayer.readError && !moviePlayer.videoError && !moviePlayer.audioError) {
            ++moviePlayer.retraces;
            if (!moviePlayer.retraces && !IsFirstMovieFieldReady()) {
                moviePlayer.retraces = -1;
                return;
            }
            if (moviePlayer.retraces == 1) moviePlayer.internalState = MoviePlayer::Playing;
            if (!moviePlayer.retraces || IsNextMovieFrameDue()) {
                next = PopDecodedMovieFrame(FALSE);
                if (next) {
                    --moviePlayer.decodedFrames;
                    ++moviePlayer.videoFrame;
                    if (moviePlayer.hasAudio && !AwlPlayMovieAudioFrame(next->number)) {
                        moviePlayer.audioError = TRUE;
                    }
                }
            }
        }
        if (moviePlayer.readError || moviePlayer.videoError || moviePlayer.audioError) {
            moviePlayer.state = moviePlayer.internalState = MoviePlayer::Error;
            if (moviePlayer.hasAudio) THPStopAudio();
            return;
        }
#else
        if (moviePlayer.readError || moviePlayer.videoError) {
            moviePlayer.state = MoviePlayer::Error;
            moviePlayer.internalState = MoviePlayer::Error;
            return;
        }

        ++moviePlayer.retraces;
        if (moviePlayer.retraces == 0) {
            if (IsFirstMovieFieldReady()) {
                if (moviePlayer.hasAudio) {
                    if (moviePlayer.videoFrame - moviePlayer.audioFrame <= 1) {
                        next = PopDecodedMovieFrame(FALSE);
                        --moviePlayer.decodedFrames;
                        ++moviePlayer.videoFrame;
                    } else {
                        moviePlayer.internalState = MoviePlayer::Playing;
                    }
                } else {
                    next = PopDecodedMovieFrame(FALSE);
                }
            } else {
                moviePlayer.retraces = -1;
            }
        } else {
            if (moviePlayer.retraces == 1) {
                moviePlayer.internalState = MoviePlayer::Playing;
            }
            if (IsNextMovieFrameDue()) {
                if (moviePlayer.hasAudio) {
                    if (moviePlayer.videoFrame - moviePlayer.audioFrame <= 1) {
                        next = PopDecodedMovieFrame(FALSE);
                        --moviePlayer.decodedFrames;
                        ++moviePlayer.videoFrame;
                    }
                } else {
                    next = PopDecodedMovieFrame(FALSE);
                }
            }
        }

#endif
        if (next && next != reinterpret_cast<MovieFrame*>(-1)) {
            if (moviePlayer.display) {
                PushUsedMovieFrame(moviePlayer.display);
            }
            moviePlayer.display = next;
        }
        if (!(moviePlayer.flags & MoviePlayer::Loop)) {
#ifndef AWL_HOST
            if (moviePlayer.hasAudio) {
                s32 currentFrame = moviePlayer.audioFrame + moviePlayer.startFrame;
                if (currentFrame == moviePlayer.header.frameCount && moviePlayer.playing == NULL) {
                    moviePlayer.state = moviePlayer.internalState = MoviePlayer::Finished;
                }
            } else
#endif
            {
                u32 frame;
                if (moviePlayer.display) {
                    frame = moviePlayer.display->number + moviePlayer.startFrame;
                } else {
                    frame = moviePlayer.startFrame - 1;
                }
                if (frame == moviePlayer.header.frameCount - 1 && !next) {
                    moviePlayer.state = moviePlayer.internalState = MoviePlayer::Finished;
                }
            }
        }
    }
}

BOOL IsNextMovieFrameDue() {
    if (moviePlayer.video.fields & 1) {
        if (VIGetNextField() == 0) {
            return TRUE;
        }
    } else if (moviePlayer.video.fields & 2) {
        if (VIGetNextField() == 1) {
            return TRUE;
        }
    } else {
        s32 rate = static_cast<s32>(100.0f * moviePlayer.header.frameRate);
        if (VIGetTvFormat() == VI_PAL) {
            moviePlayer.count = moviePlayer.retraces * rate / 5000;
        } else {
            moviePlayer.count = moviePlayer.retraces * rate / 5994;
        }
        if (moviePlayer.lastCount != moviePlayer.count) {
            moviePlayer.lastCount = moviePlayer.count;
            return TRUE;
        }
    }
    return FALSE;
}

s32 DrawCurrentMovieFrame(void* mode, s16 x, s16 y, s16 width, s16 height) {
    if (moviePlayer.open && moviePlayer.state != MoviePlayer::Stopped && moviePlayer.display) {
        SetupMovieYuvConversion(mode);
        DrawMovieYuvQuad(moviePlayer.display->y, moviePlayer.display->u, moviePlayer.display->v, x, y,
                   (s16)moviePlayer.video.width, (s16)moviePlayer.video.height, width, height);
        RestoreMovieGxState();
        return (moviePlayer.display->number + moviePlayer.startFrame) %
               moviePlayer.header.frameCount;
    }
    return -1;
}
}
