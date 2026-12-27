#include "game/CropItem.h"

struct HybridResult {
    s32 species;
    s32 quality;
};

struct HybridTraits : HybridResult {
    bool allSeasons;
    bool allSoils;

    HybridTraits(const HybridTraits& input)
        : HybridResult(input), allSeasons(input.allSeasons), allSoils(input.allSoils) {}
};

struct RoomMaskList {
    RoomMaskList() : count(0) {}

    virtual ~RoomMaskList() {}

    s32 count;
    u16 masks[4];
};

extern "C" {
#ifdef AWL_HOST
s16 GetCropSpecies(const CropItem*);
#else
s32 GetCropSpecies(const CropItem*);
#endif
u32 CountFieldCropAncestors(u16);
u32 CountTreeCropAncestors(u16);
u16 GetDominantFieldCropBit(u16);
bool TryApplyHybridSpeciesRule(HybridResult*, CropItem, CropItem, u32);
bool RollFirstGenerationHybrid(u32, u32);
void ClearHybridMaskList(RoomMaskList*);
RoomMaskList* AppendHybridMask(RoomMaskList*, const u16&);
void SortHybridMasks(RoomMaskList*, bool);

s32 ResolveHybridSeed(s32* result, s32 first, s32 second, u32 points, const HybridTraits& input) {
    HybridTraits traits = input;
    if (traits.species == 0) {
        CropItem a(first);
        CropItem b(second);
        u16 x = a.Code();
        u16 y = b.Code();
        s32 quality = a.Quality() > b.Quality() ? a.Quality() : b.Quality();
        traits.allSeasons = a.AllSeasons() || b.AllSeasons();
        traits.allSoils = a.AllSoils() || b.AllSoils();
        u32 combined = x | y;
        if (CountFieldCropAncestors(combined) + CountTreeCropAncestors(combined) >= 3) {
            if (!TryApplyHybridSpeciesRule(&traits, a, b, points)) {
                u16 shared = x & y;
                if (shared) {
                    u16 mask = ~shared;
                    u32 firstOnly = static_cast<u16>(x & mask);
                    u32 secondOnly = static_cast<u16>(y & mask);
                    u16 dominant = firstOnly > secondOnly ? firstOnly : secondOnly;
                    traits.species = CropItem::SpeciesFromCode(shared | dominant);
                } else {
                    RoomMaskList list;
                    ClearHybridMaskList(&list);
                    u16 mask = 0;
                    mask = GetDominantFieldCropBit(x);
                    AppendHybridMask(&list, mask);
                    AppendHybridMask(&list, x & static_cast<u16>(~mask));
                    mask = GetDominantFieldCropBit(y);
                    AppendHybridMask(&list, mask);
                    AppendHybridMask(&list, y & static_cast<u16>(~mask));
                    SortHybridMasks(&list, true);
                    traits.species = CropItem::SpeciesFromCode(list.masks[0] | list.masks[1]);
                }
                traits.quality = quality;
            }
        } else if (RollFirstGenerationHybrid(a.Quality() + b.Quality() + 2, points)) {
            traits.species = CropItem::SpeciesFromCode(combined);
            traits.quality = 0;
        } else {
            traits.species = x > y ? GetCropSpecies(&a) : GetCropSpecies(&b);
            traits.quality = quality;
        }
    }
    *result = CropItem::MakeSeed(traits.species, traits.quality,
                                 CropItem::Traits(traits.allSoils, traits.allSeasons));
    return 0;
}
}
