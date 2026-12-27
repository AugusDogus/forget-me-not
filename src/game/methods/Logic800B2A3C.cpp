#include "game/AnimalRecord.h"
#include "game/BirdRecord.h"
#include "game/FrameEvents.h"

static const Vec lowerBound = {-1.0f, 0.0f, -1.0f};
static const Vec upperBound = {1.0f, 2.0f, 1.0f};

static s32 commandStates[6][9] = {
    {0, 5, 49, 4, 4, 49, 1, 1, 1},
    {0, 0, 49, 0, 0, 0, 0, 0, 0},
    {49, 49, 49, 4, 49, 2, 49, 49, 49},
    {49, 49, 49, 4, 49, 3, 49, 49, 49},
    {0, 5, 49, 4, 4, 3, 4, 4, 49},
    {0, 5, 49, 4, 4, 3, 5, 5, 5},
};

inline s32 CommandState(const CompanionActor* animal, s32 command) {
    return commandStates[animal->state][command];
}

extern "C" {
extern void* gIconManager;
void PlaySheepActionMotion(AnimalModel*, s32, s32, bool);
void PlaySheepActionMotionAtSpeed(AnimalModel*, s32, s32, bool, f32);
void CheckCompanionIllnessAtRest(CompanionData*);
void CreateObjectIconForRoom(void*, s32, s32, const Vec*, bool, f32, f32);
}

s32 CompanionActor::Tick(u32 events) {
    if (paused) {
        return 0;
    }
    switch (state) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        if (data->deadline <= *gClock) {
            CheckCompanionIllnessAtRest(data);
            SetCompanionState(this, 2);
        }
        break;
    }
    (this->*companionStateTable[state].tick)(events);
    return 0;
}

s32 CompanionActor::LateUpdate(u32 events) {
    if (IsAnimalInEvent(data)) {
        return 0;
    }
#ifdef AWL_HOST
    if (model->Update(&position, &direction, &lowerBound, &upperBound, 0.0f)) {
#else
    if (model->Display(&position, &direction, lowerBound, upperBound, 0.0f)) {
#endif
        gTasks->DrawQueue::Register(this, 0x2003);
    }
    return 0;
}

extern "C" {
static inline void PlayMotion(CompanionActor* self, s32 motion) {
    s32 kind = self->data->kind;
    f32 speed = self->data->movement.speed;
    f32 rate = 30.0f * speed / (1.5f * GetLivestockModelScale(kind));
    PlaySheepActionMotionAtSpeed(self->model, kind, motion, self->data->Sick(), rate);
}

void ResumeCompanionMovementAnimation(CompanionActor* self) {
    if (self->state == 0) {
        PlayMotion(self, 2);
    } else if (self->state == 9) {
        PlayMotion(self, 4);
    }
}

s32 DispatchCompanionEvent(CompanionActor* self, AnimalMessage* event) {
    s32 result = HandleAnimalLifecycleEvent(self, event, self->data->id);
    if (result != 3) {
        return result;
    }
    result = HandleAnimalPlacementEvent(self, event, self->data->id);
    if (result != 3) {
        ResetAnimalMovement(&self->data->movement);
        if (self->state == 0) {
            SetCompanionState(self, 0);
        }
        return result;
    }
    return (self->*companionStateTable[self->state].event)(event);
}

void SetCompanionState(CompanionActor* self, s32 state) {
    if (state == 49) {
        return;
    }
    switch (state) {
    case 11:
    case 13:
    case 16:
    case 19:
    case 21:
    case 23:
    case 25:
    case 31:
    case 33:
    case 35:
    case 37:
    case 39:
    case 41:
    case 43:
    case 44:
        self->previous = self->state;
        break;
    }
    self->state = state;
    (self->*companionStateTable[self->state].enter)(29);
}

void ApplyCompanionMotionCommand(CompanionActor* self, s32 command) {
    if (command == 10) {
        return;
    }
    s32 next = CommandState(self, command);
    s32 mode;
    switch (command) {
    default:
    case 0:
        mode = 2;
        break;
    case 1:
        mode = 0;
        break;
    case 2:
        mode = 5;
        break;
    case 3:
        mode = 1;
        break;
    case 4:
        mode = 1;
        break;
    case 5:
        mode = 1;
        break;
    case 6:
        mode = 21;
        break;
    case 7:
        mode = 9;
        break;
    case 8:
        mode = 14;
        break;
    }
    if (next != 49) {
        self->previous = self->state;
        self->state = next;
    }
    (self->*companionStateTable[self->state].enter)(mode);
}

void PlayCompanionAction(CompanionActor* self, const AnimalAction* action) {
    u16 sound;
    s32 kind;
    void* effects;
    s32 room;
    Vec* position;
    kind = self->data->kind;
    sound = action->sound;
    if (kind == 24) {
        if (sound == 0xE3) {
            sound = 0x103;
        } else if (sound == 0xE2) {
            sound = 0x103;
        }
    }
    PlaySheepActionMotion(self->model, kind, action->motion, self->data->Sick());
    position = &self->position;
    PlayAnimalSoundInCurrentRoom(sound, self->room, position, 127, 0, 0, 60.0f);
    room = self->room;
    effects = gIconManager;
    CreateObjectIconForRoom(effects, action->effect, room, position, true, GetLivestockModelHeight(self->data->kind), 1.0f);
    SetLivestockModelTextureFrame(self->model, self->data->kind, action->mode);
}
}
