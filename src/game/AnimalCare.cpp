#include "game/SaveGame.h"
#include "game/FrameEvents.h"

#ifdef AWL_HOST
FeedBarn::FeedBarn() {
#else
FeedBarn::FeedBarn() : feed(36000, 36000), maximum(36000) {
#endif
    for (u32 i = 0; i < 8; ++i) {
        stalls[i].Reset();
    }
}

extern "C" void ConsumeCoopFeed(CoopFeed* self) {
    s32 count = 0;
    s32 id;
    for (u32 i = 0; i < 8; ++i) {
        id = i + 57;
        const AnimalRecord* animal = FindAnimalRecord(&gSaveGame->animals, id);
        if (animal && animal->id != -1 && gSaveGame->rooms[id] == 9) {
            ++count;
        }
    }
    self->feed.Subtract(count);
}

extern "C" s32 GetEggIncubationMinutesRemaining(const EggIncubator* self) {
    GameTime* clock = gClock;
    GameTime elapsed;
    if (*clock <= self->deadline) {
        elapsed = self->deadline - *clock;
        return elapsed.TotalMinutes();
    }
    elapsed = *clock - self->deadline;
    return -elapsed.TotalMinutes();
}
