#include "game/CookingData.h"
#include "game/Field.h"
#include "game/FileManager.h"
#include "game/FrameEvents.h"
#include "game/Ingredients.h"
#include "game/CropItem.h"
#include "game/Memory.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
extern void* gSaveGame;
#endif

char cookingSource[] = "CookingData.cpp";
char cookingFile[] = "cooking.bin";

#ifdef __MWERKS__
extern "C" void* memcpy(void*, const void*, unsigned long);
extern "C" void* __memcpy(void*, const void*, unsigned long);
#endif

// The file is big endian. The GameCube reads halfwords directly, even in
// three-byte records, but the host may require aligned loads and byte swaps.
static inline s16 Half(const u8* p) {
#ifdef __MWERKS__
    return *reinterpret_cast<const s16*>(p);
#else
    return static_cast<s16>(p[0] << 8 | p[1]);
#endif
}

static inline void ReadBlock(CookingBlock* header, const u8* data) {
#ifdef __MWERKS__
    memcpy(header, data, 6);
#else
    header->size = (u32(data[0]) << 24) | (data[1] << 16) | (data[2] << 8) | data[3];
    header->count = Half(data + 4);
#endif
}

IngredientSlot::IngredientSlot() : rules(NULL), count(0) {}

IngredientSlot::~IngredientSlot() {
    Clear();
}

void IngredientSlot::Clear() {
    if (rules) {
        delete[] rules;
        rules = NULL;
        count = 0;
    }
}

inline u32 IngredientSlot::Read(const u8* data) {
    Clear();
    CookingBlock block;
    ReadBlock(&block, data);
    data += 6;
    count = block.count;
    rules = new (cookingSource, 152) IngredientRule[block.count];
    for (int i = 0; i < block.count; ++i) {
        rules[i].type = static_cast<IngredientMatch>(data[0]);
        rules[i].id = Half(data + 1);
        data += 3;
    }
    return block.size + 6;
}

#define MATCH_CATEGORY(value, name)       \
    case value:                           \
        if (Is##name(item)) {             \
            *match = ItemCategory;        \
            return true;                  \
        }                                 \
        break

bool IngredientSlot::Accepts(s32 item, IngredientMatch* match) const {
    IngredientRule* rule = rules;
    int n = count;
    for (int i = 0; i < n; ++i) {
        switch (rule[i].type) {
        case ExactItem:
            if (item == rule[i].id) {
                *match = ExactItem;
                return true;
            }
            break;
        case ItemCategory:
            switch (rule[i].id) {
                MATCH_CATEGORY(1, Milk);
                MATCH_CATEGORY(2, Egg);
                MATCH_CATEGORY(3, Tomato);
                MATCH_CATEGORY(4, HybridVegetable);
                MATCH_CATEGORY(5, RootVegetable);
                MATCH_CATEGORY(6, HybridRoot);
                MATCH_CATEGORY(7, Fruit);
                MATCH_CATEGORY(8, HybridFruit);
                MATCH_CATEGORY(9, Fish);
                MATCH_CATEGORY(10, Butter);
                MATCH_CATEGORY(11, Cheese);
                MATCH_CATEGORY(12, WildHerb);
                MATCH_CATEGORY(13, Mushroom);
                MATCH_CATEGORY(14, Spice);
            }
            break;
        default:
            break;
        }
    }
    *match = NoMatch;
    return false;
}

#undef MATCH_CATEGORY

Recipe::Recipe() {}

Recipe::~Recipe() {
    Clear();
}

static inline u32 ReadSlots(CookingList<IngredientSlot>* list, const u8* data, int count) {
    list->Clear();
    int i;
    list->count = count;
    list->entries = new (cookingSource, 312) IngredientSlot[count];
    u32 size = 0;
    for (i = 0; i < count; ++i) {
        u32 used = list->entries[i].Read(data);
        data += used;
        size += used;
    }
    return size;
}

static inline u32 ReadSteps(CookingList<s32>* list, const u8* data) {
    list->Clear();
    CookingBlock block;
    ReadBlock(&block, data);
    data += 6;
    list->count = block.count;
    list->entries = new (cookingSource, 421) s32[block.count];
    for (int i = 0; i < block.count; ++i) {
        list->entries[i] = data[0];
        ++data;
    }
    return block.size + 6;
}

