#ifdef AWL_HOST
#include "game/FarmOrders.h"
#include "game/Memory.h"

extern "C" {
void* memcpy(void*, const void*, size_t);

s32 RecordAnimalSaleNotice(AnimalOrders* self, const char* name, s32 id, const u32* date, s32 flag) {
    memcpy(self->data.name, name, sizeof(self->data.name));
    self->data.id = id;
    self->data.date = *date;
    u32 previous = self->data.flags;
    self->data.flags |= 1U << flag;
    return previous;
}
}
#else
#include "game/Memory.h"

struct AnimalSaleNotices {
    u8 field00[8];
    char name[15];
    s32 saleId;
    u32 ticks;
    u8 field20[0x40];
    u32 flags;
};

extern "C" {
void* memcpy(void*, const void*, size_t);

s32 RecordAnimalSaleNotice(AnimalSaleNotices* notices, const char* name, s32 saleId, u32* ticks, s32 flag) {
    memcpy(notices->name, name, sizeof(notices->name));
    notices->saleId = saleId;
    notices->ticks = *ticks;
    u32 previous = notices->flags;
    notices->flags = previous | (1U << flag);
    return previous;
}
}
#endif
