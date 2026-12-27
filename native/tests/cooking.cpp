#include "disc.h"
#include "game/CookingData.h"
#include "game/CookingSkill.h"
#include "game/FrameEvents.h"
#include "game/SaveGame.h"
#include "sdk/aram.h"
#include "sdk/dvd.h"

#include <cassert>

void InitializeGame();

namespace {
void checkRecipes(CookingData& cooking) {
    assert(cooking.count == 93);
    cooking.Choose(0, 43, 0, 0);
    assert(cooking.success && cooking.Result() == 1156 && cooking.Experience() == 7);
    s32 animation = 0;
    assert(cooking.NextStep(&animation) && animation == 88);
    assert(cooking.NextStep(&animation) && animation == 92);
    assert(!cooking.NextStep(&animation) && animation == 0);
    cooking.ResetSteps();
    assert(cooking.NextStep(&animation) && animation == 88);

    // The egg can come last, but two grades of tomato are still one ingredient.
    cooking.Choose(0, 55, 31, 28);
    assert(cooking.success && cooking.Result() == 1154);
    assert(cooking.NextStep(&animation) && animation == 88);
    assert(cooking.NextStep(&animation) && animation == 89);
    cooking.Choose(0, 31, 32, 28);
    assert(!cooking.success && cooking.Result() == 1152 && cooking.Experience() == 1);
    assert(!cooking.NextStep(&animation) && animation == 0);
    cooking.Choose(3, 46, 47, 0);
    assert(!cooking.success && cooking.Result() == 1151);
    cooking.Choose(0, 0, 0, 28);
    assert(!cooking.success && cooking.Result() == 28);
}

void checkProgress(CookingData& cooking, SaveGame& save) {
    auto& skill = save.player.cookingSkill;
    assert(skill.level == 1 && !skill.points);
    cooking.Choose(4, 241, 0, 0);
    assert(!cooking.success && cooking.Result() == 241);

    cooking.Choose(3, 52, 0, 0);
    assert(cooking.success && cooking.Result() == 1226 && cooking.Experience() == 10);
    RecordCookedDish(cooking.Result(), cooking.Experience() * 8);
    assert(save.dishes.made[3] == 1 && save.pendingDishes.value == 1 && skill.points == 64);
    for (const auto& resident : save.residents) assert(!resident.statTopic);
    skill.points = 936;
    RecordCookedDish(cooking.Result(), cooking.Experience() * 8);
    assert(save.pendingDishes.value == 1 && skill.points == 1000 && skill.level == 2);
    for (const auto& resident : save.residents) assert(resident.statTopic);

    cooking.Choose(4, 241, 0, 0);
    assert(cooking.success && cooking.Result() == 1242);
    cooking.Choose(4, 52, 0, 0);
    assert(!cooking.success && cooking.Result() == 52);
    gClock->Set(1, 0, 0, 0, 6, 0, 0);
    cooking.Choose(4, 52, 0, 0);
    assert(cooking.success && cooking.Result() == 1169);
    RecordCookedDish(cooking.Result(), cooking.Experience() * 8);
    assert(save.pendingDishes.value == 1 && skill.points == 1064);

    save.pendingDishes.Set(save.pendingDishes.maximum);
    skill.points = 4999;
    skill.level = 5;
    cooking.Choose(0, 1075, 43, 1135);
    assert(cooking.success && cooking.Result() == 1159);
    RecordCookedDish(cooking.Result(), cooking.Experience() * 8);
    assert(save.dishes.made[9] == 1 && save.pendingDishes.value == save.pendingDishes.maximum);
    assert(skill.points == 5043 && skill.level == 5);
}
} // namespace

int main(int argc, char** argv) {
    assert(argc == 2);
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    ARInit(nullptr, 0);
    ARQInit();
    InitializeGame();
    SaveGame save;
    gClock->Set(0, 0, 0, 0, 6, 0, 0);
    CookingData cooking;
    cooking.Load();
    checkRecipes(cooking);
    checkProgress(cooking, save);
}
