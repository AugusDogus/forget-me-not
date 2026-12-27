#include "game/RoomGroup.h"
#include "game/Field.h"
#include "game/RoomActors.h"

enum ActorId { NoActor = -1, LastActor = 64 };

struct RoomData {
    u8 data[0x2A290];
    RoomId rooms[LastActor + 1];
};

extern "C" {
extern RoomData* gSaveGame;
void UpdateResidentActionEffects(Resident*, s32, s32);

s32 UpdateResidentRoomPartnerSearch(void* self, s32 flags) {
    UpdateResidentActionEffects(Field<Resident*>(self, 8), flags, -1);
    ActorId index = static_cast<ActorId>(Field<s32>(self, 0x10));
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
