#include "game/Field.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/ResidentChild.h"
extern "C" {
ResidentSave* GetResidentSave(Resident*);
u8 SetResidentMood(ResidentSave*, s32);

void EndResidentWaitForPlayer(ChildWaitAction* self) {
    ResidentSave* save = GetResidentSave(self->resident);
    SetResidentMood(save, save->mood - 1);
    self->entry.Start(self->resident, 20);
}
}
#else
struct ActionData {
    s32 kind;
    s32 values[3];
};

struct ActionEntry {
    u8 flag;
    u16 id;
    ActionData data;
};

union ActionEntryData {
    ActionEntry entry;
    u32 words[5];
};

struct ActionArgs {
    s32 type;
    ActionEntry entry;

    explicit ActionArgs(const ActionEntryData& data) : type(6) {
        ActionEntryData local = data;
        entry = local.entry;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);

ResidentSave* GetResidentSave(Resident*);
void SetResidentMood(ResidentSave*, s32);

void EndResidentWaitForPlayer(void* self) {
    ResidentSave* save = GetResidentSave(Field<Resident*>(self, 8));
    SetResidentMood(save, Field<u8>(save, 7) - 1);
    ActionArgs args(Field<ActionEntryData>(self, 0xC));
    u8* resident = Field<u8*>(self, 8);
    ReplaceResidentAction(20, resident + 0x2D8, resident, &args);
}
}
#endif
