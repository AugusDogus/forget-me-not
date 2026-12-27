#include "game/ResidentInteractions.h"

struct LocationScore {
    s16 id;
    u16 score;
};

template <u32 Capacity> struct LocationScores {
    virtual ~LocationScores();
    u32 count;
    LocationScore items[Capacity];

    void Append(const LocationScore& entry) {
        items[count] = entry;
        ++count;
    }
};

extern "C" {
s32 GetPairedActionFlags(s32 choice) {
    return pairedActionFlags[choice];
}

void AppendNearbyLocationScore(LocationScores<16>* scores, const LocationScore& entry) {
    scores->Append(entry);
}

void AppendResidentLocationScore(LocationScores<32>* scores, const LocationScore& entry) {
    scores->Append(entry);
}
}
