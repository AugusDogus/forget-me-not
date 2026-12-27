#include "dolphin/gx/GXStruct.h"
#include "game/CameraPreset.h"
#include "game/Task.h"

struct Camera;
struct DialogueArguments;
struct BoardConsole;
struct BoardControl;
struct BoardPlayer;
struct TombActor;
struct SoundManager;

struct SoundSystem {
    u8 data[0x54];
    SoundManager* manager;
};

struct SoundVoice {
    u8 data[0x18];
    u32 handle;
};

struct OrbitView {
    u8 data[0xB4];
};

struct MiniCamera : OrbitView, Task {
    u8 field100[0xBC];
    CameraPreset camera;
};

#ifndef AWL_HOST
struct TimerDisplay {
    u8 data[0x58];
    u32 color;
};

struct TimerTask : Task {
    s32 state;
    bool flag;
    bool countUp;
    u8 field52[0x1E];
    u8 stopwatch[0x30];
    u8 reserved[0x20];
    TimerDisplay* display;
};

struct WaitTask : Task {
    s32 state;
    u32 duration;
    f32 remaining;
    u8 stopwatch[0x30];
};

struct TombScene {
    u8 field00[0x24];
    TombActor* actor;
    u8 field28[0xC];
    TimerTask* timer;
};

struct BoardScene {
    u8 field00[0x18];
    s32 state, previous, resume;
    u8 field24[0x14];
    BoardControl* control;
    u8 field3C[0x10];
    BoardPlayer* first;
    BoardPlayer* second;
};
#endif

#ifdef AWL_HOST
#include "wlp0/BoardSearch.h"
#else
struct BoardEdge;

struct BoardNode {
    BoardNode* prev;
    BoardNode* next;
    void* owner;
    void* value;
    void* vtable;
};

struct BoardList {
    BoardNode head, tail;
    void* vtable;
};

struct EdgeLink : BoardNode {
    BoardEdge* edge;
    u8 used;
};

struct BorderLink : BoardNode {
    BoardEdge* first;
    BoardEdge* second;
    u8 used;
};

struct BoardHistory {
    u8* data;
    u32 cursor;
};

struct Board {
    bool first;
    bool simulate;
    s32 turns;
    BoardList path;
    EdgeLink pathLinks[90];
    s32 pathCursor;
    BoardList regions[21];
    BorderLink borders[45];
    s32 borderCursor;
    u32 field1350[3];
    BoardList inner, outer;
    EdgeLink innerLinks[90];
    s32 innerCursor;
    EdgeLink outerLinks[90];
    s32 outerCursor;
    BoardHistory history;
};
#endif

