#include "disc.h"
#include "dolphin/vi.h"
#include "sdk/ai.h"
#include "sdk/dvd.h"
#include "sdk/thp.h"
#include "wlp1/MoviePlayer.h"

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
        std::fprintf(stderr, "%s (state %u, read error %d, video error %d)\n",
                     message, moviePlayer.state, moviePlayer.readError, moviePlayer.videoError);
        std::abort();
    }
}

u32 retraces;
void post(u32) { ++retraces; }

void play(const char* path, u32 frames, BOOL preload, bool loop) {
    check(InitializeMoviePlayer(2), "Movie initialization required an audio callback");
    check(OpenMovieFile(path, preload) && moviePlayer.header.frameCount == frames,
          "Could not open the movie or read its frame count");
    std::vector<u8> storage(CalculateMovieBufferSize());
    check(SetMovieBuffer(storage.data()) && PrepareMoviePlayback(0, loop, 0),
          "Movie player could not prepare the first frame");
    check(!moviePlayer.hasAudio && !movieAudioThreadCreated, "The host started an audio track");
    check(StartMoviePlayback(), "Prepared movie did not start");
    const auto start = retraces;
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
        }
        if (preload && !field) {
            // Sample two tile rows of the first dreaming_bad frame. Allow IDCT rounding.
            check(frame->y[0] < 25 && frame->y[32] > 155 && frame->y[4 * 256] < 25 &&
                      frame->u[0] > 185 && frame->v[0] < 115,
                  "THP output does not match GX I8 tiling or chroma order");
        }
        RecycleUsedMovieFrames();
    }
    StopMoviePlayback();
    check(VISetPostRetraceCallback(post) == post, "Movie stop lost the previous retrace callback");
    check(!movieReadThreadCreated && !movieVideoThreadCreated && CloseMovieFile(),
          "Movie stop left a thread or file active");
    ShutdownMoviePlayer();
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
    check(!THPAudioDecode(nullptr, nullptr, 0), "The silent host returned decoded samples");
}

} // namespace

int main(int argc, char** argv) {
    check(argc == 2, "Pass the GYWEE9 disc path to the movie test");
    awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    DVDInit();
    VISetPostRetraceCallback(post);
    play("dreaming_good.thp", 30, FALSE, false);
    play("dreaming_bad.thp", 60, TRUE, true);
    play("dreaming_normal.thp", 29, FALSE, true);
    play("demo3.thp", 1648, FALSE, false);
    play("staff.thp", 5682, FALSE, false);
    check(!awl::ai::stats().dmaStarts, "Video-only playback started audio DMA");
    invalidInput();
}
