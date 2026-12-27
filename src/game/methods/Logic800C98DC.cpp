#include "game/AnimalMovement.h"
#include "game/Barn.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/Item.h"
#include "game/Task.h"
#include "game/Random.h"
#include "game/LivestockRecord.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
typedef SaveGame AnimalSave;
#else
struct AnimalSave {
    u8 field00[0x11CC4];
    s32 heldItem;
    u8 field11CC8[0x123D0 - 0x11CC8];
    Barn barn;
    u8 field124A4[0x299A6 - 0x123D0 - sizeof(Barn)];
    u8 facility2;
    u8 field299A7[9];
    u8 calfFeedPending;
    u8 field299B1[0x29C78 - 0x299B1];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];
};
#endif

extern "C" {
extern s32 lbl_8034759C;
extern s32 lbl_803475A0;
extern s32 lbl_803475A4;
extern s32 lbl_803475A8;
extern s32 lbl_803475AC;
extern s32 lbl_803475B0;
extern s32 lbl_803476A4;
extern s32 lbl_803476A8;
extern s32 lbl_803476AC;
extern s32 lbl_803476B0;
extern s32 lbl_803476B4;
extern s32 lbl_803476B8;
extern s32 lbl_803476BC;
extern s32 lbl_803476C0;
#ifdef AWL_HOST
Barn* GetEventBarn(void*);
#else
extern AnimalSave* gSaveGame;
#endif
extern void* gFieldManager;
extern const Vec stressTarget = {197.0f, 13.0f, 134.9f};

u8 IsCalfKind(s32);
u8 FindNearestGrassPatch(void*, Vec*, const Vec*, s32);
u8 IsCowMilkingWindowOpen(Livestock*);
u8 ShouldCowVisitMilkingStation(Livestock*);
u8 IsCalfOldEnoughForFodder(Livestock*);
void CheckCalfBarnApproach(Livestock*, s32, const Vec*);
u8 TrySelectCowAffinityTarget(Livestock*, s32, const Vec*);
void RetryCowMovement(Livestock*, const Vec*, const Vec*, s32, s32, s32);

static inline s32 Roll(s32 minimum, const s32& maximum) {
    return minimum + NextRandom() % (maximum - minimum + 1);
}

static inline void CheckHunger(Livestock* self) {
    if (self->movement.mode == 4 || self->hungry == 1) {
        return;
    }
    u32 chance;
    if (self->feed.value <= lbl_8034759C) {
        chance = 100;
    } else if (self->feed.value <= lbl_803475A0) {
        chance = 3;
    } else if (self->feed.value <= lbl_803475A4) {
        chance = 2;
    } else if (self->feed.value <= lbl_803475A8) {
        chance = 1;
    } else {
        chance = 0;
    }
    if (Roll(lbl_803475AC, lbl_803475B0) <= chance) {
        self->hungry = 1;
    }
}

static inline bool HasFeed(AnimalSave* save, s32 id) {
#ifdef AWL_HOST
    Barn& barn = *GetEventBarn(save);
#else
    Barn& barn = save->barn;
#endif
    return barn.HasFeed(barn.Find(id));
}

void UpdateCowMovementTargets(Livestock* self, const Vec* position, const Vec* direction, s32 room, s32 mode,
                 s32 actor) {
    GameTime* clock = gClock;
    u32 hour = clock->Hour();
    u32 minutes = clock->Minute() + clock->Hour() * 60;
    AnimalSave* save = gSaveGame;
    if (save->facility2 && (hour < 12 || hour > 14) && self->movement.mode != 4 &&
        self->movement.mode != 12 && IsCowMilkingWindowOpen(self) && self->moved && ShouldCowVisitMilkingStation(self)) {
        SetAnimalPresetDestination(&self->movement, 4, room, position, -1);
    }

    if (IsCalfKind(self->kind)) {
        if (!self->fed && IsCalfOldEnoughForFodder(self)) {
            if (!self->hungry) {
                CheckHunger(self);
                if (self->hungry) {
                    SetAnimalPresetDestination(&self->movement, 6, room, position, -1);
                }
            } else if (save->calfFeedPending) {
                SetAnimalPresetDestination(&self->movement, 6, room, position, -1);
            } else {
                CheckCalfBarnApproach(self, room, position);
            }
        } else {
            CheckCalfBarnApproach(self, room, position);
        }
    } else {
#ifdef AWL_HOST
        Barn& barn = *GetEventBarn(save);
        if (room == 7 && self->field172 && barn.HasAnyFeed() &&
            ((minutes >= 630 && minutes <= 690) || (minutes >= 1230 && minutes <= 1290))) {
            s32 stall = barn.NearestFed(position);
            if (stall != -1) {
                SetAnimalTargetOnModeChange(&self->movement, 12, barn.Position(stall), room, position, stall);
            }
        }
#else
        if (room == 7 && self->field172 && save->barn.HasAnyFeed() &&
            ((minutes >= 630 && minutes <= 690) || (minutes >= 1230 && minutes <= 1290))) {
            u32 stall = save->barn.NearestFed(position);
            if (stall != -1) {
                SetAnimalTargetOnModeChange(&self->movement, 12, save->barn.Position(stall), room, position, stall);
            }
        }
#endif
        if (!self->hungry) {
            CheckHunger(self);
        }

        if (room == 7) {
            AnimalSave* current = gSaveGame;
            if (self->hungry && (!self->field172 || HasFeed(current, self->id))) {
#ifdef AWL_HOST
                s32 stall = barn.Find(self->id);
                SetAnimalTargetOnModeChange(&self->movement, 13, barn.Position(stall), room, position, stall);
#else
                SetAnimalTargetOnModeChange(&self->movement, 13, save->barn.Position(save->barn.Find(self->id)),
                            room, position, save->barn.Find(self->id));
#endif
            }
        } else if (room == 1 && self->hungry) {
            Vec target;
            if (FindNearestGrassPatch(gFieldManager, &target, position, 1)) {
                if (position->x != target.x || position->z != target.z) {
                    SetAnimalTargetOnModeChange(&self->movement, 14, &target, room, position, -1);
                }
            }
        }
    }
    if (self->movement.Mode() != 20) {
        AnimalMovement next = self->movement;
        if (!AdvanceAnimalMovement(&next, true) && !next.arrived) {
            RetryCowMovement(self, position, direction, room, mode, actor);
        }
    }
}

static inline u32 ItemFlags(s32 id) {
    const ItemInfo* item = itemTable;
    item = &itemTable[id];
    return item->flags;
}

static inline u8 FollowActor(Livestock* self, const Vec* position, s32 room) {
    if (self->field172 && room == gSaveGame->rooms[0] &&
#ifdef AWL_HOST
        (ItemFlags(gSaveGame->player.item) & 2) &&
#else
        (ItemFlags(gSaveGame->heldItem) & 2) &&
#endif
        PSVECSquareDistance(position, &gSaveGame->positions[0]) < 10.0f) {
        SetAnimalFollowTarget(&self->movement, 19, 0, room, position);
        return 1;
    }
    if (self->movement.mode == 12) {
        return 0;
    }
    if (TrySelectCowAffinityTarget(self, room, position)) {
        return 1;
    }
    return 0;
}

static inline void ChooseMovement(Livestock* self, const Vec* position, const Vec* direction,
                                  s32 room) {
    if (IsCalfKind(self->kind)) {
        SetAnimalPresetDestination(&self->movement, 8, room, position, -1);
        return;
    }
    if (FollowActor(self, position, room)) {
        return;
    }
    s32 stress = self->stress.value;
    if (stress >= lbl_803476A4) {
        s32 weighted = stress * lbl_803476B0;
        if (Roll(lbl_803476A8, lbl_803476AC) <= (weighted + 5000) * 5 / 1000) {
            Vec target = stressTarget;
            SetAnimalTargetOnModeChange(&self->movement, 17, &target, room, position, -1);
            return;
        }
    }
    if (room == 7) {
        if (self->field172 && Roll(lbl_803476B4, lbl_803476B8) <= 75) {
            SetAnimalPresetDestination(&self->movement, 3, room, position, -1);
        } else if (Roll(lbl_803476BC, lbl_803476C0) <= 20) {
            SetAnimalPresetDestination(&self->movement, 2, room, position, -1);
        } else {
            ChooseAnimalWanderTarget(&self->movement, room, position, direction);
        }
    } else {
        ChooseAnimalWanderTarget(&self->movement, room, position, direction);
    }
}

void ChooseInitialCowMovement(Livestock* self, const Vec* position, const Vec* direction, s32 room) {
    ChooseMovement(self, position, direction, room);
}

void RetryCowMovement(Livestock* self, const Vec* position, const Vec* direction, s32 room, s32, s32) {
    ChooseMovement(self, position, direction, room);
    if (self->movement.mode == 20) {
        ChooseAlternateAnimalWanderTarget(&self->movement, room, position, direction);
    }
}
}