extern "C" {
void OSResetStopwatch(void*);
void OSStartStopwatch(void*);
void __destroy_arr(void*, void (*)(void*, s32), s32, s32);
void __dl__FPv(void*);
void ResetBoardDisplay(BoardConsole*);
void EnterBoardDisplayState(BoardConsole*, s32);
#ifndef AWL_HOST
void ResetBoardGame(Board*);
#endif
void EnterBoardControlState(BoardControl*, s32);
void DetachMinigameUpdateNode(UpdateTask*);
void DetachMinigameDrawNode(DrawTask*);
void DetachMinigameScheduledNode(ScheduledTask*);
#ifndef AWL_HOST
void DetachBoardEdgeLink(BoardNode*);
void ClearBoardEdgeList(BoardList*);
void DestroyBoardBorderList(void*, s32);
void DestroyBoardBorderLink(void*, s32);
void DestroyBoardEdgeLink(void*, s32);
#endif
void FreeBoardHistoryStack(BoardHistory*);
#ifndef AWL_HOST
s32 EnterMinigameTimerState(TimerTask*, s32);
void EnterTombPlayerState(TombActor*, s32);
#endif
void EnterBoardPlayerState(BoardPlayer*, s32);
void RefreshFieldCameraPlane(MiniCamera*);
const u8* GetDialogueSpeakerName(s32);
bool TryOpenDialogueWindow(DialogueArguments*, s32, s32, u32, s32, s32, u8, void (*)(u32));
void SetDialogueString(DialogueArguments*, s32, const u8*);
s32 PlaySoundEffect(SoundSystem*, u16, s32);
void ApplyOrbitCameraProjection(OrbitView*);
void ApplyOrbitCameraSettings(OrbitView*, const CameraPreset*);
MtxPtr GetOrbitCameraView(OrbitView*);
void SetCameraView(Camera*, Mtx);
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
void RegisterUpdateTask(UpdateQueue&, UpdateTask*, u32);
u8 ReleaseSoundEffectVoice(SoundVoice*);
SoundVoice* FindNextSoundEffectVoice(SoundManager*, u16, SoundVoice*);
SoundVoice* FindNextSongSequence(SoundManager*, u16, SoundVoice*);
void SetAmbientLighting(GXColor);
extern s32 boardEdgeListNodeVtable;
extern s32 lbl_1_data_A5C;
extern s32 lbl_1_data_A68;
extern BoardConsole* gBoardConsole;
#ifndef AWL_HOST
extern Board* gBoardGame;
#endif
extern DialogueArguments* gDialogTask;
extern SoundSystem* gSoundManager;
extern Camera* gCameraAlias;
extern TaskManager* gTasksAlias;
extern const u32 labelBlack;
void* memcpy(void*, const void*, u32);
void sndSeqPause(u32);

bool TryOpenMinigameDialogue(u32 index, s32 speaker) {
    return TryOpenDialogueWindow(gDialogTask, 0, 0x34, index, speaker, 0x70, 0, NULL);
}

void SetMinigameDialogueName(s32 slot, s32 actor) {
    DialogueArguments* dialog = gDialogTask;
    SetDialogueString(dialog, slot, GetDialogueSpeakerName(actor));
}

s32 BeginMinigameCameraUpdate(MiniCamera* self) {
    ApplyOrbitCameraSettings(self, &self->camera);
    RefreshFieldCameraPlane(self);
    RegisterUpdateTask(*gTasksAlias, self, 1);
    RegisterDrawTask(*gTasksAlias, self, 1);
    return 0;
}

s32 ApplyMinigameCameraView(MiniCamera* self) {
    Camera* camera = gCameraAlias;
    SetCameraView(camera, GetOrbitCameraView(self));
    ApplyOrbitCameraProjection(self);
    return 0;
}

void ApplyMinigameCameraPreset(MiniCamera* self, const CameraPreset* preset) {
    memcpy(&self->camera, preset, sizeof(CameraPreset));
    ApplyOrbitCameraSettings(self, preset);
}

#ifndef AWL_HOST
void StartMinigameTimer(TimerTask* self) {
    OSResetStopwatch(self->stopwatch);
    OSStartStopwatch(self->stopwatch);
}

void FinishMinigameTimer(TimerTask* self) {
    self->display->color = labelBlack;
}

void ResetMinigameWaitTimer(WaitTask* self) {
    OSResetStopwatch(self->stopwatch);
}

void BeginTombGameplay(TombScene* self) {
    enum TimerState { Running = 2 };
    enum TombPlayerState { Ready = 3 };
    EnterMinigameTimerState(self->timer, Running);
    self->timer->countUp = false;
    self->timer->flag = true;
    EnterTombPlayerState(self->actor, Ready);
}

#endif

s32 QueueBoardOverlay(Task* self) {
    RegisterDrawTask(*gTasksAlias, self, 0x2002);
    return 0;
}

s32 DrawBoardOverlay() {
    GXColor ambient = {255, 255, 255, 255};
    SetAmbientLighting(ambient);
    return 0;
}

#ifndef AWL_HOST
void PauseBoardGame(BoardScene* self) {
    self->resume = self->previous;
    PlaySoundEffect(gSoundManager, 0xFC, 0);
    sndSeqPause(FindNextSongSequence(gSoundManager->manager, 0x13, NULL)->handle);
    SoundVoice* voice = FindNextSoundEffectVoice(gSoundManager->manager, 0xC8, NULL);
    if (voice != NULL) {
        ReleaseSoundEffectVoice(voice);
    }
    EnterBoardDisplayState(gBoardConsole, 1);
    EnterBoardPlayerState(self->first, 1);
    EnterBoardPlayerState(self->second, 1);
}

void StartBoardTutorial(BoardScene* self) {
    ResetBoardGame(gBoardGame);
    ResetBoardDisplay(gBoardConsole);
    EnterBoardControlState(self->control, 1);
}

#endif

void UnlinkMinigameUpdateTask(UpdateTask* self) {
    DetachMinigameUpdateNode(self);
}

void UnlinkMinigameDrawTask(DrawTask* self) {
    DetachMinigameDrawNode(self);
}

void UnlinkMinigameScheduledTask(ScheduledTask* self) {
    DetachMinigameScheduledNode(self);
}

#ifdef AWL_HOST
}

Board::~Board() {
    FreeBoardHistoryStack(&history);
}
#else
// The list, its base and both sentinel nodes each run a destructor.
static inline void DestroyEdgeList(BoardList* list) {
    if (list != NULL) {
        list->vtable = &lbl_1_data_A68;
        if (list != NULL) {
            list->vtable = &lbl_1_data_A5C;
            ClearBoardEdgeList(list);
            BoardNode* tail = &list->tail;
            if (tail != NULL) {
                list->tail.vtable = &boardEdgeListNodeVtable;
                DetachBoardEdgeLink(tail);
            }
            if (&list->head != NULL) {
                list->head.vtable = &boardEdgeListNodeVtable;
                DetachBoardEdgeLink(&list->head);
            }
        }
    }
}

Board* DestroyBoardGame(Board* self, s16 deleting) {
    if (self != NULL) {
        if (&self->history != NULL) {
            FreeBoardHistoryStack(&self->history);
        }
        if (self->outerLinks != NULL) {
            __destroy_arr(self->outerLinks, DestroyBoardEdgeLink, sizeof(EdgeLink), 90);
        }
        if (self->innerLinks != NULL) {
            __destroy_arr(self->innerLinks, DestroyBoardEdgeLink, sizeof(EdgeLink), 90);
        }
        DestroyEdgeList(&self->outer);
        DestroyEdgeList(&self->inner);
        if (self->borders != NULL) {
            __destroy_arr(self->borders, DestroyBoardBorderLink, sizeof(BorderLink), 45);
        }
        __destroy_arr(self->regions, DestroyBoardBorderList, sizeof(BoardList), 21);
        if (self->pathLinks != NULL) {
            __destroy_arr(self->pathLinks, DestroyBoardEdgeLink, sizeof(EdgeLink), 90);
        }
        DestroyEdgeList(&self->path);
        if (self != NULL) {
            gBoardGame = NULL;
        }
        if (deleting > 0) {
            __dl__FPv(self);
        }
    }
    return self;
}
}
#endif
