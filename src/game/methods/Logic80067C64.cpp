#include "game/Field.h"
#include "game/ResidentAction.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/ResidentSequence.h"
#include "game/RuntimeState.h"

Class_802A981C::~Class_802A981C() {
    if (!active && resident->id == 36 && GetResidentSave(resident)->location == 0x81)
        gRuntimeState->field3F3 = true;
}
#else
extern "C" {
extern void* gRuntimeState;
ResidentSave* GetResidentSave(Resident*);
}

struct Class_802A981C : ResidentAction {
    virtual ~Class_802A981C();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    void Query(void* result);
    bool active;
};

Class_802A981C::~Class_802A981C() {
    if (!active && resident->id == 36 && GetResidentSave(resident)->location == 0x81 &&
        !Field<u8>(gRuntimeState, 0x3F3)) {
        Field<u8>(gRuntimeState, 0x3F3) = 1;
    }
}
#endif
