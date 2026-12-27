#include "game/Field.h"
#include "game/Task.h"
#include "wlp2/states/RoomStates8040E9F8.h"

struct TelevisionDisplay;

struct DialogTask : TaskLinks {
    s32 status;
};

extern "C" {
s32 AdvanceRoomCharacterState(RoomStates8040E9F8*);
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
void QueueTextureRenderer(TelevisionDisplay*);
extern TelevisionDisplay televisionDisplay;
extern DialogTask* gDialogTask;
extern TaskManager* gTasksAlias;

void QueueRoomTelevisionDraw(Task* television) {
    TaskManager* tasks = gTasksAlias;
    QueueTextureRenderer(&televisionDisplay);
    if (Field<s32>(television, 0x26C) == 3) {
        QueueMenuBlending(tasks);
        QueueMenuAgcPass(tasks);
        RegisterDrawTask(*tasks, television, 0xC013);
    }
}

s32 FinishRoomCharacterDialogue(RoomStates8040E9F8* character, StateEvent*) {
    if (gDialogTask->status != 0) {
        return 0;
    }
    AdvanceRoomCharacterState(character);
    return 0;
}
}
