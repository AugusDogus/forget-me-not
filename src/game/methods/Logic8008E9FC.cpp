#include "game/State.h"
#include "game/CropItem.h"
#include "game/GameTime.h"
#include "game/MapObject.h"
#include "game/PlotActor.h"
#include "game/Directions.h"

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/states/ObjectFarm.h"
struct ItemMessage : FieldEvent {};
extern "C" f64 cos(f64);
#else
struct ItemMessage : StateEvent {};

struct CropTransform {
    virtual ~CropTransform();
    u8 fields[0x44];
};

struct CropFlags : BitMask<1> {
    CropFlags() {
        Clear();
    }

    PriorityBit operator[](u32);
};

struct CropVisibility : BitMask<2> {
    CropVisibility() {
        Clear();
    }
};

struct CropVisibleParts : CropVisibility {};

struct PackedLevels : PackedArray {
    PackedLevels() : PackedArray(2, sizeof(storage), storage, 0) {}

    u8 storage[8];
};

struct LevelMask : PackedLevels {
    LevelMask() {
        Clear();
    }
};

struct CropLevels : LevelMask {};

extern "C" {
void ResetPlotGraphic(void*);
void ResetCropGraphic(void*);
f64 cos(f64);
}

struct CropGraphicBase {
    virtual ~CropGraphicBase() {}

    void* resource;
};

struct CropGraphic : CropGraphicBase {
    CropGraphic();

    virtual ~CropGraphic() {
        ResetCropGraphic(this);
    }

    CropItem crop;
    u8 field10[0x34 - 0x10];
    CropTransform transform;
    u8 field7C[4];
    CropVisibleParts visible;
    CropLevels levels;
    u8 fieldBC[0x180 - 0xBC];
};

struct SoilGraphic : CropGraphicBase {
    SoilGraphic();

    virtual ~SoilGraphic() {
        ResetPlotGraphic(this);
    }

    u8 attributes[8];
};

struct CropLocation {
    Vec position;
    s32 fieldC;
};

inline CropLocation InitialLocation() {
    CropLocation location = {origin};
    return location;
}

struct SoilPlot {
    u8 field00[8];
    u8 soil;
};

struct CropActor : PlotActor {
    CropActor();
    ~CropActor();
    virtual s32 Receive(ItemMessage*);
    virtual void GetTarget(TargetId*);

    SoilPlot* plot;
    u8 index;
    u8 plotIndex;
    s8 event;
    s8 row;
    u8 directionTimer;
    u8 field79;
    CropLocation location;
    CropFlags flags;
    Task* object; // Assigned by the field setup loop before use.
    CropGraphic graphic;
    SoilGraphic soil;
    MapObject collision;
    u8 field2F0[4];
};
#endif

#include "game/MapObject.inl"

#ifdef AWL_HOST
CropActor::CropActor()
    : plot(NULL), index(0), field75(0), phase(0), action(0), result(0), hits(0),
      payload(), effect(NULL), cell(0) {
    cosine = cos(3.141592653589793f);
}

CropActor::~CropActor() {
    collision.Unload();
    visual.effect = NULL;
    delete effect;
}

typedef CropSave SavedCrop;
#else
CropActor::CropActor()
    : plot(NULL), index(0), plotIndex(0), event(0), row(0), directionTimer(0), field79(0),
      location(InitialLocation()) {
    flags.Clear();
    cosine = cos(3.141592653589793f);
}

CropActor::~CropActor() {
    collision.Unload();
    if (object) {
        delete object;
        object = NULL;
    }
}

struct SavedCrop {
    u32 field00;
    s16 seed;
    s8 field06;
    s8 field07;
    s8 previous;
    u8 field09[0x24 - 9];
    PackedArray flags;
};
#endif

typedef s32 (CropActor::*CropHandler)(StateEvent*);

struct CropStage {
    CropHandler enter;
    CropHandler other[3];
    CropHandler handlers[8][3];
};

