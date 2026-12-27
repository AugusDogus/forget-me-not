#include "game/CookingSkill.h"
#include "game/Field.h"

extern void* roomActorsAlias;
extern void* gSaveGame;
extern "C" void MarkAllResidentStatTopics(void* manager);

void CookingSkill::AddExperience(u32 amount) {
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

DishHistory::DishHistory() {
    for (int i = 0; i < 10; ++i) {
        made[i] = 0;
    }
}

bool DishHistory::Register(s32 item) {
    int index = -1;
    for (int i = 0; i < 10; ++i) {
        if (item == trackedDishes[i]) {
            index = i;
            break;
        }
    }
    if (index >= 0 && made[index] < 1) {
        made[index] = 1;
        s16& current = Field<s16>(gSaveGame, 0x29C6C);
        if (current < Field<s16>(gSaveGame, 0x29C6E)) {
            ++current;
        }
        return true;
    }
    return false;
}
