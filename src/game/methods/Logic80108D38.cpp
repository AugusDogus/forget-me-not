#include "game/Camera.h"
#include "game/DisplayObject.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Memory.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/EventCharacter.h"
#include "game/EventInterpreter.h"
#include "game/List.inl"
#include "game/SaveGame.h"
#include "sdk/pets.h"

typedef EventInterpreter EventScene;
typedef Cast::Actor EventActor;
typedef SaveGame EventSave;
typedef PlayerStatus PlayerSave;
#else
struct EventScene;
struct EventActor;

struct PlayerSave {
    s32 field11CC4, field11CC8;
};

struct EventSave {
    u8 fields00[0x11CC4];
    PlayerSave player;
    u8 fields11CCC[0x27E60 - 0x11CCC];
    u8 animals[0x29C78 - 0x27E60];
    Vec positions[65];
    Vec headings[65];
};
#endif

extern "C" {
#ifndef AWL_HOST
extern EventSave* gSaveGame;
extern u8 lbl_802F320C[];
void* AllocateRingBufferSlot(void*, const char*, s32);
#endif
MtxPtr GetCameraView(Camera*);
void ResetEventScene(EventScene*);
s32 GetEmptyLivestockSlotId(void*, u32);
s32 GetEmptyBirdSlotId(void*, u32);
void QueueLivestockPalette(s32, s32, s32, s32, s32);
void LoadPendingLivestockPalettes();
EventActor* FindEventSceneActor(EventScene*, s32);
EventActor* RegisterEventActor(EventScene*, s32, EventActor*);
}

#ifndef AWL_HOST
struct ActorObject {
    u8 base[0x10];
    virtual ~ActorObject();
    u8 fields14[0x70 - 0x14];
};

struct EventActor : ActorObject, Task, ListNode<EventActor> {
    EventActor(s32, s32);
    virtual ~EventActor();
    virtual s32 BeginUpdate(u32 events);
    s32 id;

    static void* operator new(size_t, const char* file, s32 line) {
        return AllocateRingBufferSlot(lbl_802F320C, file, line);
    }
};

struct BarnActor : EventActor {
    BarnActor(s32, s32, s32, s32, s32, s32, s32);
};

struct CoopActor : EventActor {
    CoopActor(s32, s32, s32, s32);
};

struct ScriptData {
    virtual ~ScriptData();
    virtual s32 Execute(s32 command) = 0;
    u8 data[0x4DC - 4];
};

struct ScriptTask : ScriptData, Task {
    virtual ~ScriptTask();
    u8 fields528[0x10];
};

struct SceneController {
    virtual ~SceneController();
    u8 fields[0x62C - 0x550 - 4];
};

struct EventMask : BitMask<3> {
    virtual ~EventMask() {}
};

struct EventScene : ScriptTask {
    virtual ~EventScene();
    virtual s32 Execute(s32 command);
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);

    GplInstance* models[5];
    u32 field54C;
    SceneController controller;
    IntrusiveList<EventActor> actors;
    EventMask mask;

    static s32 ActorId(const EventActor* actor) {
        return actor->id;
    }

    static void MapId(s32& id) {
        switch (id) {
        case 75:
            id = 39;
            break;
        case 76:
            id = 40;
            break;
        }
    }

    EventActor* Find(const s32& actorId, ListNode<EventActor>* limit) {
        ListNode<EventActor>* end;
        s32 id = actorId;
        MapId(id);
        end = limit;
        for (ListNode<EventActor>* node = actors.head.next; node != end; node = node->next) {
            s32 currentId = node->value->id;
            if (id == currentId) {
                return node->value;
            }
        }
        return NULL;
    }

    // The standalone lookup uses the actor accessor. The inlined searches read the ID directly.
    EventActor* Find(const s32& actorId) {
        ListNode<EventActor>* end;
        s32 id = actorId;
        MapId(id);
        end = &actors.tail;
        for (ListNode<EventActor>* node = actors.head.next; node != end; node = node->next) {
            s32 currentId = ActorId(node->value);
            if (id == currentId) {
                return node->value;
            }
        }
        return NULL;
    }
};

