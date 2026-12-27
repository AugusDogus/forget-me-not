#include "game/Field.h"
#include "game/Memory.h"

#ifdef AWL_HOST
#include "game/Scene.h"

Scene* AwlCreateRoomScene(u32 flags);

extern "C" void CreateRoomScene() {
    if (gSceneController->currentScene == 6) {
        gSceneController->current = AwlCreateRoomScene(gSceneController->transitionEvents);
    }
}
#else
struct RoomScene {
    explicit RoomScene(u32 flags);

    u8 data[0x4C];
};

extern "C" {
extern void* gSceneController;

void CreateRoomScene() {
    void* manager = gSceneController;
    switch (Field<s32>(manager, 0x5C)) {
    case 6:
        Field<RoomScene*>(manager, 0x4C) =
            new ("RelocationRoom.cpp", 86) RoomScene(Field<u32>(manager, 0x7C));
        break;
    }
}
}
#endif
