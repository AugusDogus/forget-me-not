#include "dolphin/thread.h"
#include "wlp1/MoviePlayer.h"
#ifdef AWL_HOST
#include "sdk/thp.h"
#endif

extern "C" {
extern MovieDmaBuffer movieDmaBuffers[2];
extern s32 movieDmaIndex;
extern s32 movieAudioMode;
extern MovieDmaCallback previousDmaCallback;
extern s16* movieLastDma;
extern s16* movieDmaSource;

void AIInitDMA(void*, u32);
u32 AIGetDMAStartAddr();
BOOL OSEnableInterrupts();
void DCFlushRange(void*, u32);
void DCInvalidateRange(void*, u32);
void MixMovieAudio(s16*, const s16*, u32);

static inline s16* CachedDmaStart() {
    const u32 cachedRegion = 0x80000000U;
    return reinterpret_cast<s16*>(AIGetDMAStartAddr() + cachedRegion);
}

void HandleMovieAudioDma() {
    if (movieAudioMode == 0) {
        movieDmaIndex ^= 1;
        AIInitDMA(movieDmaBuffers[movieDmaIndex], sizeof(MovieDmaBuffer));
        BOOL enabled = OSEnableInterrupts();
        MixMovieAudio(movieDmaBuffers[movieDmaIndex], NULL, MovieDmaSamples);
        DCFlushRange(movieDmaBuffers[movieDmaIndex], sizeof(MovieDmaBuffer));
        OSRestoreInterrupts(enabled);
    } else {
        if (movieAudioMode == 1) {
            if (movieLastDma) {
                movieDmaSource = movieLastDma;
            }
            previousDmaCallback();
            movieLastDma = CachedDmaStart();
        } else {
            previousDmaCallback();
            movieDmaSource = CachedDmaStart();
        }
        movieDmaIndex ^= 1;
        AIInitDMA(movieDmaBuffers[movieDmaIndex], sizeof(MovieDmaBuffer));
        BOOL enabled = OSEnableInterrupts();
        if (movieDmaSource) {
            DCInvalidateRange(movieDmaSource, sizeof(MovieDmaBuffer));
        }
        MixMovieAudio(movieDmaBuffers[movieDmaIndex], movieDmaSource, MovieDmaSamples);
        DCFlushRange(movieDmaBuffers[movieDmaIndex], sizeof(MovieDmaBuffer));
        OSRestoreInterrupts(enabled);
    }
}
}

extern "C" {
extern u16 movieVolumeTable[];
void* memcpy(void*, const void*, u32);
void* memset(void*, int, u32);
MovieAudioBuffer* PopDecodedMovieAudioBuffer(s32);
}

static inline s32 ClampMovieSample(s32 value) {
    if (value < -32768) {
        value = -32768;
    }
    if (value > 32767) {
        value = 32767;
    }
    return value;
}

static inline u16 NextMovieVolume() {
    if (moviePlayer.volumeFrames != 0) {
        --moviePlayer.volumeFrames;
        moviePlayer.volume += moviePlayer.volumeStep;
    } else {
        moviePlayer.volume = moviePlayer.targetVolume;
    }
    return movieVolumeTable[static_cast<s32>(moviePlayer.volume)];
}

