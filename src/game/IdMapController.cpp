#include "game/IdMapController.h"
#include "game/Location.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/Directions.h"
#include "game/MapWorld.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
extern void* gSaveGame;
#endif

extern "C" s32 GetMapPathFileIndex(u32 arg0) {
    switch (arg0) {
    case 0x1:
        return 0;
    case 0x2:
        return 1;
    case 0x3:
        return 2;
    case 0x4:
        return 3;
    case 0x5:
        return 4;
    case 0x6:
        return 5;
    case 0x7:
        return 6;
    case 0x8:
        return 7;
    case 0x9:
        return 8;
    case 0xA:
        return 9;
    case 0xB:
        return 0xA;
    case 0xC:
        return 0xB;
    case 0xD:
        return 0xC;
    case 0xE:
        return 0xD;
    case 0xF:
        return 0xE;
    case 0x10:
        return 0xF;
    case 0x11:
        return 0x10;
    case 0x12:
        return 0x11;
    case 0x13:
        return 0x12;
    case 0x14:
        return 0x13;
    case 0x15:
        return 0x14;
    case 0x16:
        return 0x15;
    case 0x17:
        return 0x16;
    case 0x18:
        return 0x17;
    case 0x19:
        return 0x18;
    case 0x1A:
        return 0x19;
    case 0x1B:
        return 0x1A;
    case 0x1C:
        return 0x1B;
    case 0x1D:
        return 0x1C;
    case 0x1E:
        return 0x1D;
    case 0x1F:
        return 0x1E;
    case 0x20:
        return 0x1F;
    case 0x21:
        return 0x20;
    case 0x22:
        return 0x21;
    case 0x23:
        return 0x22;
    case 0x24:
        return 0x23;
    case 0x25:
        return 0x24;
    case 0x26:
        return 0x25;
    case 0x27:
        return 0x26;
    case 0x28:
        return 0x27;
    case 0x29:
        return 0x28;
    case 0x2A:
        return 0x29;
    case 0x2B:
        return 0x2A;
    case 0x2C:
        return 0x2B;
    case 0x2D:
        return 0x2C;
    case 0x2E:
        return 0x2D;
    case 0x2F:
        return 0x2E;
    case 0x30:
        return 0x2F;
    case 0x31:
        return 0x30;
    case 0x32:
        return 0x31;
    case 0x33:
        return 0x32;
    case 0x34:
        return 0x33;
    case 0x35:
        return 0x34;
    case 0x36:
        return 0x35;
    case 0x37:
        return 0x36;
    default:
        return -1;
    }
}

