#include "game/Field.h"
#include "game/IdMapController.h"
#include "game/RoomActors.h"
#ifdef AWL_HOST
#include "game/ResidentRoute.h"
#endif

struct ActionData {
    s32 kind;
    s32 values[3];
};

struct ActionEntry {
    u8 flag;
    ActionData data;
};

union ActionEntryData {
    ActionEntry entry;
    u32 words[5];
};

struct ActionArgs {
    s32 type;
    ActionEntry entry;

    explicit ActionArgs(const ActionEntryData& data) : type(9) {
        ActionEntryData local = data;
        entry = local.entry;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
extern const ActionEntryData emptyResidentActionEvent;
extern const ActionData defaultResidentActionData;
void UpdateResidentActionEffects(void*, s32, s32);
}

#ifdef AWL_HOST
static inline bool ChangeAction(ResidentRoute* self, u32 flags) {
#else
static inline bool ChangeAction(void* self, u32 flags) {
#endif
    ActionEntryData value = emptyResidentActionEvent;
    value.entry.flag = 0;
    value.entry.data = defaultResidentActionData;
    ActionArgs args(value);
    if (flags & 0x800) {
#ifdef AWL_HOST
        Resident* resident = self->resident;
        ReplaceResidentAction(16, resident->priorityStorage, resident, &args);
#else
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(16, resident + 0x2B8, resident, &args);
#endif
        return true;
    }
    return false;
}

#ifndef AWL_HOST
struct RouteSearch {
    u8 data[0x88];
};

struct StartSearch {
    u8 data00[0xC];
    u32 start;
    u8 data10[0x18];
};

struct ResidentRoute {
    u8 header[8];
    Resident* resident;
    u8 details[0xC];
    s32 location;
    s32 state;
    s32 key;
    u8 info[0x10];
    s32 next;
    IdMapController map;
    StartSearch search;
    RouteSearch path;
};
#endif

extern "C" {
bool HasResidentRouteSearchLock(Resident*);
bool TryAcquireResidentRouteSearchLock(Resident*);
#ifndef AWL_HOST
IdHistory* GetResidentMapHistory(Resident*);
void ReserveResidentMapKey(Resident*, s32, u32);
s32 StepRouteStartSearch(StartSearch*);
#endif
void SetRouteSearchMap(RouteSearch*, const IdMapController*);
bool SetRouteSearchStart(RouteSearch*, u32);
bool SetRouteSearchGoal(RouteSearch*, u32);
s32 StepRouteSearch(RouteSearch*);
u32 FindRoutePointOffset(const IdMapController*, u32);
}

static inline bool FindStart(ResidentRoute* self, bool immediate) {
    if (immediate) {
        while (StepRouteStartSearch(&self->search) == 0) {
        }
        return true;
    }
    for (u32 i = 0; i < 64; ++i) {
        if (StepRouteStartSearch(&self->search) != 0) {
            return true;
        }
    }
    return false;
}

static inline void BeginPath(ResidentRoute* self) {
    s32& state = self->state;
    s32& next = self->next;
    s32& key = self->key;
    state = 4;
    next = 2;
    SetRouteSearchMap(&self->path, &self->map);
#ifdef AWL_HOST
    if (SetRouteSearchStart(&self->path, self->search.best)) {
        s32 location = self->action.location;
#else
    if (SetRouteSearchStart(&self->path, self->search.start)) {
        s32 location = self->location;
#endif
        key = self->map.Select(location, GetResidentMapHistory(self->resident));
        if (SetRouteSearchGoal(&self->path, FindRoutePointOffset(&self->map, key))) {
            if (self->map.ValueForKey(key) == -1) {
                ReserveResidentMapKey(self->resident, self->map.map, key);
            }
            state = 3;
            next = 0;
        }
    }
}

static inline bool FindPath(ResidentRoute* self, bool immediate) {
    s32& next = self->next;
    if (next == 0) {
        if (immediate) {
            while (next == 0) {
                next = StepRouteSearch(&self->path);
            }
            return true;
        }
        for (u32 i = 0; i < 256; ++i) {
            next = StepRouteSearch(&self->path);
            if (next != 0) {
                return true;
            }
        }
    }
    return false;
}

#ifdef AWL_HOST
extern "C" bool StepResidentRouteSearch(ResidentRoute* self, u32 flags) {
#else
extern "C" s32 StepResidentRouteSearch(ResidentRoute* self, u32 flags) {
#endif
    if (!ChangeAction(self, flags)) {
        UpdateResidentActionEffects(self->resident, flags, -1);
        bool ready = HasResidentRouteSearchLock(self->resident);
        bool immediate = (flags & 0x600) != 0;
        s32& state = self->state;
        switch (state) {
        case 1:
            if (!ready) {
                TryAcquireResidentRouteSearchLock(self->resident);
            }
            if (FindStart(self, immediate)) {
                if (ready) {
                    BeginPath(self);
                } else {
                    state = 2;
                }
            }
            break;
        case 2:
            if (TryAcquireResidentRouteSearchLock(self->resident)) {
                BeginPath(self);
            }
            break;
        case 3:
            if (FindPath(self, immediate)) {
                state = 4;
            }
            break;
        }
        return 0;
    }
    return 1;
}
