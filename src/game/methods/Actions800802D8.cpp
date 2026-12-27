#include "game/Field.h"
#include "game/FieldActor.h"
#include "game/GameTime.h"
#include "game/MapWorld.h"
#include "game/OrbitCamera.h"
#include "game/Scene.h"

#ifdef AWL_HOST
struct ResidentSlots;
typedef ResidentSlots CharData;
#else
struct CharData;
#endif
struct GplInstance;

#ifdef AWL_HOST
#include "game/EventCharacter.h"
typedef Cast::Model EventModel;
typedef Cast::Path EventPath;
typedef Cast::Actor EventActor;
typedef Cast::Resident EventResident;
typedef Cast::GroupActor EventLivestock;
typedef Cast::SmallActor EventBird;
#else
struct EventModel {
    u8 fields00[0x54];
    u8 motion[0xD0];
    u8 face[0x38];
    bool motionLocked;
};

struct EventPath {
    virtual ~EventPath();
    u8 data[0x6C];
};

struct EventActor : PositionedActor, Task, ListNode<EventActor> {
    s32 id;
    EventModel* model;
    f32 speed;
    s32 item, carried;
    GplInstance* held;
    u32 fieldE8;
    Vec* displayPosition;
    bool flagF0, suppress, ownsModel;
    EventPath path;
    Vec waypoints[8];
    u8 waypointCount;
    Cast::Turn turn;
    s32 state;

    bool UnlockMotion() {
        EventModel* current = model;
        bool locked = current->motionLocked;
        current->motionLocked = false;
        return locked;
    }

    EventModel* RestoreMotionLock(bool locked) {
        EventModel* current = model;
        current->motionLocked = locked;
        return current;
    }
};

struct EventResident : EventActor {
    u8 variant;
};

struct EventLivestock : EventActor {
    s32 kind, group;
    u8 variant, option, clip;
};

struct EventBird : EventActor {
    s32 group;
    u8 option;
};
#endif

