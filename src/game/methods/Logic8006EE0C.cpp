#include "game/TextureBlocks.h"
#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#ifdef AWL_HOST
#include "game/ResidentChild.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif

struct Class_802A8E0C {
    explicit Class_802A8E0C(s32 id);

    virtual ~Class_802A8E0C() {}

    u32 Value() const;
    u32 Metric() const;
    s32 id;
    const void* entry;
};

#ifdef AWL_HOST
typedef ChildInteractionLine EventParameters;
#else
struct EventParameters {
    s32 type;
    s32 message;

    EventParameters(s32 eventType, s32 value) : type(eventType), message(value) {}
};

// The action tables share their read-only pool with texture and movement constants.
static const Vec origin = {};
#endif

struct ActionData {
    s32 kind;
    s32 values[3];
};

struct ActionTarget {
    s16 id;
    u8 flags;
    ActionData data;
};

struct ActionEntry {
    u8 flag;
    ActionData data;
};

static const ActionTarget emptyTarget = {};
static const ActionData emptyAction = {};
static const ActionEntry emptyEntry = {};
static const ActionEntry emptyEvent = {};
static const f32 speedFactors[] = {1.0f, 0.8f, 1.2f};
static const Vec startOffset = {0.0f, 0.0f, -3.5f};
static const Vec endOffset = {0.0f, 0.0f, -3.5f};
static const s32 greetingMessages[2][3] = {{62, 63, 64}, {65, 66, 67}};
static const s32 actionMessages[3][8] = {
    {8, 9, 10, 11, 12, 13, 14, 15}, {0, 1, 2, 3, 4, 5, 6, 7}, {16, 17, 18, 19, 20, 21, 22, 23}};
static const s32 responseMessages[2][3] = {{24, 25, 26}, {27, 28, 29}};
static const s32 chapterMessages[3][8] = {{68, 69, 70, 71, 72, 73, 74, 75},
                                          {76, 77, 78, 79, 80, 81, 82, 83},
                                          {84, 85, 86, 87, 88, 89, 90, 91}};
static const s32 lowMessages[] = {32, 33, 36, 37};
static const s32 specialMessages[] = {187, 184, 185, 186, 183};
static const s32 conditionMessages[5][4] = {
    {30, 31, 34, 35}, {38, 39, 40, 41}, {42, 43, 44, 45}, {46, 47, 48, 49}, {50, 51, 52, 53}};
static const s32 alternateMessages[] = {56, 57, 58, 59};

static inline u32 Roll(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

extern "C" {
extern u32 lbl_80346E58, lbl_80346E5C;
extern u32 lbl_80346E60, lbl_80346E64;
extern u32 lbl_80346E68, lbl_80346E6C;
extern u32 lbl_80346E70, lbl_80346E74;
extern u32 lbl_80346E78, lbl_80346E7C;
extern u32 lbl_80346E80, lbl_80346E84;
extern u32 lbl_80346E88, lbl_80346E8C;
extern u32 lbl_80346E90, lbl_80346E94;
extern u32 lbl_80346E98, lbl_80346E9C;
extern u32 lbl_80346EA0, lbl_80346EA4;
extern u32 lbl_80346EA8, lbl_80346EAC;
#ifndef AWL_HOST
extern u8* gSaveGame;
extern void* gRuntimeState;
u32 GetChildSkillAbility(const void*, s32);
u32 GetChildAbilityLimit(const void*, s32);
#endif
ResidentSave* GetResidentSave(Resident*);
bool IsChildActionCounterActive(RoomActors*);
}

#ifdef AWL_HOST
static inline s32 MessageBlock(ChildInteractionDialogue* self) {
    return GetResidentSave(self->resident)->mood >= Roll(lbl_80346E58, lbl_80346E5C) ? 1 : 0;
}

extern "C" EventParameters ChooseChildInteractionDialogue(ChildInteractionDialogue* self) {
#else
static inline s32 MessageBlock(void* self) {
    u32 threshold = Roll(lbl_80346E58, lbl_80346E5C);
    return Field<u8>(GetResidentSave(Field<Resident*>(self, 8)), 7) >= threshold ? 1 : 0;
}

extern "C" EventParameters ChooseChildInteractionDialogue(void* self) {
    u8* stats;
#endif
    u32 chapter = gClock->Chapter();
    if (chapter > 1) {
        int index = chapter != 2 ? (chapter != 3 ? 2 : 1) : 0;
        s32 block = MessageBlock(self);
        s32 group = Class_802A8E0C(1).Value() * 90 / 100 + 10 == 0 ? 1 : 0;
        return EventParameters(
            48, chapterMessages[index][block * 4 + group * 2 + Roll(lbl_80346E60, lbl_80346E64)]);
    }

    RoomActors* actors;
    s32 condition = (actors = roomActors)->FirstCondition();
    bool active = Class_802A8E0C(1).Value() >= Roll(lbl_80346E68, lbl_80346E6C);

    // The original test uses OR, so the later alternatives are unreachable.
    if (condition != 0 || condition != 6 || condition != 7) {
        u32 threshold = Roll(lbl_80346E70, lbl_80346E74);
#ifdef AWL_HOST
        if (GetResidentSave(self->resident)->mood < threshold) {
#else
        if (Field<u8>(GetResidentSave(Field<Resident*>(self, 8)), 7) < threshold) {
#endif
            return EventParameters(
                48, lowMessages[(active ? 0 : 2) + Roll(lbl_80346E78, lbl_80346E7C)]);
        }
        int group = condition != 5
                        ? (condition != 2 ? (condition != 4 ? (condition != 3 ? 4 : 3) : 2) : 1)
                        : 0;
        if (IsChildActionCounterActive(actors)) {
            return EventParameters(45, specialMessages[group]);
        }
        u32 low = lbl_80346E80;
        return EventParameters(
            48, conditionMessages[group][(active ? 0 : 2) + Roll(low, lbl_80346E84)]);
    }

#ifdef AWL_HOST
    if (gRuntimeState->field3F1) {
        ChildStats* stats = &gSaveGame->childStats;
#else
    if (Field<u8>(gRuntimeState, 0x3F1)) {
        stats = gSaveGame + 0x14A68;
#endif
        bool selected = Class_802A8E0C(1).Metric() >= Roll(lbl_80346E88, lbl_80346E8C);
        if (selected) {
            u32 current = GetChildSkillAbility(stats, 5);
            u32 maximum = GetChildAbilityLimit(stats, 5);
            if (current * 100 / maximum >= Roll(lbl_80346E90, lbl_80346E94)) {
                enum Message { First = 54, Second = 55 };

                Message message = Roll(lbl_80346E98, lbl_80346E9C) == 0 ? First : Second;
                return EventParameters(48, static_cast<u8>(message));
            }
        }
        return EventParameters(
            48, alternateMessages[(active ? 0 : 2) + Roll(lbl_80346EA0, lbl_80346EA4)]);
    }

    enum Message { First = 60, Second = 61 };

    Message message = Roll(lbl_80346EA8, lbl_80346EAC) == 0 ? First : Second;
    return EventParameters(48, static_cast<u8>(message));
}
