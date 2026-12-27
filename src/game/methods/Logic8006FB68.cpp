#include "game/RoomGroup.h"
#include "game/Field.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/ResidentSequence.h"
#include "game/SaveGame.h"

extern "C" {
void UpdateResidentActionEffects(Resident*, s32, s32);

bool UpdateResidentRoomPartnerSearch(ResidentPartnerSearch* self, u32 flags) {
    Resident* actor = self->resident;
    UpdateResidentActionEffects(actor, flags, -1);
    if (self->target != -1 && actor->room != gSaveGame->rooms[self->target]) self->target = -1;
    return false;
}
}
#else
enum ResidentActorId { NoActor = -1, LastActor = 64 };

struct RoomData {
    u8 data[0x2A290];
    RoomId rooms[LastActor + 1];
};

extern "C" {
extern RoomData* gSaveGame;
void UpdateResidentActionEffects(Resident*, s32, s32);

s32 UpdateResidentRoomPartnerSearch(void* self, s32 flags) {
    UpdateResidentActionEffects(Field<Resident*>(self, 8), flags, -1);
    ResidentActorId index = static_cast<ResidentActorId>(Field<s32>(self, 0x10));
    if (index != NoActor) {
        RoomId room = gSaveGame->rooms[index];
        RoomId current = static_cast<RoomId>(Field<Resident*>(self, 8)->room);
        if (current != room) {
            Field<s32>(self, 0x10) = NoActor;
        }
    }
    return 0;
}
}
#endif
