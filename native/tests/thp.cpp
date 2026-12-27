#include "disc.h"
#include "dolphin/vi.h"
#include "sdk/ai.h"
#include "sdk/audio.h"
#include "sdk/dvd.h"
#include "sdk/musyx.h"
#include "sdk/thp.h"
#include "wlp1/MoviePlayer.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <vector>

extern "C" {
s32 StartMoviePlayback();
void RecycleUsedMovieFrames();
}

namespace {

void check(bool ok, const char* message) {
    if (!ok) {
        std::fprintf(stderr, "%s (state %u, read error %d, video error %d, audio error %d, frames %d/%d)\n",
                     message, moviePlayer.state, moviePlayer.readError, moviePlayer.videoError,
                     moviePlayer.audioError, moviePlayer.videoFrame, moviePlayer.audioFrame);
        std::abort();
    }
}

u32 retraces;
void post(u32) { ++retraces; }

void checkStopped() {
    check(GetMoviePlayerState() == MoviePlayer::Stopped && !moviePlayer.display && !moviePlayer.playing &&
              !movieReadThreadCreated && !movieVideoThreadCreated && !movieAudioThreadCreated,
          "Movie stop left a frame or worker active");
    check(VISetPostRetraceCallback(post) == post, "Movie stop lost the previous retrace callback");
    std::array<s16, 2> pair;
    check(awl::audio::readMovie(pair) == 0, "A stopped movie left audio in the device queue");
}

struct Playback {
    u64 due{}, played{}, left{}, right{};
    u32 luma{}, changes{};

