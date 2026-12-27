#ifndef GAME_AFFECTION_H
#define GAME_AFFECTION_H

#include "game/Task.h"

struct AffectionFlags : BitMask<1> {
    AffectionFlags() {
        Clear();
    }
};

struct Affection {
    Affection();
    ~Affection();

    AffectionFlags flags;
    u8 type;
    u8 points;
    u8 field1E;
};

extern "C" {
void SetPartnerAffectionSlot(Affection*, s32);
void AdjustPartnerAffection(Affection*, s8);
bool MeetsPartnerAffectionThreshold(const Affection*, s32);
s32 GetPartnerAffectionLevel(const Affection*);
void SerializePartnerAffection(Affection*, struct SaveStream*);
}

#endif