s32 IdMapController::Select1(s32 id, const IdHistory* history) const {
    switch (id) {
    case 0x26:
    case 0x3C:
    case 0x3D:
    case 0x3E:
    case 0x58:
    case 0x59:
    case 0x5A:
    case 0x5B:
    case 0x5C:
    case 0x5D:
    case 0x5E:
    case 0x5F:
    case 0x60:
    case 0x61:
    case 0x62:
        return MakeKey(1, 0, history);
    case 0x25:
    case 0x27:
        return MakeKey(1, 1, history);
    case 0x28:
    case 0x38:
    case 0x4D:
    case 0x82:
    case 0x84:
        return MakeKey(1, 2, history);
    case 0x29:
        return MakeKey(1, 3, history);
    case 0x39:
    case 0x6E:
    case 0x6F:
        return MakeKey(1, 4, history);
    case 0x3B:
    case 0x70:
    case 0x71:
    case 0x72:
    case 0x73:
        return MakeKey(1, 5, history);
    case 0x3A:
        return MakeKey(1, 6, history);
    case 0x2E:
    case 0x46:
    case 0x47:
    case 0x48:
    case 0x49:
        return MakeKey(1, 7, history);
    case 0x2F:
    case 0x4A:
    case 0x4B:
        return MakeKey(1, 8, history);
    case 0x2C:
        return MakeKey(1, 9, history);
    case 0x2B:
    case 0x40:
        return MakeKey(1, 10, history);
    case 0x2A:
    case 0x3F:
        return MakeKey(1, 11, history);
    case 0x2D:
    case 0x41:
    case 0x42:
    case 0x43:
    case 0x44:
    case 0x45:
    case 0x7B:
        return MakeKey(1, 12, history);
    case 0x30:
    case 0x7C:
    case 0x7D:
        return MakeKey(1, 13, history);
    case 0x31:
        return MakeKey(1, 14, history);
    case 0x32:
        return MakeKey(1, 15, history);
    case 0x33:
        return MakeKey(1, 16, history);
    case 0x36:
        return MakeKey(1, 17, history);
    case 0x34:
    case 0x4C:
        return MakeKey(1, 18, history);
    case 0x37:
        return MakeKey(1, 19, history);
    case 0x35:
        return MakeKey(1, 20, history);
    case 0xA2:
        return MakeKey(1, 21, history);
    case 0x86:
        return RandomKey(2, history);
    case 0x87:
        return RandomKey(3, history);
    case 0x88:
        return RandomKey(4, history);
    case 0x89:
        return RandomKey(5, history);
    case 0x8A:
        return RandomKey(6, history);
    case 0x8B:
        return RandomKey(7, history);
    case 0x8C:
        return RandomKey(8, history);
    case 0x8D:
        return RandomKey(9, history);
    case 0x92:
        return RandomKey(11, history);
    case 0x93:
        return RandomKey(12, history);
    case 0xA3:
        return RandomKey(13, history);
    case 0x96:
        return RandomKey(14, history);
    case 0x94:
        return RandomKey(15, history);
    case 0x95:
        return RandomKey(16, history);
    case 0x98:
        return RandomKey(17, history);
    case 0xA6:
        return RandomKey(18, history);
    case 0x99:
        return RandomKey(19, history);
    case 0x9D:
        return RandomKey(20, history);
    case 0x9A:
        return RandomKey(21, history);
    case 0x9C:
        return RandomKey(22, history);
    case 0x9E:
        return RandomKey(23, history);
    case 0x9F:
        return RandomKey(24, history);
    case 0xA0:
        return RandomKey(25, history);
    case 0xA1:
        return RandomKey(26, history);
    case 0xA5:
        return RandomKey(27, history);
    case 0xA7:
        return RandomKey(28, history);
    case 0xA8:
        return RandomKey(29, history);
    case 0xA9:
        return RandomKey(30, history);
    case 0xAB:
        return RandomKey(31, history);
    case 0x97:
        return RandomKey(32, history);
    case 0xA4:
        return RandomKey(33, history);
    case 0x9B:
        return RandomKey(34, history);
    case 0x83:
        return RandomKey(35, history);
    case 0x8E:
        return RandomKey(36, history);
    case 0x8F:
        return RandomKey(37, history);
    case 0x90:
        return RandomKey(38, history);
    case 0x91:
        return RandomKey(39, history);
    case 0x53:
        return MakeKey(0, 0, history);
    case 0x54:
        return MakeKey(0, 1, history);
    case 0x55:
        return MakeKey(0, 2, history);
    case 0x56:
        return MakeKey(0, 3, history);
    case 0x7A:
        return MakeKey(0, 4, history);
    case 0x7E:
        return MakeKey(0, 5, history);
    case 0x78:
        return MakeKey(0, 6, history);
    case 0x79:
        return MakeKey(0, 7, history);
    case 0x51:
        return MakeKey(0, 8, history);
    case 0x52:
        return MakeKey(0, 9, history);
    case 0x81:
        return MakeKey(0, 10, history);
    default:
        return -1;
    }
}

s32 IdMapController::Select48(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x3C:
    case 0x59:
        return MakeKey(1, 1, history);
    case 0x3D:
        return RandomKey(2, history);
    case 0x5D:
        return MakeKey(0, 0, history);
    case 0x5C:
        return MakeKey(0, 1, history);
    case 0x57:
        return MakeKey(0, 2, history);
    case 0x62:
        return MakeKey(0, 3, history);
    }
}

