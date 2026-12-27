#ifndef GAME_COOKING_DATA_H
#define GAME_COOKING_DATA_H

#include "dolphin/types.h"
#include "game/Singleton.h"

// cooking.bin stores six-byte headers. Size excludes the header itself.
struct CookingBlock {
    u32 size;
    s16 count;
};

enum IngredientMatch { ExactItem, ItemCategory, MatchType2, NoMatch };

struct IngredientRule {
    IngredientRule() : type(NoMatch), id(0) {}
    IngredientMatch type;
    s16 id;
};

// A slot accepts any one of its rules. A recipe has up to three slots.
struct IngredientSlot {
    IngredientSlot();
    ~IngredientSlot();

    void Clear();
    bool Accepts(s32 item, IngredientMatch* match) const;
    u32 Read(const u8* data);

    IngredientRule* rules;
    s16 count;
};

template <class T> struct CookingList {
    CookingList() : entries(NULL), count(0) {}
    ~CookingList() { Clear(); }

    void Clear() {
        if (entries) {
            delete[] entries;
            entries = NULL;
            count = 0;
        }
    }

    T* entries;
    s16 count;
};

struct Recipe {
    Recipe();
    virtual ~Recipe();

    u32 Read(const u8* data);
    void Clear();
    bool Matches(s32 first, s32 second, s32 third) const;
    bool Different(s32 first, s32 second) const;

    CookingBlock header;
    CookingList<IngredientSlot> slots;
    CookingList<s32> steps;
    s32 result;
    s32 category;
    u16 excludedChapters;
    s16 experience;
    s8 requiredLevel;
    u8 field29;
};

struct FailedRecipe : Recipe {
    FailedRecipe() {
        excludedChapters = 0xFFFF;
        experience = 1;
        requiredLevel = 0;
        field29 = 0;
    }
    virtual ~FailedRecipe() {}
};

struct CookingData;
extern CookingData* gCooking;

struct CookingData : Singleton<CookingData, &gCooking> {
    CookingData();
    virtual ~CookingData();
    void Load();
    void Clear();
    void Read(const u8* data);
    void InitFailures();
    void ClearFailures();
    void Choose(s32 category, s32 first, s32 second, s32 third);
    s32 Result() const;
    s16 Experience() const;
    bool NextStep(s32* animation);
    void ResetSteps();

    s16 count;
    s16 version;
    Recipe* recipes;
    FailedRecipe* failures;
    Recipe* selected;
    s32 nextStep;
    bool success;
    bool field19;
};

#endif
