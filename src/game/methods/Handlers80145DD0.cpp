#include "game/SaveDataManager.h"
#include "game/ScheduleController.h"

extern "C" void TransferScheduleEvents(ScheduleEvents* events, SaveStream* stream) {
    stream->Transfer(&events->active, sizeof(events->active));
    stream->Transfer(&events->previous, sizeof(events->previous));
    stream->TransferInt(reinterpret_cast<s32*>(&events->nextHalfSeason.ticks));
    stream->TransferInt(reinterpret_cast<s32*>(&events->eventEnd.ticks));
    stream->TransferBits(&events->seen);
}
