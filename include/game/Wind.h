#ifndef GAME_WIND_H
#define GAME_WIND_H

#include "dolphin/mtx.h"
#include "game/SaveRecord.h"
#include "game/Singleton.h"

namespace Wind {
struct Manager;
}

extern Wind::Manager* gWind;

namespace Wind {
struct Speed : SaveRecord {
    virtual ~Speed() {}

    virtual void Transfer(void*);
    s32 current;
    s32 target;
    s32 begin;
    s32 end;
    u32 interval; // Half-hour index.
};

struct Direction : SaveRecord {
    virtual ~Direction() {}

    virtual void Transfer(void*);
    s32 current;
    s32 target;
    s32 turn; // Signed step around the eight compass points.
    s32 begin;
    s32 end;
    u32 interval; // Three-hour index.
};

struct Manager : SaveRecord, Singleton<Manager, &gWind> {
    Manager();
    virtual ~Manager();
    virtual void Transfer(void*);
    void SetSpeed(int level);
    void SetDirection(int direction);

    Speed speed;
    Direction direction;
};
} // namespace Wind

extern "C" {
void UpdateWindEffects(Wind::Manager*);
void UpdateWindSpeed(Wind::Speed*);
void UpdateWindDirection(Wind::Direction*);
f32 GetInterpolatedWindSpeed(const Wind::Speed*);
f32 GetWindDirectionAngle(const Wind::Direction*);
void GetWindDirectionVector(const Wind::Direction*, Vec*);
void GetWindDirectionBlend(const Wind::Direction*, Vec*, Vec*, f32*);
void ApplyPlantWindTransform(Wind::Manager*, const Mtx, Mtx);
void ApplyGrassWindTransform(Wind::Manager*, const Mtx, Mtx);
}

#endif
