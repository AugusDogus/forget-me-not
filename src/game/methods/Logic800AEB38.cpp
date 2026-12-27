#ifdef AWL_HOST
#include "game/BirdRecord.h"
#include "game/Horse.h"
#include "game/SaveGame.h"

extern "C" {
void ReduceHorseCleanlinessInBarn(Horse* self) {
    u32 amount = (u32(self->cleanliness.value) - gSaveGame->barn.feed.value) / 4 + 5;
    self->cleanliness.Subtract(amount);
}

void ReduceCompanionCleanlinessInBarn(CompanionData* self) {
    u32 amount = (u32(gSaveGame->barn.feed.value) - self->cleanliness.value) / 4 + 5;
    self->cleanliness.Set(self->cleanliness.value - s32(amount));
}
}
#else
#include "game/Field.h"

namespace {
struct AnimalStat {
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

void ReduceHorseCleanlinessInBarn(void* self) {
    AnimalStat& stat = Field<AnimalStat>(self, 0xA8);
    u32 amount = (stat.Get() - Field<u32>(gSaveGame, 0x123D4)) / 4 + 5;
    stat.Subtract(amount);
}

void ReduceCompanionCleanlinessInBarn(void* self) {
    AnimalStat& stat = Field<AnimalStat>(self, 0x90);
    u32 amount = (Field<u32>(gSaveGame, 0x123D4) - stat.Get()) / 4 + 5;
    stat.Subtract(amount);
}
}
#endif
