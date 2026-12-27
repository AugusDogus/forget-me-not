#include "game/Field.h"
#include "game/Memory.h"
#include "game/Scene.h"
#include "game/Screen.h"
#include "game/ScreenEffect.h"
#include "game/ConsoleMovie.h"
#include "wlp1/MoviePlayer.h"

extern SceneController* gSceneController;
#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
extern void* gSaveGame;
#endif

namespace ConsoleMovie {
struct GameState {
    void* vtable;
    Transition next;
};

extern "C" {
extern GameState* gRuntimeState;
extern char lbl_2_data_41D8[]; // Fallback movie path from ConsoleDefaults.
void ResetMenuAudio();
void MuteMapAudioForMenu();
void ResetTevKonstSelectors();
void ReleaseConsoleMovie(Movie*);
void CheckMovieDvdErrors();
}

Movie::Movie()
    : buffer(NULL), x(0), y(0), offsetX(-320), offsetY(-240), width(320), height(240), state(0),
      finished(false), playing(false), flagC2(false) {
    ResetMenuAudio();
    renderMode = gScreen->adjusted;
}

Movie::~Movie() {
    ReleaseConsoleMovie(this);
    ResetTevKonstSelectors();
}

extern "C" s32 FinishStaffRollMovie(Movie* movie) {
    movie->finished = true;
    movie->next.scene = 0x1D;
    movie->next.mode = 0x20;
    movie->next.arg0 = 0;
    gRuntimeState->next = movie->next;
    gSceneController->Request(1, false);
    return 0;
}

Dream::Dream() {
    MuteMapAudioForMenu();
    gScreenEffects->Start(2);
    const char* path;
#ifdef AWL_HOST
    s32 dreamType = gSaveGame->player.dreamType;
#else
    s32 dreamType = Field<s32>(gSaveGame, 0x11CE8);
#endif
    switch (dreamType) {
    case 1:
    default:
        path = "dreaming_normal.thp";
        break;
    case 0:
        path = "dreaming_bad.thp";
        break;
    case 2:
        path = "dreaming_good.thp";
        break;
    }
    PrepareConsoleMovie(this, path, MoviePlayer::Loop);
}

#ifdef AWL_HOST
static bool PrepareMovie(Movie* movie, const char* path, s32 loop) {
    if (!InitializeMoviePlayer(2)) return false;
    SetMovieReadWaitCallback(CheckMovieDvdErrors);
    if (!OpenMovieFile(path, FALSE) && !OpenMovieFile(lbl_2_data_41D8, FALSE)) return false;
    movie->buffer = new ("ConsoleMovie.cpp", 126) u8[CalculateMovieBufferSize()];
    return SetMovieBuffer(movie->buffer) && PrepareMoviePlayback(0, loop, 0);
}
#endif

extern "C" void PrepareConsoleMovie(Movie* movie, const char* path, s32 loop) {
    ReleaseConsoleMovie(movie);
#ifdef AWL_HOST
    if (!PrepareMovie(movie, path, loop)) {
        // Leave through the normal fade instead of polling a stopped movie.
        ReleaseConsoleMovie(movie);
        movie->state = 5;
        return;
    }
#else
    InitializeMoviePlayer(2);
    SetMovieReadWaitCallback(CheckMovieDvdErrors);
    if (!OpenMovieFile(path, FALSE)) {
        OpenMovieFile(lbl_2_data_41D8, FALSE);
    }
    movie->buffer = new ("ConsoleMovie.cpp", 126) u8[CalculateMovieBufferSize()];
    SetMovieBuffer(movie->buffer);
    PrepareMoviePlayback(0, loop, 0);
#endif
    MovieVideoInfo info;
    GetMovieVideoInfo(&info);
    movie->x = (movie->renderMode.fbWidth - static_cast<s32>(info.width)) / 2;
    movie->y = (movie->renderMode.efbHeight - static_cast<s32>(info.height)) / 2;
    movie->width = info.width;
    movie->height = info.height;
}

} // namespace ConsoleMovie