EventScene::~EventScene() {
    ResetEventScene(this);
    for (u32 i = 0; i < 5; ++i) {
        ReleaseDisplayObject(&models[i]);
    }
}
#endif

extern "C" s32 DrawEventSceneModels(EventScene* self, u32 events) {
    MtxPtr view = GetCameraView(gCamera);
    for (u32 i = 0; i < 5; ++i) {
        if (!IsEmpty(self->models[i])) {
            self->models[i]->Draw(view, 0);
        }
    }
    return 0;
}

extern "C" bool IsActorControlledByEvent(EventScene* self, s32 id) {
#ifdef AWL_HOST
    bool set = self->hidden.Get(id) != 0;
#else
    bool set = self->mask.Get(id) != 0;
#endif
    if (set) {
        return true;
    }
    EventActor* actor = FindEventSceneActor(self, id);
    if (actor == NULL) {
        return false;
    } else {
        return actor->ScheduledTask::owner != NULL;
    }
}

extern "C" EventActor* FindEventSceneActor(EventScene* self, s32 id) {
    return self->Find(id);
}

extern "C" EventActor* CreateEventBarnActor(EventScene* self, s32 kind) {
    void* animals = &gSaveGame->animals;
    ListNode<EventActor>* end = &self->actors.tail;
    s32 id;
    for (u32 i = 0; i < 8; ++i) {
        id = GetEmptyLivestockSlotId(animals, i);
        if (id != -1 && !self->Find(id, end)) {
            QueueLivestockPalette(id - 49, kind, 0, 2, 0);
            LoadPendingLivestockPalettes();
#ifdef AWL_HOST
            EventActor* actor = new ("Event.cpp", 839) Cast::GroupActor(id, kind, 0, 2, 0, 0);
            if (!actor) return NULL;
#else
            EventActor* actor = new ("Event.cpp", 839) BarnActor(1, id, kind, 0, 2, 0, 0);
#endif
            RegisterEventActor(self, id, actor);
            return actor;
        }
    }
    return NULL;
}

extern "C" EventActor* CreateEventCoopActor(EventScene* self, s32 kind) {
    void* animals = &gSaveGame->animals;
    ListNode<EventActor>* end = &self->actors.tail;
    s32 id;
    for (u32 i = 0; i < 7; ++i) {
        id = GetEmptyBirdSlotId(animals, i);
        if (id != -1 && !self->Find(id, end)) {
#ifdef AWL_HOST
            EventActor* actor = new ("Event.cpp", 870) Cast::SmallActor(id, kind, 0);
            if (!actor) return NULL;
#else
            EventActor* actor = new ("Event.cpp", 870) CoopActor(1, id, kind, 0);
#endif
            RegisterEventActor(self, id, actor);
            return actor;
        }
    }
    return NULL;
}

extern "C" EventActor* GetOrCreateEventActor(EventScene* self, s32 id) {
    EventActor* actor = self->Find(id, &self->actors.tail);
    if (!actor) {
        actor = RegisterEventActor(self, id, NULL);
    }
    return actor;
}

extern "C" void RemoveEventActor(EventScene* self, s32 id) {
    delete self->Find(id, &self->actors.tail);
}

#ifndef AWL_HOST
struct EventPlayer : EventActor {
    EventPlayer(s32, s32, s32);
};

struct EventPet : EventActor {
    EventPet(s32, s32);
};

struct EventCompanion : EventActor {
    EventCompanion(s32, s32);
};

struct AnimalRecord {
    s32 kind, variant;
    u8 fields[0x18];
    virtual s32 Appearance();
    virtual s32 Sex();
};

