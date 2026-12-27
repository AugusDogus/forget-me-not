#include "game/Item.h"
#include "game/Motion.h"

struct ActionState;

enum ActionOffset { FirstActionOffset = 0, LastActionOffset = 17 * 8 + 3 * sizeof(u16) };

extern "C" {
extern const u8 residentMotionDataPool[];
s32 GetPlayerBasicMotionColumn(ActionState*, s32, s32);
s32 GetPlayerCarryMotionColumn(ActionState*, s32, s32, u8, u8);
s32 GetPlayerModeMotionColumn(ActionState*, s32);
s32 GetPlayerItemMotionColumn(ActionState*, s32);
s32 GetPlayerAlternateMotionColumn(ActionState*, u8, s32, s32);
s32 GetPlayerToolMotionColumn(ActionState*, s32, s32, s32);
}

template <s32 Width> struct ActionRows {
    const u8* rows;

    explicit ActionRows(const u16 (*table)[Width])
        : rows(reinterpret_cast<const u8*>(table)) {}

    const u8* At(s32 action) const {
        return rows + action * (Width * sizeof(u16));
    }

    void Advance(s32 action) {
        rows = At(action);
    }
};

template <s32 Base, s32 Width>
static inline s32 ActionIndex(const u16 (*rows)[Width], s32 action, s32 column) {
    // Rows are indexed by the action ID. Each table starts at its own base ID.
#ifdef AWL_HOST
    return rows[action - Base][column];
#else
    ActionRows<Width> table(rows);
    table.Advance(action);
    const u16* row = reinterpret_cast<const u16*>(table.rows - Base * sizeof(*rows));
    return row[column];
#endif
}

