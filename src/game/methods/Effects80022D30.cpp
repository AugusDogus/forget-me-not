#ifdef AWL_HOST
#include "game/FileManager.h"
#include "game/WorldLighting.h"

extern "C" void ReleaseWorldLighting(WorldLighting* self) {
    gFiles->Release(self->table);
    self->table = NULL;
    gFiles->Release(self->ambient);
    self->ambient = NULL;
    gFiles->Release(self->fog);
    self->fog = NULL;
    self->count = 0;
}
#else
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
#endif