struct SceneContext {
    u8 fields[0x4564];
    s32 room;
    s32 field4568;
    s32 event;
};
#endif

extern "C" {
#ifndef AWL_HOST
extern SceneContext* gEventManager;
extern void* gRuntimeState;
#endif
bool IsBarnActorId(s32);
bool IsCoopActorId(s32);
bool IsStandardCharacterId(s32);
bool IsPetActorId(s32);
bool IsCompanionActorId(s32);
bool IsAdditionalEventCharacterId(s32);
void EnableEventActor(EventActor*);
void SetEventActorPosition(EventActor*, const Vec&);
void SetEventActorDirection(EventActor*, const Vec&);
void OverrideEventActorMotion(EventActor*, s32, s32);
void SetEventActorItemModel(EventActor*, s32);
#ifdef AWL_HOST
void SetEventActorAttachment(EventActor*, s32, ActorModel*);
#else
void SetEventActorAttachment(EventActor*, s32, s32);
#endif
bool IsSheepWoolReady(AnimalRecord*);
bool HasPartialSheepWool(AnimalRecord*);
s32 ShouldUseCowCalvingModel(AnimalRecord*);
AnimalRecord* FindBirdRecordById(void*, s32, s32);
AnimalRecord* FindLivestockRecordById(void*, s32, s32);
AnimalRecord* FindHorseRecordById(void*, s32);
AnimalRecord* FindCowRecordById(void*, s32);
bool UsesLowInteractionCamera(s32, u32);
}

static inline s32 PositionIndex(s32 id) {
    switch (id) {
    case 75:
        return 39;
    case 76:
        return 40;
    default:
        return id;
    }
}

#ifdef AWL_HOST
EventActor* EventInterpreter::Find(s32 id, const ListNode<EventActor>* limit) const {
    if (!limit) limit = &actors.tail;
    const s32 index = PositionIndex(id);
    for (const ListNode<EventActor>* node = actors.head.next; node != limit; node = node->next) {
        if (node->value->id == index) return node->value;
    }
    return NULL;
}
#endif

