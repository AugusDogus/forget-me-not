#include "game/ActorModel.h"
#include "game/Clz.h"
#include "game/Directions.h"
#include "game/Dvd.h"
#include "game/EventFlags.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Memory.h"
#include "game/ResourceArchive.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "game/TaskCallbacks.inl"
#include "game/Virtual.h"
#ifdef AWL_HOST
#include "data/files.h"
#include "game/EventCharacter.h"
#include "game/EventInterpreter.h"
#include "game/List.inl"
#include "game/RuntimeState.h"
#include "sdk/boot.h"
#include "sdk/pets.h"
#endif

struct ChapterPaths {
    char* scripts;
    char* conditions;
};

static char chapter1[] = "Chapter1.arc";
static char conditions1[] = "EventCondition_C00.arc";
static char chapter2[] = "Chapter2.arc";
static char conditions2[] = "EventCondition_C01.arc";
static char chapter3[] = "Chapter3.arc";
static char conditions3[] = "EventCondition_C02.arc";
static char chapter4[] = "Chapter4.arc";
static char conditions4[] = "EventCondition_C03.arc";
static char chapter5[] = "Chapter5.arc";
static char conditions5[] = "EventCondition_C04.arc";
static char chapter6[] = "Chapter6.arc";
static char conditions6[] = "EventCondition_C05.arc";

static ChapterPaths chapterPaths[] = {
    {chapter1, conditions1},
    {chapter2, conditions2},
    {chapter3, conditions3},
    {chapter4, conditions4},
    {chapter5, conditions5},
    {chapter6, conditions6},
};

static char dialogue1[] = "NPC_NormalTalk_1.arc";
static char dialogue2[] = "NPC_NormalTalk_2.arc";
static char dialogue3[] = "NPC_NormalTalk_3.arc";
static char dialogue4[] = "NPC_NormalTalk_4.arc";
static char dialogue5[] = "NPC_NormalTalk_5.arc";
static char dialogue6[] = "NPC_NormalTalk_6.arc";
static char* dialoguePaths[] = {dialogue1, dialogue2, dialogue3, dialogue4, dialogue5, dialogue6};
static char source[] = "Event.cpp";

#ifndef AWL_HOST
struct Script {
    virtual ~Script();
    virtual s32 Execute(s32 command) = 0;
};

struct ScriptData : Script {
    u8 data[0x4DC - sizeof(Script)];
};

struct ScriptTask : ScriptData, Task {
    ScriptTask();
    virtual ~ScriptTask();
    virtual s32 BeginUpdate(u32 events);

    void Stop();
    u32 flags;
    s32 running;
};

struct EventView : Task {
    EventView();
    virtual ~EventView();
    virtual s32 BeginUpdate(u32 events);
    void Reset();
    u8 data[0xD0 - sizeof(Task)];
};

struct EventActor : ListNode<EventActor> {
    virtual ~EventActor();
};

struct HiddenActors : BitMask<9> {
    HiddenActors() {
        Clear();
    }
};

struct EventInterpreter;
#endif
extern "C" {
extern void* gEraseManager;
extern void* gSoundManager;
#ifdef AWL_HOST
void PlaceItemModel(GplInstance**, void*);
void StopScriptTask(ScriptTask*);
void ResetEventCameraTask(Task*);
s32 ExecuteEventSceneCommand(EventInterpreter*, s32);
s32 UpdateEventScene(EventInterpreter*, u32);
s32 DrawEventSceneModels(EventInterpreter*, u32);
u16 PopSoundArchiveGroup(void*);
#else
void PlaceItemModel(GplInstance**, s32);
void PopSoundArchiveGroup(void*);
#endif
void SetEraseTargetCheck(void*, u32);
void SetEraseTargetActor(void*, s32);
void InitializeEventCharacterPools(s32);
void ReleaseEventCharacterPools();
}

#ifdef AWL_HOST
EventInterpreter::EventInterpreter()
    : message(-1), reply(-1), actorCount(65), pending(-1), parameter(0), drawOverlay(false),
      soundLoaded(false) {
    hidden.Clear();
    for (u32 i = 0; i < 5; ++i) {
        PlaceItemModel(&models[i], NULL);
    }
}

