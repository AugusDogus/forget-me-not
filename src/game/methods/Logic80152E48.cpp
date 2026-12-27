#include "game/RoomGroup.h"
#include "game/Scene.h"
#include "game/WildPlant.h"

#ifdef AWL_HOST
#include "game/FrameEvents.h"
#else
inline bool WildPlantData::AdvanceRegrowth() {
    return regrowthDays != 0 && --regrowthDays == 0;
}
#endif

extern "C" SceneController* gSceneController;

s32 WildPlant::BeginUpdate(u32 events) {
#ifdef AWL_HOST
    s8& days = data->value;
    if ((events & MidnightEvent) && days != 0 && --days == 0) {
        SetLocation(1, &position);
    }
    if ((events & ScenePairEvent) && days < 0) {
        SetLocation(1, &position);
    }
#else
    if ((events & 0x10) && data->AdvanceRegrowth()) {
        SetLocation(1, &position);
    }
    if ((events & 0x100) && data->regrowthDays < 0) {
        SetLocation(1, &position);
    }
#endif
    RoomId current = static_cast<RoomId>(gSceneController->currentMode);
    if (room == current) {
        gTasks->UpdateQueue::Register(this, 0x1000);
    }
    return 0;
}
