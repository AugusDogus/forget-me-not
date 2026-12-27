#include "sdk/audio.h"

#include "sdk/musyx.h"

#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_error.h>

#include <algorithm>
#include <climits>
#include <cstdio>

namespace awl::audio {
namespace {
float musicGain = 1.f;

// SDL mixes these logical devices with MusyX and converts their rates. Submit
// on the game thread without retaining pointers into the decoder queues.
struct Output {
    const char* name;
    SDL_AudioStream* stream{};
    u32 rate{};
    bool failed{};

    void stop() {
        if (stream) SDL_DestroyAudioStream(stream);
        stream = nullptr;
        rate = 0;
        failed = false;
    }

    void error() {
        std::fprintf(stderr, "hmawl: Cannot play %s audio (%s). Continuing without it.\n", name, SDL_GetError());
        stop();
        failed = true;
    }

    void updateGain() {
        if (stream && !SDL_SetAudioStreamGain(stream, musicGain)) error();
    }

    void updatePause() {
        if (!stream || musyx::stats().output != musyx::Output::Device) return;
        if (!(musyx::stats().paused ? SDL_PauseAudioStreamDevice(stream) : SDL_ResumeAudioStreamDevice(stream)))
            error();
    }

    int read(std::span<s16> stereo) {
        const auto mixer = musyx::stats();
        if (mixer.output != musyx::Output::Offline || failed || stereo.size() % 2 ||
            stereo.size_bytes() > INT_MAX) return -1;
        if (!stream || mixer.paused || stereo.empty()) return 0;
        const int bytes = SDL_GetAudioStreamData(stream, stereo.data(), static_cast<int>(stereo.size_bytes()));
        if (bytes < 0) {
            error();
            return -1;
        }
        return bytes / (2 * sizeof(s16));
    }

    void submit(std::span<const s16> samples, u32 frequency) {
        const auto output = musyx::stats().output;
        if (failed || output == musyx::Output::Silent) return;
        if (frequency < 8000 || frequency > 96000 || samples.empty() ||
            samples.size() % 2 || samples.size() / 2 > frequency) return;
        if (rate != frequency) {
            stop();
            const SDL_AudioSpec spec{SDL_AUDIO_S16, 2, static_cast<int>(frequency)};
            if (output == musyx::Output::Offline) {
                const SDL_AudioSpec mixer{SDL_AUDIO_S16, 2, 32000};
                stream = SDL_CreateAudioStream(&spec, &mixer);
            } else {
                stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
            }
            if (!stream) return error();
            rate = frequency;
            updateGain();
            updatePause();
            if (!stream) return;
        }
        const int queued = SDL_GetAudioStreamQueued(stream);
        if (queued < 0) return error();
        // A delayed display can advance several frames in a burst. Drop
        // stale sound before it falls more than a tenth of a second behind.
        if (static_cast<u32>(queued) > rate * 2 * sizeof(s16) / 10 && !SDL_ClearAudioStream(stream))
            return error();
        if (!SDL_PutAudioStreamData(stream, samples.data(), static_cast<int>(samples.size_bytes())))
            error();
    }
};

Output movieOutput{"movie"}, discOutput{"DVD"};
} // namespace

void setLevels(int master, int music, int effects) {
    musyx::setLevels(master, music, effects);
    // AWL's only embedded THP track is the staff roll soundtrack.
    musicGain = std::clamp(master, 0, 100) * std::clamp(music, 0, 100) / 10000.f;
    movieOutput.updateGain();
    discOutput.updateGain();
}

void pause(bool value) {
    musyx::pause(value);
    movieOutput.updatePause();
    discOutput.updatePause();
}

void movie(std::span<const s16> samples, u32 rate) { movieOutput.submit(samples, rate); }
void disc(std::span<const s16> samples, u32 rate) { discOutput.submit(samples, rate); }
void stopMovie() { movieOutput.stop(); }
void stopDisc() { discOutput.stop(); }
int readMovie(std::span<s16> stereo) { return movieOutput.read(stereo); }
int readDisc(std::span<s16> stereo) { return discOutput.read(stereo); }
} // namespace awl::audio