extern "C" s32 GetResidentMapLocation(const IdMapController* self) {
    u32 value;

    value = self->map;
    switch (value) {
    case 0x2:
        return 0x82;
    case 0x3:
    case 0x2C:
    case 0x2D:
    case 0x2E:
        return 0x26;
    case 0x4:
    case 0x2F:
        return 0x3E;
    case 0x5:
    case 0x30:
        return 0x3D;
    case 0x6:
        return 0x3C;
    case 0x8:
        return 0x38;
    case 0x7:
        return 0x28;
    case 0x9:
        return 0x29;
    case 0xA:
        return 0x3B;
    case 0xB:
        return 0x3A;
    case 0xC:
        return 0x39;
    case 0xD:
    case 0x31:
        return 0x27;
    case 0xE:
        return 0x30;
    case 0xF:
        return 0x31;
    case 0x10:
        return 0x32;
    case 0x11:
        return 0x33;
    case 0x12:
        return 0x2F;
    case 0x13:
        return 0x4A;
    case 0x14:
        return 0x2E;
    case 0x15:
        return 0x47;
    case 0x16:
        return 0x46;
    case 0x17:
        return 0x48;
    case 0x18:
        return 0x49;
    case 0x1A:
        return 0x36;
    case 0x1B:
        return 0x41;
    case 0x1C:
        return 0x42;
    case 0x1D:
        return 0x43;
    case 0x1E:
        return 0x44;
    case 0x1F:
        return 0x2D;
    case 0x20:
        return 0x45;
    case 0x21:
        return 0x2A;
    case 0x22:
        return 0x3F;
    case 0x23:
        return 0x2B;
    case 0x24:
        return 0x40;
    case 0x25:
    case 0x32:
        return 0x2C;
    case 0x26:
        return 0x35;
    case 0x27:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
    case 0x37:
        return 0xA2;
    case 0x29:
        return 0x37;
    case 0x2A:
        return 0x34;
    case 0x2B:
        return 0x4C;
    default:
        return 0;
    }
}

