#include "game/RoomGroup.h"
#include "game/Scene.h"
#include "game/WildPlant.h"

inline bool WildPlantData::AdvanceRegrowth() {
    return regrowthDays != 0 && --regrowthDays == 0;
}

extern "C" SceneController* gSceneController;

s32 WildPlant::BeginUpdate(u32 events) {
    if ((events & 0x10) && data->AdvanceRegrowth()) {
        SetLocation(1, &position);
    }
    if ((events & 0x100) && data->regrowthDays < 0) {
        SetLocation(1, &position);
    }
    RoomId current = static_cast<RoomId>(gSceneController->currentMode);
    if (room == current) {
        gTasks->UpdateQueue::Register(this, 0x1000);
    }
    return 0;
}
