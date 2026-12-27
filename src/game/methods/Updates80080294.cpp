#include "game/FieldActor.h"
#include "game/Scene.h"
#include "game/ScreenFade.h"
#ifdef AWL_HOST
#include "game/EventCharacter.h"
#include "game/EventInterpreter.h"
#include "game/SaveGame.h"
#endif

struct MapChangeRecord;
struct MapChangePointStorage {
    const MapChangeRecord* record;
    s32 index;
};

struct ActorModel;
struct GplInstance;
struct ResidentChildModelStorage;

#ifdef AWL_HOST
typedef Cast::Actor EventActor;
typedef Cast::Model ActorDisplay;
typedef ResidentPlayback ActorAnimation;
#else
struct ActorAnimation {
    u8 data[0xCC];
    ResidentChildModelStorage* childStorage;
};

struct ActorFace {
    u8 field00[0xC];
    void* animation;
    u8 field10[0x28];
};

struct ActorDisplay {
    u8 field00[0x14];
    ActorModel* model;
    u8 field18[0x54 - 0x18];
    ActorAnimation animation;
    ActorFace face;
    bool enabled;
};

struct EventActor : PositionedActor, Task, ListNode<EventActor> {
    virtual ~EventActor();
    virtual s32 Kind();
    virtual s32 GroupId();
    virtual void Play(s32, f32);
    virtual void PlayPlayer(s32, f32);
    virtual void PlayKind27(s32, f32);
    virtual void PlayActor(s32, f32);
    virtual void PlayGroup(s32, f32);
    virtual void PlayVariant(s32, f32);
    virtual void PlayLargeAnimal(s32, f32);
    virtual void PlaySmallAnimal(s32, f32);
    virtual void PlayGroup17(s32, f32);
    virtual void PlayGroup16(s32, f32);
    virtual void PlayClip(s32);

    s32 id;
    ActorDisplay* display;
    f32 speed;
    s32 item;
    s32 attachedActor;
    GplInstance* heldItem;
    ActorModel* heldModel;
    Vec* displayPosition;
    bool flagF0;
    bool suppress;
};

struct EventInterpreter {
    u8 field00[0x52C];
    s32 running;
    u8 field530[0x620 - 0x530];
    s32 pending;

    bool Idle() const {
        return pending == -1 && running == 0;
    }
};

struct EventManager : Task {
    u8 field4C[0x60 - 0x4C];
    EventInterpreter script;
};
#endif

struct EffectManager;
struct MapSoundListener;
struct SoundSystem;

