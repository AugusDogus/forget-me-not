#ifndef GAME_MOTION_H
#define GAME_MOTION_H

#include "dolphin/types.h"

// Sequences end at clip 0x3FF. The action word is a player status index
// or packed resident data, selected by bit 28.
struct MotionStep {
    enum Mode { Once, Hold, Timed, Repeat };
    enum Flags { ScaleSpeed = 1 << 12, Flag21 = 1 << 13, Reverse = 1 << 24 };

    u32 motion;
    u32 options;
    u32 action;

    u32 Bank() const;
    u32 Clip() const;
    bool End() const;
    s32 PlayMode() const;
    u32 Amount() const;
    u32 Blend() const;
    s32 Child() const;
    s32 Expression() const;
    s32 Effect() const;
};

struct MotionFiles {
    const char* motion;
    const char* archive;
    const char* extra;
    const MotionStep* const* entries;
    u8 chapters;
};

struct ConditionColumn {
    s8 column;
    s8 condition;
};

// Chapter lookup followed by the player action tables. Each table starts on a word boundary.
struct MotionTables {
    u8 chapters[49][6];
    u8 pad126[2];
    u16 basic[18][4];
    u16 carry[7][11];
    u16 pad252;
    u16 alternate[6][3];
    u16 mode[2][3];
    u16 item[4][2];
    u16 tool[20][11];
};

// Slot indices in the child variant tables correspond to the first three banks of actor 1.
struct ResidentMotionSlots {
    u8 banks[37][6];
    u8 padDE[2];
    ConditionColumn conditions[7];
    u8 padEE[2];
    u8 variants[3][7];
    u8 pad105[3];
};

struct HeldItemSet {
    u8 variants[5];
    u8 count;
    s16 items[5];

    bool Matches(s32 variant) const;
    bool Contains(s32 previous) const;
};

struct HeldItemGroup {
    u32 count;
    const HeldItemSet* sets;
};

extern "C" {
extern const MotionFiles motionBankFiles[74];
extern const MotionTables motionActionTables;
extern const u8 horseActionIndices[26][2];
extern const u8 cowActionIndices[31][4];
extern const u8 sheepActionIndices[28];
extern const u8 poultryActionIndices[18][2];
extern const u8 residentActionIndices[56][7];
extern const u8 residentMotionOverrides[4][4][3];
extern const ResidentMotionSlots residentMotionSlots;
extern const HeldItemGroup childHeldItemGroups[3];
extern const char* wildAnimalMotionPaths[5];

extern const MotionStep* playerMotionSequences[283];
extern const MotionStep* catMotionSequences[29];
extern const MotionStep* chickenMotionSequences[18];
extern const MotionStep* cowMotionSequences0[18];
extern const MotionStep* cowMotionSequences1[38];
extern const MotionStep* darActorMotionSequences[3];
extern const MotionStep* dogMotionSequences[28];
extern const MotionStep* duckMotionSequences[17];
extern const MotionStep* hiActorMotionSequences[21];
extern const MotionStep* turtleMotionSequences[14];
extern const MotionStep* lizardMotionSequences[11];
extern const MotionStep* mouseMotionSequences[6];
extern const MotionStep* owlMotionSequences[5];
extern const MotionStep* sheepGoatMotionSequences[32];
extern const MotionStep* tanukiMotionSequences[11];
extern const MotionStep* horseMotionSequences[42];
}

#endif
