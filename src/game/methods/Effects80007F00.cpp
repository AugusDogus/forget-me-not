#include "game/Field.h"

extern "C" {
void RegisterDrawTask(s32, void*, s32);
extern u8* gSceneController;
extern s32 gTasksAlias;

u8* QueueMapItemEntityDraw(u8* self) {
    u8* value;

    value = self;
    if (Field<s32>(gSceneController, 0x68) == Field<s32>(Field<u8*>(value, 0xD0), 4)) {
        if (value != NULL) {
            value += 0xA0;
        }
        RegisterDrawTask(gTasksAlias + 0x48, value, 0x2006);
        value = (u8*)NULL;
    }
    return value;
}

u8* QueueStoredItemDraw(u8* self) {
    u8* value;

    value = self;
    if (Field<s32>(gSceneController, 0x68) == Field<s32>(Field<u8*>(value, 0xD0), 4)) {
        if (value != NULL) {
            value += 0xA0;
        }
        RegisterDrawTask(gTasksAlias + 0x48, value, 0x2006);
        value = (u8*)NULL;
    }
    return value;
}
}
