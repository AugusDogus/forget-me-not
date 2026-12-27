#include "game/CropItem.h"

struct HybridTraits {
    s32 species;
    s32 quality;
    bool allSeasons;
    bool allSoils;

    HybridTraits(const HybridTraits& input)
        : species(input.species), quality(input.quality), allSeasons(input.allSeasons),
          allSoils(input.allSoils) {}

    void Set(s32 id, s32 level, bool seasons, bool soils) {
        species = id;
        quality = level;
        allSeasons = seasons;
        allSoils = soils;
    }
};

extern "C" {
s32 ResolveHybridSeed(void*, s32, s32, s32, const HybridTraits&);
#ifdef AWL_HOST
s16 GetCropSpecies(const CropItem*);
#else
s32 GetCropSpecies(const CropItem*);
#endif
u32 CountFieldCropAncestors(u16);
u32 CountTreeCropAncestors(u16);

s32 ResolveDominantHybridParent(void* self, s32 first, s32 second, s32 mode, const HybridTraits& input) {
    HybridTraits traits = input;
    if (traits.species == 0) {
        CropItem a(first);
        CropItem b(second);
        u16 x, y;
        s32 firstId = GetCropSpecies(&a);
        s32 secondId = GetCropSpecies(&b);
        x = a.Code();
        y = b.Code();
        s32 quality = a.Quality() < b.Quality() ? b.Quality() : a.Quality();
        bool seasons = a.AllSeasons() || b.AllSeasons();
        bool soils = a.AllSoils() || b.AllSoils();

        if ((x & 0x8000) && (y & 0x8000)) {
            s32 id = (x & 0x7FFF) > (y & 0x7FFF) ? firstId : secondId;
            traits.Set(id, quality, seasons, soils);
        } else if ((x & 0x8000) && !(y & 0x8000)) {
            traits.Set(firstId, quality, seasons, soils);
        } else if ((y & 0x8000) && !(x & 0x8000)) {
            traits.Set(secondId, quality, seasons, soils);
        } else if ((x & 0x1FE0) && (y & 0x1F)) {
            s32 id = CountFieldCropAncestors(x) >= CountTreeCropAncestors(y) ? firstId : secondId;
            traits.Set(id, quality, seasons, soils);
        } else if ((x & 0x1F) && (y & 0x1FE0)) {
            s32 id = CountTreeCropAncestors(x) >= CountFieldCropAncestors(y) ? firstId : secondId;
            traits.Set(id, quality, seasons, soils);
        }
    }
    return ResolveHybridSeed(self, first, second, mode, traits);
}
}
