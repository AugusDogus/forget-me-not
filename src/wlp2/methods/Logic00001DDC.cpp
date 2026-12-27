#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/Virtual.h"
#include "wlp2/DigTile.h"
#ifdef AWL_HOST
#include "game/ItemGroups.h"
#include "game/RoomPiece.h"
#include "game/SaveGame.h"

DigTile::DigTile() {
    cosine = cos(3.1415927f);
    rangeSquared = 1.0f;
}

DigTile::~DigTile() {}

void DigTile::GetTarget(TargetId* target) {
    target->kind = 18;
    target->index = 17 + state;
}
#else
DigTile::DigTile() : object(NULL), state(0), index(0), active(0) {
    facing = cos(3.1415927f);
    radiusSquared = 1.0f;
}

DigTile::~DigTile() {}

void DigTile::GetIds(s32* out) {
    s32 current = state;
    out[0] = 18;
    out[1] = 17 + current;
}

DigGroundObject::DigGroundObject() : DigMapObject(-1, -1, -1) {}

DigGroundObject::~DigGroundObject() {}
#endif

extern "C" {
#ifdef AWL_HOST
s32 EnterDigTileState(DigGroundStates*, s32);
void RegisterPositionedActor(ItemGroups*, LinkedActor*);
RoomPiece* FindRoomObjectById(RoomPieces*, s32);
RoomPiece::ParentMatrix GetRoomObjectParentPosition(RoomPiece*, Vec*);
s32 SetActorLocation(ItemGroup59&, s32, Vec*);

void InitializeDigTile(DigTile* self, s32 index) {
    self->id = index + 0x4B5;
#else
extern void* gItemGroups;
extern void* gRoomObjects;
extern u8* gSaveGame;
s32 EnterDigTileState(DigTile*, s32);
void RegisterPositionedActor(void*, void*);
void* FindRoomObjectById(void*, s32);
void GetRoomObjectParentPosition(void*, Vec*);
s32 SetActorLocation(DigObjectLink<2>&, s32, const Vec*);

void InitializeDigTile(DigTile* self, s32 index) {
    self->ids[0] = index + 0x4B5;
    self->ids[1] = 11;
    self->ids[2] = 0x36;
#endif
    RegisterPositionedActor(gItemGroups, self);
    self->object = FindRoomObjectById(gRoomObjects, index + 0x139);
    Vec position;
    GetRoomObjectParentPosition(self->object, &position);
    position.x += 0.5f;
    position.z -= 0.5f;
    SetActorLocation(*self, 40, &position);
#ifdef AWL_HOST
    if (gSaveGame->report.counts[index] > 0) {
#else
    if (Field<s16[128]>(gSaveGame, 0x14C0C)[static_cast<s16>(index)] > 0) {
#endif
        self->state = 1;
    } else {
        self->state = 0;
    }
    self->index = index;
    EnterDigTileState(self, self->state);
}
}

struct DigItem {
    s32 id;
    s16 value;
    s16 weight;
    u8 chapters;
    u8 repeatable;
    u8 enabled;
};

#ifdef AWL_HOST
static inline void SetDigItem(ReportRecord& record, const DigItem& item) {
    record.value = item.id;
    record.first = item.value;
    record.second = item.weight;
    record.field12C = item.chapters;
    record.field12D = item.repeatable;
    record.field12E = item.enabled;
}
#else
struct DigRecord {
    u8 header[8];
    s16 counts[128];
    u8 fields[18];
    u8 results[5];
    s16 total;
    DigItem result;
    u8 field130;
};
#endif

extern "C" {
extern f32 digChances[18];
extern f32 totalDigChance;
extern s32 lbl_3_data_AD8;
extern s32 lbl_3_data_ADC;
extern s32 lbl_3_data_AE0;
extern s32 lbl_3_data_AE4;
DigItem* GetDigItem(s32);
DigItem* GetDigTablet(s32);
#ifdef AWL_HOST
ReportRecord* ClearDigItemResult(ReportRecord*);
#else
void ClearDigItemResult(DigRecord*);
#endif
bool RollDigSuccess(DigTile*);
bool RollDigTabletChance(DigTile*);
bool HasAvailableDigTablet(DigTile*);
s32 FindAvailableDigTablet(DigTile*);
s32 RollDigItemIndex(DigTile*);

bool ResolveDigAttempt(DigTile* self) {
#ifdef AWL_HOST
    ReportRecord& record = gSaveGame->report;
#else
    DigRecord& record = Field<DigRecord>(gSaveGame, 0x14C04);
    typedef Method2<4, 0x18, bool, s32, s32> Inventory;
    Inventory& items = Field<Inventory>(gSaveGame, 0x1188C);
#endif
    if (RollDigSuccess(self)) {
        if (RollDigTabletChance(self)) {
            s32 tablet = FindAvailableDigTablet(self);
            if (tablet != 6) {
                record.field130 = true;
                record.results[static_cast<s16>(tablet)] = true;
#ifdef AWL_HOST
                SetDigItem(record, *GetDigTablet(tablet));
#else
                record.result = *GetDigTablet(tablet);
#endif
                record.total = 0;
                ++record.counts[static_cast<s16>(self->index)];
                return true;
            }
        }
        s32 index;
        for (s32 tries = 0; tries < 128; ++tries) {
            index = RollDigItemIndex(self);
#ifdef AWL_HOST
            if (index != 19 && gSaveGame->digFindBox.CanChange(GetDigItem(index)->id, 1)) {
#else
            if (index != 19 && items.Invoke(GetDigItem(index)->id, 1)) {
#endif
                record.fields[static_cast<s16>(index)] = true;
#ifdef AWL_HOST
                SetDigItem(record, *GetDigItem(index));
#else
                record.result = *GetDigItem(index);
#endif
                if (HasAvailableDigTablet(self)) {
                    ++record.total;
                }
                ++record.counts[static_cast<s16>(self->index)];
                return true;
            }
        }
    }
    ClearDigItemResult(&record);
    if (HasAvailableDigTablet(self)) {
        ++record.total;
    }
    ++record.counts[static_cast<s16>(self->index)];
    return false;
}

bool RollDigSuccess(DigTile* self) {
#ifdef AWL_HOST
    ReportRecord& record = gSaveGame->report;
    if (!gSaveGame->digFindBox.HasSpace()) {
#else
    DigRecord& record = Field<DigRecord>(gSaveGame, 0x14C04);
    typedef Method0<4, 0x14, bool> Inventory;
    if (!Field<Inventory>(gSaveGame, 0x1188C).Invoke()) {
#endif
        return false;
    }
    s32 minimum = lbl_3_data_AD8;
    s32 roll = minimum + NextRandom() % (lbl_3_data_ADC - minimum + 1);
    s32 limit = 30.0f / (record.counts[static_cast<s16>(self->index)] + 1);
    return roll < limit;
}

bool RollDigTabletChance(DigTile* self) {
#ifdef AWL_HOST
    ReportRecord& record = gSaveGame->report;
#else
    DigRecord& record = Field<DigRecord>(gSaveGame, 0x14C04);
#endif
    if (record.field130) {
        return false;
    }
    if (!HasAvailableDigTablet(self)) {
        return false;
    }
    s32 minimum = lbl_3_data_AE0;
    s32 roll = minimum + NextRandom() % (lbl_3_data_AE4 - minimum + 1);
    return roll < record.total * record.total / 20;
}

bool HasAvailableDigTablet(DigTile*) {
#ifdef AWL_HOST
    ReportRecord& record = gSaveGame->report;
#else
    DigRecord& record = Field<DigRecord>(gSaveGame, 0x14C04);
#endif
    u32 mask = 1 << gClock->Chapter();
    for (s32 i = 0; i < 5; ++i) {
        if (!record.results[static_cast<s16>(i)]) {
            DigItem* tablet = GetDigTablet(i);
            if (tablet->enabled && (tablet->chapters & mask)) {
                return true;
            }
        }
    }
    return false;
}

s32 FindAvailableDigTablet(DigTile*) {
#ifdef AWL_HOST
    ReportRecord& record = gSaveGame->report;
#else
    DigRecord& record = Field<DigRecord>(gSaveGame, 0x14C04);
#endif
    u32 mask = 1 << gClock->Chapter();
    for (s32 i = 0; i < 5; ++i) {
        if (!record.results[static_cast<s16>(i)]) {
            DigItem* tablet = GetDigTablet(i);
            if (tablet->enabled && (tablet->chapters & mask)) {
                return i;
            }
        }
    }
    return 6;
}

s32 RollDigItemIndex(DigTile*) {
    f32* chances = digChances;
    s32 maximum = 100.0f * (0.5f + totalDigChance);
    s32 roll = NextRandom() % (maximum + 1);
    f32 cumulative = 0.0f;
    for (s32 i = 0; i < 18; ++i) {
        if (chances[i] > 0.0f) {
            f32 weight = 100.0f * chances[i];
            cumulative += weight;
            if (roll < cumulative) {
                return i;
            }
        }
    }
    return 19;
}
}
