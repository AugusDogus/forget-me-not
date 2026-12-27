#include "game/Field.h"
#ifdef AWL_HOST
#include "sdk/grass.h"

extern "C" {
s32 GetElapsedGameSeconds(void*, s32);
s32 GetGrassGrowthStage(const GrassRecord*);
s32 SetGrassGrowthStage(GrassRecord*, s32);

void UpdateGrassGrazing(FieldMarker* self, s32 events) {
    if (events & 1) {
        u32 elapsed = GetElapsedGameSeconds(&self->time, 0);
        if (self->phase <= elapsed) {
            GrassRecord* record = self->Record();
            if (SetGrassGrowthStage(record, GetGrassGrowthStage(record) - 1) == 0)
                self->state = 0;
        }
    }
}
}
#else

extern "C" {
s32 GetGrassPatchRecord(s32, s32);
s32 GetElapsedGameSeconds(void*, s32);
s32 GetGrassGrowthStage(s32);
void SetGrassGrowthStage(s32, s32);
extern s32 gSaveGame;

void UpdateGrassGrazing(u8* self, s32 events) {
    if (events & 1) {
        u32 elapsed = GetElapsedGameSeconds(self + 0x74, 0);
        if (Field<u8>(self, 0x71) <= elapsed) {
            s32 value = GetGrassPatchRecord(gSaveGame, Field<u16>(self, 0x72));
            SetGrassGrowthStage(value, GetGrassGrowthStage(value) - 1);
            if (GetGrassGrowthStage(value) == 0) {
                Field<u8>(self, 0x70) = 0;
            }
        }
    }
}
}
#endif
