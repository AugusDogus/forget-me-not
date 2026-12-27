#include "game/Field.h"

extern "C" {
s32 GetTargetActionVariant(void* self) {
    void* value;

    value = Field<void*>(self, 4);
    if (value != NULL) {
        return Field<s8>(value, 2);
    }
    return -1;
}
}
