#include "dolphin/gx/GXEnum.h"
#include "game/Field.h"
#include "wlp2/states/RoomObjectFacility.h"

struct Agc;
struct AgcHeader;
struct DrawTask;
struct FileManager;
struct MessageWindow;
struct TexturePalette;
struct _GXTexObj;

#ifdef AWL_HOST
#include "game/FacilityMenu.h"
#include "game/FileManager.h"
#include "wlp2/TelevisionDisplay.h"
#else
struct ScreenLayer {
    u8 data[0x9C];
};

struct TelevisionDisplay {
    u8 field00[0xA4];
    ScreenLayer layers[3];
    s32 count;
};
#endif

extern "C" {
void OnMenuGraphicsLoaded();
void ReleaseAlternateMenuGraphics();
#ifndef AWL_HOST
void UpdateChoiceMenu(MessageWindow*);
void DrawChoiceMenu(MessageWindow*);
void RegisterDrawTask(void*, DrawTask*, u32);
void ConstructAgcSprite(ScreenLayer*, Agc*, _GXTexObj*, u32, u32, u8);
void SetAgcResources(Agc*, AgcHeader*, TexturePalette*);
void* LoadManagedFile(FileManager*, const char*);
void ReleaseManagedFile(FileManager*, void*);
void InitializeTextureRenderer(TelevisionDisplay*, u32, u32, GXTexFmt);
void ReleaseTextureRenderer(TelevisionDisplay*);
void LoadDisplayTexturePalette(TexturePalette**, const char*);
void CloseDisplayTexturePalette(TexturePalette**);
extern AgcHeader* televisionHeader;
extern Agc televisionGraphics;
extern TexturePalette* televisionTextures;
extern TelevisionDisplay televisionDisplay;
extern FileManager* gFilesAlias;
#endif
extern u8* gTasksAlias;

#ifdef AWL_HOST
s32 UpdateRoomFacilityTreeMenu(RoomObjectFacility* self, StateEvent*) {
    return UpdateFacilityChoice(self);
}

s32 DrawRoomFacilityTreeMenu(RoomObjectFacility* self, StateEvent*) {
    return DrawFacilityChoice(self);
}
#else
s32 UpdateRoomFacilityTreeMenu(RoomObjectFacility* self, StateEvent*) {
    UpdateChoiceMenu(Field<MessageWindow*>(self, 0xD8));
    void* draw = self;
    if (self != NULL) {
        draw = &Field<DrawTask>(self, 0x9C);
    }
    RegisterDrawTask(gTasksAlias + 0x48, static_cast<DrawTask*>(draw), 0xD001);
    return 0;
}

s32 DrawRoomFacilityTreeMenu(RoomObjectFacility* self, StateEvent*) {
    MessageWindow* menu = Field<MessageWindow*>(self, 0xD8);
    if (menu == NULL) {
        return 0;
    }
    DrawChoiceMenu(menu);
    return 0;
}
#endif

#ifdef AWL_HOST
void LoadRoomTelevisionResources() {
    TelevisionDisplay& display = TelevisionDisplay::Instance();
    if (!display.graphics.header) {
        AgcHeader* header = static_cast<AgcHeader*>(gFiles->Load("tv-console2.agc"));
        TexturePalette* palette = static_cast<TexturePalette*>(gFiles->Load("tv-console2.tpl"));
        display.graphics.Set(header, palette->Unpack());
        InitializeTextureRenderer(&display, 192, 144, GX_TF_RGB5A3);
        display.count = 0;
        OnMenuGraphicsLoaded();
    }
}

void ReleaseRoomTelevisionResources() {
    TelevisionDisplay& display = TelevisionDisplay::Instance();
    if (display.graphics.header) {
        gFiles->Release(display.graphics.textures);
        gFiles->Release(display.graphics.header);
        display.graphics.Set(NULL, NULL);
    }
    ReleaseAlternateMenuGraphics();
    ReleaseTextureRenderer(&display);
}
#else
void LoadRoomTelevisionResources() {
    if (televisionHeader == NULL) {
        televisionHeader = static_cast<AgcHeader*>(LoadManagedFile(gFilesAlias, "tv-console2.agc"));
        LoadDisplayTexturePalette(&televisionTextures, "tv-console2.tpl");
        SetAgcResources(&televisionGraphics, televisionHeader, televisionTextures);
        InitializeTextureRenderer(&televisionDisplay, 192, 144, GX_TF_RGB5A3);
        televisionDisplay.count = 0;
        OnMenuGraphicsLoaded();
    }
}

void ReleaseRoomTelevisionResources() {
    if (televisionHeader != NULL) {
        CloseDisplayTexturePalette(&televisionTextures);
        ReleaseManagedFile(gFilesAlias, televisionHeader);
        televisionTextures = NULL;
        televisionHeader = NULL;
    }
    ReleaseAlternateMenuGraphics();
    ReleaseTextureRenderer(&televisionDisplay);
}
#endif
}

