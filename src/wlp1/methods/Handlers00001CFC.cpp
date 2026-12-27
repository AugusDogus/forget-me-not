#include "game/Field.h"
#include "game/Virtual.h"

extern "C" {
u8 PollRucksackMenuResult(void*, s32);
void RequestSceneReturn(s32);
extern s32 gSceneController;

s32 PollDigsiteScene(void* self) {
    void* value;
    void* value2;

    value = Field<void*>(self, 0x18);
    if ((value != NULL) && (PollRucksackMenuResult(value, 0) != 0)) {
        value2 = Field<void*>(self, 0x18);
        delete reinterpret_cast<Polymorphic<0x10>*>(value2);
        Field<void*>(self, 0x18) = NULL;
        RequestSceneReturn(gSceneController);
    }
    return 0;
}
}
