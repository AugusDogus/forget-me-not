#include "game/AnimalMovement.h"
#include "game/ActorSpeed.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/Item.h"
#include "game/Task.h"
#include "game/Random.h"
#include "game/LivestockRecord.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
extern s32 lbl_803475C8;
extern s32 lbl_803475CC;
extern s32 lbl_803475D0;
extern s32 lbl_803475D4;
extern s32 lbl_803475D8;
extern s32 lbl_803475DC;
extern s32 lbl_803475E0;
extern s32 lbl_803475E4;
extern s32 lbl_803475E8;
extern s32 lbl_803475EC;
extern s32 lbl_803475F0;
extern s32 lbl_803475F4;
extern s32 lbl_803475F8;
extern s32 lbl_803475FC;
extern s32 lbl_80347600;
extern s32 lbl_80347604;
extern s32 lbl_80347608;
extern s32 lbl_8034760C;
extern s32 lbl_80347610;
extern s32 lbl_80347614;
extern s32 lbl_80347618;
extern s32 lbl_8034761C;
extern s32 lbl_80347620;
extern s32 lbl_80347624;
extern s32 lbl_80347628;
extern s32 lbl_8034762C;
extern s32 lbl_80347630;
extern s32 lbl_80347634;
extern s32 lbl_80347638;
extern s32 lbl_8034763C;
extern s32 lbl_80347640;
extern s32 lbl_80347644;
extern s32 lbl_80347648;
extern s32 lbl_8034764C;
extern s32 lbl_80347650;
extern s32 lbl_80347654;
extern s32 lbl_80347658;
extern s32 lbl_8034765C;
extern s32 lbl_80347660;
extern s32 lbl_80347664;
extern s32 lbl_80347668;
extern s32 lbl_8034766C;
extern s32 lbl_80347670;
extern s32 lbl_80347674;
extern s32 lbl_80347678;
extern s32 lbl_8034767C;

#ifndef AWL_HOST
struct AnimalSave {
    u8 field00[0x27E54];
    s32 actor;
    u8 field27E58[0x29C78 - 0x27E58];
    Vec positions[65];
};

extern AnimalSave* gSaveGame;
#endif

s32 affinityActors[4] = {-1, 0, 1, 7};

int abs(int);
s32 GetCowActorAffinity(const Livestock*, s32);
s32 ScoreCowApproach(const Livestock*, s32, s32, const Vec*);
s32 ScoreCowAvoidance(const Livestock*, s32, s32, const Vec*);
u8 RollCowApproach(const Livestock*, s32);
u8 RollCowAvoidance(const Livestock*, s32);

static inline s32 Roll(s32 minimum, const s32& maximum) {
    return minimum + NextRandom() % (maximum - minimum + 1);
}

u8 TrySelectCowAffinityTarget(Livestock* self, s32 room, const Vec* position) {
    s32 scores[4];
    s32 actor;
    s32 best;
    u32 i;
    s32 id;
    u32 j;
#ifdef AWL_HOST
    affinityActors[0] = gSaveGame->spouse;
#else
    affinityActors[0] = gSaveGame->actor;
#endif
    for (i = 0; i < 4; ++i) {
        id = affinityActors[i];
        if (id == -1) {
            scores[i] = 0;
        } else {
            s32 affinity = GetCowActorAffinity(self, id);
            if (affinity >= 1300) {
                scores[i] = ScoreCowApproach(self, id, room, position);
            } else if (affinity <= 700) {
                scores[i] = -ScoreCowAvoidance(self, id, room, position);
            } else {
                scores[i] = 0;
            }
        }
    }

    best = 0;
    actor = -1;
    for (j = 0; j < 4; ++j) {
        if (abs(scores[j]) > abs(best)) {
            best = scores[j];
            actor = affinityActors[j];
        }
    }
    if (actor == -1) {
        return 0;
    }
    if (best > 0) {
        if (RollCowApproach(self, best)) {
            SetAnimalFollowTarget(&self->movement, 19, actor, room, position);
            return 1;
        }
    } else {
        if (RollCowAvoidance(self, best)) {
            SetAnimalFollowTarget(&self->movement, 19, actor, room, position);
            return 1;
        }
    }
    return 0;
}

s32 ScoreCowApproach(const Livestock* self, s32 id, s32, const Vec* position) {
    s32 score = 0;
    s32 affinity = GetCowActorAffinity(self, id);
    if (affinity <= 1500) {
        score += Roll(lbl_803475C8, lbl_803475CC);
    } else if (affinity <= 1700) {
        score += Roll(lbl_803475D0, lbl_803475D4);
    } else if (affinity <= 1900) {
        score += Roll(lbl_803475D8, lbl_803475DC);
    } else {
        score += Roll(lbl_803475E0, lbl_803475E4);
    }

    const Vec* other = &gSaveGame->positions[id];
    f32 distance = PSVECSquareDistance(position, other);
    if (distance >= 100.0f) {
        return 0;
    } else if (distance > 400.0f) {
        // The original distance tests are ordered this way.
    } else if (distance > 1600.0f) {
        score += Roll(lbl_803475E8, lbl_803475EC);
    } else if (distance > 4900.0f) {
        score += Roll(lbl_803475F0, lbl_803475F4);
    } else if (distance > 10000.0f) {
        score += Roll(lbl_803475F8, lbl_803475FC);
    } else {
        score += Roll(lbl_80347600, lbl_80347604);
    }

    s32 value = self->trait.value;
    if (value <= lbl_80347608) {
        score += Roll(lbl_8034760C, lbl_80347610);
    } else if (value <= lbl_80347614) {
        score += Roll(lbl_80347618, lbl_8034761C);
    } else if (value <= lbl_80347620) {
        score += Roll(lbl_80347624, lbl_80347628);
    } else if (value <= lbl_8034762C) {
        score += Roll(lbl_80347630, lbl_80347634);
    } else {
        score += Roll(lbl_80347638, lbl_8034763C);
    }
    return score;
}

s32 ScoreCowAvoidance(const Livestock* self, s32 id, s32, const Vec* position) {
    s32 score = 0;
    s32 affinity = GetCowActorAffinity(self, id);
    if (affinity >= 501) {
        score += Roll(lbl_80347640, lbl_80347644);
    } else if (affinity >= 301) {
        score += Roll(lbl_80347648, lbl_8034764C);
    } else if (affinity >= 101) {
        score += Roll(lbl_80347650, lbl_80347654);
    } else {
        score += Roll(lbl_80347658, lbl_8034765C);
    }

    const Vec* other = &gSaveGame->positions[id];
    f32 distance = PSVECSquareDistance(position, other);
    if (distance >= 100.0f) {
        return 0;
    } else if (distance > 400.0f) {
        // The original distance tests are ordered this way.
    } else if (distance > 1600.0f) {
        score += Roll(lbl_80347660, lbl_80347664);
    } else if (distance > 4900.0f) {
        score += Roll(lbl_80347668, lbl_8034766C);
    } else if (distance > 10000.0f) {
        score += Roll(lbl_80347670, lbl_80347674);
    } else {
        score += Roll(lbl_80347678, lbl_8034767C);
    }
    return score;
}
}
