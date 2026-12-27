#include "dolphin/thread.h"
#include "game/Field.h"
#include "game/Memory.h"
#include "wlp1/SaveSlot.h"

#ifdef AWL_HOST
#include "game/ConsoleDream.h"
#include "game/SaveGame.h"
#include "wlp1/CardMenu.h"
#endif

struct Task;
struct TaskManager;

namespace ConsoleDream {
struct Scene;
}

extern "C" {
void LoadCardMenuGraphics();
Task* ConstructCardSaveMenu(void*, int);
void RegisterScheduledTask(TaskManager*, Task*, u32);
extern TaskManager* gTasksAlias;

void OpenDreamCardMenu(ConsoleDream::Scene* scene) {
#ifdef AWL_HOST
    if (!scene->cardMenu) {
        LoadCardMenuGraphics();
        scene->cardMenu = CreateCardSaveMenu("SceneConsoleDream.cpp", 212);
        gTasks->Register(scene->cardMenu, 0xE001);
        scene->state = 13;
    }
#else
    if (!Field<Task*>(scene, 0x1C)) {
        LoadCardMenuGraphics();
        Task* menu = static_cast<Task*>(operator new(0x31E0, "SceneConsoleDream.cpp", 212));
        if (menu) {
            menu = ConstructCardSaveMenu(menu, 1);
        }
        Field<Task*>(scene, 0x1C) = menu;
        RegisterScheduledTask(gTasksAlias, Field<Task*>(scene, 0x1C), 0xE001);
        Field<s32>(scene, 0x2C) = 13;
    }
#endif
}
}

#include "dolphin/gx.h"
#include "game/ConsoleMovie.h"
#include "game/Scene.h"
#include "wlp1/MoviePlayer.h"

struct DvdErrorScreen;
typedef void* OSMessage;

