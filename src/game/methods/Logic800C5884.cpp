#include "game/AnimalRecord.h"
#include "game/LivestockRecord.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/RoomGroup.h"
#include "game/Scene.h"

extern "C" {
u8 IsCalfKind(s32);
void SetPausedCowMotion(LargeAnimal*);
void UpdateLivestockMinuteStats(Livestock*, u32, s32, s32);
void UpdateLivestockHalfDayStats(Livestock*, s32);
void UpdateLivestockAtMidnight(Livestock*, s32);
u8 IsCowReadyToGrow(Livestock*);
void ScheduleLivestockRestDeadlines(Livestock*);
}

s32 LargeAnimal::BeginUpdate(u32 events) {
    if (ShouldRemove()) {
        delete this;
        return 1;
    }
    if (IsCalfKind(data->kind) && IsCowReadyToGrow(data)) {
#ifdef AWL_HOST
        gSaveGame->eventFlags.story[53].Set();
#else
        Field<PriorityMask>(gSaveGame, 0x1207C)[53].Set();
#endif
    }
    if (events & 0x100) {
#ifdef AWL_HOST
        if (gRuntimeState->modelChanged[data->id - 49]) {
            model->Release();
#else
        AnimalRuntime* flags = gRuntimeState;
        if (flags->modelChanged[data->id]) {
            model->Reset();
#endif
            LoadLivestockModelSlot(model, data->Id(), data->Kind(), 2);
#ifdef AWL_HOST
            gRuntimeState->modelChanged[data->id - 49] = 0;
#else
            flags->ClearModelChange(data->ModelId());
#endif
            SetLargeAnimalState(this, 0);
        } else {
            RefreshLivestockModelTextures(model);
        }
    }
    s32 result;
    if (events & 0x800) {
        if (state == 0 || u32(state) - 1 <= 13 || state == 15) {
            if (!paused) {
                SetPausedCowMotion(this);
            }
            paused = true;
            result = 0;
        } else {
            (this->*largeAnimalStateTable[state].update)();
            paused = false;
            result = 0;
        }
    } else {
        if (paused) {
            ResumeLargeAnimalWalkMotion(this);
        }
        paused = false;
        GameClock* clock = gClock;
        s32 resting = 0;
        if (state == 2 || state == 3) {
            resting = 1;
        }
        if (events & 4) {
            UpdateLivestockMinuteStats(data, events, resting, room);
        }
        if (events & 0x20) {
            UpdateLivestockHalfDayStats(data, room);
        }
        if (events & 0x10) {
            UpdateLivestockAtMidnight(data, room);
        }
        if (clock->Hour() == 22 && clock->Minute() == 0 && clock->Second() == 0) {
            ScheduleLivestockRestDeadlines(data);
        }
        (this->*largeAnimalStateTable[state].update)();
        result = 0;
    }
    AnimalSave* save = gSaveGame;
    s32 index = data->id;
    save->rooms[index] = room;
    save->positions[index] = position;
#ifdef AWL_HOST
    save->directions[data->Id()] = direction;
#else
    save->SaveDirection(data->Id(), direction);
#endif
    RoomId playerRoom = static_cast<RoomId>(gSceneController->currentMode);
    if (room == playerRoom) {
        gTasks->UpdateQueue::Register(this, 0x1000);
    }
    return result;
}
