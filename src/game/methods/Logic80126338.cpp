#include "game/Field.h"
#include "game/ToolRack.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/SaveGame.h"
typedef Cast::Actor ActorAction;
#else
struct ActorAction;
#endif
extern "C" {
#ifdef AWL_HOST
void SetEventActorMotionCycles(ActorAction*, u32);
s32 IsEventActorActionFinished(ActorAction*);
#else
extern void* gSaveGame;
void SetEventActorMotionCycles(ActorAction* action, s32 state);
bool IsEventActorActionFinished(ActorAction* action);
#endif
extern u16 lbl_8034934C;
extern s32 lbl_80349360;

s32 PlayEventActorAction(ActorAction* action, s32 type);
void PlayEventActorAnimation(ActorAction* action, s32 type);
void SetEventActorHeldItem(ActorAction* action, s32 item);
}

extern "C" s32 UpdateEventItemHandoff(s32 action, ActorAction* player, ActorAction* recipient) {
    switch (action) {
    case 71:
    case 72:
    case 73:
    case 74:
    case 75:
    case 76:
    case 77:
    case 78:
    case 79:
    case 80:
    case 81:
    case 82:
    case 83:
    case 84:
    case 85:
    case 86:
    case 87:
    case 88:
    case 89:
    case 90:
    case 91:
    case 92:
    case 93:
    case 94:
    case 95:
    case 96:
    case 97:
    case 98:
    case 99:
    case 100:
    case 101:
    case 102:
    case 103:
    case 104:
    case 105:
    case 106:
    case 107:
    case 108:
    case 109:
    case 110:
        return 0;
    case 36:
    case 37:
    case 38:
    case 39:
    case 40:
        switch (lbl_8034934C) {
        case 0:
            if (!IsEventActorActionFinished(player)) {
                return 1;
            }
#ifdef AWL_HOST
            lbl_80349360 = gSaveGame->player.item;
#else
            lbl_80349360 = Field<s32>(gSaveGame, 0x11CC4);
#endif
            SetEventActorHeldItem(recipient, lbl_80349360);
            SetEventActorHeldItem(player, 0);
#ifdef AWL_HOST
            gSaveGame->player.item = NoItem;
            gSaveGame->toolRack.ClearUpgrades();
#else
            Field<s32>(gSaveGame, 0x11CC4) = 0;
            Field<ToolRack>(gSaveGame, 0x1550).ClearUpgrades();
#endif
            PlayEventActorAction(recipient, 3);
            SetEventActorMotionCycles(recipient, 1);
            ++lbl_8034934C;
            return 1;
        case 1:
            if (!IsEventActorActionFinished(recipient)) {
                return 1;
            }
            PlayEventActorAnimation(player, 0);
            SetEventActorMotionCycles(player, 1);
            SetEventActorHeldItem(recipient, 0);
            return 0;
        default:
            return 0;
        }
    case 111:
    case 112:
    case 113:
    case 114:
    case 115:
    case 116:
    case 117:
    case 118:
    case 119:
    case 120:
    case 121:
    case 122:
    case 123:
    case 124:
    case 125:
    case 126:
    case 127:
    case 128:
    case 129:
    case 130:
    case 131:
    case 132:
    case 133:
    case 134:
    case 135:
    case 136:
    case 137:
    case 138:
    case 139:
    case 140:
    case 141:
        return 0;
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
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
    case 34:
    case 35:
    default:
        return 0;
    }
}
