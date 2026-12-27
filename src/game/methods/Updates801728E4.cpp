#include "game/Field.h"
#include "game/FishingMotion.h"
#include "game/FrameEvents.h"
#include "dolphin/mtx.h"
#include "dolphin/gx/GXTransform.h"

struct MapWorld;
struct ScreenFade;

struct RumbleCommand;
extern const RumbleCommand longPulse[];
extern const RumbleCommand shortPulse[];
extern const RumbleCommand quickPulse[];
extern const RumbleCommand biteRumble[];

static const RumbleCommand* rumblePatterns[] = {
    longPulse, shortPulse, quickPulse, biteRumble, longPulse,
};

extern "C" {
s32 HSD_PadRumbleAdd(u8, s32, s32, u8, void*);
bool CanFishAtMapPoint(MapWorld*, const Vec*);
void SetFishingReelView(FishingManager*);
void StartScreenFadeBetweenColors(ScreenFade*, const u32*, const u32*, f32, bool, bool);
static s32 rumbleId = 1;
extern ScreenFade* gScreenEffectsAlias;
extern void* gSaveGame;
extern MapWorld* gMapWorldAlias;
extern GameClock* gClockAlias;
extern u32 lbl_8034B9D0;
extern u32 lbl_8034B9E0;
extern u32 lbl_8034CF68;
extern u32 lbl_8034CF70;

bool CanFishAtCastPoint(FishingManager* self, const Vec* start, const Vec* direction) {
    Vec point;
    CalculateFishingCastPoint(self, &point, start, direction);
    return CanFishAtMapPoint(gMapWorldAlias, &point);
}

void BeginReelingFish(FishingManager* self) {
    SetFishingReelView(self);
    s32 fishIndex = Field<s32>(self, 0x60);
    Field<s16>(self, 0x78) = GetFishReelFrames(self, fishIndex);
}

void StartFishingEntryFade() {
    u32 from;
    u32 to = lbl_8034B9D0;
    from = lbl_8034CF68;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 1.0f, true, false);
    gClockAlias->running = false;
}

void StartFishingExitFade() {
    u32 from;
    u32 to = lbl_8034B9E0;
    from = lbl_8034CF70;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 1.0f, true, false);
    gClockAlias->running = false;
}

s32 PlayRumblePattern(s32 pattern) {
    if (Field<u8>(gSaveGame, 0x29A00) != 0 &&
        HSD_PadRumbleAdd(0, rumbleId, -2, 0, const_cast<RumbleCommand*>(rumblePatterns[pattern])) != 0) {
        s32 nextId = rumbleId + 1;
        rumbleId = nextId;
        if (nextId == 0) {
            rumbleId = 1;
        }
        return rumbleId;
    }
    return 0;
}
}

extern "C" {
Vec* ComputeOrbitCameraPosition(const OrbitCamera*, Vec*);
Vec* ClampOrbitCameraPosition(OrbitCamera*, Vec*);
Vec* ComputeOrbitCameraTarget(const OrbitCamera*, Vec*);
Vec* ComputeOrbitCameraUp(const OrbitCamera*, Vec*);
void BuildLookAtMatrix(Mtx, const Vec*, const Vec*, const Vec*);
void BuildPerspectiveMatrix(f32 projection[4][4], f32 fov, f32 aspect, f32 nearZ, f32 farZ);
u32 GetFrameClockMilliseconds();

void ApplyOrbitCameraProjection(OrbitCamera* self) {
    f32 projection[4][4];
    const CameraPreset& settings = self->settings;
    BuildPerspectiveMatrix(projection, settings.fieldOfView, settings.aspect, settings.nearPlane,
                           settings.farPlane);
    GXSetProjection(projection, GX_PERSPECTIVE);
}

void UpdateOrbitCameraView(OrbitCamera* self) {
    Vec target, up;
    ComputeOrbitCameraPosition(self, &self->position);
    ClampOrbitCameraPosition(self, &self->position);
    ComputeOrbitCameraTarget(self, &target);
    ComputeOrbitCameraUp(self, &up);
    BuildLookAtMatrix(self->view, &self->position, &up, &target);
}

void SetMotionSequenceDuration(MotionSequence* self, u32 duration) {
    self->until = duration + GetFrameClockMilliseconds();
    self->cycles = 0;
}
}

#include "game/WorldLighting.h"
#include "dolphin/gx/GXStruct.h"

struct ScalarKey;

struct FogData {
    u32 relocated;
    s32 mode;
    const void* start;
    const void* end;
    GXColor color;
};

struct LightData {
    u8 spot;
    u8 attenuation;
    u8 reserved[2];
    GXColor color;
    f32 angle, width, distance;
    Vec position;
    Vec direction;
    const void* colorKeys;
    const void* angleKeys;
    const void* widthKeys;
    const void* distanceKeys;
    const void* xKeys;
    const void* yKeys;
    const void* zKeys;
    const void* rotationKeys;
};

struct Billboard {
    enum Mode { Fixed, Screen, LockY, LockX, Rolled, Facing, PivotY, PivotX };
    Mode mode;
};

