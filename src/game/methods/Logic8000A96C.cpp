#include "game/Field.h"
#include "game/MapWorld.h"

#ifdef AWL_HOST
#include "game/MapItemActor.h"
#include "game/SaveGame.h"
#include "game/State.h"

extern "C" s32 HandleMapItemRemovalMessage(MapItemActor* self, const StateEvent* event) {
    switch (event->kind) {
    case 40:
        self->field84 = true;
        return 0;
    case 39: {
        u32 flags = 0x80;
        if (gSaveGame->facility0) flags |= 4;
        else if (gSaveGame->facility1) flags |= 1;
        else if (gSaveGame->facility2) flags |= 2;
        else if (gSaveGame->calfAreaActive) flags |= 0x40;
        if (!gMapWorld->InArea(self->room, &self->position, flags)) return 0;
        // Fall through.
    }
    case 38:
        self->field85 = true;
        return 0;
    default:
        return 3;
    }
}
#else
extern "C" {
extern void* gSaveGame;

s32 HandleMapItemRemovalMessage(u8* self, const void* event) {
    u32 flags;

    switch (Field<s32>(event, 4)) {
    case 40:
        Field<bool>(self, 0x84) = true;
        return 0;
    case 39:
        flags = 0x80;
        if (Field<bool>(gSaveGame, 0x299A4)) {
            flags |= 4;
        } else if (Field<bool>(gSaveGame, 0x299A5)) {
            flags |= 1;
        } else if (Field<bool>(gSaveGame, 0x299A6)) {
            flags |= 2;
        } else if (Field<bool>(gSaveGame, 0x299AF)) {
            flags |= 0x40;
        }
        if (!gMapWorld->InArea(Field<s32>(self, 0x64), &Field<Vec>(self, 0x4C), flags)) {
            return 0;
        }
        // Fall through.
    case 38:
        Field<bool>(self, 0x85) = true;
        return 0;
    default:
        return 3;
    }
}
}
#endif
