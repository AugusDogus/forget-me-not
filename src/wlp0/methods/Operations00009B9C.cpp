#include "game/Field.h"

#ifdef AWL_HOST
#include "wlp0/MiniScene.h"
#include "wlp0/states/SceneDrink.h"

extern "C" {
u32 NextRandomWord();
extern u8 drinkChoiceFirst, drinkChoiceLast;
void InitializeDrinkRound(SceneDrink* self) {
    self->mode = drinkChoiceFirst + NextRandomWord() % (drinkChoiceLast - drinkChoiceFirst + 1);
    self->scores[0] = SceneDrink::Score();
    self->scores[1] = SceneDrink::Score();
    self->step = 0;
    self->timer->countUp = false;
    EnterMinigameTimerState(self->timer, 0);
    SetMinigameTimeLimit(self->timer, 60);
}
}
#else
extern "C" {
void EnterMinigameTimerState(void*, u32);
void SetMinigameTimeLimit(void*, u32);
u32 NextRandomWord();
extern u8 lbl_1_data_D88;
extern u8 lbl_1_data_D89;
void* memset(void*, u32, u32);

void InitializeDrinkRound(u8* self) {
    u8 value;

    value = lbl_1_data_D88;
    Field<s8>(self, 0xB5) = (s8)(value + (NextRandomWord() % ((lbl_1_data_D89 - value) + 1)));
    memset(self + 0x48, 0, 0x48);
    Field<u32>(self, 0x1C) = 0;
    Field<s8>(Field<u8*>(self, 0x38), 0x51) = 0;
    EnterMinigameTimerState(Field<u8*>(self, 0x38), 0);
    SetMinigameTimeLimit(Field<u8*>(self, 0x38), 0x3C);
}
}
#endif
