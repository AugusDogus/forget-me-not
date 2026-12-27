#include "game/BirdActions.h"
#include "game/MapWorld.h"
#include "game/Field.h"
#include "game/State.h"
#include "game/Virtual.h"

using namespace BirdActions;

namespace {
struct Animal {
    s32 kind;
    s32 variant;
    s32 id;
    s32 field0C;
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
    Animal* animal;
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
extern Phase birdStateTable[];
extern void* gIconManager;
extern Save* gSaveGame;
extern Player* gSceneController;

s32 HandleAnimalLifecycleEvent(Controller*, StateEvent*, s32);
s32 HandleAnimalPlacementEvent(Controller*, StateEvent*, s32);
void ResetAnimalMovement(void*);
f32 GetPoultryModelHeight(s32);
void PlayBirdActionMotion(void*, s32, s32, s32, s32);
void SetBirdModelTextureFrame(void*, s32, s32);
void PlayAnimalSoundInCurrentRoom(u16, s32, const Vec*, s32, s32, s32, f32);
s32 IsBirdInFieldObstacles(Controller*, s32, const Vec*);
void CreateObjectIconForRoom(void*, s32, s32, const Vec*, s32, f32, f32);

void DispatchBirdCommand(Controller* self, s32 command) {
    if (command == NoCommand) {
        return;
    }
    s32 next = nextState[Field<s32>(self, 0xD4)][command];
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

s32 DispatchBirdEvent(Controller* self, StateEvent* event) {
    if (event->kind == 50) {
        switch (self->state) {
        case 9:
            SetState(self, 3);
            break;
        case 8:
            SetState(self, 2);
            break;
        default:
            self->previous = Field<s32>(self, 0xD4);
            self->state = 5;
            (self->*birdStateTable[self->state].enter)(19);
            break;
        }
        return 0;
    }
    s32 result = HandleAnimalLifecycleEvent(self, event, self->animal->id);
    if (result != 3) {
        return result;
    }
    result = HandleAnimalPlacementEvent(self, event, self->animal->id);
    if (result != 3) {
        ResetAnimalMovement(self->animal->movement);
        if (self->state == 0) {
            SetState(self, 0);
        }
        return result;
    }
    return (self->*birdStateTable[self->state].event)(event);
}

void GetBirdInteraction(Controller* self, Interaction* result) {
    u8 type = self->animal->Type();
    s32 message = 68;
    if (type) {
        message = 69;
    }
    if (gSceneController->room == 1 &&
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
    s32 variant = self->animal->variant;
    Vec* position;
    u16 sound = action->sound;
    if (variant == 3 && self->animal->field0C == 1) {
        if (action->sound == 0xDD) {
            sound = 0xDB;
        } else if (action->sound == 0xDE) {
            sound = 0xDC;
        }
    }
    position = &self->position;
    PlayBirdActionMotion(self->model, variant, action->motion,
                reinterpret_cast<Method0<0x20, 8, s32>*>(self->animal)->Invoke(),
                IsBirdInFieldObstacles(self, self->room, position));
    SetBirdModelTextureFrame(self->model, self->animal->variant, action->mode);
    PlayAnimalSoundInCurrentRoom(sound, self->room, position, 127, 0, 0, 60.0f);
    room = self->room;
    effects = gIconManager;
    CreateObjectIconForRoom(effects, action->effect, room, position, 1, GetPoultryModelHeight(self->animal->variant),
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
