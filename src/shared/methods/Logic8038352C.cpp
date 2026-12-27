#include "game/Barn.h"
#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/Field.h"
#include "game/Item.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/List.inl"
#include "game/Scene.h"
#endif

#include "game/RoomFacility.h"

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/SaveGame.h"
#include "game/RoomObjects.h"

struct ItemMessage : FieldEvent {};

s32 FacilityObject::Receive(ItemMessage* event) {
    FieldStateEvent input(*event);
    return Handle(&input);
}
#endif

struct FeedDisplayBit : PackedValue {
    virtual ~FeedDisplayBit() {}

    void Set(bool on) {
        value = on;
    }
};

extern "C" {
double cos(double);
void PSMTXTrans(Mtx, f32, f32, f32);
void LoadRoomTelevisionResources();
void ReleaseRoomTelevisionResources();
void SetFacilityAnimationRate(FacilityObject*, f32);
void RewindFacilityAnimation(FacilityObject*);
s32 ResetFacilityState(FacilityObject*);
FeedDisplayBit GetRoomPieceFlag(PackedArray*, u32);
#ifdef AWL_HOST
s32 SetActorLocation(ItemGroup59*, s32, Vec*);
#else
s32 SetActorLocation(PositionedFacilityNode&, s32, Vec*);
#endif
void SetItemDisplayModel(const ItemInfo**, GplInstance**);
void PlaceItemModel(GplInstance**, s32);
MtxPtr BuildRoomObjectMatrix(void*, Mtx);
#ifndef AWL_HOST
void* FindRoomObjectById(void*, s32);
extern void* gRoomObjects;
extern void* gSaveGame;
extern void* gSceneController;
#endif
}

static inline void SetFeedDisplay(FacilityObject* self, u32 base, u32 index, s32 scale, s32 first) {
#ifdef AWL_HOST
    bool enabled = self->actor->flags.Get(RoomPiece::Visible) != 0;
#else
    u8 enabled = Field<PackedArray>(self->actor, 0xD8).Get(0) != 0;
#endif
    if (enabled) {
#ifdef AWL_HOST
        u16 slot = self->actor->id - base;
#else
        u16 slot = Field<s32>(self->actor, 0x60) - base;
#endif
        u16 model;
#ifdef AWL_HOST
        switch (gSaveGame->barn.stalls[slot].feed[index]) {
#else
        switch (Field<Barn>(gSaveGame, 0x123D0).Feed(slot, index)) {
#endif
        case 0:
        default:
            model = 0x13;
            break;
        case 3:
            model = 0;
            break;
        case 4:
            model = 3;
            break;
        }
#ifdef AWL_HOST
        RoomPiece* object = FindRoomObjectById(gRoomObjects, slot * scale + first);
        object->index = model;
        object->flags[RoomPiece::Visible].value = model < 4;
#else
        void* object = FindRoomObjectById(gRoomObjects, slot * scale + first);
        Field<s32>(object, 0x64) = model;
        GetRoomPieceFlag(&Field<PackedArray>(object, 0xD8), 0).Set(model < 4);
#endif
    }
}

FacilityObject::FacilityObject(s32 id, s32 type, Vec* location, const Vec* facing, void* object,
                               FacilityDisplayResource options, f32 distance, f32 angle)
#ifdef AWL_HOST
    : FacilityObjectBase(id), kind(type), actor(static_cast<RoomPiece*>(object)), flags(options),
      message(0), item(0) {
    SetActorLocation(this, gSceneController->currentMode, location);
#else
    : FacilityObjectBase(id), kind(type), actor(object), flags(options), message(0), item(0) {
    SetActorLocation(*this, Field<s32>(gSceneController, 0x68), location);
#endif
    direction.x = facing->x;
    direction.y = facing->y;
    direction.z = facing->z;
    if (distance > 0.0f) {
#ifdef AWL_HOST
        rangeSquared = distance * distance;
#else
        distanceSquared = distance * distance;
#endif
    }
    if (angle > 0.0f) {
#ifdef AWL_HOST
        cosine = cos(angle);
#else
        facingCosine = cos(angle);
#endif
    }
    switch (kind) {
    case 4:
#ifdef AWL_HOST
        television = NULL;
#else
        display = NULL;
#endif
        fieldDC = 0;
        fieldE0 = 0;
        first.x = origin.x;
        first.y = origin.y;
        first.z = origin.z;
        second.x = origin.x;
        second.y = origin.y;
        second.z = origin.z;
        LoadRoomTelevisionResources();
        break;
    case 25: {
        Mtx matrix;
        display = NULL;
        PlaceItemModel(&display, 0);
        const ItemInfo* info = itemTable;
        info += 30;
        SetItemDisplayModel(&info, &display);
        PSMTXTrans(matrix, -2.76f, 0.63f, -8.74f);
        display->SetMatrix(matrix);
        break;
    }
    case 17:
        display = NULL;
        break;
    case 19:
        SetFeedDisplay(this, 0x46, 1, 2, 0x2E);
        break;
    case 20:
        SetFeedDisplay(this, 0x46, 0, 2, 0x2F);
        break;
    case 21:
        SetFeedDisplay(this, 0x4E, 0, 1, 0x3E);
        break;
    case 30: {
        Mtx matrix;
        s32 model;
#ifdef AWL_HOST
        switch (actor->id) {
#else
        switch (Field<s32>(actor, 0x60)) {
#endif
        case 0x11D:
            model = 0x44F;
            break;
        case 0x11E:
            model = 0x450;
            break;
        case 0x11F:
            model = 0x44A;
            break;
        case 0x120:
            model = 0x44B;
            break;
        case 0x121:
            model = 0x445;
            break;
        case 0x122:
            model = 0x446;
            break;
        default:
            model = 0;
            break;
        }
        display = NULL;
        PlaceItemModel(&display, 0);
        if (model != 0) {
            const ItemInfo* info = itemTable;
            info += model;
            SetItemDisplayModel(&info, &display);
            display->SetMatrix(BuildRoomObjectMatrix(actor, matrix));
        }
        break;
    }
    default:
        display = NULL;
        fieldDC = 0;
        break;
    }
    ResetFacilityState(this);
    switch (kind) {
    case 2:
#ifdef AWL_HOST
        if (gSceneController->lastScene == 0x24) {
#else
        if (Field<s32>(gSceneController, 0x60) == 0x24) {
#endif
            SetFacilityAnimationRate(this, -1.0f);
            RewindFacilityAnimation(this);
        }
        break;
    case 5:
        SetFacilityAnimationRate(this, 1.0f);
        break;
    }
}

FacilityObject::~FacilityObject() {
    switch (kind) {
    case 4:
        ReleaseRoomTelevisionResources();
        break;
    case 17:
    case 25:
    case 30:
        ReleaseDisplayObject(&display);
        break;
    }
}

FacilityObjectBase::~FacilityObjectBase() {}
