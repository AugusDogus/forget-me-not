#include "game/Virtual.h"
#include "game/Field.h"

struct CommandData {
    u32 fields[3];
    u8 (*moves)[16];
    u8 (*actions)[4];
    u8 (*targets)[8];
};

struct MotionCommand {
    MotionCommand(s32 index, s32 type, s32 argument, CommandData* source);
    virtual ~MotionCommand();

    void* record;
    CommandData* data;
    s32 type;
    s32 argument;
    u32 readerStorage[2];
};

extern "C" void ConstructMotionCommandReader(MotionCommand*);

MotionCommand::MotionCommand(s32 index, s32 type, s32 argument, CommandData* source)
    : record(NULL), data(source), type(type), argument(argument) {
    if (data) {
        switch (type) {
        case 1:
            record = &data->moves[index];
            break;
        case 2:
            record = &data->actions[index];
            break;
        case 3:
            record = &data->targets[index];
            break;
        }
    }
    ConstructMotionCommandReader(this);
}

MotionCommand::~MotionCommand() {
    Field<Polymorphic<0> >(readerStorage, 0).~Polymorphic();
}
