#include "game/BirdActions.h"
#include "game/MapWorld.h"
#include "game/Field.h"
#include "game/State.h"
#include "game/Virtual.h"

using namespace BirdActions;

#ifdef AWL_HOST
#include "game/AnimalRecord.h"
#include "game/BirdRecord.h"
#include "game/Scene.h"

typedef SmallAnimal Controller;
#else
typedef StateEvent AnimalMessage;

namespace {
struct Animal {
    s32 kind;
    s32 variant;
    s32 id;
    s32 sex;
    u8 field10[0x14];
    u8 movement[0x48];

    s32 Type() {
        return reinterpret_cast<Method0<0x20, 8, s32>*>(this)->Invoke();
    }
};

struct Controller {
    u8 field00[0x4C];
    Vec position;
    Vec direction;
    s32 room;
    u8 field68[0x68];
    Animal* data;
    s32 state;
    void* model;
    u8 fieldDC[0x6C];
    s32 previous;
};

struct Phase {
    void (Controller::*enter)(s32);
    void (Controller::*update)();
    void (Controller::*tick)();
    void (Controller::*end)();
    s32 (Controller::*event)(StateEvent*);
};

struct Save {
    u8 field00[0x29C78];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];
};

struct Player {
    u8 field00[0x68];
    s32 room;
};

} // namespace
#endif

namespace {
struct Interaction {
    s32 command;
    s32 message;
};
} // namespace

enum Transition { Keep = 36 };
static s32 nextState[][CommandCount] = {
    {0, 6, 1, 5, Keep, 1, 1, 1, 1, Keep, Keep, Keep, Keep, Keep},
    {0, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep},
    {Keep, Keep, Keep, 5, 5, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep, 2},
    {Keep, Keep, Keep, 5, 5, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep, 3},
    {Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep},
    {0, Keep, Keep, 5, 5, Keep, Keep, Keep, Keep, 5, 5, 5, 5, 3},
    {0, 6, 6, 5, 5, 6, 6, 6, 6, Keep, Keep, Keep, Keep, Keep},
    {Keep, Keep, Keep, 7, 7, Keep, Keep, Keep, Keep, 7, 7, Keep, 7, 9},
    {Keep, Keep, Keep, 7, 7, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep, 8},
    {Keep, Keep, Keep, 7, 7, Keep, Keep, Keep, Keep, Keep, Keep, Keep, Keep, 9},
};