extern "C" s32 MapForChangePoint(u32 id) {
    s32 chapter;
    u8 flag;
    s32 result;

    result = 0;
    chapter = gClock->Chapter();
#ifdef AWL_HOST
    flag = gSaveGame->flag299AE;
#else
    flag = *reinterpret_cast<const bool*>(static_cast<const u8*>(gSaveGame) + 0x299AE);
#endif
    switch (id) {
    case 0x0:
    case 0x1F:
    case 0x23:
        switch (chapter) {
        case 0:
            result = 3;
            break;
        case 1:
            result = 0x2C;
            break;
        case 2:
            result = 0x2D;
            break;
        case 3:
        case 4:
        case 5:
            result = 0x2E;
            break;
        }
        break;
    case 0x1:
        result = 9;
        break;
    case 0x2:
    case 0x3:
    case 0x32:
    case 0x34:
        result = 7;
        break;
    case 0x4:
        result = flag ? 0x31 : 0xD;
        break;
    case 0x6:
    case 0x30:
        result = 8;
        break;
    case 0x7:
    case 0x2F:
        result = 0xC;
        break;
    case 0x8:
        result = 0x11;
        break;
    case 0x9:
    case 0x37:
        result = 0x21;
        break;
    case 0x36:
        result = 0x22;
        break;
    case 0xA:
    case 0x3A:
        result = 0x23;
        break;
    case 0x39:
        result = 0x24;
        break;
    case 0xB:
        result = chapter == 0 ? 0x25 : 0x32;
        break;
    case 0xC:
    case 0x3E:
    case 0x3F:
    case 0x40:
    case 0x41:
    case 0x4D:
    case 0x4E:
        result = 0x1F;
        break;
    case 0xD:
        result = 0xE;
        break;
    case 0xE:
        result = 0xF;
        break;
    case 0xF:
        result = 0x10;
        break;
    case 0x10:
    case 0x56:
        result = 0x12;
        break;
    case 0x11:
        result = 0x1A;
        break;
    case 0x12:
        result = 0x29;
        break;
    case 0x13:
    case 0x5C:
        result = 0x2A;
        break;
    case 0x14:
    case 0x61:
    case 0x62:
    case 0x67:
        result = 0x14;
        break;
    case 0x15:
        result = 0x26;
        break;
    case 0x16:
        result = 0x28;
        break;
    case 0x17:
    case 0x2B:
        result = 0xA;
        break;
    case 0x18:
    case 0x29:
        result = 0xB;
        break;
    case 0x19:
        switch (chapter) {
        case 0:
            result = 0x27;
            break;
        case 1:
            result = 0x33;
            break;
        case 2:
            result = 0x34;
            break;
        case 3:
            result = 0x35;
            break;
        case 4:
            result = 0x36;
            break;
        case 5:
            result = 0x37;
            break;
        }
        break;
    case 0x1C:
    case 0x27:
    case 0x28:
    case 0x2A:
    case 0x2C:
    case 0x2E:
    case 0x31:
    case 0x33:
    case 0x35:
    case 0x38:
    case 0x3B:
    case 0x3D:
    case 0x45:
    case 0x51:
    case 0x52:
    case 0x53:
    case 0x54:
    case 0x58:
    case 0x59:
    case 0x5A:
    case 0x5D:
    case 0x68:
    case 0x69:
    case 0x6A:
        result = 1;
        break;
    case 0x1D:
    case 0x25:
        switch (chapter) {
        case 0:
        case 1:
        case 2:
            result = 4;
            break;
        default:
            result = 0x2F;
            break;
        }
        break;
    case 0x1E:
    case 0x26:
        switch (chapter) {
        case 0:
        case 1:
        case 2:
            result = 5;
            break;
        default:
            result = 0x30;
            break;
        }
        break;
    case 0x20:
    case 0x24:
        result = 6;
        break;
    case 0x2D:
        result = 2;
        break;
    case 0x42:
    case 0x4A:
    case 0x4B:
        result = 0x20;
        break;
    case 0x46:
    case 0x47:
        result = 0x1B;
        break;
    case 0x48:
        result = 0x1C;
        break;
    case 0x49:
        result = 0x1D;
        break;
    case 0x4C:
        result = 0x1E;
        break;
    case 0x55:
        result = 0x13;
        break;
    case 0x5B:
        result = 0x2B;
        break;
    case 0x5E:
        result = 0x16;
        break;
    case 0x5F:
        result = 0x15;
        break;
    case 0x60:
    case 0x63:
    case 0x64:
        result = 0x19;
        break;
    case 0x65:
        result = 0x17;
        break;
    case 0x66:
        result = 0x18;
        break;
    }
    return result;
}