extern "C" {
void StartColorTrack(LightCurve*, const void*);
void TickColorTrack(LightCurve*);
void SetColorTrackProgress(LightCurve*, f32);
void StartScalarTrack(LightCurve*, const void*);
void TickScalarTrack(LightCurve*);
void SetScalarTrackProgress(LightCurve*, f32);
void FindScalarTrackKeys(LightCurve*, ScalarKey**, ScalarKey**, f32);
f32 InterpolateScalarKeys(LightCurve*, const ScalarKey*, const ScalarKey*, f32);
void StartRotationTrack(LightCurve*, const void*);
void TickRotationTrack(LightCurve*);
void SetRotationTrackProgress(LightCurve*, f32);
void AlignBillboardAroundY(Billboard*, const Mtx, Mtx);
void AlignBillboardAroundX(Billboard*, const Mtx, Mtx);
void AlignBillboardToView(Billboard*, const Mtx, Mtx);
void BuildRolledBillboardMatrix(Billboard*, const Mtx, Mtx);

f32 SampleScalarTrack(LightCurve* self) {
    ScalarKey* left;
    ScalarKey* right;
    FindScalarTrackKeys(self, &left, &right, self->time);
    return InterpolateScalarKeys(self, left, right, self->time);
}

void InitializeFogAnimation(FogAnimation* self, FogData* data) {
    self->data = data;
    StartScalarTrack(&self->start, self->data->start);
    StartScalarTrack(&self->end, self->data->end);
}
}

template <void (*start)(LightCurve*, const void*)>
static inline void StartTrack(LightCurve* curve, const void* keys) {
    if (keys != NULL) {
        start(curve, keys);
    }
}

template <void (*tick)(LightCurve*)>
static inline void TickTrack(LightCurve* curve, const void* keys) {
    if (keys != NULL) {
        tick(curve);
    }
}

template <void (*set)(LightCurve*, f32)>
static inline void SetTrackProgress(LightCurve* curve, const void* keys, f32 progress) {
    if (keys != NULL) {
        set(curve, progress);
    }
}

extern "C" {
void InitializeLightAnimation(LightAnimation* self, LightData* data) {
    self->data = data;
    StartTrack<StartColorTrack>(&self->color, self->data->colorKeys);
    StartTrack<StartScalarTrack>(&self->angle, self->data->angleKeys);
    StartTrack<StartScalarTrack>(&self->width, self->data->widthKeys);
    StartTrack<StartScalarTrack>(&self->distance, self->data->distanceKeys);
    StartTrack<StartScalarTrack>(&self->x, self->data->xKeys);
    StartTrack<StartScalarTrack>(&self->y, self->data->yKeys);
    StartTrack<StartScalarTrack>(&self->z, self->data->zKeys);
    StartTrack<StartRotationTrack>(&self->rotation, self->data->rotationKeys);
}

void TickLightAnimation(LightAnimation* self) {
    TickTrack<TickColorTrack>(&self->color, self->data->colorKeys);
    TickTrack<TickScalarTrack>(&self->angle, self->data->angleKeys);
    TickTrack<TickScalarTrack>(&self->width, self->data->widthKeys);
    TickTrack<TickScalarTrack>(&self->distance, self->data->distanceKeys);
    TickTrack<TickScalarTrack>(&self->x, self->data->xKeys);
    TickTrack<TickScalarTrack>(&self->y, self->data->yKeys);
    TickTrack<TickScalarTrack>(&self->z, self->data->zKeys);
    TickTrack<TickRotationTrack>(&self->rotation, self->data->rotationKeys);
}

void SetLightAnimationProgress(LightAnimation* self, f32 progress) {
    SetTrackProgress<SetColorTrackProgress>(&self->color, self->data->colorKeys, progress);
    SetTrackProgress<SetScalarTrackProgress>(&self->angle, self->data->angleKeys, progress);
    SetTrackProgress<SetScalarTrackProgress>(&self->width, self->data->widthKeys, progress);
    SetTrackProgress<SetScalarTrackProgress>(&self->distance, self->data->distanceKeys, progress);
    SetTrackProgress<SetScalarTrackProgress>(&self->x, self->data->xKeys, progress);
    SetTrackProgress<SetScalarTrackProgress>(&self->y, self->data->yKeys, progress);
    SetTrackProgress<SetScalarTrackProgress>(&self->z, self->data->zKeys, progress);
    SetTrackProgress<SetRotationTrackProgress>(&self->rotation, self->data->rotationKeys, progress);
}

void OrientBillboardMatrix(Billboard* self, const Mtx view, const Mtx local, Mtx out) {
    Mtx modelView;
    PSMTXConcat(view, local, modelView);
    switch (self->mode) {
    case Billboard::Screen:
    case Billboard::Facing:
        AlignBillboardToView(self, modelView, out);
        return;
    case Billboard::LockY:
    case Billboard::PivotY:
        AlignBillboardAroundY(self, modelView, out);
        return;
    case Billboard::LockX:
    case Billboard::PivotX:
        AlignBillboardAroundX(self, modelView, out);
        return;
    case Billboard::Rolled:
        BuildRolledBillboardMatrix(self, modelView, out);
        return;
    default:
        PSMTXCopy(modelView, out);
        return;
    }
}
}
