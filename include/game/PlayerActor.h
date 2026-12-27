#ifndef GAME_PLAYER_ACTOR_H
#define GAME_PLAYER_ACTOR_H

#include "game/EventCharacter.h"
#include "game/PositionedMapObject.h"
#include "game/PlayerStatus.h"
#include "game/SlotDisplay.h"
#include "game/states/ObjectSyosakuState.h"

struct EventTrack;
struct Rucksack;

struct AnimationPlayer {
    EventTrack* track;
    f32 current;
    f32 previous;
    Vec* position;
    Vec* direction;
    ActorModel* model;
};

struct TurnController {
    u32 field00;
    Vec target, direction;
    f32 step;
};

struct ActionState {
    s32 action;
};

struct ActionParams {
    s32 action, expression, direction;
};

struct PlayerActor : PositionedActor, Task, ObjectSyosakuState {
    PlayerActor();
    virtual ~PlayerActor();
    s32 Tick(u32 events);
    s32 BeginUpdate(u32 events);
    s32 EndUpdate(u32 events);
    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);
    s32 Receive(ItemMessage* event);
    void GetTarget(TargetId* result);
    void PlayItemAction(s32 action);
    void PlayTargetItemAction(s32 action);

    ResidentSlot* display;
    ActionState animation;
    AnimationPlayer motion;
    SlotDisplay::Screen overlay;
    Task* task;
    PlayerStatus* status;
    Rucksack* rucksack;
    s32 state, timer;
    f32 targetSpeed, speed;
    Vec stick;
    u8 flag1380;
    u32 events;
    s32 target;
    TargetId targetId;
    f32 yaw, pitch;
    Cast::Path path;
    Vec destination, points[2];
    u8 side;
    TurnController turn;
    GplInstance* primary;
    GplInstance* secondary;
    u8 flag145C;
    Vec start, velocity, point;
    f32 step;
    u8 enabled;
    s32 field148C, field1490;
    f32 duration;
    ActionParams condition;
    s32 milkItem;
    u32 milkCount;
    s32 guideTarget, guidePrevious, guideMode;
    f32 guideDistance, guideAngle;
    s32 message, argument;
    u8 callPending;
    PositionedMapObject linked;
    MapObject object;
};

#endif