extern "C" s32 RoomForMap(u32 map) {
    s32 value;

    value = 0;
    switch (map) {
    case 0x1:
    case 0x2:
        value = 1;
        break;
    case 0x3:
    case 0x2C:
    case 0x2D:
    case 0x2E:
        value = 3;
        break;
    case 0x4:
    case 0x2F:
        value = 4;
        break;
    case 0x5:
    case 0x30:
        value = 5;
        break;
    case 0x6:
        value = 6;
        break;
    case 0x7:
        value = 7;
        break;
    case 0x8:
        value = 8;
        break;
    case 0x9:
        value = 9;
        break;
    case 0xA:
        value = 0xA;
        break;
    case 0xB:
        value = 0xB;
        break;
    case 0xC:
        value = 0xC;
        break;
    case 0xD:
    case 0x31:
        value = 0xD;
        break;
    case 0xE:
        value = 0xE;
        break;
    case 0xF:
        value = 0xF;
        break;
    case 0x10:
        value = 0x10;
        break;
    case 0x11:
        value = 0x11;
        break;
    case 0x12:
        value = 0x12;
        break;
    case 0x13:
        value = 0x13;
        break;
    case 0x14:
        value = 0x14;
        break;
    case 0x15:
        value = 0x15;
        break;
    case 0x16:
        value = 0x16;
        break;
    case 0x17:
        value = 0x17;
        break;
    case 0x18:
        value = 0x18;
        break;
    case 0x19:
        value = 0x19;
        break;
    case 0x1A:
        value = 0x1A;
        break;
    case 0x1B:
        value = 0x1B;
        break;
    case 0x1C:
        value = 0x1C;
        break;
    case 0x1D:
        value = 0x1D;
        break;
    case 0x1E:
        value = 0x1E;
        break;
    case 0x1F:
        value = 0x1F;
        break;
    case 0x20:
        value = 0x20;
        break;
    case 0x21:
        value = 0x21;
        break;
    case 0x22:
        value = 0x22;
        break;
    case 0x23:
        value = 0x23;
        break;
    case 0x24:
        value = 0x24;
        break;
    case 0x25:
        value = 0x25;
        break;
    case 0x26:
        value = 0x27;
        break;
    case 0x27:
        value = 0x28;
        break;
    case 0x28:
        value = 0x29;
        break;
    case 0x29:
        value = 0x2A;
        break;
    case 0x2A:
        value = 0x2B;
        break;
    case 0x2B:
        value = 0x2C;
        break;
    case 0x32:
        value = 0x26;
        break;
    case 0x33:
        value = 0x28;
        break;
    case 0x34:
        value = 0x28;
        break;
    case 0x35:
        value = 0x28;
        break;
    case 0x36:
        value = 0x28;
        break;
    case 0x37:
        value = 0x28;
        break;
    }
    return value;
}

struct IdHandlers {
    s32 (IdMapController::*select)(s32, const IdHistory*) const;
    s32 (IdMapController::*valueForKey)(s32) const;
    s32 (IdMapController::*keyForValue)(s32) const;
};

#define HANDLERS(index)                                                     \
    {&IdMapController::Select##index, &IdMapController::ValueForKey##index,   \
     &IdMapController::KeyForValue##index}

IdHandlers idHandlers[] = {
    HANDLERS(0), HANDLERS(1), HANDLERS(2), HANDLERS(3),
    HANDLERS(4), HANDLERS(5), HANDLERS(6), HANDLERS(7),
    HANDLERS(8), HANDLERS(9), HANDLERS(10), HANDLERS(11),
    HANDLERS(12), HANDLERS(13), HANDLERS(14), HANDLERS(15),
    HANDLERS(16), HANDLERS(17), HANDLERS(18), HANDLERS(19),
    HANDLERS(20), HANDLERS(21), HANDLERS(22), HANDLERS(23),
    HANDLERS(24), HANDLERS(25), HANDLERS(26), HANDLERS(27),
    HANDLERS(28), HANDLERS(29), HANDLERS(30), HANDLERS(31),
    HANDLERS(32), HANDLERS(33), HANDLERS(34), HANDLERS(35),
    HANDLERS(36), HANDLERS(37), HANDLERS(38), HANDLERS(39),
    HANDLERS(40), HANDLERS(41), HANDLERS(42), HANDLERS(43),
    HANDLERS(44), HANDLERS(45), HANDLERS(46), HANDLERS(47),
    HANDLERS(48), HANDLERS(49), HANDLERS(50), HANDLERS(51),
    HANDLERS(52), HANDLERS(53), HANDLERS(54), HANDLERS(55),
};

#undef HANDLERS

s32 IdMapController::Select(s32 id, const IdHistory* history) const {
    return (this->*idHandlers[map].select)(id, history);
}

s32 IdMapController::ValueForKey(s32 key) const {
    return (this->*idHandlers[map].valueForKey)(key);
}

s32 IdMapController::KeyForValue(s32 value) const {
    return (this->*idHandlers[map].keyForValue)(value);
}

s32 IdMapController::ValueForKey0(s32) const {
    return -1;
}

s32 IdMapController::KeyForValue0(s32) const {
    return -1;
}

s32 IdMapController::Select0(s32, const IdHistory*) const {
    return -1;
}

s32 IdMapController::Select2(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x38:
        return MakeKey(1, 1, history);
    case 0x82:
        return RandomKey(2, history);
    case 0x84:
        return RandomKey(3, history);
    case 0x85:
        return RandomKey(4, history);
    case 0x4D:
        return MakeKey(0, 0, history);
    }
}

