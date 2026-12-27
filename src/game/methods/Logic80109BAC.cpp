#include "game/List.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/EventCharacter.h"
#include "game/EventInterpreter.h"
#else
struct ActorRecord : ListNode<ActorRecord> {
    u8 data[0xD0 - sizeof(ListNode<ActorRecord>)];
    s32 id;
    u8* actor;
};

typedef ListNode<ActorRecord> ActorLink;
typedef IntrusiveList<ActorRecord> ActorList;

struct EventActors {
    u8 data[0x62C];
    ActorList list;
};

struct EventController {
    u8 data[0x60];
    EventActors event;
};

static inline ActorRecord* FindActor(EventActors* event, int actor, ActorLink& sentinel) {
    ActorRecord* entry;
    ActorLink* tail;
    s32 id = actor;
    switch (id) {
    case 75:
        id = 39;
        break;
    case 76:
        id = 40;
        break;
    }
    tail = &sentinel;
    for (ActorLink* link = event->list.head.next; link != tail; link = link->next) {
        entry = link->value;
        if (id == entry->id) {
            return entry;
        }
    }
    return NULL;
}
#endif

extern "C" {
extern const s32 lbl_80251B70[3];
extern void* gResidentManager;
#ifdef AWL_HOST
Cast::Model* FindSelectedResidentModel(void*, s32, bool);

void ClearEventActors(EventInterpreter* event) {
    event->DeleteActors();
}

void RemoveTemporaryEventActors(EventInterpreter* event) {
    for (u32 i = 0; i < 3; ++i) {
        delete event->Find(lbl_80251B70[i]);
    }
}

Cast::Model* FindDialogueSpeakerActor(EventManager* controller, s32 id) {
    Cast::Actor* actor = controller->script.Find(id);
    if (actor && actor->model) return actor->model;
    Cast::Model* model = FindSelectedResidentModel(gResidentManager, id, false);
    return model && model->active ? model : NULL;
}
#else
u8* FindSelectedResidentModel(void*, s32, s32);

void ClearEventActors(EventActors* event) {
    ActorList* list = &event->list;
    ActorLink* end = &list->tail;
    ActorLink* link = event->list.head.next;
    while (link != end) {
        ActorRecord* entry = link->value;
        link = link->next;
        delete entry;
    }
}

void RemoveTemporaryEventActors(EventActors* event) {
    ActorLink& end = event->list.tail;
    for (u32 i = 0; i < 3; ++i) {
        delete FindActor(event, lbl_80251B70[i], end);
    }
}

u8* FindDialogueSpeakerActor(EventController* controller, s32 id) {
    ActorRecord* entry = FindActor(&controller->event, id, controller->event.list.tail);
    u8* actor = entry == NULL ? NULL : entry->actor;
    if (actor == NULL) {
        actor = FindSelectedResidentModel(gResidentManager, id, 0);
        if (!actor[0xC]) {
            actor = NULL;
        }
    }
    return actor;
}
#endif

extern u32 pendingEventMinutes;
extern const u32 lbl_8034AFC8;
void UpdateWeather(Weather*, u32);

void ProcessPendingEventMinutes() {
    bool running;
    TaskManager* tasks;
    GameTime* time = gClock;
    GameClock* clock = static_cast<GameClock*>(time);
    tasks = gTasks;
    running = clock->running;
    if (time->RoundUpMinute()) {
        --pendingEventMinutes;
    }
    clock->running = true;
    while (pendingEventMinutes != 0) {
        u32 events = GetFrameEvents();
        events |= lbl_8034AFC8;
        tasks->BeginUpdate(events);
        tasks->Update(events);
        tasks->EndUpdate(events);
        tasks->UpdateQueue::Clear();
        tasks->DrawQueue::Clear();
        time->AddMinutes(1);
        UpdateWeather(gWeather, events);
        --pendingEventMinutes;
    }
    clock->running = running;
    SetFrameCallback(NULL);
}
}