extern "C" {
static inline s32 ItemCategory(const ItemInfo* const& info) {
    return info->category;
}

#ifdef AWL_HOST
// Host data symbols are independent of the resident table's console address.
static inline const MotionTables* PlayerTables(const MotionTables* page) {
    return page;
}

static inline s32 BasicAction(const MotionTables* page, s32 action, s32 column) {
    return page->basic[action][column];
}

static inline s32 ToolTarget(const MotionTables* page, s32 column) {
    return page->tool[6][column];
}
#else
static inline const MotionTables* PlayerTables(const u8* page) {
    return reinterpret_cast<const MotionTables*>(page - 0x5B30);
}

static inline s32 BasicAction(const u8* page, s32 action, s32 column) {
    ActionOffset row = ActionOffset(action * (4 * sizeof(u16)));
    const u8* table = reinterpret_cast<const u8*>(PlayerTables(page)->basic);
    ActionOffset offset = ActionOffset(row + column * sizeof(u16));
    table += offset;
    return *reinterpret_cast<const u16*>(table);
}

static inline s32 ToolTarget(const u8* page, s32 column) {
    const u16* table = PlayerTables(page)->tool[0];
    table += column;
    return table[6 * 11];
}
#endif

const MotionStep* SelectPlayerActionMotion(ActionState* self, s32 action, s32 actor, s32 item, s32 target,
                              s32 mode, u8 alternate) {
    const MotionStep* result = NULL;

#ifdef AWL_HOST
    const MotionTables* page = &motionActionTables;
#else
    // The action tables are grouped in the resident data pool.
    const u8* page = residentMotionDataPool + 0x10000;
#endif

    if (action == 40) {
        if (item) {
            action = 41;
        } else if (target) {
            action = 42;
        }
    }
    if (s32(itemTable[item].category) == 5) {
        switch (action) {
        case 47:
            action = 52;
            break;
        case 48:
            action = 53;
            break;
        case 49:
            break;
        case 50:
            action = 54;
            break;
        }
    }

    switch (action) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 16:
    case 17:
        result = playerMotionSequences[BasicAction(page, action, GetPlayerBasicMotionColumn(self, item, target))];
        break;
    case 4:
    case 5:
    case 6:
        result = playerMotionSequences[BasicAction(page, action, GetPlayerBasicMotionColumn(self, item, target))];
        break;
    case 18:
    case 19:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
        result = playerMotionSequences[ActionIndex<18>(
            PlayerTables(page)->carry, action, GetPlayerCarryMotionColumn(self, item, target, 0, 0))];
        break;
    case 25:
    case 26:
    case 27:
    case 28:
    case 29:
    case 30:
        result = playerMotionSequences[ActionIndex<25>(
            PlayerTables(page)->alternate, action, GetPlayerAlternateMotionColumn(self, alternate, item, target))];
        break;
    case 31:
    case 32:
        result = playerMotionSequences[ActionIndex<31>(
            PlayerTables(page)->mode, action, GetPlayerModeMotionColumn(self, mode))];
        break;
    case 34:
        if (actor == 20) {
            result = playerMotionSequences[270];
            break;
        }
        if (actor == 21) {
            result = playerMotionSequences[272];
            break;
        }
        if (actor == 27 || actor == 43 || actor == 39) {
            result = playerMotionSequences[268];
            break;
        }
        goto normalItem;
    case 35:
        if (actor == 20) {
            result = playerMotionSequences[271];
            break;
        }
        if (actor == 21) {
            result = playerMotionSequences[273];
            break;
        }
        if (actor == 27 || actor == 43 || actor == 39) {
            result = playerMotionSequences[269];
            break;
        }
        // Fall through.
    case 33:
    case 36:
    normalItem:
        result = playerMotionSequences[ActionIndex<33>(
            PlayerTables(page)->item, action, GetPlayerItemMotionColumn(self, item))];
        break;
    case 37:
    case 38:
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
    case 44:
    case 45:
    case 46:
    case 47:
    case 48:
    case 49:
    case 50:
    case 52:
    case 53:
    case 54:
    case 55:
    case 56:
        result = playerMotionSequences[ActionIndex<37>(
            PlayerTables(page)->tool, action, GetPlayerToolMotionColumn(self, actor, item, target))];
        break;
    case 57:
        if (ItemCategory(&itemTable[item]) == Seed) {
            result = playerMotionSequences[174];
            break;
        }
        switch (item) {
        default:
        case 1246:
            result = playerMotionSequences[169];
            break;
        case 1247:
        case 1251:
            result = playerMotionSequences[170];
            break;
        case 1248:
        case 1252:
            result = playerMotionSequences[171];
            break;
        case 1249:
            result = playerMotionSequences[172];
            break;
        case 1250:
            result = playerMotionSequences[173];
            break;
        case 1260:
            result = playerMotionSequences[175];
            break;
        case 1261:
        case 1264:
            result = playerMotionSequences[176];
            break;
        case 1262:
        case 1265:
            result = playerMotionSequences[177];
            break;
        case 1263:
            result = playerMotionSequences[178];
            break;
        case 1253:
            result = playerMotionSequences[187];
            break;
        case 1254:
        case 1258:
            result = playerMotionSequences[188];
            break;
        case 1255:
        case 1259:
            result = playerMotionSequences[189];
            break;
        case 1256:
            result = playerMotionSequences[190];
            break;
        case 1257:
            result = playerMotionSequences[191];
            break;
        case 1274:
            result = playerMotionSequences[238];
            break;
        case 1275:
            result = playerMotionSequences[239];
            break;
        case 1276:
        case 1277:
            result = playerMotionSequences[240];
            break;
        case 1278:
            result = playerMotionSequences[244];
            break;
        case 1:
            result = playerMotionSequences[183];
            break;
        case 5:
            result = playerMotionSequences[ToolTarget(page, GetPlayerToolMotionColumn(self, actor, item, target))];
            break;
        }
        break;
    case 58:
        switch (item) {
        default:
            result = playerMotionSequences[179];
            break;
        case 1261:
        case 1264:
            result = playerMotionSequences[180];
            break;
        case 1262:
        case 1265:
            result = playerMotionSequences[181];
            break;
        case 1263:
            result = playerMotionSequences[182];
            break;
        }
        break;
    case 59:
        result = playerMotionSequences[162];
        break;
    case 60:
        result = playerMotionSequences[164];
        break;
    case 61:
        result = playerMotionSequences[163];
        break;
    case 62:
        result = playerMotionSequences[165];
        break;
    case 63:
        result = playerMotionSequences[166];
        break;
    case 64:
        result = playerMotionSequences[167];
        break;
    case 65:
        result = playerMotionSequences[168];
        break;
    case 66:
        result = NULL;
        break;
    case 67:
        result = playerMotionSequences[186];
        break;
    case 68:
        result = playerMotionSequences[196];
        break;
    case 69:
        result = NULL;
        break;
    case 70:
        result = NULL;
        break;
    case 71:
        result = NULL;
        break;
    case 72:
        result = playerMotionSequences[139];
        break;
    case 73:
        result = playerMotionSequences[138];
        break;
    case 74:
        result = playerMotionSequences[149];
        break;
    case 75:
        result = playerMotionSequences[148];
        break;
    case 76:
        result = playerMotionSequences[151];
        break;
    case 77:
        result = playerMotionSequences[150];
        break;
    case 78:
        result = playerMotionSequences[152];
        break;
    case 79:
        result = playerMotionSequences[153];
        break;
    case 80:
        result = playerMotionSequences[154];
        break;
    case 81:
        result = playerMotionSequences[155];
        break;
    case 82:
        result = playerMotionSequences[156];
        break;
    case 83:
        result = playerMotionSequences[157];
        break;
    case 84:
        result = playerMotionSequences[152];
        break;
    case 85:
        result = playerMotionSequences[152];
        break;
    case 86:
        result = playerMotionSequences[209];
        break;
    case 87:
        result = playerMotionSequences[246];
        break;
    case 88:
        result = playerMotionSequences[254];
        break;
    case 89:
        result = playerMotionSequences[255];
        break;
    case 90:
        result = playerMotionSequences[256];
        break;
    case 91:
        result = playerMotionSequences[257];
        break;
    case 92:
        result = playerMotionSequences[258];
        break;
    case 93:
        result = playerMotionSequences[248];
        break;
    case 94:
        result = playerMotionSequences[249];
        break;
    case 95:
        result = playerMotionSequences[250];
        break;
    case 96:
        result = playerMotionSequences[259];
        break;
    case 97:
        result = playerMotionSequences[260];
        break;
    case 98:
        result = playerMotionSequences[261];
        break;
    case 99:
        result = playerMotionSequences[262];
        break;
    case 100:
        result = playerMotionSequences[263];
        break;
    }
    return result;
}
}
