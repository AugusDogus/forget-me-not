#include "game/Field.h"

extern "C" {
void ReleaseManagedFile(s32, s32);
extern s32 gFilesAlias;

void ReleaseWorldLighting(void* self) {
    s32 value;

    value = gFilesAlias;
    ReleaseManagedFile(value, Field<s32>(self, 0x5C));
    Field<s32>(self, 0x5C) = 0;
    ReleaseManagedFile(value, Field<s32>(self, 0));
    Field<s32>(self, 0) = 0;
    ReleaseManagedFile(value, Field<s32>(self, 0x14));
    Field<s32>(self, 0x14) = 0;
    Field<s32>(self, 0x480) = 0;
}
}
