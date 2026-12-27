#include "wlp0/MiniCostume.h"

extern "C" {
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
void UpdateMotionSequence(MiniMotion*);
extern TaskManager* gTasksAlias;

s32 UpdateTombGuide(MiniGuide* guide) {
    if (!guide->enabled) {
        UpdateMotionSequence(&guide->motion);
    }
    RegisterDrawTask(*gTasksAlias, guide, 0x2005);
    RegisterActorShadowDraw(&guide->costume);
    return 0;
}

void SetDrinkPlayerExpression(DrinkPlayer* player, s32 expression) {
    if (expression != player->expression) {
        player->expression = expression;
        switch (expression) {
        case 0:
            SetCharacterFaceExpression(&player->face, 0);
            return;
        case 1:
            SetCharacterFaceExpression(&player->face, 0x20);
            return;
        case 2:
            SetCharacterFaceExpression(&player->face, 0x12);
            break;
        }
    }
}
}
