#include "game/Field.h"
#include "game/ScreenEffect.h"
#include "game/MapObject.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "wlp2/RoomTelevision.h"
#endif

extern "C" {
void SelectRoomTelevisionChannel(void*, s32);
extern const GXColor lbl_3_rodata_19D4;
extern const GXColor lbl_3_rodata_19D8;

void StartRoomTelevisionFadeIn(void* self) {
    SelectRoomTelevisionChannel(self, 5);
    gScreenEffects->fade.Start(lbl_3_rodata_19D4, lbl_3_rodata_19D8, 0.25f, false, false);
#ifdef AWL_HOST
    static_cast<RoomTelevision*>(self)->state = RoomTelevision::FadeIn;
#else
    Field<s32>(self, 0x26C) = 1;
#endif
}
}

#ifndef AWL_HOST
// All three links point at the same virtual base.
struct RoomInteraction {
    virtual ~RoomInteraction() {}

    virtual s32 Interact(u32 events);
};

struct RoomInteractionIds : RoomInteraction {
    virtual ~RoomInteractionIds() {}

    virtual void GetIds(s32* ids);

    s32 ids[3];
};

template <int Index>
struct RoomObjectLink : ListNode<RoomObjectLink<Index> >, virtual RoomInteractionIds {
    virtual ~RoomObjectLink();
};

struct RoomMapObject : RoomObjectLink<0>, RoomObjectLink<1>, RoomObjectLink<2> {
    virtual ~RoomMapObject();

    u8 field48[4];
    Vec position;
    Vec heading;
    s32 kind;
    f32 field68;
    f32 field6C;
};

struct RoomObjectTask : RoomMapObject, Task {
    virtual ~RoomObjectTask();
    void GetIds(s32* ids);
    s32 BeginUpdate(u32 events);
    s32 Tick(u32 events);
    s32 EndUpdate(u32 events);
    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);
    s32 Interact(u32 events);

    void* model;
    s32 state;
    LinkedMapObject collision;
};

inline LinkedMapObject::~LinkedMapObject() {}

RoomObjectTask::~RoomObjectTask() {}
#endif
