#include "game/Field.h"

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
extern u8* gTasksAlias;

s32 UpdateConsoleMovie(u8* movie, u32) {
    u8* tasks = gTasksAlias;
    if ((u8)DispatchConsoleMovieState(movie, Field<s32>(movie, 0xA4))) {
        u8* draw = movie;
        if (movie != NULL) {
            draw = movie + 0x18;
        }
        RegisterDrawTask(tasks + 0x48, draw, 0xC002);
    }
    return 0;
}

s32 PollConsoleMovieFadeIn(Movie* movie) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        Field<s32>(movie, 0xA4) = 3;
    }
    return 1;
}

s32 BeginConsoleMovieFadeOut(Movie* movie) {
    u32 from, to;
    to = lbl_2_rodata_17B0;
    from = lbl_2_rodata_17AC;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 0.25f, true, false);
    Field<s32>(movie, 0xA4) = 6;
    return 1;
}

s32 PollConsoleMovieFadeOut(Movie* movie) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        Field<bool>(movie, 0xC1) = false;
        Field<s32>(movie, 0xA4) = 7;
    }
    return 1;
}

s32 PollStaffRollMovieFadeOut(Movie* movie) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        s32& delay = Field<s32>(movie, 0xC4);
        ++delay;
        if (delay > 180) {
            Field<bool>(movie, 0xC1) = false;
            Field<s32>(movie, 0xA4) = 7;
        }
    }
    return 1;
}
}
} // namespace ConsoleMovie
