#include "game/CookingSkill.h"
#include "game/Field.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
extern void* gSaveGame;
#endif
extern void* roomActorsAlias;
extern "C" void MarkAllResidentStatTopics(void* manager);

#ifdef AWL_HOST
static void AddExperience(StatusLevel& skill, u32 amount) {
    u16& points = skill.points;
    u8& level = skill.level;
#else
void CookingSkill::AddExperience(u32 amount) {
#endif
    u8 previous = level;
    points += static_cast<u16>(amount * 8 / 10);
    level = points / 1000 + 1;
    if (level > 5) {
        level = 5;
    }
    if (previous < level) {
        MarkAllResidentStatTopics(roomActorsAlias);
    }
}

extern const s32 trackedDishes[10] = {
    1189, 1223, 1165, 1226, 1161, 1171, 1180, 1181, 1184, 1159,
};

#ifdef AWL_HOST
void SavedDishes::Clear() {
#else
DishHistory::DishHistory() {
#endif
    for (int i = 0; i < 10; ++i) {
        made[i] = 0;
    }
}

#ifdef AWL_HOST
static bool RegisterDish(SavedDishes& history, s32 item) {
    s8* made = history.made;
#else
bool DishHistory::Register(s32 item) {
#endif
    int index = -1;
    for (int i = 0; i < 10; ++i) {
        if (item == trackedDishes[i]) {
            index = i;
            break;
        }
    }
    if (index >= 0 && made[index] < 1) {
        made[index] = 1;
#ifdef AWL_HOST
        LimitedValue<s16>& pending = gSaveGame->pendingDishes;
        pending.Set(pending.value + 1);
#else
        s16& current = Field<s16>(gSaveGame, 0x29C6C);
        if (current < Field<s16>(gSaveGame, 0x29C6E)) {
            ++current;
        }
#endif
        return true;
    }
    return false;
}

#ifdef AWL_HOST
extern "C" void RecordCookedDish(s32 item, u32 amount) {
    RegisterDish(gSaveGame->dishes, item);
    AddExperience(gSaveGame->player.cookingSkill, amount);
}
#endif
