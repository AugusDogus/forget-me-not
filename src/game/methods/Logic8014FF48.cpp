#include "game/DayTimer.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"

struct MapSoundListener;

extern "C" {
bool CheckResident9Condition12(const RoomActors*);
bool CheckResident9MapSound(const RoomActors*);

bool CheckMapSoundCondition(MapSoundListener*, s32 condition) {
    GameClock* clock = gClock;
    s32 seconds = gDayTimer->Seconds();
    switch (condition) {
    case 0:
        return CheckResident9MapSound(roomActors);
    case 1:
        return CheckResident9Condition12(roomActors) && clock->Chapter() < 2;
    case 2:
        return CheckResident9Condition12(roomActors) && clock->Chapter() >= 2;
    case 3:
        return static_cast<u8>(clock->Season() != 3);
    case 4:
        return static_cast<u8>(clock->Season() == 0);
    case 5:
        return static_cast<u8>(clock->Season() == 1);
    case 6:
        return static_cast<u8>(clock->Season() == 2);
    case 7:
        return static_cast<u8>(clock->Season() == 3);
    case 8:
        return !roomActors->Blocked(27) && seconds >= 21600.0f && seconds < 64800.0f;
    case 9:
        return !roomActors->Blocked(27) && (seconds >= 64800.0f || seconds < 21600.0f);
    case 12:
        return true;
    }
    return true;
}

bool CheckMapSoundPeriod(MapSoundListener*, s32 period) {
    s32 seconds = gDayTimer->Seconds();
    switch (period) {
    case 0:
        return seconds >= 16200.0f && seconds < 63000.0f;
    case 1:
        return seconds >= 73800.0f && seconds < 86400.0f;
    case 2:
        return seconds >= 55800.0f && seconds < 84600.0f;
    case 3:
        return seconds >= 21600.0f && seconds < 64800.0f;
    case 4:
        return seconds >= 18000.0f && seconds < 64800.0f;
    case 6:
        return true;
    }
    return true;
}
}
