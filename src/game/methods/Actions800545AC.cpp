#include "game/Field.h"
#include "game/Memory.h"
#include "game/OrderList.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/ResidentSlots.h"
#include "game/ResidentTask.h"
typedef ResidentSlot ResidentDisplay;
typedef ResidentSlots CharData;
#else
struct ResidentDisplay {
    virtual void Release();
    virtual void Update();
    s32 id, variant;
    bool active;
};

struct ResidentTask {
    s32 type;
    virtual ~ResidentTask();
    Resident* resident;
};
#endif

struct LocationScore {
    s16 id;
    u16 score;
};

template <u32 Capacity> struct LocationScores {
    virtual ~LocationScores() {}
    u32 count;
    LocationScore items[Capacity];
};

#ifndef AWL_HOST
struct CharData;
#endif

extern "C" {
ResidentSave* FindSavedResident(void*, s32);
void SortResidentLocationScoreRange(LocationScores<32>*, u32, u32, bool);
void SortNearbyLocationScoreRange(LocationScores<16>*, u32, u32, bool);
s32 DispatchResidentBehaviorEvent(ResidentTask*, void*);
s32 HandleResidentBehaviorUpdate(ResidentTask*);
s32 CheckResidentBehaviorChange(ResidentTask*);
s32 InterruptResidentBehavior(ResidentTask*);
void QueryActiveResidentAction(void*, void*);
ResidentDisplay* FindSelectedResidentModel(CharData*, s32, bool);
extern void* gSaveGame;
extern CharData* gResidentManager;
void* memset(void*, int, size_t);

void ClearBreedingOrder(OrderList* self) {
    self->data.service.kind = OrderList::NoKind;
    memset(self->data.service.name.text, 0, sizeof(self->data.service.name.text));
    self->data.service.slot = -1;
    self->data.service.partner = -1;
}

ResidentSave* GetResidentSave(Resident* self) {
    return FindSavedResident(gSaveGame, self->id);
}

ResidentDisplay* GetActiveResidentDisplay(Resident* self) {
    ResidentDisplay* model = FindSelectedResidentModel(gResidentManager, self->id, true);
    bool active = false;
    if (model != NULL) {
        active = model->active;
    }
    if (active) {
        return model;
    }
    return NULL;
}

LocationScore* ConstructResidentLocationScore(LocationScore* self) {
    self->id = 0;
    self->score = 0;
    return self;
}

void SortNearbyLocationScores(LocationScores<16>* self, bool descending) {
    if (self->count > 1) {
        SortNearbyLocationScoreRange(self, 0, self->count - 1, descending);
    }
}

void SortResidentLocationScores(LocationScores<32>* self, bool descending) {
    if (self->count > 1) {
        SortResidentLocationScoreRange(self, 0, self->count - 1, descending);
    }
}

s32 UpdateResidentTask(ResidentTask* self, u32) {
    HandleResidentBehaviorUpdate(self);
    return 0;
}

s32 FinishResidentTask(ResidentTask* self, u32) {
    CheckResidentBehaviorChange(self);
    return 0;
}

s32 InterruptResidentTask(ResidentTask* self, u32) {
    InterruptResidentBehavior(self);
    return 0;
}

s32 HandleResidentTaskEvent(ResidentTask* self, void* event) {
    return DispatchResidentBehaviorEvent(self, event);
}

void QueryResidentInteractionTarget(ResidentTask* self, void* target) {
#ifdef AWL_HOST
    QueryActiveResidentAction(self->resident->behaviorStorage, target);
#else
    QueryActiveResidentAction(&Field<u8>(self->resident, 0x198), target);
#endif
}
}
