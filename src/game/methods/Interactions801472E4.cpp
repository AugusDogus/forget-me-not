#include "game/ResidentMotion.h"

struct MotionCommand;

struct ActorSchedule {
    u32* table;
    const ResidentMotion::Rule* rule;
    const ResidentMotion::Schedule* data;
};

extern "C" {
MotionCommand* InitEmptyMotionCommand(MotionCommand*);
void ConstructMotionCommand(MotionCommand*, s32, s32, s32, const ResidentMotion::Schedule*);

void GetResidentMotionCommand(MotionCommand* result, const ActorSchedule* self, u32 index) {
    const ResidentMotion::Schedule* data = self->data;
    if (data) {
        const ResidentMotion::Rule* rule = self->rule;
        if (rule->commandCount > index) {
            const ResidentMotion::Command& command = data->commands[rule->firstCommand + index];
            s32 type;
            if (command.kind != ResidentMotion::MoveCommand) {
                type = 2;
                if (command.kind != ResidentMotion::BranchCommand) {
                    type = 3;
                }
            } else {
                type = 1;
            }
            ConstructMotionCommand(result, command.index, type, rule->commandCount, data);
            return;
        }
    }
    InitEmptyMotionCommand(result);
}
}
