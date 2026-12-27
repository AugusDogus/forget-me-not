#include "game/AnimalMovement.h"
#include "game/Field.h"
#include "game/Barn.h"

#ifdef AWL_HOST
#include "game/BirdRecord.h"
#include "game/SaveGame.h"
typedef CompanionData Animal;
#else
namespace {
struct Animal {
    s32 kind;
    s32 subtype;
    s32 id;
    u8 field0C[0x18];
    AnimalMovement movement;
    u8 field6C[0x30];
    s32 feed;
    s32 maxFeed;
    s32 minFeed;

    bool Hungry() const {
        return feed == minFeed;
    }
};

struct Save {
    u8 field00[0x123D0];
    Barn barn;
};
} // namespace
#endif

extern "C" {
#ifdef AWL_HOST
Barn* GetEventBarn(SaveGame*);
#else
extern Save* gSaveGame;
#endif
extern void* gFieldManager;
extern s32 lbl_80347314;
u8 FindNearestGrassPatch(void*, Vec*, const Vec*, s32);
s32 CheckCompanionFeedApproach(Animal*, const Vec*, const Vec*, s32, const Vec*);
s32 ChooseCompanionMovingFeedMotion(Animal*);
s32 ChooseCompanionAlternateFeedMotion(Animal*);
s32 ChooseCompanionDefaultFeedMotion(Animal*);

static inline void ChooseMotion(s32& motion, Animal* self, const Vec* position,
                                const Vec* direction, s32 room, u8 first, u8 second) {
    if (first) {
        motion = ChooseCompanionMovingFeedMotion(self);
    } else if (second) {
        motion = ChooseCompanionAlternateFeedMotion(self);
    } else {
        motion = ChooseCompanionDefaultFeedMotion(self);
    }
    if (motion == 0) {
        ChooseAnimalWanderTarget(&self->movement, room, position, direction);
    }
}

s32 ChooseCompanionFeedingMotion(Animal* self, const Vec* position, const Vec* direction, s32 room, u8 first,
                u8 second, s32 sender) {
#ifdef AWL_HOST
    Barn& barn = *GetEventBarn(gSaveGame);
    if (self->feed.Empty() && room == 7) {
        if (barn.HasAnyFeed()) {
            u8 stall = barn.Nearest(position);
            Vec target = *barn.Position(stall);
#else
    Save* save = gSaveGame;
    if (self->Hungry() && room == 7) {
        if (save->barn.HasAnyFeed()) {
            u8 stall = save->barn.Nearest(position);
            Vec target = *save->barn.Position(stall);
#endif
            SetAnimalTargetOnModeChange(&self->movement, 12, &target, room, position, stall);
            return CheckCompanionFeedApproach(self, position, direction, room, &target);
        }
    } else {
#ifdef AWL_HOST
        if (self->feed.value <= lbl_80347314) {
            if (room == 7) {
                s32 stall = barn.Find(self->id);
                if (stall >= 0 && barn.HasFeed(stall)) {
                    Vec target = *barn.Position(stall);
                    SetAnimalTargetOnModeChange(&self->movement, 13, &target, room, position, stall);
#else
        if (Field<s32>(self, 0x9C) <= lbl_80347314) {
            if (room == 7) {
                Barn& barn = save->barn;
                if (barn.HasFeed(barn.Find(self->id))) {
                    Vec target = *save->barn.Position(save->barn.Find(self->id));
                    SetAnimalTargetOnModeChange(&self->movement, 13, &target, room, position,
                                save->barn.Find(self->id));
#endif
                    return CheckCompanionFeedApproach(self, position, direction, room, &target);
                }
                s32 motion;
                ChooseMotion(motion, self, position, direction, room, first, second);
                return motion;
            }
            Vec target;
            if (FindNearestGrassPatch(gFieldManager, &target, position, 1)) {
                if (position->x != target.x || position->z != target.z) {
                    SetAnimalTargetOnModeChange(&self->movement, 14, &target, room, position, -1);
                    return CheckCompanionFeedApproach(self, position, direction, room, &target);
                }
            } else {
                s32 motion;
                ChooseMotion(motion, self, position, direction, room, first, second);
                return motion;
            }
        } else {
            return 10;
        }
    }
    return 10;
}

s32 CheckCompanionFeedApproach(Animal* self, const Vec* position, const Vec* direction, s32 room,
                const Vec* target) {
    AnimalMovement previous = self->movement;
    if (PSVECDistance(position, target) <= 1.5f) {
        self->movement.arrived = true;
        return 10;
    }
    if (!AdvanceAnimalMovement(&self->movement, true)) {
        self->movement = previous;
        ChooseAnimalWanderTarget(&self->movement, room, position, direction);
        return 0;
    }
    self->movement = previous;
    return 0;
}
}
