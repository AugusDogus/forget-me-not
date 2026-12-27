#include "game/GameTime.h"
#include "game/Singleton.h"
#include "game/Directions.h"
#include "dolphin/types.h"
#include "game/Ledger.h"
#include "game/PetSave.h"

struct RuntimeResource {
    u8 fields[0x18];
    RuntimeResource();
    virtual ~RuntimeResource();
};

struct RuntimeCoordinates {
    s32 x;
    s32 y;
    s32 z;

    RuntimeCoordinates() {
        x = y = z = 0;
    }
};

extern "C" void UnsetGameTime(GameTime*);

struct RuntimeState;
extern RuntimeState* gRuntimeState;

struct RuntimeState : Singleton<RuntimeState, &gRuntimeState> {
    RuntimeState();
    virtual ~RuntimeState();

    s32 field04;
    s32 field08;
    s32 field0C;
    RuntimeCoordinates coordinates;
    s32 field1C;
    s32 field20;
    s32 field24;
    s32 field28;
    s32 field2C;
    s32 field30;
    s32 field34;
    s32 field38;
    s32 field3C;
    s32 field40;
    s32 field44;
    bool field48;
    bool field49;
    s32 field4C;
    RuntimeResource resource;
    DailyStatement statement;
    s32 field390;
    s32 field394;
    s32 field398;
    s32 field39C;
    s32 values[7];
    s32 field3BC;
    Vec start;
    Vec end;
    f32 field3D8;
    s32 field3DC;
    s32 field3E0;
    s32 field3E4;
    s32 field3E8;
    s32 field3EC;
    bool field3F0;
    bool field3F1;
    bool field3F2;
    bool field3F3;
    bool field3F4;
    bool field3F5;
    s32 field3F8;
    s32 field3FC;
    s32 field400;
    GameTime startTime;
    GameTime endTime;
    PetSave pets[2];
    bool field53C;
    s32 field540;
    bool field544;
    bool field545;
    bool field546;
    s32 field548;
    Vec position;
    Vec direction;
    s32 field564;
    s32 field568;
    bool field56C;
    f32 field570;
    u8 field574;
    bool field575;
    bool field576;
    bool field577;
    s32 field578;
    s32 field57C;
    s32 field580;
    s32 field584;
    s32 field588;
    s32 field58C;
    s32 field590;
    bool field594;
};

RuntimeState::RuntimeState()
    : Singleton<RuntimeState, &gRuntimeState>(this), field04(32), field08(32), field0C(0),
      field1C(45), field20(3), field24(49), field28(0), field2C(0), field30(0), field34(0),
      field38(0), field3C(0), field40(0), field44(0), field48(false), field49(false), field390(0),
      field394(0), field398(0), field39C(0), field3BC(0), start(origin), end(origin),
      field3D8(0.0f), field3DC(0), field3E0(0), field3E4(0), field3E8(0), field3EC(0),
      field3F0(false), field3F1(false), field3F2(false), field3F3(false), field3F4(false),
      field3F5(false), field3F8(44), field3FC(0), field400(0), field53C(false), field540(-1),
      field544(false), field545(false), field546(false), field548(0), field568(0), field56C(false),
      field570(0.0f), field575(false), field576(false), field577(false), field578(-1), field57C(-1),
      field580(-1), field584(0), field588(0), field594(false) {
    UnsetGameTime(&startTime);
    UnsetGameTime(&endTime);
    for (u32 i = 0; i < 7; ++i) {
        values[i] = 0;
    }
    position.x = origin.x;
    position.y = origin.y;
    position.z = origin.z;
    direction.x = unitZ.x;
    direction.y = unitZ.y;
    direction.z = unitZ.z;
}

RuntimeState::~RuntimeState() {}

extern "C" void SetRuntimeCameraPose(RuntimeState* self, const Vec* position, const Vec* target) {
    Vec direction;
    PSVECSubtract(target, position, &direction);
    PSVECNormalize(&direction, &direction);
    self->position.x = position->x;
    self->position.y = position->y;
    self->position.z = position->z;
    self->direction.x = direction.x;
    self->direction.y = direction.y;
    self->direction.z = direction.z;
}

extern "C" {
bool IsPetActorId(s32 id) {
    switch (id) {
    case 39:
    case 40:
    case 75:
    case 76:
        return true;
    }
    return false;
}

bool IsAdditionalEventCharacterId(s32 id) {
    switch (id) {
    case 38:
    case 69:
    case 70:
        return true;
    }
    return false;
}

static inline bool InFirstGroup(s32 id) {
    switch (id) {
    case 49:
    case 50:
    case 51:
    case 52:
    case 53:
    case 54:
    case 55:
    case 56:
        return true;
    }
    return false;
}

static inline bool InSecondGroup(s32 id) {
    switch (id) {
    case 57:
    case 58:
    case 59:
    case 60:
    case 61:
    case 62:
    case 63:
    case 64:
        return true;
    }
    return false;
}

static inline bool InLastGroup(s32 id) {
    switch (id) {
    case 41:
    case 42:
    case 43:
        return true;
    }
    return false;
}

bool IsAnimalActorId(s32 id) {
    return InFirstGroup(id) || InSecondGroup(id) || IsPetActorId(id) || InLastGroup(id);
}
}

extern "C" s32 GetAnimalKindGroup(s32 id) {
    switch (id) {
    default:
        return 8;
    case 0:
    case 1:
    case 2:
    case 3:
    case 6:
    case 7:
    case 8:
    case 9:
    case 12:
    case 13:
    case 14:
    case 15:
    case 18:
    case 19:
    case 20:
    case 21:
        return 0;
    case 4:
    case 5:
    case 10:
    case 11:
    case 16:
    case 17:
    case 22:
    case 23:
        return 1;
    case 24:
    case 25:
    case 26:
        return 3;
    case 27:
        return 2;
    }
}
