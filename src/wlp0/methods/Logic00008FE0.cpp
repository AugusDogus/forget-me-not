#include "game/Field.h"
#include "game/Task.h"
#include "game/Virtual.h"
#include "wlp0/states/SceneDrink.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/RoomObjects.h"
#include "game/RoomPiece.h"
#include "game/SoundPlayback.h"
#include "sdk/boot.h"
#include "wlp0/MiniCostume.h"
#include "wlp0/MiniScene.h"

extern "C" {
u16 PopSoundArchiveGroup(void*);
bool TryStartEventById(EventManager*, s32, s32, s32);
s32 UpdateDrinkScene(SceneDrink*, StateEvent*);
}

SceneDrink::~SceneDrink() {
    PopSoundArchiveGroup(AwlGetSoundArchives(gSoundManager));
    AwlDestroyWorldEffects(effects);
    delete pieces;
    delete room;
    delete actors[0];
    delete actors[1];
    delete host;
    delete camera;
    delete timer;
    delete wait;
    delete overlay;
    TryStartEventById(gEventManager, 0x18A, 0, 0);
}

s32 SceneDrink::Leave() { return UpdateDrinkScene(this, NULL); }
#else
struct DrinkSceneBase : VirtualPrefix<0x14> {
    virtual ~DrinkSceneBase() {}
    virtual s32 Update(StateEvent* event);
    virtual void fn_1_401C();
    virtual void fn_1_4020();
};

struct DrinkCameraBase : VirtualPrefix<0xB4>, Task {
    virtual ~DrinkCameraBase();
    s32 BeginUpdate(u32);
};

struct DrinkCamera : DrinkCameraBase {
    ~DrinkCamera();
    u8 data[0xFC];
};

struct DrinkScene : DrinkSceneBase {
    ~DrinkScene();
    s32 Update(StateEvent* event);
    s32 state;
    s32 step;
    s32 opponent;
    Polymorphic<0x10>* player;
    Polymorphic<0x10>* partner;
    Polymorphic<0x10>* host;
    Task* extra;
    Task* room;
    Task* timer;
    Task* wait;
    Task* overlay;
    DrinkCamera* camera;
};

extern "C" {
extern void* gSoundManager;
extern void* gEffectManager;
extern void* gEventManager;
extern Polymorphic<0x28>* gRoomObjects;
void PopSoundArchiveGroup(void*);
void DestroyEffectManager(void*, s32);
void TryStartEventById(void*, s32, s32, s32);
}

DrinkScene::~DrinkScene() {
    PopSoundArchiveGroup(Field<void*>(gSoundManager, 0x50));
    DestroyEffectManager(gEffectManager, 1);
    delete gRoomObjects;
    delete room;
    delete player;
    delete partner;
    delete host;
    delete camera;
    delete timer;
    delete wait;
    delete overlay;
    TryStartEventById(gEventManager, 0x18A, 0, 0);
}
#endif

extern "C" {
void PollDrinkMusicReady(SceneDrink*);
void AfterDrinkSceneEvent(SceneDrink*);
s32 DispatchDrinkSceneEvent(SceneDrink*, StateEvent*);

s32 UpdateDrinkScene(SceneDrink* self, StateEvent* event) {
    PollDrinkMusicReady(self);
    return DispatchDrinkSceneEvent(self, event);
}

s32 DispatchDrinkSceneEvent(SceneDrink* self, StateEvent* event) {
    s32 result = (self->*sceneDrinkTable[self->state].handlers[0])(event);
    AfterDrinkSceneEvent(self);
    return result;
}
}