EventInterpreter::~EventInterpreter() {
    Reset();
    for (u32 i = 0; i < 5; ++i) {
        ReleaseDisplayObject(&models[i]);
    }
}

s32 EventInterpreter::Execute(s32 command) { return ExecuteEventSceneCommand(this, command); }
s32 EventInterpreter::BeginUpdate(u32 events) { return UpdateEventScene(this, events); }
s32 EventInterpreter::Draw(u32 events) { return DrawEventSceneModels(this, events); }

void EventInterpreter::DeleteActors() {
    while (actors.head.next != &actors.tail) {
        delete actors.head.next->value;
    }
}

void EventInterpreter::Reset() {
    StopScriptTask(this);
    ResetEventCameraTask(&view);
    DeleteActors();
    hidden.Clear();
    SetEraseTargetCheck(gEraseManager, 1);
    SetEraseTargetActor(gEraseManager, 0);
    if (soundLoaded) {
        soundLoaded = false;
        PopSoundArchiveGroup(AwlGetSoundArchives(gSoundManager));
    }
}
#else
struct EventInterpreter : ScriptTask {
    s32 message;
    s32 reply;
    GplInstance* models[5];
    s32 actorCount;
    EventView view;
    s32 pending;
    s32 parameter;
    bool drawOverlay;
    IntrusiveList<EventActor> actors;
    HiddenActors hidden;
    bool soundLoaded;
    u8 field67D[3];
    u8 soundBuffer[0x4480 - 0x680];

    EventInterpreter() : actorCount(65), pending(-1), drawOverlay(false), soundLoaded(false) {
        message = -1;
        reply = -1;
        for (u32 i = 0; i < 5; ++i) {
            PlaceItemModel(&models[i], 0);
        }
    }

    virtual ~EventInterpreter() {
        Reset();
        for (u32 i = 0; i < 5; ++i) {
            ReleaseDisplayObject(&models[i]);
        }
    }

    virtual s32 Execute(s32 command);
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);

    bool Idle() const {
        return pending == -1 && running == 0;
    }

    void DeleteActors() {
        IntrusiveList<EventActor>* list = &actors;
        ListNode<EventActor>* end = &list->tail;
        ListNode<EventActor>* node = actors.head.next;
        while (node != end) {
            EventActor* actor = node->value;
            node = node->next;
            delete actor;
        }
    }

    void Reset() {
        Stop();
        view.Reset();
        DeleteActors();
        hidden.Clear();
        SetEraseTargetCheck(gEraseManager, 1);
        SetEraseTargetActor(gEraseManager, 0);
        if (soundLoaded) {
            soundLoaded = false;
            PopSoundArchiveGroup(Field<void*>(gSoundManager, 0x50));
        }
    }
};

struct EventManager;
extern EventManager* gEventManager;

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

EventManager::EventManager()
    : Singleton<EventManager, &gEventManager>(this), chapter(-1), buffer(NULL), conditions(NULL),
      eventId(-1), type(-1), state(2), paused(false) {
    InitializeEventCharacterPools(16);
    common.Load("Common.arc");
    gTasks->Register(this, 0x2000);
    gTasks->Register(&script, 0x2001);
}

EventManager::~EventManager() {
    script.Reset();
    ReleaseEventCharacterPools();
    Unload();
}

