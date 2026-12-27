#ifndef GAME_EVENT_CHARACTER_H
#define GAME_EVENT_CHARACTER_H

#include "game/DisplayObject.h"
#include "game/FieldActor.h"
#include "game/OrbitCamera.h"
#include "game/State.h"
#ifdef AWL_HOST
#include "game/Memory.h"
#include "game/ResidentSlot.h"

struct PathCursor;
#endif

namespace Cast {
struct Binding {
    u8 fields[0xC];
    Vec* position;
    Vec* rotation;
};

#ifdef AWL_HOST
typedef ResidentSlot Model;
#else
struct Model {
    void PlayClip(s32 clip, s32 variant);
    virtual void Release();
    virtual void Update();
    virtual bool Visible(Vec*, Vec*, const Vec&, const Vec&, f32);
    s32 field04;
    s32 variant;
    u8 active;
    u8 fields0D[0x58 - 0xD];
    s32 field58;
    u8 fields5C[0x90 - 0x5C];
    Binding* binding;
    u8 fields94[0x15C - 0x94];
    bool locked;
};
#endif

struct Path {
    Path();
    virtual ~Path();
    void Reset();
    void Begin(void*, u8, f32);
    void SetPosition(Vec*);
    void Advance(s32);
    Vec* Position();
    Vec* Rotation();
    bool Finished();
#ifdef AWL_HOST
    Vec* points;
    u32 count;
    f32 speed;
    Vec position;
    PathCursor* cursor;
    u8 storage[0x40];
    s32 room;
    Vec roomPosition;
#else
    u8 fields[0x6C];
#endif
};

inline Turn::Turn() : angle(0.0f), speed(0.0f) {}

struct Actor : PositionedActor, Task, ListNode<Actor> {
    Actor(s32);
    virtual ~Actor();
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
    virtual f32 Speed() const;
    virtual void SetMotion(s32);
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
    virtual s32 Receive(ItemMessage*);
#ifdef AWL_HOST
    static void* operator new(size_t, const char* file, s32 line) throw();
#endif
    static void operator delete(void* object);

    s32 id;
    Model* model;
    f32 speed;
    s32 item;
    s32 carried;
    GplInstance* held;
#ifdef AWL_HOST
    ActorModel* heldModel;
#else
    u32 heldModel;
#endif
    Vec* displayPosition;
    bool flagF0, suppress, ownsModel;
    u8 fieldF3;
    Path path;
    Vec pathData[8];
    u8 waypointCount;
    Turn turn;
    s32 state;

    f32 HorizontalDistance(const Vec* point) const;
    f32 Bearing(const Vec* point) const;
    void SetItem(s32 item);
    void PlayAnimation(s32 clip);

    void Init();
    s32 BeginInit(u32 events);
    s32 TickInit(u32 events);
    s32 EndInit(u32 events);
    void Idle();
    s32 BeginIdle(u32 events);
    s32 TickIdle(u32 events);
    s32 EndIdle(u32 events);
    void BeginPath();
    s32 FollowPath(u32 events);
    s32 EndPath(u32 events);
    s32 FinishPath(u32 events);
    void StartTurn();
    s32 UpdateTurn(u32 events);
    s32 EndTurn(u32 events);
    s32 FinishTurn(u32 events);
    void StartClip();
    s32 UpdateClip(u32 events);
    s32 EndClip(u32 events);
    s32 FinishClip(u32 events);

    void Enter(s32 next);
    s32 ClipCategory();

#ifdef AWL_HOST
    bool UnlockMotion() {
        bool previous = model->locked;
        model->locked = false;
        return previous;
    }

    Model* RestoreMotionLock(bool locked) {
        model->locked = locked;
        return model;
    }
#endif

    void PlayMovement(s32 clip, f32 rate) {
        bool enabled = true;
        if (!suppress) {
            Play(clip, rate);
            if (clip == 0) {
                enabled = false;
            }
        }
        model->locked = enabled;
    }

    void ReleaseModel() {
        if (ownsModel) {
            ownsModel = false;
            model->Release();
        }
    }
};

struct Resident : Actor {
    Resident(s32 id, u8 variant);
    virtual ~Resident();
    virtual void PlayPlayer(s32, f32);
    u8 variant;
};

struct GroupActor : Actor {
    GroupActor(s32 id, s32 kind, u8 variant, s32 group, u8 option, u8 clip);
    virtual ~GroupActor();
    virtual s32 Kind();
    virtual void Play(s32, f32);
    virtual void PlayKind27(s32, f32);
    virtual void PlayActor(s32, f32);
    virtual void PlayGroup(s32, f32);
    virtual f32 Speed() const;
    virtual void SetMotion(s32);
    s32 kind, group;
    u8 variant, option, clip;
};

struct SmallActor : Actor {
    SmallActor(s32 id, s32 group, u8 option);
    virtual ~SmallActor();
    virtual s32 GroupId();
    virtual void Play(s32, f32);
    virtual void PlayVariant(s32, f32);
    virtual f32 Speed() const;
    virtual void SetMotion(s32);
    s32 group;
    u8 option;
};

struct Visitor : Actor {
    Visitor(s32 id);
    virtual ~Visitor();
    virtual void Play(s32, f32);
    virtual void PlayLargeAnimal(s32, f32);
    virtual void SetMotion(s32);
};

struct Extra : Actor {
    Extra(s32 id);
    virtual ~Extra();
    virtual void Play(s32, f32);
    virtual void PlaySmallAnimal(s32, f32);
    virtual void SetMotion(s32);
};

typedef StateEntry<Actor, 4, void (Actor::*)(), s32 (Actor::*)(u32)> ActorState;
} // namespace Cast

#endif