extern GameTime* gClock;
extern "C" {
extern void* gSaveGame;
extern void* gDialogTask;
extern CropStage farmPlotStateTable[];
extern const u32 lbl_8024FAAC[4], lbl_8024FABC[4];
extern const s32 lbl_8024FACC[25];
SavedCrop* GetSavedCropRecord(void*, s32);
s32 SetPreviousCropPlotState(SavedCrop*, s32);
s32 SetCropPlotState(SavedCrop*, s32);
void AdvanceFarmActionPhase(CropActor*);
void ClearFarmAction(CropActor*);
bool IsCropCrowded(SavedCrop*);
bool HasUnsuitableCropConditions(SavedCrop*);
bool IsCropWilting(SavedCrop*);
// Species returns its signed halfword extended to the full register.
CropItemShort GetCropSpecies(const CropItem*);
void SetDialogueArgument(void*, s32, s32);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
u8 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
}

inline SavedCrop* Record(CropActor* self) {
    return GetSavedCropRecord(gSaveGame, self->index);
}

inline s32 DispatchCrop(CropActor* self, StateEvent* event) {
#ifdef AWL_HOST
    s32 stage = Record(self)->field07;
    return (self->*farmPlotStateTable[stage].handlers[self->action][self->phase])(event);
#else
    s32 row = self->row;
    s32 stage = GetSavedCropRecord(gSaveGame, self->index)->field07;
    return (self->*farmPlotStateTable[stage].handlers[row][self->event])(event);
#endif
}

s32 CropActor::Receive(ItemMessage* event) {
#ifdef AWL_HOST
    FarmRequest input;
    input.field00 = event->sender;
    input.kind = event->kind;
    input.data = event->data;
    input.item = event->item;
    return DispatchCrop(this, &input);
#else
    return DispatchCrop(this, event);
#endif
}

extern "C" {
s32 EnterCropActorState(CropActor* self, s32 stage, StateEvent* event) {
    s32 previous = Record(self)->field07;
    SetPreviousCropPlotState(Record(self), previous);
    s32 next = SetCropPlotState(Record(self), stage);
    return (self->*farmPlotStateTable[next].enter)(event);
}

u32 CalculateSoilWaterLoss() {
    const GameTime* clock = gClock;
    u32 amount = lbl_8024FAAC[clock->Season() % 4] * 15;
    u32 multiplier = lbl_8024FABC[clock->Hour() % 4];
    return multiplier * amount / 100;
}

s32 DispatchFarmActionCompletion(CropActor* self, StateEvent* event) {
    if (event->kind == 28) {
        AdvanceFarmActionPhase(self);
        return DispatchCrop(self, event);
    }
    return 3;
}

static inline void* MessageWindow() {
    return gDialogTask;
}

static inline s32 MessageResult(u32 active) {
    s32 result = 3;
    if (active)
        result = 0;
    return result;
}

s32 TryOpenCropInspection(CropActor* self) {
    void* window = MessageWindow();
    ClearFarmAction(self);
    s32 stage = Record(self)->field07;
    SavedCrop* record = Record(self);
    s32 message = lbl_8024FACC[stage];
    CropItem crop(record->seed);
    if (IsCropCrowded(record) || HasUnsuitableCropConditions(record) || (stage == 9 && !record->flags.Get(2))) {
        message = 36;
    }
    s32 detail = 51;
    if (!record->flags.Get(3)) {
        if (self->plot->soil & 4)
            detail = 49;
        if (self->plot->soil & 2)
            detail = 48;
        if (self->plot->soil & 1)
            detail = 47;
    } else if (IsCropCrowded(record)) {
        detail = 44;
    } else if (HasUnsuitableCropConditions(record)) {
        detail = 43;
    } else if (IsCropWilting(record)) {
        detail = 42;
    } else if (stage == 3 || stage == 12) {
        detail = 46;
    } else if (stage == 8 || stage == 16) {
        detail = 45;
    } else if (crop.Kind() == 2 || crop.Kind() == 3) {
        detail = 50;
    }
    SetDialogueArgument(window, 0, message);
    SetDialogueArgument(window, 1, detail);
    SetDialogueArgument(window, 2, GetCropSpecies(&crop));
    self->flags[1].value = TryOpenDialogueWindow(window, 1, 51, 207, -1, 112, 0, 0) ? 1 : 0;
    return MessageResult(self->flags[1].value);
}
} // extern "C"