u32 Recipe::Read(const u8* data) {
    ReadBlock(&header, data);
    result = Half(data + 6);
    category = static_cast<s8>(data[8]);
    data += 9;
    data += ReadSlots(&slots, data, header.count);
    data += ReadSteps(&steps, data);
#ifdef __MWERKS__
    __memcpy(&requiredLevel, data, sizeof(requiredLevel));
    excludedChapters = *reinterpret_cast<const u16*>(data + 1);
#else
    requiredLevel = static_cast<s8>(data[0]);
    excludedChapters = Half(data + 1);
#endif
    experience = Half(data + 3);
    field29 = data[5];
    return header.size + 6;
}

void Recipe::Clear() {
    slots.Clear();
    steps.Clear();
}

struct SlotMatches {
    SlotMatches() : item(0), type(NoMatch), accepted(0), ignored(0) {}

    bool Check(int n, IngredientSlot* entries) {
        int i;
        accepted = 0;
        for (i = 0; i < n; ++i) {
            if (!(ignored & (1 << i)) && entries[i].Accepts(item, &type)) {
                accepted |= 1 << i;
            }
        }
        return accepted ? true : false;
    }

    s32 item;
    IngredientMatch type;
    u32 accepted;
    u32 ignored;
};

bool Recipe::Matches(s32 first, s32 second, s32 third) const {
    SlotMatches matches[3];
    s32 input[3] = {0, 0, 0};
    s32 items[3];
    u32 accepted;
    int i;
    int count = 0;
    input[0] = first;
    input[1] = second;
    input[2] = third;
    for (int i = 0; i < 3; ++i) {
        if (input[i] != 0) {
            items[count++] = input[i];
        }
    }
    if (slots.count > count) {
        return false;
    }

    accepted = 0;
    for (i = 0; i < count; ++i) {
        matches[i].item = items[i];
        if (!matches[i].Check(slots.count, slots.entries)) {
            return false;
        }
        accepted |= matches[i].accepted;
    }
    if (slots.count == 1) {
        return true;
    }

    u32 required = 0;
    for (i = 0; i < slots.count; ++i) {
        required |= 1 << i;
    }
    if (required != (required & accepted)) {
        return false;
    }

    CropItem item(0);
    for (i = 0; i < count; ++i) {
        item.Set(items[i]);
        item.Species();
    }

    // Multi-slot recipes reject repeated ingredients even when the item IDs
    // differ only by quality. Two slots allow one duplicate among three items.
    switch (slots.count) {
    case 3:
        for (int i = 1; i < 3; ++i) {
            for (int j = 0; j < i; ++j) {
                if (!Different(items[i], items[j])) {
                    return false;
                }
            }
        }
        break;
    case 2: {
        int i, j;
        int duplicates;
        bool ok;
        ok = true;
        duplicates = 0;
        for (i = 1; i < count; ++i) {
            for (j = 0; j < i; ++j) {
                if (!Different(items[i], items[j])) {
                    ++duplicates;
                }
            }
        }
        if (duplicates >= count - 1) {
            ok = false;
        }
        if (!ok) {
            return false;
        }
        break;
    }
    }
    return true;
}

bool Recipe::Different(s32 first, s32 second) const {
    ItemId items[2];
    s32 ids[2];
    items[0] = static_cast<ItemId>(first);
    items[1] = static_cast<ItemId>(second);
    ids[0] = IngredientId(first);
    ids[1] = IngredientId(second);
    if (items[0] == items[1]) {
        return false;
    }
    if (ids[0] != NoIngredient && ids[0] == ids[1]) {
        return false;
    }
    return true;
}

CookingData::CookingData()
    : Singleton<CookingData, &gCooking>(this), recipes(NULL), failures(NULL), selected(NULL),
      nextStep(0), success(false), field19(false) {
    count = 0;
    version = 0;
}

CookingData::~CookingData() {
    Clear();
}

void CookingData::Load() {
    u8* buffer = static_cast<u8*>(Allocate(gFiles->Size(cookingFile), cookingSource, 811));
    gFiles->Read(cookingFile, buffer);
    Read(buffer);
    Release(buffer);
    InitFailures();
}