extern "C" {
bool IsPointInFieldObstacles(MapWorld*, s32, const Vec*);
void DrawActorDisplay(EventModel*);
void PlayActorStateMotionAtSpeed(EventModel*, s32, s32, s32, s32, f32);
void PlayPlayerActionVariantAtSpeed(EventModel*, s32, s32, s32, s32, s32, f32);
void PlayLivestockStateMotionAtSpeed(EventModel*, s32, s32, s32, f32);
#ifdef AWL_HOST
void PlayBirdStateMotionAtSpeed(EventModel*, s32, s32, s32, s32, f32);
#else
void PlayBirdStateMotionAtSpeed(EventModel*, s32, s32, s32, bool, f32);
#endif
void PlayHorseActionMotionAtSpeed(EventModel*, s32, s32, f32);
void PlayCowActionMotionAtSpeed(EventModel*, s32, s32, s32, f32);
void PlaySheepActionMotionAtSpeed(EventModel*, s32, s32, s32, f32);
void PlayBirdActionMotionAtSpeed(EventModel*, s32, s32, s32, bool, f32);
void PlayActor38ActionMotion(EventModel*, s32, s32);
void PlayActor37DefaultMotionAtSpeed(EventModel*, f32);
void PlayCatActionMotionAtSpeed(EventModel*, s32, s32, f32);
void SetLivestockModelTextureFrame(EventModel*, s32, s32);
void SetBirdModelTextureFrame(EventModel*, s32, s32);
void SetDogModelTextureFrame(EventModel*, s32, s32);
void SetCatModelTextureFrame(EventModel*, s32);
EventModel* FindResidentModelByVariant(CharData*, s32, s32);
u32 GetCurrentWaypointIndex(const EventPath*);
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
void RegisterUpdateTask(UpdateQueue&, UpdateTask*, u32);
void SetMotionSequenceDuration(void*, s32);
void SetMotionSequenceCycleLimit(void*, u32);
extern CharData* gResidentManager;
extern MapWorld* gMapWorldAlias;
extern SceneController* gSceneController;
extern TaskManager* gTasksAlias;

void SetEventActorMotionDuration(EventActor* actor, s32 milliseconds) {
#ifdef AWL_HOST
    SetMotionSequenceDuration(&actor->model->playback, milliseconds);
#else
    SetMotionSequenceDuration(actor->model->motion, milliseconds);
#endif
}

void SetEventActorMotionCycles(EventActor* actor, u32 cycles) {
#ifdef AWL_HOST
    SetMotionSequenceCycleLimit(&actor->model->playback, cycles);
#else
    SetMotionSequenceCycleLimit(actor->model->motion, cycles);
#endif
}

EventModel* SelectEventActorModelVariant(EventActor* actor, s32 variant) {
    EventModel* model = FindResidentModelByVariant(gResidentManager, actor->id, variant);
    actor->model = model;
    return model;
}

EventModel* PlayEventActorStateMotion(EventActor* actor, s32 state, f32 speed) {
    bool locked = actor->UnlockMotion();
    PlayActorStateMotionAtSpeed(actor->model, actor->id, state, actor->item, actor->carried, speed);
    return actor->RestoreMotionLock(locked);
}

EventModel* PlayDefaultEventHorseMotion(EventActor* actor, s32 action, f32 speed) {
    bool locked = actor->UnlockMotion();
    PlayHorseActionMotionAtSpeed(actor->model, action, 0, speed);
    return actor->RestoreMotionLock(locked);
}

EventModel* PlayDefaultEventCatMotion(EventActor* actor, s32 action, f32 speed) {
    bool locked = actor->UnlockMotion();
    PlayCatActionMotionAtSpeed(actor->model, action, 0, speed);
    return actor->RestoreMotionLock(locked);
}

EventModel* PlayEventActor38Motion(EventActor* actor, s32 action) {
    s32 variant;
    switch (actor->id) {
    default:
    case 38:
        variant = 0;
        break;
    case 69:
        variant = 2;
        break;
    case 70:
        variant = 1;
        break;
    }
    bool locked = actor->UnlockMotion();
    PlayActor38ActionMotion(actor->model, action, variant);
    return actor->RestoreMotionLock(locked);
}

EventModel* PlayEventActor37DefaultMotion(EventActor* actor, f32 speed) {
    bool locked = actor->UnlockMotion();
    PlayActor37DefaultMotionAtSpeed(actor->model, speed);
    return actor->RestoreMotionLock(locked);
}

s32 CountRemainingEventActorWaypoints(const EventActor* actor) {
    return actor->waypointCount - GetCurrentWaypointIndex(&actor->path);
}

s32 IsEventActorTurnComplete(const EventActor* actor) {
    if (actor->turn.speed == 0.0f) {
        return 1;
    }
    return actor->turn.angle == actor->turn.rotation.y;
}

EventModel* PlayEventPlayerMotion(EventResident* actor, s32 action, f32 speed) {
    bool locked = actor->UnlockMotion();
    PlayPlayerActionVariantAtSpeed(actor->model, action, 0x35, actor->item, actor->carried,
                                   actor->variant, speed);
    return actor->RestoreMotionLock(locked);
}

EventModel* PlayEventLivestockStateMotion(EventLivestock* actor, s32 state, f32 speed) {
    bool locked = actor->UnlockMotion();
    PlayLivestockStateMotionAtSpeed(actor->model, actor->kind, state, actor->clip, speed);
    return actor->RestoreMotionLock(locked);
}

EventModel* PlayEventHorseMotion(EventLivestock* actor, s32 action, f32 speed) {
    bool locked = actor->UnlockMotion();
    PlayHorseActionMotionAtSpeed(actor->model, action, actor->clip, speed);
    return actor->RestoreMotionLock(locked);
}

EventModel* PlayEventCowMotion(EventLivestock* actor, s32 action, f32 speed) {
    bool locked = actor->UnlockMotion();
    PlayCowActionMotionAtSpeed(actor->model, actor->kind, action, actor->clip, speed);
    return actor->RestoreMotionLock(locked);
}

EventModel* PlayEventSheepAction(EventLivestock* actor, s32 action, f32 speed) {
    bool locked = actor->UnlockMotion();
    PlaySheepActionMotionAtSpeed(actor->model, actor->kind, action, actor->clip, speed);
    return actor->RestoreMotionLock(locked);
}

EventModel* PlayEventBirdStateMotion(EventBird* actor, s32 state, f32 speed) {
    bool locked = actor->UnlockMotion();
    PlayBirdStateMotionAtSpeed(actor->model, actor->group, state, actor->option,
                               IsPointInFieldObstacles(gMapWorldAlias, gSceneController->currentMode,
                                                       &actor->position), speed);
    return actor->RestoreMotionLock(locked);
}

EventModel* PlayEventBirdAction(EventBird* actor, s32 action, f32 speed) {
    bool locked = actor->UnlockMotion();
    PlayBirdActionMotionAtSpeed(actor->model, actor->group, action, actor->option,
                                IsPointInFieldObstacles(gMapWorldAlias, gSceneController->currentMode,
                                                        &actor->position), speed);
    return actor->RestoreMotionLock(locked);
}

EventModel* PlayEventDogStateMotion(EventActor* actor, s32 state, f32 speed) {
    bool locked = actor->UnlockMotion();
    PlayActorStateMotionAtSpeed(actor->model, actor->id, state, 0, 0, speed);
    return actor->RestoreMotionLock(locked);
}

EventModel* PlayEventCatStateMotion(EventActor* actor, s32 state, f32 speed) {
    bool locked = actor->UnlockMotion();
    PlayActorStateMotionAtSpeed(actor->model, actor->id, state, 0, 0, speed);
    return actor->RestoreMotionLock(locked);
}

EventModel* PlayEventCatActionOverride(EventActor* actor, s32 action, f32 speed) {
    bool locked = actor->UnlockMotion();
    PlayCatActionMotionAtSpeed(actor->model, action, 0, speed);
    return actor->RestoreMotionLock(locked);
}

void SetEventLivestockTextureFrame(EventLivestock* actor, s32 frame) {
    SetLivestockModelTextureFrame(actor->model, actor->kind, frame);
}

void SetEventBirdTextureFrame(EventBird* actor, s32 frame) {
    SetBirdModelTextureFrame(actor->model, actor->group, frame);
}

void SetEventDogTextureFrame(EventActor* actor, s32 frame) {
    SetDogModelTextureFrame(actor->model, actor->id, frame);
}

void SetEventCatTextureFrame(EventActor* actor, s32 frame) {
    SetCatModelTextureFrame(actor->model, frame);
}

s32 DrawEventActor(EventActor* actor, u32 events) {
    if (events & 0x400) {
        return 0;
    }
    DrawActorDisplay(actor->model);
    return 0;
}

s32 QueueEventActorIdleUpdate(EventActor* actor) {
    RegisterUpdateTask(*gTasksAlias, actor, actor->id + 0x1000);
    return 0;
}
}

