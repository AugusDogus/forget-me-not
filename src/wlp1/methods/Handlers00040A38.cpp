#ifdef AWL_HOST
#include "game/ConsoleMovie.h"
#include "game/ScreenFade.h"
#include "wlp1/MoviePlayer.h"
#else
#include "game/Field.h"
#endif

struct ScreenFade;

namespace ConsoleMovie {
struct Movie;

extern "C" {
s32 DispatchConsoleMovieState(void*, u32);
void RegisterDrawTask(void*, void*, u32);
void StartScreenFadeBetweenColors(ScreenFade*, const u32*, const u32*, f32, bool, bool);
bool IsScreenFading(const ScreenFade*);
extern u32 lbl_2_rodata_17AC;
extern u32 lbl_2_rodata_17B0;
extern ScreenFade* gScreenEffectsAlias;
#ifdef AWL_HOST
extern TaskManager* gTasksAlias;

s32 UpdateConsoleMovie(Movie* movie, u32) {
    TaskManager* tasks = gTasksAlias;
    if (movie->state < 5 && GetMoviePlayerState() == MoviePlayer::Error) movie->state = 5;
    if ((u8)DispatchConsoleMovieState(movie, movie->state)) {
        RegisterDrawTask(static_cast<DrawQueue*>(tasks), static_cast<DrawTask*>(movie), 0xC002);
#else
extern u8* gTasksAlias;

s32 UpdateConsoleMovie(u8* movie, u32) {
    u8* tasks = gTasksAlias;
    if ((u8)DispatchConsoleMovieState(movie, Field<s32>(movie, 0xA4))) {
        u8* draw = movie;
        if (movie != NULL) {
            draw = movie + 0x18;
        }
        RegisterDrawTask(tasks + 0x48, draw, 0xC002);
#endif
    }
    return 0;
}

s32 PollConsoleMovieFadeIn(Movie* movie) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
#ifdef AWL_HOST
        movie->state = 3;
#else
        Field<s32>(movie, 0xA4) = 3;
#endif
    }
    return 1;
}

s32 BeginConsoleMovieFadeOut(Movie* movie) {
#ifdef AWL_HOST
    GXColor from = {0, 0, 0, 0};
    GXColor to = {0, 0, 0, 255};
    gScreenEffectsAlias->Start(from, to, 0.25f, true, false);
    movie->state = 6;
#else
    u32 from, to;
    to = lbl_2_rodata_17B0;
    from = lbl_2_rodata_17AC;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 0.25f, true, false);
    Field<s32>(movie, 0xA4) = 6;
#endif
    return 1;
}

s32 PollConsoleMovieFadeOut(Movie* movie) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
#ifdef AWL_HOST
        movie->playing = false;
        movie->state = 7;
#else
        Field<bool>(movie, 0xC1) = false;
        Field<s32>(movie, 0xA4) = 7;
#endif
    }
    return 1;
}

#ifdef AWL_HOST
s32 PollStaffRollMovieFadeOut(StaffRoll* movie) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        s32& delay = movie->delay;
#else
s32 PollStaffRollMovieFadeOut(Movie* movie) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        s32& delay = Field<s32>(movie, 0xC4);
#endif
        ++delay;
        if (delay > 180) {
#ifdef AWL_HOST
            movie->playing = false;
            movie->state = 7;
#else
            Field<bool>(movie, 0xC1) = false;
            Field<s32>(movie, 0xA4) = 7;
#endif
        }
    }
    return 1;
}
}
} // namespace ConsoleMovie
