#include "game/Directions.h"
#include "game/Field.h"
#include "game/Memory.h"
#include "game/VectorMath.h"
#ifdef AWL_HOST
#include "game/OrbitCamera.h"
#include "game/RoomFacility.h"
#include "game/SaveGame.h"
#include "sdk/modules.h"
#endif

struct FacilityPlacement {
    s32 room;
    Vec position;
    Vec direction;
    u8 reserved[4];
};

struct FacilityEvent {
    s32 source;
    s32 kind;
    FacilityPlacement* placement;
    s32 flags;
    s32 target;
    s32 group;
    s32 index;
    void* object;
    Vec position;
    f32 radius;

    FacilityEvent(s32 from, FacilityPlacement* data)
        : source(from), kind(0x1F), placement(data), flags(0), target(1), group(-1), index(-1),
          object(NULL), position(origin), radius(0.0f) {}

    virtual ~FacilityEvent() {}
};

#ifdef AWL_HOST
struct CameraTask : Task, OrbitCamera {
    CameraTask();
    virtual ~CameraTask();
    virtual s32 BeginUpdate(u32);
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);
    Vec up;
    Mtx view;
    u32 drawPriority;
};

extern "C" {
s32 SendActorMessage(FacilityEvent*);
void ApplyOrbitCameraState(CameraTask*, const OrbitView*);
void ActivateCameraTask(CameraTask*, u32);

static void SendPlacement(FacilityObject* self, s32 room, const Vec& position, const Vec& direction) {
    FacilityPlacement placement = {room, position, direction, {0}};
    FacilityEvent event(self->id, &placement);
    SendActorMessage(&event);
}

void RestoreMiniPlayerAfterTelevision(FacilityObject* self) {
    SendPlacement(self, self->fieldE0, self->first, self->second);
}

void StartMiniTelevisionSession(FacilityObject* self) {
    self->television = AwlCreateRoomTelevision(self->flags);
    CameraTask* view = new ("ObjectFacility.cpp", 0x586) CameraTask;
    self->fieldDC = view;
    ApplyOrbitCameraState(view, AwlFieldOrbitView());
    view->center = self->position;
    PSVECScale(&self->direction, &view->eye, 3.0f);
    PSVECAdd(&self->position, &view->eye, &view->eye);
    RecomputeCameraOrbit(*view);
    view->center.y += 0.4f;
    view->eye.y += 0.4f;
    view->changed = true;
    ActivateCameraTask(view, 3);

    self->fieldE0 = gSaveGame->rooms[0];
    self->first = gSaveGame->positions[0];
    self->second = gSaveGame->directions[0];
    SendPlacement(self, self->fieldE0, origin, self->second);
}

void AwlReleaseTelevisionTasks(void* object) {
    FacilityObject* self = static_cast<FacilityObject*>(object);
    delete self->television;
    self->television = NULL;
    delete self->fieldDC;
    self->fieldDC = NULL;
}
}
#else
struct FacilityView {
    FacilityView();

    u8 task[0x4C];
    Vec eye;
    u8 fields[0x78];
};

extern "C" {
extern u8* gSaveGame;
extern void* gFieldView;

s32 SendActorMessage(FacilityEvent*);
void* ConstructRoomTelevision(void*, s16, s32);
void ApplyOrbitCameraState(FacilityView*, void*);
void SetOrbitCameraCenter(Vec*, const Vec&);
void RecomputeCameraOrbit(Vec*);
void TranslateOrbitCameraVertically(Vec*, f32);
void ActivateCameraTask(FacilityView*, s32);

static inline void SendPlacement(void* self, FacilityPlacement* placement) {
    s32 source = Field<s32>(Field<void*>(self, 0x14), 4);
    FacilityEvent event(source, placement);
    SendActorMessage(&event);
}

void RestoreMiniPlayerAfterTelevision(void* self) {
    FacilityPlacement placement;
    placement.room = Field<s32>(self, 0xE0);
    CopyVector(&placement.position, &Field<Vec>(self, 0xE4));
    CopyVector(&placement.direction, &Field<Vec>(self, 0xF0));
    SendPlacement(self, &placement);
}

void StartMiniTelevisionSession(void* self) {
    void* task = operator new(0x2C0, "ObjectFacility.cpp", 0x57E);
    if (task != NULL) {
        task = ConstructRoomTelevision(task, 1, Field<s32>(self, 0x100));
    }
    Field<void*>(self, 0xD8) = task;

    Vec eye;
    Vec& position = Field<Vec>(self, 0x4C);
    PSVECScale(&Field<Vec>(self, 0x58), &eye, 3.0f);
    PSVECAdd(&position, &eye, &eye);
    FacilityView*& view = Field<FacilityView*>(self, 0xDC);
    view = new ("ObjectFacility.cpp", 0x586) FacilityView;
    ApplyOrbitCameraState(view, gFieldView);
    SetOrbitCameraCenter(&view->eye, position);
    Vec* camera = &view->eye;
    CopyVector(camera, &eye);
    RecomputeCameraOrbit(camera);
    TranslateOrbitCameraVertically(&view->eye, 0.4f);
    ActivateCameraTask(view, 3);

    u8* data = gSaveGame;
    Field<s32>(self, 0xE0) = Field<s32>(data, 0x2A290);
    CopyVector(&Field<Vec>(self, 0xE4), &Field<Vec>(data, 0x29C78));
    CopyVector(&Field<Vec>(self, 0xF0), &Field<Vec>(data, 0x29F84));

    FacilityPlacement placement;
    placement.room = Field<s32>(data, 0x2A290);
    CopyVector(&placement.position, &origin);
    CopyVector(&placement.direction, &Field<Vec>(data, 0x29F84));
    SendPlacement(self, &placement);
}
}
#endif