extern "C" {
void ConstructMapChangePoint(MapChangePointStorage*, s32);
s32 GetMapChangeRoom(const MapChangePointStorage*);
void SetActorDisplayHeldModel(ActorDisplay*, ActorModel*);
void SetEventActorItemModel(EventActor*, s32);
void SetEventActorAttachment(EventActor*, s32, ActorModel*);
#ifdef AWL_HOST
bool StartDoorSwing(DoorActor*, bool, f32, f32);
#else
s32 StartDoorSwing(DoorActor*, bool, f32, f32);
#endif
void CreateWorldEffect(EffectManager*, s32, const Vec*, const Vec*, Vec*, Vec*, f32);
f32 WrapAngleRadians(f32);
void PlayPositionalSoundEffect(SoundSystem*, s32, const Vec*, s32, s32, u32*, f32);
void FadeMapSoundsToRoom(MapSoundListener*, s32);
void ClearMotionChildAttachment(ActorAnimation*);
void StartScreenFadeBetweenColors(ScreenFade*, GXColor, GXColor, f32, bool, bool);
extern MapSoundListener* gMapSoundListener;
extern ScreenFade* gScreenEffectsAlias;
extern EventManager* gEventManager;
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern SoundSystem* gSoundManager;
extern SceneController* gSceneController;
extern EffectManager* gEffectManager;
extern const GXColor lbl_8034A768;
extern const GXColor lbl_8034CD98;

static inline void AttachEventActor(EventActor* actor, s32 id, ActorModel* model) {
    SetEventActorItemModel(actor, 0);
    SetEventActorAttachment(actor, id, model);
    if (!actor->heldModel) {
#ifdef AWL_HOST
        ClearMotionChildAttachment(&actor->model->playback);
#else
        ClearMotionChildAttachment(&actor->display->animation);
#endif
        actor->Play(0, 1.0f);
    } else {
#ifdef AWL_HOST
        SetActorDisplayHeldModel(actor->model, actor->heldModel);
#else
        SetActorDisplayHeldModel(actor->display, actor->heldModel);
#endif
    }
}

void SetCarriedEventActor(EventActor* actor, EventActor* carried) {
    if (!carried) {
        AttachEventActor(actor, 0, NULL);
        return;
    }
#ifdef AWL_HOST
    AttachEventActor(actor, carried->ActorId::id, carried->model->resources.model);
#else
    AttachEventActor(actor, carried->ActorId::id, carried->display->model);
#endif
    carried->displayPosition = &actor->position;
}

f32 WrapEventActorBearing(f32 angle) {
    return WrapAngleRadians(angle);
}

void SpawnAnimalMedicineEffect(void*, s32 room, const Vec* position, const Vec* facing) {
    if (gEventManager->script.Idle() && room == gSceneController->currentMode) {
        switch (gSceneController->currentScene) {
        case 28:
        case 29:
        case 30:
        case 39:
            break;
        default:
            PlayPositionalSoundEffect(gSoundManager, 0xD8, position, 0x7F, 0, 0, 60.0f);
        }
    }
    CreateWorldEffect(gEffectManager, 0x11, position, facing, NULL, NULL, 0.0f);
}

void OverrideEventActorMotion(EventActor* actor, s32 clip, bool suppress) {
#ifdef AWL_HOST
    actor->model->locked = true;
#else
    actor->display->enabled = true;
#endif
    actor->suppress = suppress;
    if (clip >= 0) {
        actor->PlayClip(clip);
    }
}

#ifdef AWL_HOST
enum FeedFlagOffset { PetFoodAvailable, CalfFeedQueued };

static inline bool& FeedFlag(FeedFlagOffset flag) {
    return flag == PetFoodAvailable ? gSaveGame->petFoodAvailable : gSaveGame->calfFeedPending;
}
#else
enum FeedFlagOffset {
    PetFoodAvailable = 0x299AA,
    CalfFeedQueued = 0x299B0
};

static inline u8& FeedFlag(FeedFlagOffset flag) {
    return gSaveGame[flag];
}
#endif

void GetPetFoodTarget(FieldActor<78>*, TargetId* target) {
    s32 index = 0x41;
    if (!FeedFlag(PetFoodAvailable)) {
        index = 0x40;
    }
    target->kind = 0x2F;
    target->index = index;
}

void MarkPetFoodAvailable() {
    FeedFlag(PetFoodAvailable) = 1;
}

void ClearPetFoodAvailability() {
    FeedFlag(PetFoodAvailable) = 0;
}

void GetCalfFeedTarget(FieldActor<79>*, TargetId* target) {
    s32 index = 0x43;
    if (!FeedFlag(CalfFeedQueued)) {
        index = 0x42;
    }
    target->kind = 0x30;
    target->index = index;
}

void QueueCalfFeed() {
    FeedFlag(CalfFeedQueued) = 1;
}

s32 BeginDoorTransition(DoorActor* door) {
    MapChangePointStorage point;
    MapChangePointStorage destination;
    ConstructMapChangePoint(&point, door->pointIndex);
    StartScreenFadeBetweenColors(gScreenEffectsAlias, lbl_8034CD98, lbl_8034A768, 0.8f, true, false);
    ConstructMapChangePoint(&destination, door->pointIndex);
    s32 room = GetMapChangeRoom(&destination);
    if (room != 0) {
        FadeMapSoundsToRoom(gMapSoundListener, room);
    }
    return StartDoorSwing(door, true, 1.5707964f, 1.0f);
}
}