extern "C" {
extern void* gIconManager;
#ifndef AWL_HOST
extern Phase birdStateTable[];
extern Save* gSaveGame;
extern Player* gSceneController;

s32 HandleAnimalLifecycleEvent(Controller*, StateEvent*, s32);
s32 HandleAnimalPlacementEvent(Controller*, StateEvent*, s32);
void ResetAnimalMovement(void*);
#endif
f32 GetPoultryModelHeight(s32);
#ifdef AWL_HOST
void PlayBirdActionMotion(AnimalModel*, s32, s32, u8, u8);
bool IsBirdInFieldObstacles(Controller*, s32, const Vec*);
#else
void PlayBirdActionMotion(void*, s32, s32, s32, s32);
s32 IsBirdInFieldObstacles(Controller*, s32, const Vec*);
#endif
void SetBirdModelTextureFrame(void*, s32, s32);
#ifndef AWL_HOST
void PlayAnimalSoundInCurrentRoom(u16, s32, const Vec*, s32, s32, u32*, f32);
#endif
void CreateObjectIconForRoom(void*, s32, s32, const Vec*, s32, f32, f32);

void DispatchBirdCommand(Controller* self, s32 command) {
    if (command == NoCommand) {
        return;
    }
#ifdef AWL_HOST
    s32 next = nextState[self->state][command];
#else
    s32 next = nextState[Field<s32>(self, 0xD4)][command];
#endif
    s32 mode;
    switch (command) {
    case 0:
    default:
        mode = 1;
        break;
    case 1:
        mode = 0;
        break;
    case 4:
        mode = 2;
        break;
    case 3:
        mode = 2;
        break;
    case 13:
        mode = 3;
        break;
    case NoCommand:
        mode = 0;
        break;
    case 2:
        mode = 4;
        break;
    case 5:
        mode = 7;
        break;
    case 6:
        mode = 6;
        break;
    case 7:
        mode = 5;
        break;
    case 8:
        mode = 8;
        break;
    case 9:
        mode = 13;
        break;
    case 10:
        mode = 12;
        break;
    case 12:
        mode = 14;
        break;
    case 11:
        mode = 11;
        break;
    }
    if (next != Keep) {
        self->previous = self->state;
        self->state = next;
    }
    (self->*birdStateTable[self->state].enter)(mode);
}

static inline void SetState(Controller* self, s32 state) {
    self->previous = self->state;
    self->state = state;
    (self->*birdStateTable[self->state].enter)(19);
}

s32 DispatchBirdEvent(Controller* self, AnimalMessage* event) {
    if (event->kind == 50) {
        switch (self->state) {
        case 9:
            SetState(self, 3);
            break;
        case 8:
            SetState(self, 2);
            break;
        default:
#ifdef AWL_HOST
            self->previous = self->state;
#else
            self->previous = Field<s32>(self, 0xD4);
#endif
            self->state = 5;
            (self->*birdStateTable[self->state].enter)(19);
            break;
        }
        return 0;
    }
    s32 result = HandleAnimalLifecycleEvent(self, event, self->data->id);
    if (result != 3) {
        return result;
    }
    result = HandleAnimalPlacementEvent(self, event, self->data->id);
    if (result != 3) {
#ifdef AWL_HOST
        ResetAnimalMovement(&self->data->movement);
#else
        ResetAnimalMovement(self->data->movement);
#endif
        if (self->state == 0) {
            SetState(self, 0);
        }
        return result;
    }
    return (self->*birdStateTable[self->state].event)(event);
}

void GetBirdInteraction(Controller* self, Interaction* result) {
#ifdef AWL_HOST
    u8 type = self->data->Sick();
#else
    u8 type = self->data->Type();
#endif
    s32 message = 68;
    if (type) {
        message = 69;
    }
#ifdef AWL_HOST
    if (gSceneController->currentMode == 1 &&
#else
    if (gSceneController->room == 1 &&
#endif
        !gMapWorld->InFarm(gSaveGame->rooms[0], &gSaveGame->positions[0])) {
        result->command = -1;
        result->message = message;
    } else {
        result->command = 6;
        result->message = message;
    }
}

void PlayBirdAction(Controller* self, const Action* action) {
    s32 room;
    void* effects;
    s32 variant = self->data->variant;
    Vec* position;
    u16 sound = action->sound;
    if (variant == 3 && self->data->sex == 1) {
        if (action->sound == 0xDD) {
            sound = 0xDB;
        } else if (action->sound == 0xDE) {
            sound = 0xDC;
        }
    }
    position = &self->position;
    PlayBirdActionMotion(self->model, variant, action->motion,
#ifdef AWL_HOST
                self->data->Sick(),
#else
                reinterpret_cast<Method0<0x20, 8, s32>*>(self->data)->Invoke(),
#endif
                IsBirdInFieldObstacles(self, self->room, position));
    SetBirdModelTextureFrame(self->model, self->data->variant, action->mode);
    PlayAnimalSoundInCurrentRoom(sound, self->room, position, 127, 0, 0, 60.0f);
    room = self->room;
    effects = gIconManager;
    CreateObjectIconForRoom(effects, action->effect, room, position, 1, GetPoultryModelHeight(self->data->variant),
                1.0f);
}

u8 IsBirdBeingCarried(const Controller* self) {
    switch (self->state) {
    case 7:
    case 8:
    case 9:
    case 16:
    case 17:
    case 18:
    case 19:
    case 22:
    case 23:
    case 33:
    case 34:
        return 1;
    default:
        return 0;
    }
}
}
