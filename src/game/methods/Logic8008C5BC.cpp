#include "game/Scene.h"
#include "game/State.h"
#include "game/Room.h"
#include "game/ScreenEffect.h"
#include "game/FieldActor.h"
#include "game/Directions.h"

#ifdef AWL_HOST
#include "game/RoomObjects.h"
#include "game/SaveGame.h"
typedef RoomPiece DoorMotion;
typedef SaveGame DoorSave;
#else
struct DoorMotion {
    u8 field00[0xB4];
    Vec rotation;
    u8 fieldC0[0x10];
    f32 speed;
};

struct DoorSave {
    u8 field00[0x299A5];
    u8 room11;
    u8 room8;
    u8 field299A7[0x29C78 - 0x299A7];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];
};
#endif

#ifdef AWL_HOST
#define DOOR_SPEED(door) ((door)->spin.y)
#else
#define DOOR_SPEED(door) ((door)->speed)
#endif

struct MessageWindow;

extern "C" {
#ifndef AWL_HOST
extern DoorSave* gSaveGame;
extern void* gRoomObjects;
DoorMotion* FindRoomObjectById(void*, u32);
#endif
extern SceneController* gSceneController;
extern StateEntry<DoorActor, 5, s32 (DoorActor::*)(), s32 (DoorActor::*)(u32)> lbl_802AD7F8[];
extern void* gMapMotion;
extern void* gSoundManager;
extern MessageWindow* gDialogTask;
extern s32 lbl_80349120, lbl_80349124;
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
void PlayPositionalSoundEffect(void*, s32, const Vec*, s32, s32, u32*, f32);
void SetMapMotionTarget(const void*, u32, f32, f32);
void ResetMapMotionTarget(const void*, u32);
void SetMapMotionSpeed(const void*, u32, f32);
s32 GetMapMotionStatus(const void*, u32);
f64 cos(f64);
}

DoorActor::DoorActor(s32 actor, Vec* point, const Vec* facing, s32 index)
    : InteractableActor(actor), pointIndex(index), state(0), visitor(-1), angle(0.0f) {
    SetLocation(gSceneController->currentMode, point);
    Vec unit;
    PSVECNormalize(facing, &unit);
    direction = unit;
    if (pointIndex == 86)
        cosine = cos(3.141592653589793f);
}

s32 DoorActor::BeginUpdate(u32 flags) {
    if (gSceneController->currentMode == 1) {
        DoorSave* save = gSaveGame;
        MapChangePoint point(pointIndex);
        u8 available;
        switch (point.Room()) {
        case 8:
#ifdef AWL_HOST
            available = save->facility2;
#else
            available = save->room8;
#endif
            break;
        case 11:
#ifdef AWL_HOST
            available = save->facility1;
#else
            available = save->room11;
#endif
            break;
        default:
            available = 1;
            break;
        }
        Vec* location = &position;
        SetLocation(available ? 1 : 0, location);
    }
    return (this->*lbl_802AD7F8[state].handlers[0])(flags);
}

void DoorActor::GetTarget(TargetId* prompt) {
    MapChangePoint point(pointIndex);
    s32 index = pointIndex;
    switch (index) {
    case 33:
        prompt->kind = 45;
        prompt->index = 49;
        break;
    case 34:
        prompt->kind = 44;
        prompt->index = 49;
        break;
    default:
        s32 kind;
        switch (point.record->type) {
        default:
            kind = 30;
            break;
        case 3:
            kind = 31;
            break;
        }
        prompt->kind = kind;
        prompt->index = index;
        break;
    }
}

extern "C" {
bool StartDoorSwing(DoorActor* self, bool sound, f32 angle, f32 duration) {
    MapChangePoint point(self->pointIndex);
    const void* doors;
    bool opening = false;
    if (point.record->type == 2)
        angle *= -1.0f;
    if (self->angle == angle)
        return false;
    self->angle = angle;
    self->sound = sound;
    u32 index = point.record->index;
    if (gSceneController->currentMode == 1) {
        if (index == 0xFFFFFFFF)
            return false;
        doors = gMapMotion;
        if (GetMapMotionStatus(doors, index) == 0)
            opening = true;
        if (0.0f == self->angle) {
            ResetMapMotionTarget(doors, index);
            SetMapMotionSpeed(doors, index, duration);
        } else {
            SetMapMotionTarget(doors, index, self->angle / 1.5707964f, duration);
        }
    } else {
        if (index == 0xFFFFFFFF)
            return false;
        DoorMotion* door = FindRoomObjectById(gRoomObjects, index);
        f32 current = door->rotation.y;
        f32 speed = (self->angle - current) / (30.0f * duration);
        if (0.0f == current)
            opening = true;
        DOOR_SPEED(door) = speed;
        if (index == 116) {
            DoorMotion* other = FindRoomObjectById(gRoomObjects, 117);
            if (other)
                DOOR_SPEED(other) = -speed;
        }
    }
    if (self->sound && opening) {
        switch (point.record->type) {
        case 1:
        case 2:
            PlayPositionalSoundEffect(gSoundManager, 215, &self->position, 127, 0, 0, 60.0f);
            break;
        }
    }
    return true;
}

s32 ShowDoorAccessDialogue(DoorActor*) {
    MessageWindow* window = gDialogTask;
    if (lbl_80349124 == -1)
        return TryOpenDialogueWindow(window, 1, 0x33, lbl_80349120, -1, 0x70, 0, 0);
    return TryOpenDialogueWindow(window, 0, 0x33, lbl_80349120, lbl_80349124, 0x70, 0, 0);
}

s32 RequestDoorDestination(DoorActor* self, StateEvent*) {
    if (gScreenEffects->fade.IsFading())
        return 0;
    MapChangePoint point(self->pointIndex);
    s32 room = point.Room();
    if (room) {
        if (room == 1)
            gSceneController->Request(4, true);
        else
            gSceneController->Request(6, room, true);
        DoorSave* save = gSaveGame;
        const MapChangeRecord* record = point.record;
        save->rooms[0] = room;
        save->positions[0] = record->position;
        gSaveGame->directions[0] = point.record->direction;
    }
    return 0;
}

s32 UpdateDoorSwing(DoorActor* self, StateEvent*) {
    MapChangePoint point(self->pointIndex);
    u32 index = point.record->index;
    bool done;
    if (gSceneController->currentMode == 1) {
        done = GetMapMotionStatus(gMapMotion, index) != 1;
    } else {
        DoorMotion* door = FindRoomObjectById(gRoomObjects, index);
        Vec rotation = door->rotation;
        f32 speed = DOOR_SPEED(door);
        rotation.y += speed;
        if (speed > 0.0f)
            done = rotation.y >= self->angle;
        else
            done = rotation.y <= self->angle;
        if (done) {
            rotation.y = self->angle;
            door->rotation = rotation;
            DOOR_SPEED(door) = 0.0f;
            if (index == 116) {
                DoorMotion* other = FindRoomObjectById(gRoomObjects, 117);
                if (other) {
                    rotation = other->rotation;
                    rotation.y = -self->angle;
                    other->rotation = rotation;
                    DOOR_SPEED(other) = 0.0f;
                }
            }
        }
    }
    if (done) {
        if (0.0f == self->angle && self->sound) {
            switch (point.record->type) {
            case 1:
            case 2:
                PlayPositionalSoundEffect(gSoundManager, 214, &self->position, 127, 0, 0, 60.0f);
                break;
            }
        }
        self->state = 0;
        (self->*lbl_802AD7F8[self->state].enter)();
    }
    return 0;
}
}
