#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/Virtual.h"
#include "wlp2/DigTile.h"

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

extern "C" {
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
    RegisterPositionedActor(gItemGroups, self);
    self->object = FindRoomObjectById(gRoomObjects, index + 0x139);
    Vec position;
    GetRoomObjectParentPosition(self->object, &position);
    position.x += 0.5f;
    position.z -= 0.5f;
    SetActorLocation(*self, 40, &position);
    if (Field<s16[128]>(gSaveGame, 0x14C0C)[static_cast<s16>(index)] > 0) {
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

struct DigRecord {
    u8 fields[8];
    s16 digs[128];
    u8 found[18];
    u8 tablets[5];
    s16 attempts;
    DigItem result;
    u8 foundTablet;
};

extern "C" {
extern f32 digChances[18];
extern f32 totalDigChance;
extern s32 lbl_3_data_AD8;
extern s32 lbl_3_data_ADC;
extern s32 lbl_3_data_AE0;
extern s32 lbl_3_data_AE4;
DigItem* GetDigItem(s32);
DigItem* GetDigTablet(s32);
void ClearDigItemResult(DigRecord*);
bool RollDigSuccess(DigTile*);
bool RollDigTabletChance(DigTile*);
bool HasAvailableDigTablet(DigTile*);
s32 FindAvailableDigTablet(DigTile*);
s32 RollDigItemIndex(DigTile*);

bool ResolveDigAttempt(DigTile* self) {
    DigRecord& record = Field<DigRecord>(gSaveGame, 0x14C04);
    typedef Method2<4, 0x18, bool, s32, s32> Inventory;
    Inventory& items = Field<Inventory>(gSaveGame, 0x1188C);
    if (RollDigSuccess(self)) {
        if (RollDigTabletChance(self)) {
            s32 tablet = FindAvailableDigTablet(self);
            if (tablet != 6) {
                record.foundTablet = true;
                record.tablets[static_cast<s16>(tablet)] = true;
                record.result = *GetDigTablet(tablet);
                record.attempts = 0;
                ++record.digs[static_cast<s16>(self->index)];
                return true;
            }
        }
        s32 index;
        for (s32 tries = 0; tries < 128; ++tries) {
            index = RollDigItemIndex(self);
            if (index != 19 && items.Invoke(GetDigItem(index)->id, 1)) {
                record.found[static_cast<s16>(index)] = true;
                record.result = *GetDigItem(index);
                if (HasAvailableDigTablet(self)) {
                    ++record.attempts;
                }
                ++record.digs[static_cast<s16>(self->index)];
                return true;
            }
        }
    }
    ClearDigItemResult(&record);
    if (HasAvailableDigTablet(self)) {
        ++record.attempts;
    }
    ++record.digs[static_cast<s16>(self->index)];
    return false;
}

bool RollDigSuccess(DigTile* self) {
    DigRecord& record = Field<DigRecord>(gSaveGame, 0x14C04);
    typedef Method0<4, 0x14, bool> Inventory;
    if (!Field<Inventory>(gSaveGame, 0x1188C).Invoke()) {
        return false;
    }
    s32 minimum = lbl_3_data_AD8;
    s32 roll = minimum + NextRandom() % (lbl_3_data_ADC - minimum + 1);
    s32 limit = 30.0f / (record.digs[static_cast<s16>(self->index)] + 1);
    return roll < limit;
}

bool RollDigTabletChance(DigTile* self) {
    DigRecord& record = Field<DigRecord>(gSaveGame, 0x14C04);
    if (record.foundTablet) {
        return false;
    }
    if (!HasAvailableDigTablet(self)) {
        return false;
    }
    s32 minimum = lbl_3_data_AE0;
    s32 roll = minimum + NextRandom() % (lbl_3_data_AE4 - minimum + 1);
    return roll < record.attempts * record.attempts / 20;
}

bool HasAvailableDigTablet(DigTile*) {
    DigRecord& record = Field<DigRecord>(gSaveGame, 0x14C04);
    u32 mask = 1 << gClock->Chapter();
    for (s32 i = 0; i < 5; ++i) {
        if (!record.tablets[static_cast<s16>(i)]) {
            DigItem* tablet = GetDigTablet(i);
            if (tablet->enabled && (tablet->chapters & mask)) {
                return true;
            }
        }
    }
    return false;
}

s32 FindAvailableDigTablet(DigTile*) {
    DigRecord& record = Field<DigRecord>(gSaveGame, 0x14C04);
    u32 mask = 1 << gClock->Chapter();
    for (s32 i = 0; i < 5; ++i) {
        if (!record.tablets[static_cast<s16>(i)]) {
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
