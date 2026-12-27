#include "game/AnimalRecord.h"
#include "game/BirdRecord.h"
#include "game/RoomGroup.h"
#include "game/Scene.h"

extern "C" {
#ifdef AWL_HOST
s32 SetActorPosition(ItemGroup59*, Vec*);
#endif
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
#ifdef AWL_HOST
        model->Release();
#else
        model->Reset();
#endif
        LoadBirdModelSlot(model, data->variant);
        switch (state) {
        case 7:
        case 8:
        case 9:
#ifdef AWL_HOST
            gRuntimeState->carriedModel = model->resources.model;
#else
            gRuntimeState->carriedModel = model->object;
#endif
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
#ifdef AWL_HOST
            model->locked = true;
#else
            model->hidden = true;
#endif
        } else {
#ifdef AWL_HOST
            model->locked = false;
#else
            model->hidden = false;
#endif
        }
    }
    Vec current;
    if (IsBirdBeingCarried(this)) {
#ifdef AWL_HOST
        current = *GetEventSceneActorPosition(&gEventManager->script, 0);
        SetActorPosition(this, &current);
#else
        current = *GetEventSceneActorPosition(gEventManager + 0x60, 0);
        AnimalLink<2>::Move(&current);
#endif
    } else {
        current = position;
    }
    s32 index = data->id;
    save->rooms[index] = room;
    save->positions[index] = current;
#ifdef AWL_HOST
    save->directions[data->Id()] = direction;
#else
    save->SaveDirection(data->Id(), direction);
#endif
    RoomId playerRoom = static_cast<RoomId>(gSceneController->currentMode);
    if (room == playerRoom) {
        gTasks->UpdateQueue::Register(this, 0x1020);
    }
    return 0;
}