extern "C" {
void DrawConsoleMovie(ConsoleMovie::Movie*);
s32 BeginConsoleMovieFadeOut(ConsoleMovie::Movie*);
#ifdef AWL_HOST
void ClearDailyLedgerAtSeasonStart(Ledger*);
void TryNaturalCowBreeding(AnimalData*);
void ResetDailyDigTileCounts(ReportRecord*);
bool TickFacilityUpgrade(UpgradeOrder*);
s32 PlaySoundEffect(void*, s32, s32);
#else
void ClearDailyLedgerAtSeasonStart(void*);
void RefreshBroadcastSchedule(void*);
void TryNaturalCowBreeding(void*);
void ResetDailyDigTileCounts(void*);
void AdvanceDiaryEventFlags(void*);
s32 PlaySoundEffect(void*, s32, s32);
void TickFacilityUpgrade(void*);
#endif
void RequestSceneChange(SceneController*, int, bool);
void HandleDvdDriveErrors(DvdErrorScreen*, bool);
extern u32 padCopyStatus[];
extern DvdErrorScreen* lbl_8034915C;
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern void* gSoundManager;
extern SceneController* gSceneController;
void* memcpy(void*, const void*, size_t);
void* memset(void*, int, size_t);

void ApplyConsoleDayChange() {
#ifdef AWL_HOST
    ResetDailyDigTileCounts(&gSaveGame->report);
    gSaveGame->broadcast.Refresh();
    TickFacilityUpgrade(&gSaveGame->upgradeOrder);
    ClearDailyLedgerAtSeasonStart(&gSaveGame->ledger);
    TryNaturalCowBreeding(&gSaveGame->animals);
    AdvanceDiaryEventFlags(&gSaveGame->eventFlags);
#else
    u8* save = gSaveGame;
    ResetDailyDigTileCounts(save + 0x14C04);
    RefreshBroadcastSchedule(save + 0x27DE4);
    TickFacilityUpgrade(save + 0x11A84);
    ClearDailyLedgerAtSeasonStart(save + 0x1578);
    TryNaturalCowBreeding(save + 0x27E60);
    AdvanceDiaryEventFlags(save + 0x12078);
#endif
}

s32 DrawConsoleMovieTask(ConsoleMovie::Movie* movie, u32) {
    DrawConsoleMovie(movie);
    return 0;
}

bool GetConsoleMovieTransition(ConsoleMovie::Movie* movie, ConsoleMovie::Transition* next) {
    if (next) {
        *next = movie->next;
    }
    return movie->finished;
}

void ReleaseConsoleMovie(ConsoleMovie::Movie* movie) {
    StopMoviePlayback();
    CloseMovieFile();
    ShutdownMoviePlayer();
    if (movie->buffer) {
        delete[] movie->buffer;
        movie->buffer = NULL;
    }
}

s32 StartConsoleMoviePlayback(ConsoleMovie::Movie* movie) {
    movie->playing = true;
    movie->state = 2;
    return 1;
}

s32 BeginConsoleMoviePlaybackWait(ConsoleMovie::Movie* movie) {
    movie->state = 4;
    return 1;
}

s32 PollConsoleMoviePlayback(ConsoleMovie::Movie* movie) {
    if (movie->flagC2) {
        movie->state = 5;
    }
    return 1;
}

s32 FinishConsoleMovie(ConsoleMovie::Movie* movie) {
    movie->finished = true;
    return 0;
}

void CheckMovieDvdErrors() {
    HandleDvdDriveErrors(lbl_8034915C, false);
}

s32 PollDemoMoviePlayback(ConsoleMovie::Movie* movie) {
    if (padCopyStatus[2]) {
        PlaySoundEffect(gSoundManager, 3, 0);
        movie->state = 5;
    }
    if (GetMoviePlayerState() == MoviePlayer::Finished) {
        movie->state = 5;
    }
    return 1;
}

s32 FinishDemoMovie(ConsoleMovie::Movie* movie) {
    movie->finished = true;
    movie->next.scene = 0x1C;
    movie->next.mode = 0x20;
    movie->next.arg0 = 0;
    RequestSceneChange(gSceneController, 0x2A, false);
    return 0;
}

s32 PollStaffRollMoviePlayback(ConsoleMovie::StaffRoll* movie) {
    if (GetMoviePlayerState() == MoviePlayer::Finished) {
        movie->state = 5;
    }
    return 1;
}

s32 BeginStaffRollMovieFadeOut(ConsoleMovie::StaffRoll* movie) {
    movie->delay = 0;
    return BeginConsoleMovieFadeOut(movie);
}

s32 GetSaveHeaderWriteOffset(const SaveDataManager*) {
    return GetSaveHeaderBlockOffset();
}

u8* GetSaveHeaderWriteBuffer(const SaveDataManager* self) {
    return GetSaveHeaderBlock(self);
}

s32 InitializeEmptySaveFile(SaveDataManager* self) {
    memset(self->buffer, 0, SaveSlot::FileSize);
    self->header.fields[1] = 0;
    self->header.fields[0] = 0;
    self->header.usedSlots = 0;
    self->header.sequence = 1;
    self->header.slots[0] = 0;
    self->header.slots[1] = 1;
    self->header.flags = 0;
    WriteSaveFileHeader(self);
    BuildSaveCardArtwork(self, 0);
    ComputeSaveFileChecksum(self);
    StoreSaveFileChecksum(self);
    return 1;
}

s32 LoadSaveSlotData(SaveDataManager* self, s32 slot) {
    self->cursor = GetSaveSlotBuffer(self, GetSaveSlotIndex(self, slot)) + sizeof(SaveSlot::Header);
    TransferGameSaveSections(self, SaveStream::Read);
#ifdef AWL_HOST
    if (self->mode == SaveStream::Rejected) return 0;
#endif
    RestoreSaveSlotClock(self, slot);
    return 1;
}

bool AreSaveSlotsEmpty(SaveDataManager* self) {
    for (s32 slot = 0; slot < 2; ++slot) {
        if (self->header.usedSlots & (1U << GetSaveSlotIndex(self, slot))) {
            return false;
        }
    }
    return true;
}

s32 ComputeSaveSlotOffset(const SaveDataManager* self, s32 index) {
    return SaveSlot::Offset(self, index);
}

s32 MeasureSaveSlotSize(SaveDataManager* self) {
    TransferGameSaveSections(self, SaveStream::Measure);
    return self->size;
}

void ReadSaveFileChecksum(SaveDataManager* self) {
    self->checksum = Field<u32>(self->buffer, 0);
}

BOOL OSReceiveMessage(OSMessageQueue*, OSMessage*, s32);
BOOL OSSendMessage(OSMessageQueue*, OSMessage, s32);
void GXSetNumChans(u8);
extern OSMessageQueue lbl_2_bss_3738;
extern OSMessageQueue lbl_2_bss_A80;

void SignalMoviePrepareResult(BOOL ready) {
    OSSendMessage(&lbl_2_bss_A80, reinterpret_cast<OSMessage>(ready), TRUE);
}

void PushUsedMovieFrame(MovieFrame* frame) {
    OSSendMessage(&usedFrameQueue, frame, FALSE);
}

MovieFrame* PopUsedMovieFrame() {
    OSMessage frame;
    if (OSReceiveMessage(&usedFrameQueue, &frame, FALSE) == TRUE) {
        return static_cast<MovieFrame*>(frame);
    }
    return NULL;
}

void SetMovieReadWaitCallback(MovieReadWaitCallback callback) {
    movieReadWaitCallback = callback;
}

void RestoreMovieGxState() {
    GXSetZMode(GX_TRUE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_SET);
    GXSetNumTexGens(1);
    GXSetNumChans(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    GXSetTevOp(GX_TEVSTAGE0, GX_REPLACE);
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevSwapMode(GX_TEVSTAGE3, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_GREEN, GX_CH_GREEN, GX_CH_GREEN, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP3, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);
}

void StartMovieReadThread() {
    if (movieReadThreadCreated) {
        OSResumeThread(&movieReadThread);
    }
}

void PushFilledMovieReadBuffer(MovieReadBuffer* buffer) {
    OSSendMessage(&completedReadQueue, buffer, TRUE);
}

void PushFreeMovieReadBuffer(MovieReadBuffer* buffer) {
    OSSendMessage(&freeReadQueue, buffer, TRUE);
}

void PushMovieReadBufferAfterAudio(MovieReadBuffer* buffer) {
    OSSendMessage(&videoReadQueue, buffer, TRUE);
}

void StartMovieVideoThread() {
    if (movieVideoThreadCreated) {
        OSResumeThread(&movieVideoThread);
    }
}

void PushFreeMovieFrame(MovieFrame* frame) {
    OSSendMessage(&freeFrameQueue, frame, FALSE);
}

MovieFrame* PopDecodedMovieFrame(BOOL block) {
    OSMessage frame;
    if (OSReceiveMessage(&lbl_2_bss_3738, &frame, block) == TRUE) {
        return static_cast<MovieFrame*>(frame);
    }
    return NULL;
}

void PushDecodedMovieFrame(MovieFrame* frame) {
    OSSendMessage(&lbl_2_bss_3738, frame, TRUE);
}
}

void SaveDataManager::TransferBits(PackedArray* bits) {
    u32 length = bits->Size();
    switch (mode) {
    case Write:
        memcpy(cursor, bits->Data(), length);
#ifdef AWL_HOST
        // The 529 ten-bit stock entries end two bits into the last byte.
        // Exclude unused high bits from the diary and its checksum.
        if (u32 tail = (bits->count * bits->width) % 8) {
            cursor[length - 1] &= (1u << tail) - 1;
        }
#endif
        cursor += length;
        return;
    case Read:
        bits->Load(length, cursor);
        cursor += length;
        return;
    case Measure:
        size += length;
        return;
#ifdef AWL_HOST
    case Rejected:
        return;
#endif
    }
}
