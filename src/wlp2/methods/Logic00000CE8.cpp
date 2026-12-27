#include "dolphin/types.h"

#ifdef AWL_HOST
#include "game/Scene.h"
typedef Scene RoomScene;
#else
struct RoomScene {
    s32 field00;
    s32 state;
    void (RoomScene::*update)();
};
#endif

extern "C" {
void UpdateSceneClockAndWeather(RoomScene*, u32);

void EndRoomSceneFrame(RoomScene* self, u32 events) {
    UpdateSceneClockAndWeather(self, events);
#ifdef AWL_HOST
    (self->*self->callback)();
#else
    (self->*self->update)();
#endif
}
}
