#include "game/Field.h"
#include "game/FrameEvents.h"

struct RoomCharacterTask;
struct StateEvent;

extern "C" {
void ChooseRoomCharacterIdleState(RoomCharacterTask*);
u8 IsGameTimeAtOrBefore(const GameTime*, const GameTime*);
extern GameClock* gClockAlias;

s32 CheckRoomCharacterIdleMotion7Deadline(RoomCharacterTask* character, StateEvent*) {
    const GameTime& deadline = Field<GameTime>(character, 0x160);
    if (IsGameTimeAtOrBefore(&deadline, gClockAlias)) {
        ChooseRoomCharacterIdleState(character);
    }
    return 0;
}
}
