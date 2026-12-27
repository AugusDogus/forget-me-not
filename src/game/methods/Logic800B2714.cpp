#include "game/AnimalRecord.h"
#include "game/BirdRecord.h"
#include "game/RoomGroup.h"
#include "game/Scene.h"

extern "C" {
void PauseCompanionMovementAnimation(CompanionActor*);
void UpdateCompanionMinuteStats(CompanionData*, u32, u8, s32);
void UpdateCompanionNoonStats(CompanionData*, s32);
void UpdateCompanionMidnightStats(CompanionData*, s32);
u8 IsSheepWoolReady(CompanionData*);
u8 HasPartialSheepWool(CompanionData*);
}

s32 CompanionActor::BeginUpdate(u32 events) {
    if (ShouldRemove()) {
        delete this;
        return 1;
    }
    if ((events & 0x100) && data->kind == 24) {
#ifdef AWL_HOST
        if (gRuntimeState->modelChanged[data->id - 49]) {
            model->Release();
#else
        AnimalRuntime* status = gRuntimeState;
        if (status->modelChanged[data->ModelId()]) {
            model->Reset();
#endif
            s32 form;
            if (HasPartialSheepWool(data)) {
                form = 1;
            } else {
                u8 woolReady = IsSheepWoolReady(data);
                form = 0;
                if (woolReady) {
                    form = 2;
                }
            }
            LoadLivestockModelSlot(model, data->id, data->Kind(), form);
#ifdef AWL_HOST
            gRuntimeState->modelChanged[data->id - 49] = 0;
#else
            status->ClearModelChange(data->ModelId());
#endif
            SetCompanionState(this, 5);
        } else {
            if (HasPartialSheepWool(data)) {
                data->form = 1;
            } else {
                data->form = 2;
            }
            RefreshLivestockModelTextures(model);
        }
    }

    s32 result;
    if (events & 0x800) {
        if (state == 0 || (static_cast<u32>(state) - 1 <= 8) || state == 10) {
            if (!paused) {
                PauseCompanionMovementAnimation(this);
            }
            paused = true;
            result = 0;
        } else {
            (this->*companionStateTable[state].update)();
            paused = false;
            result = 0;
        }
    } else {
        if (paused) {
            ResumeCompanionMovementAnimation(this);
        }
        paused = false;
        u8 resting = 0;
        if (state == 2 || state == 3) {
            resting = 1;
        }
        if (events & 4) {
            UpdateCompanionMinuteStats(data, events, resting, room);
        }
        if (events & 0x20) {
            UpdateCompanionNoonStats(data, room);
        }
        if (events & 0x10) {
            UpdateCompanionMidnightStats(data, room);
        }
        (this->*companionStateTable[state].update)();
        result = 0;
    }

    AnimalSave* save = gSaveGame;
    s32 id = data->id;
    save->rooms[id] = room;
    save->positions[id].x = position.x;
    save->positions[id].y = position.y;
    save->positions[id].z = position.z;
    id = data->id;
    save->directions[id].x = direction.x;
    save->directions[id].y = direction.y;
    save->directions[id].z = direction.z;
    RoomId playerRoom = static_cast<RoomId>(gSceneController->currentMode);
    if (room == playerRoom) {
        gTasks->UpdateQueue::Register(this, 0x1000);
    }
    return result;
}
