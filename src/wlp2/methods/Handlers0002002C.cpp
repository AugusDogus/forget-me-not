#include "game/Field.h"
#include "game/FrameEvents.h"

#ifdef AWL_HOST
#include "wlp2/states/RoomStates8040E9F8.h"
typedef RoomStates8040E9F8 RoomCharacterTask;
#else
struct RoomCharacterTask;
#endif
struct StateEvent;

extern "C" {
void ChooseRoomCharacterIdleState(RoomCharacterTask*);
u8 IsGameTimeAtOrBefore(const GameTime*, const GameTime*);
extern GameClock* gClockAlias;

s32 CheckRoomCharacterIdleMotion7Deadline(RoomCharacterTask* character, StateEvent*) {
#ifdef AWL_HOST
    const GameTime& deadline = character->deadline;
#else
    const GameTime& deadline = Field<GameTime>(character, 0x160);
#endif
    if (IsGameTimeAtOrBefore(&deadline, gClockAlias)) {
        ChooseRoomCharacterIdleState(character);
    }
    return 0;
}
}
