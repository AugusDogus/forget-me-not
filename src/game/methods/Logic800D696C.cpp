#include "game/ReportRecord.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/Task.h"
#include "game/Virtual.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif

// The report direction vectors and virtual tables share a single data pool.
#ifdef __MWERKS__
static Vec reportNorth = axisNorth;
static Vec reportSouth = axisSouth;
static Vec reportWest = axisWest;
static Vec reportEast = axisEast;
#endif

struct ReportEvent {
    s32 sender;
    s32 type;
    saddr parameter;
    s32 state;
    s32 recipient;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    ReportEvent()
        : sender(0x13F), type(0x31), parameter(0xD8), state(0), recipient(1), target(-1), index(-1),
          object(0), position(origin), angle(0.0f) {}

    virtual ~ReportEvent() {}
};

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
extern void* gRuntimeState;
#endif
s32 SendActorMessage(ReportEvent*);
void ResetReportRecord(ReportRecord*);
ReportRecord* ClearDigItemResult(ReportRecord*);
}

ReportRecord::ReportRecord() {
    ResetReportRecord(this);
}

ReportRecord::~ReportRecord() {}

extern "C" void ResetReportRecord(ReportRecord* self) {
    s32 i;
    for (i = 0; i < 128; ++i) {
        self->counts[i] = 0;
    }
    for (i = 0; i < 5; ++i) {
        self->results[i] = 0;
    }
    for (i = 0; i < 18; ++i) {
        self->fields[i] = 0;
    }
    self->total = 0;
    ClearDigItemResult(self);
    self->field130 = 0;
    self->active = 0;
    self->locked = 0;
    self->hasTablet = 0;
    self->addedAll = 0;
    self->findCount = 0;
    self->lastFind = 0;
    self->result = 5;
}

extern "C" void ClearReportCounts(ReportRecord* self) {
    s32 i;
    for (i = 0; i < 128; ++i) {
        self->counts[i] = 0;
    }
}

extern "C" void BeginReportSession(ReportRecord* self) {
#ifdef AWL_HOST
    gRuntimeState->field4C = gSaveGame->player.item;
#else
    Field<s32>(gRuntimeState, 0x4C) = Field<s32>(gSaveGame, 0x11CC4);
#endif
    self->active = 1;
    self->locked = 0;
    self->value = 0;
    self->first = 0;
    self->second = 0;
    self->field12C = 0;
    self->field12D = 0;
    self->field12E = 0;
    self->field130 = 0;
    self->hasTablet = 0;
    self->addedAll = 0;
    self->findCount = 0;
    self->lastFind = 0;
    self->result = 5;
#ifdef AWL_HOST
    gSaveGame->digFindBox.Clear();
#else
    Field<Method0<4, 0xC, void> >(gSaveGame, 0x1188C).Invoke();
#endif
    ReportEvent event;
    SendActorMessage(&event);
}

#ifdef AWL_HOST
static inline EventBits<16>& ReportFlags(SaveGame* save) {
    return save->eventFlags.story;
}
#else
static inline PriorityMask& ReportFlags(u8* save) {
    return Field<PriorityMask>(save + 0x10000, 0x207C);
}
#endif

extern "C" void SetReportResult(ReportRecord* self, s32 result) {
#ifdef AWL_HOST
    SaveGame* save = gSaveGame;
#else
    u8* save = gSaveGame;
#endif
    if (result == 3) {
        ReportFlags(save)[62].Set();
        self->locked = 1;
        self->result = result;
    } else if (!self->locked) {
        switch (result) {
        case 0:
            ReportFlags(save)[64].Set();
            self->locked = 1;
            break;
        case 1:
            ReportFlags(save)[61].Set();
            self->locked = 1;
            break;
        case 2:
            ReportFlags(save)[63].Set();
            self->locked = 1;
            break;
        }
        self->result = result;
    }
}
