#include "game/ConsoleMovie.h"
#include "game/Memory.h"
#include "wlp1/MoviePlayer.h"
#include "wlp1/SaveSlot.h"

extern "C" {
BOOL OSReceiveMessage(OSMessageQueue*, void**, s32);
s32 StartConsoleMoviePlayback(ConsoleMovie::Movie*);
s32 BeginConsoleMovieFadeOut(ConsoleMovie::Movie*);
void* memcpy(void*, const void*, size_t);

s32 StartStaffRollMoviePlayback(ConsoleMovie::Movie* movie) {
    return StartConsoleMoviePlayback(movie);
}

s32 StartDreamMoviePlayback(ConsoleMovie::Dream* movie) {
    return StartConsoleMoviePlayback(movie);
}

s32 BeginDreamMovieFadeOut(ConsoleMovie::Dream* movie) {
    return BeginConsoleMovieFadeOut(movie);
}

s32 CopySaveSlotHeader(const SaveDataManager* self, SaveSlot::Header* info, s32 slot) {
    memcpy(info, GetSaveSlotBuffer(self, GetSaveSlotIndex(self, slot)), sizeof(*info));
    return 1;
}

u32 ComputeSaveFileChecksum(SaveDataManager* self) {
    const u8* data = self->buffer + sizeof(u32);
    u32 checksum = ComputeSaveCrc32(self, data, SaveSlot::FileSize - sizeof(u32));
    self->checksum = checksum;
    return checksum;
}

BOOL CloseMovieFile() {
    if (moviePlayer.open && moviePlayer.state == MoviePlayer::Stopped) {
#ifdef AWL_HOST
        moviePlayer.work = NULL;
        moviePlayer.movie = NULL;
#endif
        moviePlayer.open = FALSE;
        DVDClose(&moviePlayer.file);
        return TRUE;
    }
    return FALSE;
}

MoviePlayer::State GetMoviePlayerState() {
    return static_cast<MoviePlayer::State>(moviePlayer.state);
}

MovieReadBuffer* PopFilledMovieReadBuffer() {
    void* message;
    OSReceiveMessage(&completedReadQueue, &message, 1);
    return static_cast<MovieReadBuffer*>(message);
}
}
