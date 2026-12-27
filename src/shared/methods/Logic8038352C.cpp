#include "game/Barn.h"
#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/Field.h"
#include "game/Item.h"
#include "game/Task.h"

struct FacilityBase {
    virtual ~FacilityBase() {}

    virtual s32 Handle(void*);
};

struct FacilityInterface : FacilityBase {
    FacilityInterface() : id(-1), group(-1), index(-1) {}

    virtual ~FacilityInterface() {}

    virtual void Describe(void*);
    s32 id, group, index;
};

// The three links share the facility's virtual base.
template <int Index>
struct FacilityNode : ListNode<FacilityNode<Index> >, virtual FacilityInterface {
    virtual ~FacilityNode();
};

struct PositionedFacilityNode : FacilityNode<2> {
    u8 field18[4];
    Vec position;
    Vec direction;
    s32 field34;
    f32 facingCosine;
    f32 distanceSquared;
};

struct FacilityLinks : FacilityNode<0>, FacilityNode<1>, PositionedFacilityNode {
    FacilityLinks(s32 id, s32 kind, s32 flags);
    virtual ~FacilityLinks();
};

struct FacilityObjectBase : FacilityLinks, ListNode<FacilityObjectBase> {
    FacilityObjectBase(s32 id) : FacilityLinks(id, 6, 0), ListNode<FacilityObjectBase>(this) {}

    virtual ~FacilityObjectBase();
};

struct FacilityObject : FacilityObjectBase, Task {
    FacilityObject(s32 id, s32 kind, Vec* position, const Vec* direction, void* actor, s32 flags,
                   f32 distance, f32 angle);
    virtual ~FacilityObject();
    virtual s32 BeginUpdate(u32);
    virtual s32 Tick(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 Draw(u32);
    virtual s32 Handle(void*);
    virtual void Describe(void*);
    s32 kind;
    s32 state;
    GplInstance* display;
    s32 fieldDC;
    s32 fieldE0;
    Vec first;
    Vec second;
    void* actor;
    s32 flags;
    s32 message;
    s32 item;
};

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
s32 SetActorLocation(PositionedFacilityNode&, s32, Vec*);
void SetItemDisplayModel(const ItemInfo**, GplInstance**);
void PlaceItemModel(GplInstance**, s32);
MtxPtr BuildRoomObjectMatrix(void*, Mtx);
void* FindRoomObjectById(void*, s32);
extern void* gRoomObjects;
extern void* gSaveGame;
extern void* gSceneController;
}

static inline void SetFeedDisplay(FacilityObject* self, u32 base, u32 index, s32 scale, s32 first) {
    u8 enabled = Field<PackedArray>(self->actor, 0xD8).Get(0) != 0;
    if (enabled) {
        u16 slot = Field<s32>(self->actor, 0x60) - base;
        u16 model;
        switch (Field<Barn>(gSaveGame, 0x123D0).Feed(slot, index)) {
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
        void* object = FindRoomObjectById(gRoomObjects, slot * scale + first);
        Field<s32>(object, 0x64) = model;
        GetRoomPieceFlag(&Field<PackedArray>(object, 0xD8), 0).Set(model < 4);
    }
}

FacilityObject::FacilityObject(s32 id, s32 type, Vec* location, const Vec* facing, void* object,
                               s32 options, f32 distance, f32 angle)
    : FacilityObjectBase(id), kind(type), actor(object), flags(options), message(0), item(0) {
    SetActorLocation(*this, Field<s32>(gSceneController, 0x68), location);
    direction.x = facing->x;
    direction.y = facing->y;
    direction.z = facing->z;
    if (distance > 0.0f) {
        distanceSquared = distance * distance;
    }
    if (angle > 0.0f) {
        facingCosine = cos(angle);
    }
    switch (kind) {
    case 4:
        display = NULL;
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
        switch (Field<s32>(actor, 0x60)) {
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
        if (Field<s32>(gSceneController, 0x60) == 0x24) {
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