#ifdef AWL_HOST
#include "wlp2/RoomTelevision.h"
#else
struct ConsoleResult {
    s32 current, next, status;
    s32 args[3];
};

struct RoomTelevision {
    enum { StartFadeIn, FadeIn, OpenMenu, Menu, StartFadeOut, FadeOut, Finish };
    enum Channel { Weather, Right, Bottom, Left };

    u8 field00[0x26C];
    s32 state;
    s32 channel, nextChannel;
    s32 region, forecast;
    ConsoleResult result;
    bool finished;
};
#endif

extern "C" {
void __dl__FPv(void*);
void DetachRoomDrawTask(void*);
void StartRoomTelevisionFadeIn(RoomTelevision*);
s32 UpdateRoomTelevisionFadeIn(RoomTelevision*);
void ActivateRoomTelevisionMenu(RoomTelevision*);
s32 UpdateRoomTelevisionMenu(RoomTelevision*);
void StartRoomTelevisionFadeOut(RoomTelevision*);
s32 UpdateRoomTelevisionFadeOut(RoomTelevision*);
void MarkRoomTelevisionFinished(RoomTelevision*);
void QueueRoomTelevisionDraw(RoomTelevision*);
void SelectRoomTelevisionChannel(RoomTelevision*, s32);
u32 NextRandomWord();
extern s32 lbl_3_data_73AC;
extern s32 lbl_3_data_73BC;
extern s32 lbl_3_data_7518;
extern s32 lbl_3_data_751C;
extern s32 lbl_3_data_75B4;
extern s32 lbl_3_data_978;
extern s32 lbl_3_data_984;
extern s32 lbl_802BAC9C;
extern s32 lbl_802CA018;

s32 UpdateRoomTelevision(RoomTelevision* self, u32) {
    bool draw = true;
    switch (self->state) {
    case RoomTelevision::StartFadeIn:
        StartRoomTelevisionFadeIn(self);
        draw = false;
        /* fallthrough */
    case RoomTelevision::FadeIn:
        UpdateRoomTelevisionFadeIn(self);
        break;
    case RoomTelevision::OpenMenu:
        ActivateRoomTelevisionMenu(self);
        /* fallthrough */
    case RoomTelevision::Menu:
        UpdateRoomTelevisionMenu(self);
        break;
    case RoomTelevision::StartFadeOut:
        StartRoomTelevisionFadeOut(self);
        /* fallthrough */
    case RoomTelevision::FadeOut:
        UpdateRoomTelevisionFadeOut(self);
        break;
    case RoomTelevision::Finish:
        MarkRoomTelevisionFinished(self);
        draw = false;
        break;
    default:
        draw = false;
        break;
    }
    if (draw) {
        QueueRoomTelevisionDraw(self);
    }
    return 0;
}

#ifdef AWL_HOST
bool PollRoomTelevisionResult(Task* task, ConsoleResult* result) {
    RoomTelevision* self = static_cast<RoomTelevision*>(task);
#else
bool PollRoomTelevisionResult(RoomTelevision* self, ConsoleResult* result) {
#endif
    if (result != NULL) {
        result->current = self->result.current;
        result->next = self->result.next;
        result->status = self->result.status;
        result->args[0] = self->result.args[0];
        result->args[1] = self->result.args[1];
        result->args[2] = self->result.args[2];
    }
    return self->finished;
}

void RollTelevisionForecastRegion(RoomTelevision* self) {
    s32 minimum = lbl_3_data_7518;
    u32 random = NextRandomWord();
    s32 roll = minimum + random % (lbl_3_data_751C - minimum + 1);
    if (roll <= 500) {
        self->region = 0;
    } else {
        self->region = 1;
    }
}

void HandleTelevisionChannelInput(RoomTelevision* self, u32, u32 buttons) {
    if ((buttons & 0x200) || (buttons & 0x1000)) {
        self->result.current = 30;
        self->result.next = 32;
        self->result.args[0] = self->channel;
        self->state = RoomTelevision::StartFadeOut;
        return;
    }
    if ((buttons & 0x10000) || (buttons & 8)) {
        if (self->channel != RoomTelevision::Weather) {
            SelectRoomTelevisionChannel(self, RoomTelevision::Weather);
        }
    } else if ((buttons & 0x80000) || (buttons & 2)) {
        if (self->channel != RoomTelevision::Right) {
            SelectRoomTelevisionChannel(self, RoomTelevision::Right);
        }
    } else if ((buttons & 0x20000) || (buttons & 4)) {
        if (self->channel != RoomTelevision::Bottom) {
            SelectRoomTelevisionChannel(self, RoomTelevision::Bottom);
        }
    } else if (((buttons & 0x40000) || (buttons & 1)) && self->channel != RoomTelevision::Left) {
        SelectRoomTelevisionChannel(self, RoomTelevision::Left);
    }
}

#ifndef AWL_HOST
u8* DestroyRoomChannelIcon(u8* self, s16 deleteFlag) {
    if (self != NULL) {
        Field<s32*>(self, 4) = &lbl_802BAC9C;
        if ((self + 0x68) != NULL) {
            Field<s32*>(self, 0x78) = &lbl_3_data_75B4;
            if ((self + 0x68) != NULL) {
                Field<s32*>(self, 0x78) = &lbl_3_data_984;
                if ((self + 0x68) != NULL) {
                    Field<s32*>(self, 0x78) = &lbl_3_data_978;
                    DetachRoomDrawTask(self + 0x68);
                }
            }
        }
        if ((self + 0x18) != NULL) {
            Field<s32*>(self, 0x18) = &lbl_802CA018;
            if ((self + 0x18) != NULL) {
                Field<s32*>(self, 0x18) = &lbl_3_data_73AC;
                if ((self + 0x18) != NULL) {
                    Field<s32*>(self, 0x18) = &lbl_3_data_73BC;
                }
            }
        }
        if (deleteFlag > 0) {
            __dl__FPv(self);
        }
    }
    return self;
}

void ConstructRoomTelevisionLayer(ScreenLayer* layer) {
    ConstructAgcSprite(layer, NULL, NULL, 0, 0, 0);
}
#endif
}

#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "wlp2/states/RoomStates8040E9F8.h"
typedef MotionPose ActorPath;
typedef ResidentSlot ResidentVisual;
typedef RoomStates8040E9F8 RoomCharacter;
#else
struct MotionStep;
struct ResidentVisual;

struct ActorPath {
    u8 field00[0x3C];
    bool arrived, aligned;
};

struct RoomCharacter {
    u8 field00[0xBC];
    ResidentVisual* model;
    s32 fieldC0;
    s32 id, slot, state, previous;
    ActorPath path;
    u8 field112[0x66];
    s32 savedHeading;
};
#endif

extern "C" {
s32 AdvanceRoomCharacterState(RoomCharacter*);
void ChooseRoomCharacterIdleState(RoomCharacter*);
const MotionStep* GetActorMotionForChapter(s32, s32);
void LoadChapterCharacterModel(s32);
void ReleaseChapterCharacterModel(s32);
void DrawActorDisplay(ResidentVisual*);
void PlayActorMotionSequence(ResidentVisual*, const MotionStep*);
void SetActorDisplayExpression(ResidentVisual*, s32);
void SetActorPathTargetHeading(ActorPath*, s32);
bool TurnActorPathTowardTarget(ActorPath*, u8);
#ifndef AWL_HOST
extern void* gSaveGame;
#endif

void LoadRoomCharacterModel(s32 id) {
    LoadChapterCharacterModel(id);
}

void ReleaseRoomCharacterModel(s32 id) {
    ReleaseChapterCharacterModel(id);
}

s32 DrawRoomCharacter(RoomCharacter* self, u32) {
    DrawActorDisplay(self->model);
    return 0;
}

static inline void PlayRoomCharacterMotion(RoomCharacter* self, s32 motion) {
    ResidentVisual* model = self->model;
    PlayActorMotionSequence(model, GetActorMotionForChapter(self->id, motion));
    SetActorDisplayExpression(self->model, 0);
}

void BeginRoomCharacterDefaultIdle(RoomCharacter* self) {
    PlayRoomCharacterMotion(self, 0);
}

void BeginRoomCharacterInteractionWait(RoomCharacter* self) {
    PlayRoomCharacterMotion(self, 0);
}

s32 TurnRoomCharacterTowardPlayer(RoomCharacter* self, StateEvent*) {
    TurnActorPathTowardTarget(&self->path, 7);
    return 0;
}

s32 StartRoomDialogueWhenFacingPlayer(RoomCharacter* self, StateEvent*) {
    if (!self->path.aligned) {
        return 0;
    }
    AdvanceRoomCharacterState(self);
    return 0;
}

void BeginRoomCharacterReturnTurn(RoomCharacter* self) {
    PlayRoomCharacterMotion(self, 0);
    SetActorPathTargetHeading(&self->path, self->savedHeading);
}

s32 TurnRoomCharacterToSavedHeading(RoomCharacter* self, StateEvent*) {
    TurnActorPathTowardTarget(&self->path, 5);
    return 0;
}

s32 FinishRoomCharacterReturnTurn(RoomCharacter* self, StateEvent*) {
    if (!self->path.aligned) {
        return 0;
    }
#ifdef AWL_HOST
    gSaveGame->player.flag17D = true;
#else
    Field<bool>(gSaveGame, 0x11CFD) = true;
#endif
    ChooseRoomCharacterIdleState(self);
    return 0;
}

void BeginRoomCharacterIdleMotion8(RoomCharacter* self) {
    PlayRoomCharacterMotion(self, 8);
}

void BeginRoomCharacterIdleMotion12(RoomCharacter* self) {
    PlayRoomCharacterMotion(self, 12);
}

void BeginRoomCharacterIdleMotion15(RoomCharacter* self) {
    PlayRoomCharacterMotion(self, 15);
}

void BeginRoomCharacterIdleMotion7(RoomCharacter* self) {
    PlayRoomCharacterMotion(self, 7);
}
}