extern "C" EventActor* RegisterEventActor(EventScene* self, s32 id, EventActor* actor) {
    void* coop;
    PlayerSave* data;
    ListNode<EventActor>* node = self->actors.head.next;
    bool special = false;
    for (; node != &self->actors.tail; node = node->next) {
        EventActor* current = node->value;
        if (id == current->id) {
            return current;
        }
        if (id < current->id) {
            break;
        }
    }
    EventSave* save = gSaveGame;
    if (!actor) {
        if (id == 0) {
            s32 event;
            s32 variant = 0;
#ifdef AWL_HOST
            if (gEventManager->eventId == 403) {
                special = true;
                event = gEventManager->first;
#else
            if (gEventManager->room == 403) {
                special = true;
                event = gEventManager->event;
#endif
                if (UsesLowInteractionCamera(event, gClock->Chapter())) {
                    variant = 1;
                }
            }
#ifdef AWL_HOST
            // The leading 1 in the original calls was the CodeWarrior
            // complete-object constructor flag for a virtual base.
            actor = new ("Event.cpp", 676) Cast::Resident(id, variant);
#else
            actor = new ("Event.cpp", 676) EventPlayer(1, id, variant);
#endif
        } else if (IsStandardCharacterId(id) || IsAdditionalEventCharacterId(id) || id == 37) {
#ifdef AWL_HOST
            actor = new ("Event.cpp", 680) Cast::Actor(id);
            if (gEventManager->eventId == 403) {
#else
            actor = new ("Event.cpp", 680) EventActor(1, id);
            if (gEventManager->room == 403) {
#endif
                special = true;
            }
        } else if (IsBarnActorId(id)) {
            s32 kind, sex, age, variant, appearance;
            AnimalRecord* animal;
            void* animals = &save->animals;
            animal = FindCowRecordById(animals, id);
            if (animal) {
                kind = animal->kind;
#ifdef AWL_HOST
                sex = animal->State();
#else
                sex = animal->Sex();
#endif
                age = 2;
                variant = ShouldUseCowCalvingModel(animal);
#ifdef AWL_HOST
                appearance = animal->Sick();
#else
                appearance = animal->Appearance();
#endif
            } else if (AnimalRecord* other = FindHorseRecordById(animals, id)) {
                kind = other->kind;
#ifdef AWL_HOST
                sex = other->State();
#else
                sex = other->Sex();
#endif
                age = 2;
                variant = 0;
#ifdef AWL_HOST
                appearance = other->Sick();
#else
                appearance = other->Appearance();
#endif
            } else {
                AnimalRecord* young = FindLivestockRecordById(animals, 24, id);
                if (!young) {
                    young = FindLivestockRecordById(animals, 25, id);
                }
                if (young) {
                    kind = young->kind;
#ifdef AWL_HOST
                    sex = young->State();
#else
                    sex = young->Sex();
#endif
                    age = IsSheepWoolReady(young) ? 2 : HasPartialSheepWool(young) ? 1 : 0;
                    variant = 0;
#ifdef AWL_HOST
                    appearance = young->Sick();
#else
                    appearance = young->Appearance();
#endif
                } else {
                    return NULL;
                }
            }
#ifdef AWL_HOST
            actor = new ("Event.cpp", 736) Cast::GroupActor(id, kind, sex, age, variant, appearance);
#else
            actor = new ("Event.cpp", 736) BarnActor(1, id, kind, sex, age, variant, appearance);
#endif
        } else if (IsCoopActorId(id)) {
            s32 appearance, kind;
            coop = &gSaveGame->animals;
            AnimalRecord* animal = FindBirdRecordById(coop, 0, id);
            if (!animal) {
                animal = FindBirdRecordById(coop, 3, id);
            }
            if (animal) {
                kind = animal->variant;
#ifdef AWL_HOST
                appearance = animal->Sick();
#else
                appearance = animal->Appearance();
#endif
            } else {
                return NULL;
            }
#ifdef AWL_HOST
            actor = new ("Event.cpp", 760) Cast::SmallActor(id, kind, appearance);
        } else if (IsPetActorId(id)) {
            actor = new ("Event.cpp", 764) Cast::Visitor(id);
        } else if (IsCompanionActorId(id)) {
            actor = new ("Event.cpp", 768) Cast::Extra(id);
#else
            actor = new ("Event.cpp", 760) CoopActor(1, id, kind, appearance);
        } else if (IsPetActorId(id)) {
            actor = new ("Event.cpp", 764) EventPet(1, id);
        } else if (IsCompanionActorId(id)) {
            actor = new ("Event.cpp", 768) EventCompanion(1, id);
#endif
        } else {
            return NULL;
        }
    }
#ifdef AWL_HOST
    if (!actor) return NULL;
#endif
    if (special) {
        OverrideEventActorMotion(actor, -1, 1);
    }
    switch (id) {
    case 0:
        data = &gSaveGame->player;
#ifdef AWL_HOST
        SetEventActorItemModel(actor, data->item);
        SetEventActorAttachment(actor, data->carried, AwlGetCarriedPetModel());
#else
        SetEventActorItemModel(actor, data->field11CC4);
        SetEventActorAttachment(actor, data->field11CC8, Field<s32>(gRuntimeState, 0x3EC));
#endif
        break;
    }
    s32 index = PositionIndex(id);
    SetEventActorPosition(actor, save->positions[index]);
#ifdef AWL_HOST
    SetEventActorDirection(actor, save->directions[index]);
#else
    SetEventActorDirection(actor, save->headings[index]);
#endif
    EnableEventActor(actor);
    self->actors.Insert(node->prev, actor);
    gTasks->Register(actor, id + 0xC000);
    return actor;
}