s32 IdMapController::Select3(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x26:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select4(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x3E:
        return RandomKey(2, history);
    case 0x75:
        return MakeKey(0, 0, history);
    case 0x58:
        return MakeKey(0, 1, history);
    case 0x5E:
        return MakeKey(0, 2, history);
    case 0x5F:
        return MakeKey(0, 3, history);
    case 0x60:
        return MakeKey(0, 4, history);
    case 0x76:
        return MakeKey(0, 5, history);
    case 0x77:
        return MakeKey(0, 6, history);
    }
}

s32 IdMapController::Select5(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x3D:
        return RandomKey(2, history);
    case 0x5D:
        return MakeKey(0, 0, history);
    case 0x5C:
        return MakeKey(0, 1, history);
    case 0x57:
        return MakeKey(0, 2, history);
    case 0x62:
        return MakeKey(0, 3, history);
    }
}

s32 IdMapController::Select6(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x3D:
    case 0x57:
    case 0x5C:
    case 0x5D:
        return MakeKey(1, 1, history);
    case 0x3C:
        return RandomKey(2, history);
    case 0x59:
        return MakeKey(0, 0, history);
    }
}

s32 IdMapController::Select7(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x4D:
    case 0x82:
    case 0x84:
        return MakeKey(1, 1, history);
    case 0x39:
        return MakeKey(1, 2, history);
    case 0x38:
        return MakeKey(1, 3, history);
    case 0x28:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select8(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x4D:
    case 0x82:
    case 0x84:
        return MakeKey(1, 1, history);
    case 0x38:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select9(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x29:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select10(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x3A:
        return MakeKey(1, 1, history);
    case 0x3B:
        return RandomKey(2, history);
    case 0x70:
        return MakeKey(0, 0, history);
    case 0x71:
        return MakeKey(0, 1, history);
    case 0x72:
        return MakeKey(0, 2, history);
    case 0x73:
        return MakeKey(0, 3, history);
    }
}

s32 IdMapController::Select11(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x3B:
    case 0x70:
    case 0x71:
    case 0x72:
    case 0x73:
        return MakeKey(1, 1, history);
    case 0x3A:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select12(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x28:
        return MakeKey(1, 1, history);
    case 0x39:
        return RandomKey(2, history);
    case 0x6E:
        return MakeKey(0, 0, history);
    case 0x6F:
        return MakeKey(0, 1, history);
    }
}

s32 IdMapController::Select13(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x27:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select14(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x30:
        return RandomKey(2, history);
    case 0x7C:
        return MakeKey(0, 0, history);
    case 0x7D:
        return MakeKey(0, 1, history);
    }
}

s32 IdMapController::Select15(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x31:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select16(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x32:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select17(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x33:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select18(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x4A:
        return MakeKey(1, 1, history);
    case 0x2F:
        return RandomKey(2, history);
    case 0x4B:
        return RandomKey(3, history);
    }
}

s32 IdMapController::Select19(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x4A:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select20(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x46:
        return MakeKey(1, 1, history);
    case 0x47:
        return MakeKey(1, 2, history);
    case 0x48:
    case 0x49:
        return MakeKey(1, 3, history);
    case 0x2E:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select21(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x47:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select22(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x46:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select23(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x48:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select24(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x49:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select25(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x48:
        return MakeKey(1, 1, history);
    case 0x49:
        return MakeKey(1, 2, history);
    }
}

s32 IdMapController::Select26(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x36:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select27(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x41:
        return RandomKey(2, history);
    case 0x7B:
        return MakeKey(0, 0, history);
    }
}

s32 IdMapController::Select28(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x42:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select29(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x43:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select30(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x44:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select31(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x44:
    case 0x45:
        return MakeKey(1, 1, history);
    case 0x43:
        return MakeKey(1, 2, history);
    case 0x41:
    case 0x7B:
        return MakeKey(1, 3, history);
    case 0x42:
        return MakeKey(1, 4, history);
    case 0x2D:
        return RandomKey(2, history);
    case 0x74:
        return MakeKey(0, 0, history);
    }
}

s32 IdMapController::Select32(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x44:
        return MakeKey(1, 1, history);
    case 0x45:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select33(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x3F:
        return MakeKey(1, 1, history);
    case 0x2A:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select34(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x3F:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select35(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x40:
        return MakeKey(1, 1, history);
    case 0x2B:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select36(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x40:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select37(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x2C:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select38(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x35:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select39(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0xA2:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select40(s32, const IdHistory*) const {
    return -1;
}

s32 IdMapController::Select41(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x37:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select42(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x4C:
        return MakeKey(1, 1, history);
    case 0x34:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select43(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x4C:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select44(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x3E:
    case 0x58:
    case 0x5E:
    case 0x5F:
    case 0x60:
    case 0x75:
    case 0x77:
        return MakeKey(1, 1, history);
    case 0x57:
        return MakeKey(0, 0, history);
    case 0x26:
        return RandomKey(2, history);
    case 0x59:
        return MakeKey(0, 1, history);
    case 0x5A:
        return MakeKey(0, 2, history);
    case 0x5B:
        return MakeKey(0, 3, history);
    case 0x61:
        return MakeKey(0, 4, history);
    case 0x5D:
        return MakeKey(0, 5, history);
    }
}

s32 IdMapController::Select45(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x3E:
    case 0x58:
    case 0x5E:
    case 0x5F:
    case 0x60:
    case 0x75:
        return MakeKey(1, 1, history);
    case 0x3D:
    case 0x57:
    case 0x5C:
    case 0x5D:
    case 0x62:
        return MakeKey(1, 2, history);
    case 0x26:
        return RandomKey(2, history);
    case 0x59:
        return MakeKey(0, 0, history);
    case 0x5B:
        return MakeKey(0, 1, history);
    case 0x5A:
        return MakeKey(0, 2, history);
    case 0x61:
        return MakeKey(0, 3, history);
    }
}

s32 IdMapController::Select46(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x3C:
    case 0x3E:
    case 0x58:
    case 0x59:
    case 0x5E:
    case 0x5F:
    case 0x60:
    case 0x75:
        return MakeKey(1, 1, history);
    case 0x3D:
    case 0x57:
    case 0x5C:
    case 0x5D:
    case 0x62:
        return MakeKey(1, 2, history);
    case 0x26:
        return RandomKey(2, history);
    case 0x5B:
        return MakeKey(0, 0, history);
    case 0x5A:
        return MakeKey(0, 1, history);
    case 0x61:
        return MakeKey(0, 2, history);
    }
}

s32 IdMapController::Select47(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x3C:
    case 0x59:
        return MakeKey(1, 1, history);
    case 0x3E:
        return RandomKey(2, history);
    case 0x75:
        return MakeKey(0, 0, history);
    case 0x58:
        return MakeKey(0, 1, history);
    case 0x5E:
        return MakeKey(0, 2, history);
    case 0x5F:
        return MakeKey(0, 3, history);
    case 0x60:
        return MakeKey(0, 4, history);
    case 0x76:
        return MakeKey(0, 5, history);
    case 0x77:
        return MakeKey(0, 6, history);
    }
}

s32 IdMapController::Select49(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x27:
        return RandomKey(2, history);
    case 0x25:
        return MakeKey(0, 0, history);
    }
}

s32 IdMapController::Select50(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0x2C:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select51(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0xA2:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select52(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0xA2:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select53(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0xA2:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select54(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0xA2:
        return RandomKey(2, history);
    }
}

s32 IdMapController::Select55(s32 id, const IdHistory* history) const {
    switch (id) {
    default:
        return MakeKey(1, 0, history);
    case 0xA2:
        return RandomKey(2, history);
    }
}

s32 IdMapController::MakeKey(u32 group, u32 index, const IdHistory* history) const {
    u32 key = (group << 16) | (index & 0xFFFF);
    if (!(key & 0x10000) && history && history->Contains(map, key)) {
        return -1;
    }
    return key;
}

s32 IdMapController::RandomKey(u32 group, const IdHistory* history) const {
    u32 count;
    IdCandidates candidates;
    candidates.Reset();

    for (u32 i = 0; i < Info()->count; ++i) {
        u32 key = PairAt(i * sizeof(IdPair))->key;
        if ((key >> 16) == (group & 0xFFFF)) {
            bool used = false;
            if (history) {
                used = history->Contains(map, key);
            }
            if (!used) {
                candidates.Append(key);
            }
        }
    }
    count = candidates.count;
    return count ? candidates.At(NextRandom() % count) : -1;
}

u32 IdHistory::Add(s32 map, u32 key) {
    IdRecord entry(map, key);
    for (u32 i = 0; i < Capacity; ++i) {
        if (records[i].map == 0) {
            records[i] = entry;
            return i;
        }
    }
    return Capacity;
}

void IdHistory::Remove(u32 index) {
    records[index].map = 0;
    records[index].key = -1;
}

bool IdHistory::Contains(s32 map, u32 key) const {
    IdRecord query(map, key);
    if (map != 0) {
        for (u32 i = 0; i < Capacity; ++i) {
            if (records[i] == query) {
                return true;
            }
        }
    }
    return false;
}

void IdHistory::Clear() {
    for (u32 i = 0; i < Capacity; ++i) {
        records[i].map = 0;
        records[i].key = -1;
    }
}

#ifndef AWL_HOST
struct RouteStart {
    virtual ~RouteStart() {}

    const IdMapController* controller;
    u32 index;
    u32 best;
    s32 room;
    Vec start;
    f32 distance;
    bool reachable;

    RouteStart(const IdMapController*, const Vec&);
};
#endif

extern "C" {
void ResetRouteStartSearch(RouteStart*, const IdMapController*, const Vec&);
Vec GetRoutePointPosition(const PathNode*);
u32 GetPathNodeByteOffset(u32);
bool IsMapPathBlocked(MapWorld*, s32, const Vec*, const Vec*);
}

RouteStart::RouteStart(const IdMapController* map, const Vec& position)
    : controller(NULL), index(0), best(0), room(0), start(origin), distance(100.0f),
      reachable(false) {
    ResetRouteStartSearch(this, map, position);
}

extern "C" void ResetRouteStartSearch(RouteStart* self, const IdMapController* map, const Vec& position) {
    self->controller = map;
    if (self->controller) {
        self->index = 0;
        self->best = map->Info()->nodeCount * sizeof(PathNode);
        self->room = RoomForMap(map->map);
        Vec flat = {0.0f, 0.0f, 0.0f};
        flat.x = position.x;
        flat.z = position.z;
        CopyVector(&self->start, &flat);
        self->distance = 100.0f;
        self->reachable = false;
    }
}

extern "C" s32 StepRouteStartSearch(RouteStart* self) {
    if (self->controller) {
        if (self->index >= self->controller->Info()->nodeCount) {
            s32 result = 2;
            if (self->reachable) {
                result = 1;
            }
            return result;
        }
        Vec point = GetRoutePointPosition(self->controller->NodeAt(self->index * sizeof(PathNode)));
        f32 distance = PSVECSquareDistance(&point, &self->start);
        if (self->distance >= distance) {
            u32 offset = GetPathNodeByteOffset(self->index);
            bool reachable = !IsMapPathBlocked(gMapWorld, self->room, &self->start, &point);
            if (self->reachable) {
                if (reachable) {
                    self->best = offset;
                    self->distance = distance;
                }
            } else {
                self->best = offset;
                self->distance = distance;
                self->reachable = reachable;
            }
        }
        ++self->index;
    }
    return 0;
}
