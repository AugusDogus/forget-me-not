#include "game/ActorModel.h"
#include "game/Camera.h"
#include "game/Directions.h"
#include "game/Memory.h"
#include "game/Task.h"
#include "dolphin/gx/GXPixel.h"
#ifdef AWL_HOST
#include "game/List.inl"
#include "game/RoomPiece.h"
typedef RoomPiece RoomObject;
typedef RoomPieces RoomObjects;
#else

struct RoomFlags : BitMask<1> {
    RoomFlags() {
        Clear();
    }

    virtual ~RoomFlags() {}

    u8 Test(u32 bit) const {
        u8 enabled = Get(bit) != 0;
        return enabled;
    }
};

struct RoomObject : Task, ListNode<RoomObject> {
    RoomObject(s32 id);
    virtual ~RoomObject();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);

    s32 id, index;
    MtxPtr parent;
    Mtx matrix;
    GplInstance** geometry;
    ActorModel** models;
    u8 finished, alpha;
    Vec position, rotation, velocity, spin;
    RoomFlags flags;

    ActorModel* CurrentModel() {
        if (models == NULL) {
            return NULL;
        }
        return models[index];
    }
};

struct RoomObjects;
extern "C" RoomObjects* gRoomObjects;

struct RoomObjects : Singleton<RoomObjects, &gRoomObjects>, IntrusiveList<RoomObject> {
    RoomObjects();
    virtual ~RoomObjects();
};
#endif

extern "C" {
MtxPtr GetCameraView(Camera*);
void BeginShadowShader(s32);
void EndShadowShader();
void DrawRoomObjectModel(RoomObject*);
void DrawRoomObjectGeometry(RoomObject*);
void DeleteRoomObjects(RoomObjects*);
}

#ifdef AWL_HOST
RoomPiece::RoomPiece(s32 number)
#else
RoomObject::RoomObject(s32 number)
#endif
    : ListNode<RoomObject>(this), id(number), index(0), parent(NULL), geometry(NULL), models(NULL),
      finished(0), alpha(0), position(origin), rotation(origin), velocity(origin), spin(origin) {
    flags.Fill(0);
}

#ifdef AWL_HOST
RoomPiece::~RoomPiece() {}
#else
RoomObject::~RoomObject() {}
#endif

extern "C" void SetRoomObjectAnimationRate(RoomObject* self, f32 rate, u8 reset) {
    ActorModel* model = self->CurrentModel();
    if (model != NULL) {
        model->SetRate(rate);
    }
    if (reset) {
        self->finished = 0;
    }
}

extern "C" void RewindRoomObjectAnimation(RoomObject* self) {
    ActorModel* model = self->CurrentModel();
    if (model != NULL) {
        model->Rewind();
    }
}

s32 RoomObject::BeginUpdate(u32) {
    PSVECAdd(&position, &velocity, &position);
    PSVECAdd(&rotation, &spin, &rotation);
    if (flags.Test(0)) {
        u32 priority;
        if (flags.Test(2)) {
            priority = 0x8004;
        } else if (flags.Test(4)) {
            priority = 0x2804;
        } else {
            priority = 0x2004;
        }
        gTasks->DrawQueue::Register(this, priority);
    }
    PSMTXRotRad(matrix, 'Y', rotation.y);
    PSMTXConcat(parent, matrix, matrix);
    matrix[0][3] += position.x;
    matrix[1][3] += position.y;
    matrix[2][3] += position.z;
    return 0;
}

s32 RoomObject::Draw(u32) {
    if (flags.Test(2)) {
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    }
    if (flags.Test(1)) {
        BeginShadowShader(0);
    }
    DrawRoomObjectModel(this);
    DrawRoomObjectGeometry(this);
    if (flags.Test(1)) {
        EndShadowShader();
    }
    if (flags.Test(2)) {
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    }
    return 0;
}

extern "C" void DrawRoomObjectModel(RoomObject* self) {
    if (self->models != NULL) {
        ActorModel* model = self->models[self->index];
        if (self->flags.Test(5)) {
            self->finished = model->Advance();
        }
        model->Pose()->SetMatrix(self->matrix);
        model->Update();
        model->Draw(GetCameraView(gCamera), 0);
    }
}

static inline GXColor White(u8 alpha) {
    GXColor color = {255, 255, 255, 0};
    color.a = alpha;
    return color;
}

extern "C" void DrawRoomObjectGeometry(RoomObject* self) {
    if (self->geometry != NULL) {
        GplInstance* object = self->geometry[self->index];
        if (self->flags.Test(2)) {
            if (self->flags.Test(3)) {
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
            }
            object->SetColor(White(self->alpha));
        }
        object->SetMatrix(self->matrix);
        object->Draw(GetCameraView(gCamera), 0);
    }
}

#ifdef AWL_HOST
RoomPieces::RoomPieces() : Singleton<RoomPieces, &gRoomObjects>(this) {}

RoomPieces::~RoomPieces() {
#else
RoomObjects::RoomObjects() : Singleton<RoomObjects, &gRoomObjects>(this) {}

RoomObjects::~RoomObjects() {
#endif
    DeleteRoomObjects(this);
}

extern "C" void DeleteRoomObjects(RoomObjects* self) {
    RoomObjects::Link* node = self->head.next;
    while (node != &self->tail) {
        RoomObjects::Link* next = node->next;
        delete node;
        node = next;
    }
}

extern "C" RoomObject* CreateRoomObject(RoomObjects* self, s32 id) {
    RoomObject* object = new ("RoomData.cpp", 0x170) RoomObject(id);
    self->Append(object);
    gTasks->Register(object, 0xA000);
    return object;
}

extern "C" RoomObject* FindRoomObjectById(RoomObjects* self, s32 id) {
    for (RoomObjects::Link* node = self->head.next; node != &self->tail; node = node->next) {
        RoomObject* object = node->value;
        if (id == object->id) {
            return object;
        }
    }
    return NULL;
}
