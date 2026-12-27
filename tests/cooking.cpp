#include <cassert>
#include <cstdio>
#include <cstring>
#include <new>
#include <vector>

#include "game/CookingData.h"
#include "game/CookingSkill.h"
#include "game/FileManager.h"
#include "game/FrameEvents.h"
#include "game/Ingredients.h"
#include "game/CropItem.h"
#include "game/Memory.h"

static struct {
    u8 unused[0x11BB6];
    u8 level;
    u8 pad[0x29C6C - 0x11BB7];
    s16 current, limit;
} save;
void* gSaveGame = &save;
static int promotions;
void* roomActorsAlias = &promotions;
CookingData* gCooking;
GameClock* gClock;
FileManager* gFiles;
static std::vector<u8> file;

extern "C" void MarkAllResidentStatTopics(void* manager) {
    assert(manager == &promotions);
    ++promotions;
}

void* operator new[](size_t size, const char* source, long line) {
    assert(std::strcmp(source, "CookingData.cpp") == 0 && line > 0);
    return ::operator new[](size);
}

void* Allocate(u32 size, const char*, s32) {
    return new u8[size];
}

void Release(void* buffer) {
    delete[] static_cast<u8*>(buffer);
}

FileManager::FileManager() : Singleton(this) {}
FileManager::~FileManager() {}

u32 FileManager::Size(const char* path) {
    assert(std::strcmp(path, "cooking.bin") == 0);
    return file.size();
}

void FileManager::Read(const char* path, void* out) {
    assert(std::strcmp(path, "cooking.bin") == 0);
    std::memcpy(out, file.data(), file.size());
}

static void CheckCrops() {
    static_assert(sizeof(ItemInfo) == 36, "catalog row");
    static_assert(sizeof(CropRecord) == 28, "crop row");
    CropItem item(0);
    assert(item.Empty() && !item.Set(6) && item.Empty());
    int seeds = 0;
    int produce = 0;
    for (int id = 0; id <= LastItem; ++id) {
        const u8 category = itemTable[id].category;
        bool valid = item.Set(id);
        assert(valid == (category == Produce || category == Seed));
        if (!valid) {
            assert(item.Empty());
            continue;
        }
        assert(!item.Empty());
        assert(item.Species() >= 1 && item.Species() <= 84);
        assert(item.Quality() >= 0 && item.Quality() <= 2);
        assert(item.IsTree() == (item.SeedId() >= FirstTreeSeed));
        if (category == Seed) {
            ++seeds;
            assert(item.SeedId() == CropItem::BaseSeed(id));
            assert(CropItem::MakeSeed(item.Species(), item.Quality(), item.traits) == id);
            assert(CropItem::Traits(item.AllSoils(), item.AllSeasons()) == item.traits);
        } else {
            ++produce;
            assert(item.ProduceId() == id && item.traits == NormalSeed);
            assert(!(item != CropItem(item.SeedId())));
        }
    }
    assert(seeds == 792 && produce == 252);
    assert(!CropItem::MakeSeed(85, 0, NormalSeed));

    CropItem tomato(283);
    assert(tomato.GrowsIn(0) && tomato.GrowsIn(2) && !tomato.GrowsIn(3));
    assert(tomato.Species() == 1 && tomato.Fertilizer() == 4);
    assert(tomato.Improve() && tomato.ProduceId() == 32);
    assert(tomato.Improve() && tomato.ProduceId() == 33 && !tomato.Improve());
    // Tomato shares its code with the fallback row. The first match wins.
    assert(tomato.Code() == 0x1000 && CropItem::SpeciesFromCode(tomato.Code()) == 0);
    assert(CropItem::SpeciesFromCode(CropItem(34).Code()) == 2);
    assert(CropItem(285).GrowsIn(3) && !CropItem(284).GrowsIn(3));
    assert(!CropItem(779).GrowsOn(1) && CropItem(780).GrowsOn(1));
    CropItem tree(FirstTreeSeed);
    assert(tree.GrowsIn(3) && tree.TreeInSeason(0) && tree.TreeInSeason(1));
    assert(!tree.TreeInSeason(2) && !tree.TreeInSeason(3));
    assert(CropItem::MakeSeed(61, 0, AnySoilAndSeason) == FirstTreeSeed);
}

static void CheckProgress() {
    CookingSkill skill = {};
    skill.level = 1;
    skill.AddExperience(1249);
    assert(skill.points == 999 && skill.level == 1 && promotions == 0);
    skill.AddExperience(2);
    assert(skill.points == 1000 && skill.level == 2 && promotions == 1);
    skill.AddExperience(6000);
    assert(skill.points == 5800 && skill.level == 5 && promotions == 2);
    skill.AddExperience(10);
    assert(promotions == 2);

    DishHistory history;
    save.limit = 1;
    assert(!history.Register(1));
    assert(history.Register(1189) && save.current == 1);
    assert(!history.Register(1189));
    assert(history.Register(1223) && save.current == 1);
}

