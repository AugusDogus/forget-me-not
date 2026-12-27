#include "dolphin/types.h"

struct RoomScene {
    s32 field00;
    s32 state;
    void (RoomScene::*update)();
};

extern "C" {
void UpdateSceneClockAndWeather(RoomScene*, u32);

void EndRoomSceneFrame(RoomScene* self, u32 events) {
    UpdateSceneClockAndWeather(self, events);
    (self->*self->update)();
}
}