extern "C" {
void UnloadChapterEventArchives(EventManager*);

bool LoadChapterEventArchives(EventManager* self, u32 chapter) {
    if (chapter == self->chapter) {
        return true;
    }
    UnloadChapterEventArchives(self);
    self->chapter = chapter;
    u32 i;
    u32 commonSize;
    u32 size;
    bool loaded = self->events.Load(chapterPaths[self->chapter].scripts);
    u32 commonCount = self->common.handle.entryNum;
    commonSize = 0;
    for (i = 1; i < commonCount; ++i) {
        u32 bytes = ClzSize(self->common.Address(i));
        if (commonSize < bytes) {
            commonSize = bytes;
        }
    }
    u32 eventCount = self->events.handle.entryNum;
    size = 0;
    for (i = 1; i < eventCount; ++i) {
        u32 bytes = ClzSize(self->events.Address(i));
        if (size < bytes) {
            size = bytes;
        }
    }
    if (commonSize > size) {
        size = commonSize;
    }
    self->buffer = new (source, 1375) u8[size];

    DvdFile conditions(chapterPaths[self->chapter].conditions, 2);
#ifdef AWL_HOST
    if (!conditions.IsOpen()) return false;
#endif
    u32 bytes = conditions.Size();
    self->conditions = new (source, 1389) u8[bytes];
    bool read = conditions.Read(self->conditions, conditions.Size(), 0) >= 0;
#ifdef AWL_HOST
    // This direct DVD read bypasses FileManager. The ARC directory needs
    // native offsets, but each 32-byte condition is a packed bit stream.
    if (read) {
        awl::data::convertInPlace(self->conditions, conditions.DataSize(),
                                  chapterPaths[self->chapter].conditions);
    }
#endif
    bool dialogue = self->dialogue.Load(dialoguePaths[gClock->Chapter()]);
    return loaded && read && dialogue;
}
}

extern "C" {
#ifndef AWL_HOST
extern void* gRuntimeState;
#endif
extern s32 lbl_80349330;
bool TryStartEventById(EventManager*, s32, s32, s32);
bool LoadScriptTask(EventInterpreter*, void*, s32);
void SetScriptDrawPriority(EventInterpreter*, s32);
void ActivateScriptTask(EventInterpreter*);
}

static inline void* LoadScript(EventManager* self, s32 id) {
    ResourceArchive* archive;
    s32 index;
    if (id >= 300) {
        archive = &self->common;
        index = id - 300;
    } else {
        archive = &self->events;
        index = id - self->chapter * 50;
    }
    if (!self->script.Idle()) {
        return self->buffer;
    }
#ifdef AWL_HOST
    if (index <= 0 || u32(index) >= archive->handle.entryNum) return NULL;
    const u32 bytes = DecodeClz(self->buffer, archive->Address(index));
    awl::data::convertInPlace(self->buffer, bytes, "event.sb");
#else
    DecodeClz(self->buffer, archive->Address(index));
#endif
    return self->buffer;
}

