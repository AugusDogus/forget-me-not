#include "game/AnimalRecord.h"
#include "game/BirdRecord.h"
#include "game/RoomGroup.h"
#include "game/Scene.h"

extern "C" {
void ApplyBirdPauseMotion(SmallAnimal*);
void MatureYoungBird(BirdData*);
void UpdateBirdMinuteStats(BirdData*, u32, s32, s32);
void UpdateBirdAtNoon(BirdData*);
void UpdateBirdAtMidnight(BirdData*);
u8 IsBirdBeingCarried(SmallAnimal*);
Vec* GetEventSceneActorPosition(void*, s32);
}

s32 SmallAnimal::BeginUpdate(u32 events) {
    if (ShouldRemove()) {
        delete this;
        return 1;
    }
    if ((events & 0x100) && (data->variant == 2 || data->variant == 4) && data->birthday.Days(NULL) >= 5) {
        MatureYoungBird(data);
        model->Reset();
        LoadBirdModelSlot(model, data->variant);
        switch (state) {
        case 7:
        case 8:
        case 9:
            gRuntimeState->carriedModel = model->object;
            break;
        default:
            SetBirdState(this, 6);
            break;
        }
    }
    if (events & 0x800) {
        if (state == 0 || u32(state) - 1 <= 7 || state == 9) {
            if (!paused) {
                ApplyBirdPauseMotion(this);
            }
            paused = true;
        } else {
            (this->*birdStateTable[state].update)();
            paused = false;
        }
    } else {
        if (paused) {
            ResumeBirdMovementAnimation(this);
        }
        paused = false;
        if (events & 4) {
            s32 currentRoom = room;
            UpdateBirdMinuteStats(data, events, IsGameTimeUnset(&data->incubationTimer) ? 0 : 1, currentRoom);
        }
        if (events & 0x20) {
            UpdateBirdAtNoon(data);
        }
        if (events & 0x10) {
            UpdateBirdAtMidnight(data);
        }
        (this->*birdStateTable[state].update)();
    }

    AnimalSave* save = gSaveGame;
    if (!IsAnimalInEvent(data)) {
        if (IsBirdBeingCarried(this)) {
            model->hidden = true;
        } else {
            model->hidden = false;
        }
    }
    Vec current;
    if (IsBirdBeingCarried(this)) {
        current = *GetEventSceneActorPosition(gEventManager + 0x60, 0);
        AnimalLink<2>::Move(&current);
    } else {
        current = position;
    }
    s32 index = data->id;
    save->rooms[index] = room;
    save->positions[index] = current;
    save->SaveDirection(data->Id(), direction);
    RoomId playerRoom = static_cast<RoomId>(gSceneController->currentMode);
    if (room == playerRoom) {
        gTasks->UpdateQueue::Register(this, 0x1020);
    }
    return 0;
}
