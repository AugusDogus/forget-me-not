#include "game/Field.h"
#include "game/GameTime.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {

void UnsetGameTime(GameTime* self) { self->ticks = -1; }

#ifdef AWL_HOST
void SetAlarmTime(CalendarState* self, u8 hour, u8 minute) {
    self->hour = hour;
    self->minute = minute;
}

void SetAlarmEnabled(CalendarState* self, u8 value) { self->second = value; }

u8 IsAlarmEnabled(const CalendarState* self) { return self->second; }
#else
void SetAlarmTime(void* self, u8 first, u8 second) {
    Field<u8>(self, 4) = first;
    Field<u8>(self, 5) = second;
}

void SetAlarmEnabled(void* self, u8 value) { Field<u8>(self, 6) = value; }

u8 IsAlarmEnabled(const void* self) { return Field<u8>(self, 6); }
#endif

s32 ReceiveMissingActorMessage() { return 4; }

void DisarmActorTimer(void* self) { Field<u32>(self, 0xC0) = -1; }

void IdleSceneState() {}

s32 UpdateBaseScene() { return 0; }

void DrawBaseScene() {}

void BeforeSceneInitialization() {}

s32 UpdateWorldScene() { return 0; }

void ClearMapObjectPalette(void* self) { Field<u32>(self, 0x68) = 0; }

s32 TickMapObjects() { return 0; }

s32 EndMapObjectsUpdate() { return 0; }

} // extern "C"