static inline bool StartScript(EventInterpreter* script, void* data) {
#ifdef AWL_HOST
    if (!data || script->status) {
#else
    if (script->running) {
#endif
        return false;
    }
    script->message = -1;
    script->reply = -1;
    lbl_80349330 = 0;
    script->hidden.Clear();
    return LoadScriptTask(script, data, 0);
}

#ifdef AWL_HOST
extern "C" s32 FindMatchingEventId(ResourceDirectory*, s32, u32, u32, u8*);
#else
struct EventDirectory {
    ARCHandle handle;
    void* buffer;

    virtual ~EventDirectory() {}

    virtual bool Open(void* data);
    EventDirectory(void* data);
    s32 Find(s32 type, s32 first, s32 second, bool* repeatable);
};
#endif

extern "C" {
bool TryStartMatchingEvent(EventManager* controller, s32 type, s32 first, s32 second) {
#ifdef AWL_HOST
    u8 repeatable;
    ResourceDirectory directory;
    if (!controller->conditions || !directory.Open(controller->conditions)) return false;
    s32 id = FindMatchingEventId(&directory, type, first, second, &repeatable);
#else
    bool repeatable;
    EventDirectory directory(controller->conditions);
    s32 id = directory.Find(type, first, second, &repeatable);
#endif
    if (id == -1) {
        return false;
    }
    bool started = TryStartEventById(controller, id, first, second);
    if (started) {
        controller->eventId = id;
        controller->type = type;
        controller->first = first;
        controller->second = second;
        if (!repeatable) {
            gSaveGame->eventFlags.completed.Set(id);
        }
    }
    return started;
}
}

extern "C" bool TryStartEventById(EventManager* self, s32 id, s32 first, s32 second) {
    if (!self->script.Idle()) {
        return false;
    }
    bool started = StartScript(&self->script, LoadScript(self, id));
    if (started) {
#ifdef AWL_HOST
        gRuntimeState->field1C = 59;
        gRuntimeState->field24 = -1;
#else
        void* player = gRuntimeState;
        Field<s32>(player, 0x1C) = 59;
        Field<s32>(player, 0x24) = -1;
#endif
        SetScriptDrawPriority(&self->script, 0x2011);
        ActivateScriptTask(&self->script);
        gClock->running = false;
        self->paused = true;
        if (gSaveGame->player.carried) {
#ifdef AWL_HOST
            AwlGetCarriedPetModel()->Show();
#else
            Field<ActorModel*>(gRuntimeState, 0x3EC)->Show();
#endif
        }
    }
    if (started) {
        self->eventId = id;
        self->type = 12;
        self->first = first;
        self->second = second;
    }
    return started;
}

struct EventGroupAction {
    EventGroupAction(s32 group)
        : mode(0), action(40), arg(0), value(0), actor(-1), group(group), field18(-1), target(NULL),
          position(origin), direction(0.0f) {}

    s32 Send();

    s32 mode;
    s32 action;
    u32 arg;
    u32 value;
    s32 actor;
    s32 group;
    s32 field18;
    void* target;
    Vec position;
    f32 direction;

    virtual ~EventGroupAction() {}
};

extern "C" {
extern const s16 lbl_80251B58[6];
extern const s16 lbl_80251B64[6];
extern void* gResidentManager;
extern SceneController* gSceneController;
Method0<0, 8, void>* GetAnimalModelSlot(void*, s32);
void RequestPostEventScene(SceneController*);
void FinishChapterOpening(SceneController*);
void ClearSceneTaskRestriction(SceneController*);

s32 UpdateEventManager(EventManager* self, u32 events) {
    if (events & 0x100) {
        ResetScenePairEventFlags(&gSaveGame->eventFlags);
    }
#ifdef AWL_HOST
    if (!self->script.status) {
#else
    if (!self->script.running) {
#endif
        s32 id = self->script.pending;
        if (id != -1) {
            s32 parameter = self->script.parameter;
            self->script.pending = -1;
            self->script.parameter = 0;
            TryStartEventById(self, id, parameter, 0);
            return 0;
        }
        if (self->paused && !gScreenEffects->fade.IsFading()) {
            self->paused = false;
#ifdef AWL_HOST
            if (!gRuntimeState->field49) {
#else
            if (!Field<bool>(gRuntimeState, 0x49)) {
#endif
                gClock->running = true;
            }
        }
        s32 chapter = gClock->Chapter();
        switch (self->state) {
        case 0:
            TryStartEventById(self, lbl_80251B58[chapter], 0, 0);
            gSceneController->Request(3, false);
            break;
        case 1:
            FinishChapterOpening(gSceneController);
            break;
        case 3:
            gSceneController->Request(3, false);
            if (TryStartMatchingEvent(self, 9, 0, 0)) {
                return 0;
            }
            if (chapter == 5) {
                EventGroupAction(10).Send();
                EventGroupAction(9).Send();
                if (gEventManager->state != 2) {
                    void* animals = gResidentManager;
                    for (s32 i = 49; i <= 56; ++i) {
                        GetAnimalModelSlot(animals, i)->Invoke();
                    }
                    for (s32 i = 57; i <= 64; ++i) {
                        GetAnimalModelSlot(animals, i)->Invoke();
                    }
                }
            }
            TryStartEventById(self, lbl_80251B64[chapter], 0, 0);
            break;
        case 4:
#ifdef AWL_HOST
            if (gRuntimeState->field56C) {
#else
            if (Field<bool>(gRuntimeState, 0x56C)) {
#endif
                ClearSceneTaskRestriction(gSceneController);
                return 0;
            }
            gClock->running = false;
            RequestPostEventScene(gSceneController);
            break;
        default:
            if (!(events & 0xE00) && gSceneController->currentScene != 39) {
                TryStartMatchingEvent(self, 0, 0, 0);
            }
            return 0;
        }
        if (self->state + 1 < 6) {
            ++self->state;
        }
    }
    return 0;
}
}

EventFlags::EventFlags() {
    Clear();
#ifdef AWL_HOST
    // Later resets preserve these counters, but a new farm has no history.
    for (u32 i = ResetCounterCount; i < CounterCount; ++i) counters[i] = 0;
#endif
}

EventFlags::~EventFlags() {}
