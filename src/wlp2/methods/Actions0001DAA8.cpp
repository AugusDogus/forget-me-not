#include "game/Field.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "wlp2/RoomTelevision.h"
#include "wlp2/TelevisionDisplay.h"
#endif
#include "wlp2/states/RoomStates8040E9F8.h"

struct TelevisionDisplay;

#ifdef AWL_HOST
struct ConversationWindow;
extern "C" bool IsEventMessageFinished(const ConversationWindow*);
typedef ConversationWindow DialogTask;
#else
struct DialogTask : TaskLinks {
    s32 status;
};
#endif

extern "C" {
s32 AdvanceRoomCharacterState(RoomStates8040E9F8*);
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
#ifndef AWL_HOST
void QueueTextureRenderer(TelevisionDisplay*);
extern TelevisionDisplay televisionDisplay;
#endif
extern DialogTask* gDialogTask;
extern TaskManager* gTasksAlias;

void QueueRoomTelevisionDraw(Task* television) {
    TaskManager* tasks = gTasksAlias;
#ifdef AWL_HOST
    QueueTextureRenderer(&TelevisionDisplay::Instance());
    if (static_cast<RoomTelevision*>(television)->state == RoomTelevision::Menu) {
#else
    QueueTextureRenderer(&televisionDisplay);
    if (Field<s32>(television, 0x26C) == 3) {
#endif
        QueueMenuBlending(tasks);
        QueueMenuAgcPass(tasks);
        RegisterDrawTask(*tasks, television, 0xC013);
    }
}

s32 FinishRoomCharacterDialogue(RoomStates8040E9F8* character, StateEvent*) {
#ifdef AWL_HOST
    if (!IsEventMessageFinished(gDialogTask)) {
#else
    if (gDialogTask->status != 0) {
#endif
        return 0;
    }
    AdvanceRoomCharacterState(character);
    return 0;
}
}