#include "game/ConsoleItem.h"

struct CommandSlots;
struct ClockLabel;
struct Rucksack;

#ifdef AWL_HOST
#include "game/Shortcut.h"
typedef MenuTextBuffer MenuText;
typedef MenuTextLabel Label;
typedef IconElement MenuArrow;
#else
struct MenuText {
    void* vtable;
    u32 capacity;
    u8* data;
};

struct Label : ConsoleElement {
    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);

    Point position, offset;
    f32 depth;
    s32 width, height;
    MenuText text;
    u8 fields30[0x68];
};

struct MenuArrow : ConsoleElement {
    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);

    ConsoleItem item;
    Point position;
    f32 depth;
    s32 frames, speed;
    bool fadeOut, visible, steady;
    DrawTask draw;
    MenuArrow* owner;
};

struct Shortcut;

struct ShortcutDraw : DrawTask {
    Shortcut* owner;
};

struct Shortcut : Task {
    Agc* resource;
    Rucksack* inventory;
    void* skills;
    void* sound;
    ConsoleItem panel;
    MenuArrow previous, next;
    Label categoryName, itemName;
    ConsoleItem empty;
    u8 icons[3][0x250];
    ShortcutDraw draw;
    s32 page;
    s32 cursor[7];
    Point panelAnchor, categoryAnchor, nameAnchor;
    Point currentAnchor, previousAnchor, nextAnchor;
    Point leftAnchor, rightAnchor;
    Point offset;
    s32 selected;
};

#endif

