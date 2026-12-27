#include "game/Directions.h"
#include "game/Task.h"
#include "game/TextureBlocks.h"

#ifdef AWL_HOST
#include "game/states/ObjectFarm.h"
typedef FarmRequest CropEvent;
#else
struct CropSave;

struct CropPosition {
    Vec point;
};

struct CropPayload {
    CropPosition position;
    u32 level;
};

struct CropEvent {
    s32 field00;
    s32 kind;
    CropPayload* payload;
    s32 item;
};

struct CropVisual {
    u8 data[0xC4];
};

struct CropActor {
    u8 data[0x4C];
    Vec position;
    Vec direction;
    u8 field64[0x10];
    u8 index;
    u8 field75[3];
    u8 result;
    u8 hits;
    u8 field7A[2];
    CropPayload payload;
    PriorityMask flags;
    u8 fieldA8[4];
    CropVisual visual;
};

#endif

static const Vec defaultPosition = {0.0f, 0.0f, 0.0f};

static const s32 effects[5][6] = {{0, 0, 1, 1, 2, 2},
                                  {0, 1, 1, 2, 2, 2},
                                  {1, 1, 2, 2, 2, 2},
                                  {1, 2, 2, 2, 2, 2},
                                  {2, 2, 2, 2, 2, 2}};

static const u8 chances[5][6] = {{10, 20, 30, 60, 70, 100},
                                 {10, 30, 60, 70, 100, 100},
                                 {30, 60, 70, 100, 100, 100},
                                 {30, 70, 100, 100, 100, 100},
                                 {70, 100, 100, 100, 100, 100}};

extern "C" {
CropSave* GetCropActorSave(CropActor*);
void ClearFarmAction(CropActor*);
void StartTreeShake(CropVisual*, const Vec*, s32);
void RollTreeFruitDrops(CropSave*, u8);
}

template <class T> static inline T Limit(T value, T minimum, T maximum) {
    if (value < minimum) {
        return minimum;
    }
    if (value > maximum) {
        return maximum;
    }
    return value;
}

extern "C" s32 HandleTreeShakeAction(CropActor* self, CropEvent* event) {
    switch (event->kind) {
    case 28:
        if (self->flags[0].value == 0) {
            ++self->hits;
            self->flags[0].value = 1;
            u8 hit = Limit<u8>(self->hits - 1, 0, 5);
            u32 level = Limit<u32>(self->payload.level - 1, 0, 4);
            StartTreeShake(&self->visual, &self->payload.position.point, effects[level][hit]);
            RollTreeFruitDrops(GetCropActorSave(self), chances[level][hit]);
            return 0;
        }
        break;
    case 27:
        if (self->flags[0].value == 0) {
            ClearFarmAction(self);
            CropPayload clear = {{origin}, 0};
            self->payload.position = clear.position;
            self->payload.level = clear.level;
            self->hits = 0;
            self->flags[0].value = 0;
            return 1;
        }
        break;
    }
    return 3;
}
