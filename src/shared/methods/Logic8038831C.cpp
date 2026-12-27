#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
struct BoundedValue {
    s16 current;
    s16 maximum;
    s16 minimum;
};

#endif

extern "C" {
extern s32 lbl_1_data_7A3C;
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
void SendFacilityItemReply(MiniObjectFacility*, s32, s32);

s32 WithdrawMiniFodder(MiniObjectFacility* self, StateEvent*) {
#ifdef AWL_HOST
    LimitedValue<s16>& stock = gSaveGame->field27E40;
    stock.Set(stock.value - lbl_1_data_7A3C);
#else
    BoundedValue& value = Field<BoundedValue>(gSaveGame, 0x27E40);
    s32 amount = lbl_1_data_7A3C;
    if (amount < 0) {
        if (value.current <= value.maximum - amount) {
            value.current -= amount;
        } else {
            value.current = value.maximum;
        }
    } else if (amount <= value.current - value.minimum) {
        value.current -= amount;
    } else {
        value.current = value.minimum;
    }
#endif

    SendFacilityItemReply(self, 1, 3);
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

extern s32 lbl_1_data_7A40;

#ifdef AWL_HOST
s32 StoreMiniFodder(MiniObjectFacility*) {
    LimitedValue<s16>& stock = gSaveGame->field27E40;
    const s32 amount = lbl_1_data_7A40;
    const s32 previous = stock.value;
    stock.Set(previous + amount);
    return amount < 0 ? stock.minimum - amount : previous;
#else
static inline s32 AddBounded(BoundedValue& value, s32 amount) {
    if (amount < 0) {
        s32 threshold = value.minimum - amount;
        if (threshold <= value.current) {
            value.current += amount;
        } else {
            value.current = value.minimum;
        }
        return threshold;
    }

    s16 previous = value.current;
    if (amount <= value.maximum - previous) {
        value.current += amount;
    } else {
        value.current = value.maximum;
    }
    return previous;
}

s32 StoreMiniFodder(MiniObjectFacility*) {
    return AddBounded(Field<BoundedValue>(gSaveGame, 0x27E40), lbl_1_data_7A40);
#endif
}
}