extern "C" {
void AdvanceCommandSlotAnimations(CommandSlots*);
void DrawCommandSlots(CommandSlots*);
MenuText* FormatMenuItemName(MenuText*, s32);
void ConstructConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void SetMenuLabelText(Label*, const u8*);
void CopyMenuLabelText(Label*, MenuText*);
void CenterConsoleLabel(Label*);
void SetMenuLabelColors(Label*, u32, u32);
void UpdateMenuArrowAnimation(MenuArrow*);
void SetClockLabelTime(ClockLabel*, const GameTime*);
const u8* GetMessageText(void*, u32, u32);
void ClearTextBuffer(MenuText*);
void ConstructTemporaryTextBuffer(MenuText*);
void DestroyTemporaryTextBuffer(MenuText*, s16);
extern void* gMessageBank;
extern GameTime* gClockAlias;
extern const u32 labelWhite, labelBlack;

void ConstructDefaultConsoleItem(ConsoleItem* item) {
    ConstructConsoleItem(item, NULL, 0, 0, 0, NULL);
}

#ifndef AWL_HOST
s32 UpdateCommandSlotDisplay(CommandSlots* slots) {
    AdvanceCommandSlotAnimations(slots);
    SetClockLabelTime(&Field<ClockLabel>(slots, 0x1064), gClockAlias);
    DrawCommandSlots(slots);
    return 0;
}
#endif

void UpdateShortcutCategoryName(Shortcut* menu) {
    SetMenuLabelText(&menu->categoryName, GetMessageText(gMessageBank, 0x41, menu->page + 10));
    CenterConsoleLabel(&menu->categoryName);
}

void UpdateShortcutItemName(Shortcut* menu) {
#ifdef AWL_HOST
    TemporaryMenuText name;
#else
    MenuText name;
    ConstructTemporaryTextBuffer(&name);
#endif
    ClearTextBuffer(&menu->itemName.text);
    CopyMenuLabelText(&menu->itemName, FormatMenuItemName(&name, menu->selected));
    CenterConsoleLabel(&menu->itemName);
    SetMenuLabelColors(&menu->itemName, labelWhite, labelBlack);
#ifndef AWL_HOST
    DestroyTemporaryTextBuffer(&name, -1);
#endif
}

void AnimateShortcutArrows(Shortcut* menu) {
    UpdateMenuArrowAnimation(&menu->previous);
    UpdateMenuArrowAnimation(&menu->next);
}

void QueueShortcutDraw(Shortcut* menu) {
    RegisterDrawTask(*gTasksAlias, &menu->draw, 0xC002);
}

Shortcut* SetShortcutArrowHighlights(Shortcut* menu, u32 repeat, u32) {
    if (repeat & 0x40000) {
        menu->previous.steady = true;
        menu->next.steady = false;
        return menu;
    }
    if (repeat & 0x80000) {
        menu->previous.steady = false;
        menu->next.steady = true;
        return menu;
    }
    menu->previous.steady = false;
    menu->next.steady = false;
    return menu;
}

Shortcut* SetShortcutPage(Shortcut* menu, s32 page) {
    menu->page = page;
    if (menu->page < 0) {
        menu->page = 6;
    }
    if (menu->page >= 7) {
        menu->page = 0;
    }
    return menu;
}
}

#include "game/Camera.h"
#include "game/VectorMath.h"

struct RuntimeState;

#ifdef AWL_HOST
#include "game/FieldView.h"
#else
struct ViewSnapshot {
    Vec position, target, rotation, orbit;
    f32 distance;
};

struct FieldView : OrbitView {
    u8 fieldsB4[0x13C - sizeof(OrbitView)];
    ViewSnapshot snapshot;
    bool saved;
};
#endif

extern "C" {
void SetRuntimeCameraPose(RuntimeState*, const Vec*, const Vec*);
void ApplyOrbitCameraProjection(OrbitView*);
MtxPtr GetOrbitCameraView(OrbitView*);
Vec* GetOrbitCameraPosition(OrbitView*);
void SetCameraView(Camera*, MtxPtr);
extern RuntimeState* gRuntimeState;
extern Camera* gCameraAlias;

#ifdef AWL_HOST
s32 ApplyFieldCameraView(FieldView* view) {
#else
s32 ApplyFieldCameraView(OrbitView* view) {
#endif
    Camera* camera = gCameraAlias;
    SetCameraView(camera, GetOrbitCameraView(view));
    ApplyOrbitCameraProjection(view);
    Vec target;
    ComputeOrbitCameraTarget(view, &target);
    RuntimeState* runtime = gRuntimeState;
    SetRuntimeCameraPose(runtime, GetOrbitCameraPosition(view), &target);
    return 0;
}

FieldView* SaveFieldCameraSnapshot(FieldView* view) {
    ViewSnapshot& snapshot = view->snapshot;
    CopyVector(&snapshot.position, &view->settings.position);
    CopyVector(&snapshot.target, &view->settings.target);
    CopyVector(&snapshot.rotation, &view->settings.rotation);
    CopyVector(&snapshot.orbit, &view->orbitRotation);
    snapshot.distance = view->settings.distance;
    view->saved = true;
    return view;
}
}
