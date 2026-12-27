#include "game/Item.h"
#include "game/Motion.h"

struct ActionState {
    s32 action;
};

extern "C" {
#ifdef AWL_HOST
bool GetHorseMotionColumn(ActionState*, u8);
#else
s32 GetHorseMotionColumn(ActionState*, u8);
#endif
s32 GetDogMotionAction(ActionState*, s32);
const MotionStep* SelectDogActionMotion(ActionState*, s32, s32);

s32 GetPlayerCarryMotionColumn(ActionState*, s32 item, s32 target, u8 special, u8 alternate) {
    if (alternate) {
        switch (item) {
        default:
            return 5;
        case 0:
            return 4;
        }
    }
    if (special) {
        return 6;
    }
    if (item) {
        return 1;
    }
    switch (target) {
    case 2:
    case 321:
        return 3;
    default:
        return 2;
    case 0:
        return 0;
    }
}

s32 GetPlayerItemMotionColumn(ActionState*, s32 id) {
    const ItemInfo* item = itemTable;
    item = &itemTable[id];
    s32 available = (item->flags & 1) ^ 1;
    switch (available) {
    default:
        return 0;
    case 1:
        return 1;
    }
}

const MotionStep* SelectHorseActionMotion(ActionState* self, s32 action, u8 alternate) {
    const MotionStep* result = NULL;
    switch (action) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
        result = horseMotionSequences[horseActionIndices[action][GetHorseMotionColumn(self, alternate)]];
        break;
    }
    return result;
}

const MotionStep* SelectCowActionMotion(ActionState* self, s32 action, u8 alternate) {
    s32 column = alternate ? 1 : 0;
    switch (self->action) {
    case 4:
    case 5:
    case 10:
    case 11:
    case 16:
    case 17:
    case 22:
    case 23:
        return cowMotionSequences0[cowActionIndices[action][column + 2]];
    default:
        return cowMotionSequences1[cowActionIndices[action][column]];
    }
}

const MotionStep* SelectSheepGoatActionMotion(ActionState* self, s32 action, u8 alternate) {
    const MotionStep* entry;
    switch (action) {
    default:
        entry = sheepGoatMotionSequences[sheepActionIndices[action]];
        break;
    case 8:
        switch (self->action) {
        case 1:
        case 8:
        case 10:
            entry = sheepGoatMotionSequences[9];
            break;
        default:
            entry = sheepGoatMotionSequences[31];
            break;
        }
        break;
    case 0:
        switch (self->action) {
        case 1:
            entry = sheepGoatMotionSequences[27];
            break;
        case 8:
            entry = sheepGoatMotionSequences[30];
            break;
        default:
            entry = sheepGoatMotionSequences[0];
            break;
        }
        break;
    case 1:
        switch (self->action) {
        case 1:
        case 8:
        case 10:
            entry = alternate ? sheepGoatMotionSequences[2] : sheepGoatMotionSequences[1];
            break;
        default:
            entry = alternate ? sheepGoatMotionSequences[29] : sheepGoatMotionSequences[28];
            break;
        }
        break;
    case 21:
        entry = alternate ? sheepGoatMotionSequences[24] : sheepGoatMotionSequences[22];
        break;
    }
    self->action = action;
    return entry;
}

const MotionStep* SelectPoultryActionMotion(ActionState* self, s32 action, u8 alternate, u8 special) {
    switch (action) {
    case 0:
        if (special) {
            action = 16;
        }
        break;
    case 2:
        if (alternate) {
            action = 15;
        }
        break;
    case 1:
        if (special) {
            action = 16;
        }
        break;
    case 4:
        if (special) {
            action = 17;
        }
        break;
    }
    switch (self->action) {
    default:
    case 0:
    case 1:
    case 2:

        return chickenMotionSequences[poultryActionIndices[action][0]];
    case 3:
    case 4:
        return duckMotionSequences[poultryActionIndices[action][1]];
    }
}

const MotionStep* SelectDogMotionForState(ActionState* self, s32 state, s32 alternate) {
    return SelectDogActionMotion(self, GetDogMotionAction(self, state), alternate);
}

const MotionStep* SelectDogActionMotion(ActionState*, s32 action, s32) {
    const MotionStep* entry = NULL;
    switch (action) {
    case 0:
        entry = dogMotionSequences[0];
        break;
    case 1:
        entry = dogMotionSequences[1];
        break;
    case 2:
        entry = dogMotionSequences[2];
        break;
    case 3:
        entry = dogMotionSequences[3];
        break;
    case 4:
        entry = dogMotionSequences[4];
        break;
    case 5:
        entry = dogMotionSequences[5];
        break;
    case 6:
        entry = dogMotionSequences[7];
        break;
    case 7:
        entry = dogMotionSequences[8];
        break;
    case 8:
        entry = dogMotionSequences[9];
        break;
    case 9:
        entry = dogMotionSequences[10];
        break;
    case 10:
        entry = dogMotionSequences[11];
        break;
    case 11:
        entry = dogMotionSequences[12];
        break;
    case 12:
        entry = dogMotionSequences[13];
        break;
    case 13:
        entry = dogMotionSequences[14];
        break;
    case 14:
        entry = dogMotionSequences[19];
        break;
    case 15:
        entry = dogMotionSequences[20];
        break;
    case 16:
        entry = dogMotionSequences[21];
        break;
    case 17:
        entry = dogMotionSequences[22];
        break;
    case 18:
        entry = dogMotionSequences[23];
        break;
    case 19:
        entry = dogMotionSequences[24];
        break;
    case 20:
        entry = dogMotionSequences[25];
        break;
    }
    return entry;
}
}
