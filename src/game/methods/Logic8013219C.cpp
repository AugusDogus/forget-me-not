#include "game/Field.h"
#ifdef AWL_HOST
#include "game/FarmOrders.h"
#include "game/OrderManager.h"
#endif
#include "dolphin/types.h"

extern "C" {
extern const s32 upgradeDelays[4] = {5, 5, 1, 1};

#ifdef AWL_HOST
bool StartFacilityUpgrade(UpgradeOrder* self, s32 state) {
    if (self->state != 5 || state < 0 || state >= 4) return false;
    self->state = state;
    self->count = upgradeDelays[state];
    self->active = false;
    return true;
}
#else
bool StartFacilityUpgrade(void* self, s32 state) {
    if (Field<s32>(self, 8) != 5) {
        return false;
    }
    Field<s32>(self, 8) = state;
    Field<s16>(self, 0xC) = upgradeDelays[state];
    Field<u8>(self, 0xE) = 0;
    return true;
}
#endif
}

#ifdef AWL_HOST
extern "C" {
void* memcpy(void*, const void*, unsigned long);
void* memset(void*, int, unsigned long);

u32 RecordBreedingNotice(AnimalOrders* self, const char* name, const u8* secondName, s32 first, s32 second,
                         const u32* date, s16 amount, u8 kind, u32 flag) {
    AnimalOrders::Data& data = self->data;
    memcpy(data.firstName, name, sizeof(data.firstName));
    if (secondName) {
        memcpy(data.secondName, secondName, sizeof(data.secondName));
    } else {
        memset(data.secondName, 0, sizeof(data.secondName));
    }
    data.first = first;
    data.second = second;
    data.secondDate = *date;
    data.count = amount;
    data.kind = kind;
    u32 flags = data.flags;
    data.flags |= 1u << flag;
    return flags;
}

void RecordSupplyOrderNotice(AnimalOrders* self, s32 id, const u32* date, s32 index, u32 flag) {
    self->data.ids[index] = id;
    self->data.lastDate = *date;
    self->data.flags |= 1u << flag;
}
}
#else
struct EventRecord {
    u8 prefix[0x20];
    char name[15];
    char secondName[15];
    s32 first;
    s32 second;
    u32 data;
    s16 amount;
    u8 kind;
    u8 reserved[0x11];
    u32 flags;
};

extern "C" {
void* memcpy(void*, const void*, unsigned long);
void* memset(void*, int, unsigned long);

u32 RecordBreedingNotice(EventRecord* self, const char* name, const char* secondName, s32 first, s32 second,
                const u32* data, s16 amount, u8 kind, u32 flag) {
    memcpy(self->name, name, sizeof(self->name));
    if (secondName) {
        memcpy(self->secondName, secondName, sizeof(self->secondName));
    } else {
        memset(self->secondName, 0, sizeof(self->secondName));
    }
    self->first = first;
    self->second = second;
    self->data = *data;
    self->amount = amount;
    self->kind = kind;
    u32 flags = self->flags;
    self->flags = flags | (1u << flag);
    return flags;
}
}

struct EventSelection {
    u8 prefix[0x50];
    s32 ids[3];
    u32 data;
    u32 flags;
};

extern "C" void RecordSupplyOrderNotice(EventSelection* self, s32 id, const u32* data, s32 index, u32 flag) {
    self->ids[index] = id;
    self->data = *data;
    self->flags |= 1u << flag;
}

#endif

#ifdef AWL_HOST
extern "C" void ResetOrderDeliveryState(OrderManager* self) {
    for (s32 i = 0; i < 3; ++i) {
        self->ids[i] = 0;
    }
    self->current = -1;
    for (s32 i = 0; i < 5; ++i) {
        self->flags[i] = false;
    }
}

extern "C" s32 GetDeliveredToolId(const OrderManager* self, s32 index) {
    return self->ids[index];
}
#else
extern "C" void ResetOrderDeliveryState(u8* self) {
    for (s32 i = 0; i < 3; ++i) {
        Field<s32>(self + i * 4, 0x374) = 0;
    }
    Field<s32>(self, 0x370) = -1;
    Field<u8>(self, 0x380) = 0;
    Field<u8>(self, 0x381) = 0;
    Field<u8>(self, 0x382) = 0;
    Field<u8>(self, 0x383) = 0;
    Field<u8>(self, 0x384) = 0;
}

extern "C" s32 GetDeliveredToolId(const u8* self, s32 index) {
    return reinterpret_cast<const s32*>(self + 0x374)[index];
}
#endif

extern "C" {
extern const u16 linkNameCharacterCodes[];
extern const u32 lbl_8034BDE8;

u16 DecodeLinkNameCharacter(u8 id) {
    --id;
    if (id < lbl_8034BDE8) {
        return linkNameCharacterCodes[id];
    }
    return 0;
}
}