    void advance(const MovieFrame& frame, u32 field) {
        if (!(field % 2)) {
            // Sample one luma pixel from every sixteenth GX tile.
            u32 total = 0;
            const auto pixels = moviePlayer.video.width * moviePlayer.video.height;
            for (u32 i = 0; i < pixels; i += 16 * 32) total += frame.y[i];
            if (field && total != luma) ++changes;
            luma = total;
        }

        // Pull exactly one NTSC field from SDL, carrying fractional samples.
        const u64 next = u64(field + 1) * 32000 * 1001 / 60000;
        std::array<s16, 2 * 534> pcm;
        const int pairs = awl::audio::readMovie(std::span(pcm).first(2 * (next - due)));
        check(pairs >= 0, "SDL could not deliver decoded movie audio");
        due = next;
        played += pairs;
        if (!moviePlayer.hasAudio) {
            check(!played, "A video-only movie played stale audio");
            return;
        }
        check(due - played < MovieDmaSamples, "The soundtrack fell more than one DMA block behind video");
        for (int i = 0; i < pairs; ++i) {
            left += std::abs(pcm[2 * i]);
            right += std::abs(pcm[2 * i + 1]);
        }
    }
};

void checkDelayedDraw() {
    check(PrepareMoviePlayback(0, MoviePlayer::Loop, 0) && StartMoviePlayback(),
          "Could not restart the movie for a delayed draw");
    const auto start = retraces;
    VIWaitForRetrace();
    RecycleUsedMovieFrames();

    // The first sleep has a six-retrace gap between draws. Two new pictures
    // fill the remaining buffers, so the third must wait for a draw.
    for (int i = 0; i < 4; ++i) VIWaitForRetrace();
    const auto* held = moviePlayer.display;
    const u64 samples = moviePlayer.audioSamples;
    check(held && held->number == 2, "The decoder did not fill all three picture buffers");
    VIWaitForRetrace();
    VIWaitForRetrace();
    check(GetMoviePlayerState() == MoviePlayer::Playing && retraces == start + 7 &&
              moviePlayer.count == 3 && moviePlayer.display == held && held->number == 2 &&
              moviePlayer.videoFrame == 3 && moviePlayer.audioFrame == (moviePlayer.hasAudio ? 3 : 0) &&
              moviePlayer.audioSamples == samples,
          "The player did not hold picture and sound while all three buffers were in use");

    RecycleUsedMovieFrames();
    VIWaitForRetrace();
    VIWaitForRetrace();
    check(retraces == start + 9 && moviePlayer.count == 4 && moviePlayer.display &&
              moviePlayer.display->number == 3 &&
              moviePlayer.videoFrame == 4 && moviePlayer.audioFrame == (moviePlayer.hasAudio ? 4 : 0) &&
              (moviePlayer.hasAudio ? moviePlayer.audioSamples > samples : !moviePlayer.audioSamples),
          "Recycling used buffers did not resume picture and sound at the next frame");
    StopMoviePlayback();
    checkStopped();
}

void play(const char* path, u32 frames, BOOL preload, bool loop, u32 samples = 0) {
    check(InitializeMoviePlayer(2), "Movie initialization required an audio callback");
    check(OpenMovieFile(path, preload) && moviePlayer.header.frameCount == frames,
          "Could not open the movie or read its frame count");
    std::vector<u8> storage(CalculateMovieBufferSize());
    check(SetMovieBuffer(storage.data()) && PrepareMoviePlayback(0, loop, 0),
          "Movie player could not prepare the first frame");
    check(moviePlayer.hasAudio == bool(samples) && movieAudioThreadCreated == bool(samples),
          "The player started the wrong set of decoders");
    if (samples) {
        check(moviePlayer.audio.channels == 2 && moviePlayer.audio.frequency == 32000 &&
                  moviePlayer.audio.samples == samples && moviePlayer.audio.tracks == 1,
              "The player read the wrong THP audio format");
    }
    check(StartMoviePlayback(), "Prepared movie did not start");
    const auto start = retraces;
    Playback output;
    for (u32 field = 0; field < frames * 2 + (loop ? 8 : 1); ++field) {
        VIWaitForRetrace();
        check(retraces == start + field + 1, "Movie player skipped a chained retrace callback");
        const auto* frame = moviePlayer.display;
        if (!loop && field == frames * 2) {
            check(GetMoviePlayerState() == MoviePlayer::Finished, "Video clock did not finish the movie");
        } else {
            check(GetMoviePlayerState() == MoviePlayer::Playing && frame &&
                      frame->number == static_cast<s32>(field / 2),
                  "The player skipped or repeated a video frame");
            check(moviePlayer.videoFrame == frame->number + 1 &&
                      moviePlayer.audioFrame == (samples ? moviePlayer.videoFrame : 0),
                  "Audio and video advanced on different retraces");
            output.advance(*frame, field);
        }
        if (preload && !field) {
            // Sample two tile rows of the first dreaming_bad frame. Allow IDCT rounding.
            check(frame->y[0] < 25 && frame->y[32] > 155 && frame->y[4 * 256] < 25 &&
                      frame->u[0] > 185 && frame->v[0] < 115,
                  "THP output does not match GX I8 tiling or chroma order");
        }
        RecycleUsedMovieFrames();
    }
    check(output.changes > 1, "The movie produced a static image");
    check(!samples || (output.left && output.right), "The soundtrack did not reach both output channels");
    check(moviePlayer.audioSamples == samples, "The player submitted the wrong number of samples");
    std::array<s16, 2 * MovieDmaSamples> trailing;
    const int remaining = awl::audio::readMovie(trailing);
    check(remaining >= 0 && remaining < MovieDmaSamples, "Video finished before the soundtrack");
    StopMoviePlayback();
    checkStopped();
    checkDelayedDraw();
    check(CloseMovieFile(), "Could not close the stopped movie");
    ShutdownMoviePlayer();
}

void skipStaffRoll(BOOL preload) {
    check(InitializeMoviePlayer(2) && OpenMovieFile("staff.thp", preload),
          "Could not open staff roll for early exit");
    check(!SetMovieBuffer(nullptr) && !PrepareMoviePlayback(0, 0, 0), "Prepared without movie storage");
    std::vector<u8> storage(CalculateMovieBufferSize());
    check(SetMovieBuffer(storage.data()) && !PrepareMoviePlayback(0, 0, -1) &&
              !PrepareMoviePlayback(0, 0, 1), "Accepted a missing audio track");
    checkStopped();
    for (int pass = 0; pass < 2; ++pass) {
        check(PrepareMoviePlayback(0, MoviePlayer::Loop, 0) && moviePlayer.audioSamples == 0 &&
                  !moviePlayer.audioFrame && !moviePlayer.videoFrame && StartMoviePlayback(),
              "Starting the staff roll retained samples from a previous run");
        for (int i = 0; i < 9; ++i) {
            VIWaitForRetrace();
            RecycleUsedMovieFrames();
        }
        check(moviePlayer.audioFrame == 5 && moviePlayer.videoFrame == 5 && moviePlayer.audioSamples > 0,
              "Early exit did not exercise both decoders");
        const u64 samples = moviePlayer.audioSamples;
        if (!pass) {
            StopMoviePlayback();
            StopMoviePlayback();
        } else {
            // Scene teardown may shut down without explicitly stopping first.
            ShutdownMoviePlayer();
            check(!movieInitialized && !moviePlayer.open && !moviePlayer.work, "Shutdown retained movie storage");
        }
        checkStopped();
        VIWaitForRetrace();
        check(moviePlayer.audioSamples == samples && !StartMoviePlayback(),
              "Stopped movie resumed without preparation");
    }
}

void invalidInput() {
    u8 data[] = {0xff, 0xd8, 0, 0};
    u8 y[16 * 16]{}, u[8 * 8]{}, v[8 * 8]{};
    THPVideoWork work{sizeof(data), 16, 16};
    check(THPVideoDecode(nullptr, y, u, v, &work) == 25 &&
              THPVideoDecode(data, y, u, v, nullptr) == 26 &&
              THPVideoDecode(data, nullptr, u, v, &work) == 27 &&
              THPVideoDecode(data, y, u, v, &work) != 0,
          "THP decoder accepted missing buffers or a truncated frame");
    check(!THPAudioDecode(nullptr, nullptr, nullptr), "Audio decoder accepted missing input");
}

void silentAudio() {
    // Each THP audio record has an 80-byte header and 14 samples per 8-byte
    // channel block. A movie's final block can end before the 14th sample.
    std::array<u8, 96> data{};
    data[3] = 8;
    data[7] = 13;
    std::array<s16, 28> output{};
    THPAudioWork bounds{96, 14, 2, 32000};
    output.fill(1);
    check(THPAudioDecode(output.data(), data.data(), &bounds) == 13,
          "Stereo decoder rejected a silent partial block");
    for (u32 i = 0; i < output.size(); ++i) {
        check(output[i] == (i >= 26), "Audio decoder wrote beyond the declared sample count");
    }
    bounds.maxSamples = 12;
    check(!THPAudioDecode(output.data(), data.data(), &bounds), "Audio decoder exceeded output capacity");
    bounds.maxSamples = 14;
    bounds.size = 95;
    check(!THPAudioDecode(output.data(), data.data(), &bounds), "Audio decoder accepted a truncated channel");
    bounds.size = 7;
    check(!THPAudioDecode(output.data(), data.data(), &bounds), "Audio decoder accepted a truncated header");
    bounds.size = 96;
    data[3] = 0;
    check(!THPAudioDecode(output.data(), data.data(), &bounds), "Audio decoder accepted a missing channel");
    bounds = {88, 14, 1, 32000};
    data[7] = 14;
    output.fill(1);
    check(THPAudioDecode(output.data(), data.data(), &bounds) == 14, "Mono silence was not decoded");
    for (s16 sample : output) check(sample == 0, "Mono silence was not expanded to stereo");
}

} // namespace

int main(int argc, char** argv) {
    check(argc == 2, "Pass the GYWEE9 disc path to the movie test");
    awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    DVDInit();
    awl::musyx::configure(awl::musyx::Output::Offline);
    check(!sndInit(64, 48, 16, 1, 0, 0xa00000) && awl::musyx::stats().output == awl::musyx::Output::Offline,
          "Could not start the offline mixer");
    VISetPostRetraceCallback(post);
    silentAudio();
    skipStaffRoll(FALSE);
    skipStaffRoll(TRUE);
    play("dreaming_good.thp", 30, FALSE, false);
    play("dreaming_bad.thp", 60, TRUE, true);
    play("dreaming_normal.thp", 29, FALSE, true);
    play("demo3.thp", 1648, FALSE, false);
    play("staff.thp", 5682, FALSE, false, 6072265);
    check(!awl::ai::stats().dmaStarts, "Native movie playback started console audio DMA");
    invalidInput();
    sndQuit();
}
