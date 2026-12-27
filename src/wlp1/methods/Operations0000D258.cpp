#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
s32 UpdateStorageWindow(void* self) {
    u32 value;
    u8 value2;

    value2 = 1;
    reinterpret_cast<Method0<0x10, 0x5c, void>*>(self)->Invoke();
    value = Field<u32>(self, 0x4DBC);
    switch (value) {
    case 0:
        reinterpret_cast<Method0<0x10, 0xe0, void>*>(self)->Invoke();
        value2 = 0;
        /* fallthrough */
    case 1:
        reinterpret_cast<Method0<0x10, 0xe4, void>*>(self)->Invoke();
        break;
    case 2:
        reinterpret_cast<Method0<0x10, 0xe8, void>*>(self)->Invoke();
        /* fallthrough */
    case 3:
        reinterpret_cast<Method0<0x10, 0xec, void>*>(self)->Invoke();
        break;
    case 4:
        reinterpret_cast<Method0<0x10, 0xf4, void>*>(self)->Invoke();
        /* fallthrough */
    case 5:
        if (reinterpret_cast<Method0<0x10, 0xf8, u8>*>(self)->Invoke() != 0) {
            value2 = 0;
        }
        break;
    case 6:
    default:
        value2 = 0;
        break;
    }
    if (value2 != 0) {
        reinterpret_cast<Method0<0x10, 0x60, void>*>(self)->Invoke();
    }
    return 0;
}
}
