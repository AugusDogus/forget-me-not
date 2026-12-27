#include "game/Field.h"
#include "game/Virtual.h"
#ifdef AWL_HOST
#include "game/LivestockRecord.h"
#include "game/SaveGame.h"
#endif

extern "C" u8 CanGuideLargeAnimal(const void* self) {
#ifdef AWL_HOST
    switch (static_cast<const CowController*>(self)->state) {
#else
    switch (Field<s32>(self, 0xD4)) {
#endif
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
        return 0;
    default:
        return 1;
    }
}

#ifdef AWL_HOST
extern "C" {
void ReduceCowCleanlinessInBarn(Livestock* self) {
    u32 amount = (u32(gSaveGame->barn.feed.value) - self->cleanliness.value) / 4 + 5;
    self->cleanliness.Subtract(amount);
}

u8 IsGameTimeUnset(const GameTime*);
s32 GetCowBreedIndex(Livestock*, s32);
#else
namespace {
struct BoundedValue {
    u32 value;
    u32 maximum;
    u32 minimum;

    u32 Get() const {
        return value;
    }

    void Subtract(u32 amount) {
        if (amount <= Get() - minimum) {
            value -= amount;
        } else {
            value = minimum;
        }
    }
};
} // namespace

extern "C" {
extern void* gSaveGame;

void ReduceCowCleanlinessInBarn(void* self) {
    BoundedValue& stat = Field<BoundedValue>(self, 0x94);
    u32 amount = (Field<u32>(gSaveGame, 0x123D4) - stat.Get()) / 4 + 5;
    stat.Subtract(amount);
}

u8 IsGameTimeUnset(s32*);
s32 GetCowBreedIndex(void*, s32);
#endif
extern s32 lbl_80347518;
extern s32 lbl_8034751C;
extern s32 lbl_80347520;
extern s32 lbl_80347524;

#ifdef AWL_HOST
s32 GetCowMilkItem(Livestock* self) {
    if (!IsGameTimeUnset(&self->calving) && self->calving.Days(NULL) <= 3) {
        return 6;
    }
    switch (GetCowBreedIndex(self, self->kind)) {
    default: return lbl_80347518 + self->grade.value;
    case 1: return lbl_8034751C + self->grade.value;
    case 2: return lbl_80347520 + self->grade.value;
    case 3: return lbl_80347524 + self->grade.value;
    }
}
#else
s32 GetCowMilkItem(u8* self) {
    if (!IsGameTimeUnset(reinterpret_cast<s32*>(self + 0x124)) &&
        reinterpret_cast<Method1<4, 0xC, u32, s32>*>(self + 0x124)->Invoke(0) <= 3) {
        return 6;
    }

    switch (GetCowBreedIndex(self, Field<s32>(self, 0))) {
    case 0:
    default:
        return lbl_80347518 + Field<s32>(self, 0x164);
    case 1:
        return lbl_8034751C + Field<s32>(self, 0x164);
    case 2:
        return lbl_80347520 + Field<s32>(self, 0x164);
    case 3:
        return lbl_80347524 + Field<s32>(self, 0x164);
    }
}
#endif
}