void CookingData::Clear() {
    if (recipes) {
        delete[] recipes;
        recipes = NULL;
    }
    ClearFailures();
}

void CookingData::Read(const u8* data) {
    Clear();
#ifdef __MWERKS__
    memcpy(&count, data, 4);
#else
    count = Half(data);
    version = Half(data + 2);
#endif
    data += 4;
    recipes = new (cookingSource, 856) Recipe[count];
    for (int i = 0; i < count; ++i) {
        data += recipes[i].Read(data);
    }
}

static inline void SetFailureSteps(FailedRecipe* failure, int n, s32* input) {
    failure->steps.Clear();
    failure->steps.entries = new (cookingSource, 763) s32[n];
    for (int j = 0; j < n; ++j) {
        // The retail build indexes by count instead of j. Its third row
        // reads past the row. The list count remains zero so no step plays.
#ifdef __MWERKS__
        failure->steps.entries[j] = input[n];
#else
        failure->steps.entries[j] = n < 3 ? input[n] : 6;
#endif
    }
}

void CookingData::InitFailures() {
    s32 actions[3][3] = {{0, 6, 6}, {0, 2, 6}, {0, 1, 3}};
    int counts[3] = {1, 2, 3};
    ClearFailures();
    failures = new (cookingSource, 885) FailedRecipe[3];
    for (int i = 0; i < 3; ++i) {
        FailedRecipe* failure;
        int n;
        n = counts[i];
        failure = &failures[i];
        SetFailureSteps(failure, n, actions[i]);
        failures[i].experience = 1;
        failures[i].requiredLevel = 0;
    }
    failures[1].result = 1151;
    failures[2].result = 1152;
}

void CookingData::ClearFailures() {
    if (failures) {
        delete[] failures;
        failures = NULL;
    }
}

void CookingData::Choose(s32 category, s32 first, s32 second, s32 third) {
    Recipe* list = recipes;
#ifdef AWL_HOST
    u32 level = gSaveGame->player.cookingSkill.level;
#else
    u32 level = Field<u8>(gSaveGame, 0x11BB6);
#endif
    u32 chapter = gClock->Chapter();
    s16* candidates = new (cookingSource, 970) s16[count];
    int i;
    int n;
    int hits;
    n = count;
    hits = 0;
    for (i = 0; i < n; ++i) {
        Recipe& recipe = list[i];
        if (recipe.category == category && !(recipe.excludedChapters & (1 << chapter)) &&
            (s16)level >= recipe.requiredLevel && recipe.Matches(first, second, third)) {
            candidates[hits++] = i;
        }
    }
    if (hits <= 0) {
        s32 last;
        int used = 0;
        if (first) {
            last = first;
            ++used;
        }
        if (second) {
            last = second;
            ++used;
        }
        if (third) {
            last = third;
            ++used;
        }
        if (used > 0) {
            if (used == 1) {
                FailedRecipe* failure = &failures[used - 1];
                failure->result = last;
            }
            selected = &failures[used - 1];
        } else {
            selected = NULL;
        }
        ResetSteps();
        success = false;
    } else {
        selected = &recipes[candidates[0]];
        ResetSteps();
        success = true;
    }
    delete[] candidates;
}

s32 CookingData::Result() const {
    return selected->result;
}

s16 CookingData::Experience() const {
    return selected->experience;
}

static inline s32 StepAt(Recipe* recipe, int i) {
    s16 n = recipe->steps.count;
    if (n == 0 || i < 0 || recipe->steps.count <= i) {
        return 6;
    }
    return recipe->steps.entries[i];
}

static inline bool AnimationForStep(s32 step, s32* animation) {
    switch (step) {
    case 0: *animation = 88; break;
    case 1: *animation = 89; break;
    case 2: *animation = 90; break;
    case 3: *animation = 91; break;
    case 4: *animation = 92; break;
    case 6:
    default:
        *animation = 0;
        return false;
    }
    return true;
}

bool CookingData::NextStep(s32* animation) {
    if (AnimationForStep(StepAt(selected, nextStep), animation)) {
        ++nextStep;
        return true;
    }
    return false;
}

void CookingData::ResetSteps() {
    nextStep = 0;
}
