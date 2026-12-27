#include "game/Agc.h"
#include "game/Task.h"

struct RoomAgcRoot : AgcNode {
    virtual ~RoomAgcRoot();
    AgcRootData* entry;
};

RoomAgcRoot::~RoomAgcRoot() {}

struct RoomAgcFrameBase : AgcNode {
    virtual ~RoomAgcFrameBase();
    AgcFrameData* entry;
};

RoomAgcFrameBase::~RoomAgcFrameBase() {}

struct RoomDrawTask : DrawTask {
    virtual ~RoomDrawTask();
    s32 Draw(u32 events);
};

RoomDrawTask::~RoomDrawTask() {}
