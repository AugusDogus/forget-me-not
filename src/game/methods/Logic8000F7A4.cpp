#include "game/RuntimeState.h"
#ifdef AWL_HOST
#include "sdk/pets.h"
#endif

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
#ifdef AWL_HOST
    carriedModel = NULL;
    for (u32 i = 0; i < 8; ++i) {
        modelChanged[i] = 0;
    }
#endif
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

#ifdef AWL_HOST
#include "game/Memory.h"
#include "sdk/modules.h"

extern "C" void AwlCreateRuntimeState(const char* source, int line, s32 mode) {
    RuntimeState* world = new (source, line) RuntimeState;
    world->field568 = mode;
    world->field56C = false;
}

extern "C" void AwlDestroyRuntimeState() {
    delete gRuntimeState;
}

PetController*& AwlActivePet() { return gRuntimeState->field400; }
PetSave& AwlTemporaryPet(u8 index) { return gRuntimeState->pets[index]; }
GameTime& AwlPetLastUpdate() { return gRuntimeState->endTime; }
ActorModel* AwlGetCarriedPetModel() { return gRuntimeState->carriedModel; }
void AwlSetCarriedPetModel(ActorModel* model) { gRuntimeState->carriedModel = model; }
void AwlSetPetFeeding(bool value) { gRuntimeState->field3F5 = value; }

extern "C" s32 AwlCardChannel() { return gRuntimeState->field394; }
extern "C" s32 AwlCardSlot() { return gRuntimeState->field398; }

FishingData& AwlFishingData() { return gRuntimeState->resource; }
bool& AwlFishingActive() { return gRuntimeState->field3F1; }

extern "C" void AwlRememberCardSelection(s32 channel, s32 slot) {
    gRuntimeState->field394 = channel;
    gRuntimeState->field398 = slot;
}
#endif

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
