#ifndef GAME_EVENT_INTERPRETER_H
#define GAME_EVENT_INTERPRETER_H

#include "game/OrbitCamera.h"
#include "game/ResourceArchive.h"
#include "game/ScriptState.h"

namespace Cast {
struct Actor;
}
struct GplInstance;

struct CameraTask : Task, OrbitCamera {
    Vec up;
    Mtx view;
    u32 drawPriority;

    CameraTask();
    virtual ~CameraTask();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
};

struct EventInterpreter : ScriptTask {
    s32 message;
    s32 reply;
    GplInstance* models[5];
    s32 actorCount;
    CameraTask view;
    s32 pending;
    s32 parameter;
    bool drawOverlay;
    IntrusiveList<Cast::Actor> actors;
    BitMask<9> hidden;
    bool soundLoaded;
    u8 soundBuffer[0x4480 - 0x680] __attribute__((aligned(32)));

    EventInterpreter();
    virtual ~EventInterpreter();
    virtual s32 Execute(s32 command);
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);

    bool Idle() const { return pending == -1 && status == 0; }
    Cast::Actor* Find(s32 id, const ListNode<Cast::Actor>* limit = NULL) const;
    void DeleteActors();
    void Reset();
};

struct EventManager;
extern "C" EventManager* gEventManager;

struct EventManager : Task, Singleton<EventManager, &gEventManager> {
    EventManager();
    virtual ~EventManager();
    virtual s32 BeginUpdate(u32 events);
    void Unload();

    u8 field4D[0x13];
    EventInterpreter script;
    u32 chapter;
    ResourceArchive common;
    ResourceArchive events;
    u8* buffer;
    u8* conditions;
    ResourceArchive dialogue;
    s32 eventId;
    s32 type;
    s32 first;
    s32 second;
    s32 state;
    bool paused;
};

#endif
