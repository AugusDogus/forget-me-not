#ifndef GAME_RESIDENT_LOCATIONS_H
#define GAME_RESIDENT_LOCATIONS_H

#include "dolphin/types.h"

namespace ResidentLocationData {

enum Type { Other, ResidentTarget, AnimalTarget, Outdoor, Indoor };
enum Area { Inside = 1, Outside = 2, Either = Inside | Outside };

// The first 18 bytes form one mask, with the low bit first in each byte.
// Bits 0 and 1 select indoor and outdoor rules. Bits 2 through 71 select
// the profile scores to average. The runtime copies only the first 16 bytes.
struct Record {
    u8 profileFlags[9];
    u8 otherFlags[9];
    u8 type;
    u8 category;
};

struct List {
    u32 count;
    const s16* locations;
};

struct Home {
    s16 location;
    s16 room;
};

struct Target {
    s16 actor;
    s16 location;
};

struct Preference {
    s16 location;
    s8 resident;
    s8 category;
};

struct TraitSlot {
    s32 actor;
    s32 slot;
};

struct Traits {
    u8 wakeHour;
    u8 baseline;
    // Resident 1 substitutes the three scores from the save record.
    u8 scores[3];
    u16 scheduledDays;
};

} // namespace ResidentLocationData

extern const ResidentLocationData::List residentLocationLists[44];
extern const ResidentLocationData::Record residentLocations[194];
extern const ResidentLocationData::Traits residentTraits[47];
extern ResidentLocationData::Home residentHomes[30];
extern const ResidentLocationData::Target residentLocationTargets[45];
extern const s16 nearbyResidentTargets[54];
extern const ResidentLocationData::Preference childLocationPreferences[8];
extern const s8 childStatFactors[3][6];
extern const s8 childStatOrder[6];
extern const s8 childChapterPercent[6];
extern const ResidentLocationData::TraitSlot residentTraitSlots[33];

#endif
