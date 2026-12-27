#ifndef GAME_CROP_ITEM_H
#define GAME_CROP_ITEM_H

#include "game/Item.h"

// CodeWarrior sign-extends the short return value for callers. Native
// declarations must keep the short so Clang extends the returned register.
#ifdef AWL_HOST
typedef s16 CropItemShort;
#else
typedef s32 CropItemShort;
#endif

enum SeedTraits {
    NormalSeed = 0,
    AnySoil = 1,
    AnySeason = 2,
    AnySoilAndSeason = 3
};

struct CropRecord {
    s16 seed;
    s16 produce;
    s16 species;
    s8 kind;
    u8 seasons;
    u8 soils;
    s8 quality;
    s8 variant;
    s8 field0B;
    s8 generation;
    s8 stages[9];
    u16 code;
    s16 fertilizer;
    s16 field1A;
};

// Row zero is the fallback. Each of 84 species has three quality levels.
extern const CropRecord cropTable[253];

struct CropItem {
    explicit CropItem(s32 id);
    CropItem(const CropItem& other);
    CropItem& operator=(const CropItem& other);
    bool Set(s32 id);
    bool Improve();
    bool GrowsIn(s32 season) const;
    bool TreeInSeason(s32 season) const;
    bool AllSeasons() const;
    bool AllSoils() const;
    s32 FindSeed(s32 id) const;
    s32 FindProduce(s32 id) const;
    static s32 BaseSeed(s32 id);
    static SeedTraits Traits(s32 id);
    static SeedTraits Traits(bool anySoil, bool anySeason);
    static s32 MakeSeed(s32 species, s32 quality, SeedTraits traits);
    bool IsTree() const;
    bool Empty() const;
    bool operator!=(const CropItem& other) const;
    s16 SeedId() const;
    s16 ProduceId() const;
    s16 Species() const;
    s32 Stage(s32 index) const;
    s16 Fertilizer() const;
    s16 Value1A() const;
    u16 Code() const;
    s32 Quality() const;
    static s32 SpeciesFromCode(u16 code);
    s32 Kind() const;
    bool GrowsOn(u8 soilMask) const;
    s32 Variant() const;
    s32 Value0B(bool useVariant) const;

    const CropRecord* record;
    SeedTraits traits;
};

#endif
