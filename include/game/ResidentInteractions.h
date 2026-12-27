#ifndef GAME_RESIDENT_INTERACTIONS_H
#define GAME_RESIDENT_INTERACTIONS_H

#include "dolphin/types.h"

struct ResidentDialog {
    s8 group;
    s32 normal[3];
    s32 alternate[3];
};

struct PairedActionProfile {
    enum Dimension { ChoiceCount = 10 };

    u8 weights[ChoiceCount][ChoiceCount];
};

extern ResidentDialog residentDialogs[30];
extern PairedActionProfile pairedActionProfiles[13];
extern const s8 pairedActionFlags[PairedActionProfile::ChoiceCount];
extern const s8 childActionProfiles[3][6];
extern const s8 partnerSearchOrder[34];

#endif
