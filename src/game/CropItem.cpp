#include "game/CropItem.h"

extern const s32 cropValues[8];
extern const s32 cropValuesAlt[14];

CropItem::CropItem(s32 id) : record(cropTable), traits(NormalSeed) {
    Set(id);
}

CropItem::CropItem(const CropItem& other) {
    *this = other;
}

CropItem& CropItem::operator=(const CropItem& other) {
    record = other.record;
    traits = other.traits;
    return *this;
}

bool CropItem::Set(s32 id) {
    switch (itemTable[id].category) {
    case Seed:
        traits = Traits(id);
        record = &cropTable[FindSeed(BaseSeed(id))];
        return true;
    case Produce:
        traits = NormalSeed;
        record = &cropTable[FindProduce(id)];
        return true;
    default:
        traits = NormalSeed;
        record = cropTable;
        return false;
    }
}

bool CropItem::Improve() {
    if (Quality() != 2) {
        ++record;
        return true;
    }
    return false;
}

bool CropItem::GrowsIn(s32 season) const {
    bool unrestricted = IsTree() || AllSeasons();
    if (unrestricted) {
        return true;
    }
    return (record->seasons & (1 << season)) != 0;
}

bool CropItem::TreeInSeason(s32 season) const {
    u8 seasons = record->seasons;
    u8 previous = (seasons >> 1) & 15;
    u8 bit = (1 << season) & 15;
    if (previous == 0) {
        previous = 8;
    }
    if (IsTree()) {
        return (bit & (seasons | previous)) != 0;
    }
    return false;
}

bool CropItem::AllSeasons() const {
    return traits == AnySeason || traits == AnySoilAndSeason;
}

bool CropItem::AllSoils() const {
    return traits == AnySoil || traits == AnySoilAndSeason;
}

s32 CropItem::FindSeed(s32 id) const {
    for (s32 i = 0; i < 253; ++i) {
        if (id == cropTable[i].seed) {
            return i;
        }
    }
    return 0;
}

s32 CropItem::FindProduce(s32 id) const {
    for (s32 i = 0; i < 253; ++i) {
        if (id == cropTable[i].produce) {
            return i;
        }
    }
    return 0;
}

static inline bool IsTreeSeed(s32 id) {
    return id >= FirstTreeSeed && id <= LastTreeSeed;
}

s32 CropItem::BaseSeed(s32 id) {
    return IsTreeSeed(id) ? id : ((id - FirstSeed) & ~3) + FirstSeed;
}

SeedTraits CropItem::Traits(s32 id) {
    return IsTreeSeed(id) ? NormalSeed : static_cast<SeedTraits>((id - FirstSeed) & 3);
}

SeedTraits CropItem::Traits(bool anySoil, bool anySeason) {
    if (anySoil && anySeason) {
        return AnySoilAndSeason;
    }
    if (anySoil) {
        return AnySoil;
    }
    if (anySeason) {
        return AnySeason;
    }
    return NormalSeed;
}

s32 CropItem::MakeSeed(s32 species, s32 quality, SeedTraits traits) {
    for (s32 i = 0; i < 253; ++i) {
        const CropRecord* r = &cropTable[i];
        if (r->species == species && r->quality == quality) {
            s32 seed = r->seed;
            if (!IsTreeSeed(seed)) {
                s32 index = seed - FirstSeed;
                index += (traits & 3);
                seed = index + FirstSeed;
            }
            return seed;
        }
    }
    return NoItem;
}

bool CropItem::IsTree() const {
    return record->kind == 2 || record->kind == 3;
}

bool CropItem::Empty() const {
    return record == cropTable;
}

bool CropItem::operator!=(const CropItem& other) const {
    return record != other.record || traits != other.traits;
}

s16 CropItem::SeedId() const {
    return record->seed;
}

s16 CropItem::ProduceId() const {
    return record->produce;
}

s16 CropItem::Species() const {
    return record->species;
}

s32 CropItem::Stage(s32 index) const {
    return record->stages[index];
}

s16 CropItem::Fertilizer() const {
    return record->fertilizer;
}

s16 CropItem::Value1A() const {
    return record->field1A;
}

u16 CropItem::Code() const {
    return record->code;
}

s32 CropItem::Quality() const {
    return record->quality;
}

s32 CropItem::SpeciesFromCode(u16 code) {
    for (s32 i = 0; i < 253; ++i) {
        const CropRecord* r = &cropTable[i];
        if (r->code == code) {
            return r->species;
        }
    }
    return 0;
}

s32 CropItem::Kind() const {
    return record->kind;
}

bool CropItem::GrowsOn(u8 soilMask) const {
    if (AllSoils()) {
        return true;
    }
    return (soilMask & record->soils) != 0;
}

s32 CropItem::Variant() const {
    return record->variant;
}

s32 CropItem::Value0B(bool useVariant) const {
    s32 value = 0;
    if (useVariant) {
        s32 kind = record->kind;
        s32 variant = record->variant;
        if (kind == 0) {
            value = cropValues[variant];
        } else if (kind == 1) {
            value = cropValuesAlt[variant];
        }
    } else {
        value = record->field0B;
    }
    return value;
}
