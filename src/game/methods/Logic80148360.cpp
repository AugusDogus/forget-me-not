#include "game/Field.h"
#include "game/DayTimer.h"
#include "dolphin/types.h"
#include "game/Camera.h"
#include "game/DisplayObject.h"
#include "game/Wind.h"
#ifdef AWL_HOST
#include "game/ResidentTraits.h"
#include "game/SaveGame.h"
#endif

extern "C" {
#ifdef AWL_HOST
s32 ReadFirstResidentTraitScore(const ResidentTraits* self) {
    return self->id == 1 ? gSaveGame->childStats.first : self->data->scores[0];
}

s32 ReadSecondResidentTraitScore(const ResidentTraits* self) {
    return self->id == 1 ? gSaveGame->childStats.second : self->data->scores[1];
}

s32 ReadThirdResidentTraitScore(const ResidentTraits* self) {
    return self->id == 1 ? gSaveGame->childStats.third : self->data->scores[2];
}

u32 GetResidentActivityScore(const ResidentTraits* self) {
    return (ReadSecondResidentTraitScore(self) - ReadFirstResidentTraitScore(self) + 100u) / 2;
}
#else
extern void* gSaveGame;

s32 ReadFirstResidentTraitScore(const void* self) {
    u8 value;
    if (Field<s32>(self, 4) == 1) {
        value = Field<u8>(gSaveGame, 0x14ACC);
    } else {
        value = Field<const u8*>(self, 8)[2];
    }
    return value;
}

s32 ReadSecondResidentTraitScore(const void* self) {
    u8 value;
    if (Field<s32>(self, 4) == 1) {
        value = Field<u8>(gSaveGame, 0x14ACD);
    } else {
        value = Field<const u8*>(self, 8)[3];
    }
    return value;
}

s32 ReadThirdResidentTraitScore(const void* self) {
    u8 value;
    if (Field<s32>(self, 4) == 1) {
        value = Field<u8>(gSaveGame, 0x14ACE);
    } else {
        value = Field<const u8*>(self, 8)[4];
    }
    return value;
}

u32 GetResidentActivityScore(const void* self) {
    u8 first;
    u8 second;
    if (Field<s32>(self, 4) == 1) {
        first = Field<u8>(gSaveGame, 0x14ACC);
    } else {
        first = Field<const u8*>(self, 8)[2];
    }
    if (Field<s32>(self, 4) == 1) {
        second = Field<u8>(gSaveGame, 0x14ACD);
    } else {
        second = Field<const u8*>(self, 8)[3];
    }
    return (second - first + 100u) / 2;
}
#endif
}

extern "C" void SetWindSpeedLevel(Wind::Speed* self, s32 value) {
    self->target = value;
    self->current = value;
    self->interval = gDayTimer->Seconds() / 1800;
}

extern "C" void SetWindDirection(Wind::Direction* self, s32 value) {
    self->target = value;
    self->current = value;
    self->interval = gDayTimer->Seconds() / 10800;
}

extern "C" bool MatchesAdultChickenLocation(const void*, u32 id) {
    return id == 0 || id == 1;
}

extern "C" bool MatchesGoatLocation(const void*, u32 id) {
    return id == 25 || id == 26;
}

extern "C" {
void BeginShadowShader(s32);
void EndShadowShader();
MtxPtr GetCameraView(Camera*);
bool AreBoundsInFrustum(void*, const void*);
extern void* gOcclusionManager;

s32 DrawTerrainPart(u8* self) {
    if (!AreBoundsInFrustum(gOcclusionManager, self + 0x64)) {
        return 0;
    }
    BeginShadowShader(3);
    Field<GplInstance*>(self, 0x5C)->Draw(GetCameraView(gCamera), 0);
    EndShadowShader();
    return 0;
}
}