static void CheckGroups() {
    assert(IsMilk(6) && !IsEgg(6));
    assert(IsEgg(28) && !IsEgg(27));
    assert(IsTomato(31) && IngredientId(31) == IngredientId(33));
    assert(IsHybridVegetable(55) && IsHybridRoot(73) && IsHybridFruit(64));
    assert(IsRootVegetable(43) && IsFruit(34) && IsFish(1135));
    assert(IsButter(1284) && IsCheese(1290));
    assert(IsWildHerb(1075) && IsMushroom(1079) && IsSpice(1129));
    assert(IsDish(1160) && IsAnimalSupply(5) && IsFarmTool(1247));
    assert(IngredientId(1129) == 114 && IngredientId(0) == NoIngredient);
}

static void CheckRecipe(GameClock& clock) {
    // Synthetic recipe with one tomato slot and one exact egg slot.
    file = {
        0, 1, 0x10, 0,             // count and version
        0, 0, 0, 35, 0, 2,          // record size and slots
        0x04, 0x88, 2,              // dish ID and category
        0, 0, 0, 3, 0, 1, 1, 0, 3,  // tomato group
        0, 0, 0, 3, 0, 1, 0, 0, 28, // exact item
        0, 0, 0, 2, 0, 2, 1, 4,     // two animations
        2, 0, 1, 0, 12, 0,          // level, excluded chapters, experience, flag
    };
    CookingData cooking;
    assert(gCooking == &cooking);
    cooking.Load();
    assert(cooking.count == 1 && cooking.version == 0x1000);
    assert(cooking.recipes[0].Matches(31, 28, 0));
    assert(cooking.recipes[0].Matches(0, 28, 33));
    assert(!cooking.recipes[0].Matches(31, 29, 0));
    assert(!cooking.recipes[0].Matches(31, 32, 0));
    assert(cooking.recipes[0].Matches(31, 32, 28));
    assert(!cooking.recipes[0].Different(31, 33));
    assert(cooking.recipes[0].Different(31, 34));
    assert(!cooking.recipes[0].Different(0, 0));
    assert(cooking.recipes[0].Different(1, 2));

    save.level = 2;
    clock.Set(0, 0, 0, 0, 0, 0, 0);
    cooking.Choose(2, 28, 31, 0);
    assert(!cooking.success && cooking.Result() == 1151);
    s32 animation = -1;
    assert(!cooking.NextStep(&animation) && !animation);
    clock.Set(1, 0, 0, 0, 0, 0, 0);
    save.level = 1;
    cooking.Choose(2, 31, 28, 0);
    assert(!cooking.success);
    save.level = 2;
    cooking.Choose(2, 31, 28, 0);
    assert(cooking.success && cooking.Result() == 1160 && cooking.Experience() == 12);
    assert(cooking.NextStep(&animation) && animation == 89);
    assert(cooking.NextStep(&animation) && animation == 92);
    assert(!cooking.NextStep(&animation) && animation == 0 && cooking.nextStep == 2);
    cooking.Choose(3, 31, 0, 0);
    assert(!cooking.success && cooking.Result() == 31 && cooking.Experience() == 1);
    cooking.Choose(2, 31, 32, 33);
    assert(!cooking.success && cooking.Result() == 1152);
    cooking.Choose(2, 0, 0, 0);
    assert(!cooking.success && !cooking.selected);
    cooking.Load();
    assert(cooking.recipes[0].Matches(31, 28, 0));
}

static void CheckDisc() {
    file.resize(6392);
    assert(std::fread(file.data(), 1, file.size(), stdin) == file.size());
    CookingData cooking;
    cooking.Load();
    assert(cooking.count == 93 && cooking.version == 0x1000);
    int bySlots[4] = {};
    int bytes = 4;
    for (int i = 0; i < cooking.count; ++i) {
        const Recipe& recipe = cooking.recipes[i];
        assert(recipe.slots.count >= 0 && recipe.slots.count <= 3);
        ++bySlots[recipe.slots.count];
        bytes += 6 + recipe.header.size;
        assert(recipe.steps.count >= 2 && recipe.steps.count <= 4);
    }
    assert(bySlots[0] == 2 && bySlots[1] == 11 && bySlots[2] == 20 && bySlots[3] == 60);
    assert(bytes == 6392);
    save.level = 5;
    cooking.Choose(0, 178, 202, 0);
    assert(cooking.success && cooking.Result() == 1210 && cooking.Experience() == 10);
    cooking.Choose(4, 34, 37, 7);
    assert(cooking.success && cooking.Result() == 1191);
}

int main(int argc, char**) {
    FileManager files;
    GameClock clock;
    CheckCrops();
    CheckProgress();
    CheckGroups();
    CheckRecipe(clock);
    assert(gCooking == NULL);
    if (argc > 1) {
        CheckDisc();
    }
}