#ifdef AWL_HOST
// The host queues one PCM block at the same retrace as its video frame.
// The sink consumes the block before it goes back to the decoder.
extern "C" BOOL AwlPlayMovieAudioFrame(s32 frame) {
    // The staff roll carries about 169 ms more audio than its picture clock
    // at the nominal 32 kHz. Let SDL resample the whole track to its duration
    // so the playback queue never has to drop a block to catch up.
    const f64 rate = f64(moviePlayer.audio.samples) * moviePlayer.header.frameRate /
                     moviePlayer.header.frameCount;
    if (!(rate >= 8000 && rate <= 96000)) return FALSE;
    MovieAudioBuffer* audio = PopDecodedMovieAudioBuffer(0);
    if (!audio || audio->number != frame) return FALSE;
    for (u32 i = 0; i < audio->samples; ++i) {
        const u16 gain = NextMovieVolume();
        audio->data[i * 2] = (gain * audio->data[i * 2]) >> 15;
        audio->data[i * 2 + 1] = (gain * audio->data[i * 2 + 1]) >> 15;
    }
    THPSubmitAudio(audio->data, audio->samples, static_cast<u32>(rate + 0.5));
    moviePlayer.audioSamples += audio->samples;
    ++moviePlayer.audioFrame;
    PushFreeMovieAudioBuffer(audio);
    return TRUE;
}
#endif

static inline void ConsumeMovieSamples(s16* cursor, u32 count) {
    moviePlayer.playing->samples -= count;
    moviePlayer.playing->cursor = cursor;
    if (moviePlayer.playing->samples == 0) {
        PushFreeMovieAudioBuffer(moviePlayer.playing);
        moviePlayer.playing = NULL;
    }
}

static inline u32 MovieSampleCount(u32 remaining) {
    u32 count;
    if (moviePlayer.playing->samples >= remaining) {
        count = remaining;
    } else {
        count = moviePlayer.playing->samples;
    }
    return count;
}

extern "C" void MixMovieAudio(s16* dst, const s16* source, u32 samples) {
    u32 remaining;
    s16* output;
    const s16* input;
    if (source) {
        if (moviePlayer.open && moviePlayer.internalState == MoviePlayer::Playing &&
            moviePlayer.hasAudio) {
            remaining = samples;
            output = dst;
            input = source;
            for (;;) {
                if (!moviePlayer.playing) {
                    moviePlayer.playing = PopDecodedMovieAudioBuffer(0);
                    if (!moviePlayer.playing) {
                        memcpy(output, input, remaining * 4);
                        return;
                    }
                    ++moviePlayer.audioFrame;
                }
                if (moviePlayer.playing->samples != 0) {
                    u32 count = MovieSampleCount(remaining);
                    s16* audio = moviePlayer.playing->cursor;
                    for (u32 i = 0; i < count; ++i) {
                        u16 volume = NextMovieVolume();
                        output[0] = ClampMovieSample(input[0] + ((volume * audio[0]) >> 15));
                        output[1] = ClampMovieSample(input[1] + ((volume * audio[1]) >> 15));
                        output += 2;
                        input += 2;
                        audio += 2;
                    }
                    remaining -= count;
                    ConsumeMovieSamples(audio, count);
                    if (remaining == 0) {
                        break;
                    }
                }
            }
        } else {
            memcpy(dst, source, samples * 4);
        }
    } else {
        if (moviePlayer.open && moviePlayer.internalState == MoviePlayer::Playing &&
            moviePlayer.hasAudio) {
            remaining = samples;
            output = dst;
            for (;;) {
                if (!moviePlayer.playing) {
                    moviePlayer.playing = PopDecodedMovieAudioBuffer(0);
                    if (!moviePlayer.playing) {
                        memset(output, 0, remaining * 4);
                        return;
                    }
                    ++moviePlayer.audioFrame;
                }
                if (moviePlayer.playing->samples != 0) {
                    u32 count = MovieSampleCount(remaining);
                    s16* audio = moviePlayer.playing->cursor;
                    for (u32 i = 0; i < count; ++i) {
                        u16 volume = NextMovieVolume();
                        output[0] = ClampMovieSample((volume * audio[0]) >> 15);
                        output[1] = ClampMovieSample((volume * audio[1]) >> 15);
                        output += 2;
                        audio += 2;
                    }
                    remaining -= count;
                    ConsumeMovieSamples(audio, count);
                    if (remaining == 0) {
                        break;
                    }
                }
            }
        } else {
            memset(dst, 0, samples * 4);
        }
    }
}
