#include "game/Field.h"
#include "game/FishingMotion.h"
#ifdef AWL_HOST
#include "sdk/gx_display.h"
#include "game/FishingManager.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#endif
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
#ifndef AWL_HOST
void StartScreenFadeBetweenColors(ScreenFade*, const u32*, const u32*, f32, bool, bool);
#endif
static s32 rumbleId = 1;
extern ScreenFade* gScreenEffectsAlias;
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
extern MapWorld* gMapWorldAlias;
extern GameClock* gClockAlias;
#ifdef AWL_HOST
extern const GXColor enterFishingFadeStart, enterFishingBlack;
extern const GXColor exitFishingFadeStart, exitFishingBlack;
#else
extern u32 lbl_8034B9D0;
extern u32 lbl_8034B9E0;
extern u32 lbl_8034CF68;
extern u32 lbl_8034CF70;
#endif

bool CanFishAtCastPoint(FishingManager* self, const Vec* start, const Vec* direction) {
    Vec point;
    CalculateFishingCastPoint(self, &point, start, direction);
    return CanFishAtMapPoint(gMapWorldAlias, &point);
}

void BeginReelingFish(FishingManager* self) {
    SetFishingReelView(self);
#ifdef AWL_HOST
    self->cast.reelTimer = GetFishReelFrames(self, self->cast.fishIndex);
#else
    s32 fishIndex = Field<s32>(self, 0x60);
    Field<s16>(self, 0x78) = GetFishReelFrames(self, fishIndex);
#endif
}

void StartFishingEntryFade() {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(enterFishingFadeStart, enterFishingBlack, 1.0f, true, false);
#else
    u32 from;
    u32 to = lbl_8034B9D0;
    from = lbl_8034CF68;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 1.0f, true, false);
#endif
    gClockAlias->running = false;
}

void StartFishingExitFade() {
#ifdef AWL_HOST
    gScreenEffects->fade.Start(exitFishingFadeStart, exitFishingBlack, 1.0f, true, false);
#else
    u32 from;
    u32 to = lbl_8034B9E0;
    from = lbl_8034CF70;
    StartScreenFadeBetweenColors(gScreenEffectsAlias, &from, &to, 1.0f, true, false);
#endif
    gClockAlias->running = false;
}

s32 PlayRumblePattern(s32 pattern) {
#ifdef AWL_HOST
    if (gSaveGame->rumbleEnabled &&
#else
    if (Field<u8>(gSaveGame, 0x29A00) != 0 &&
#endif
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
#ifdef AWL_HOST
typedef OrbitView ProjectionView;

// Each room's camera limits were authored for the original field of view.
// Inset them by the extra width at the focus distance so the camera stops
// before revealing the open ends of the side walls.
static f32 RoomCameraX(const OrbitView* view, f32 x) {
    if (!view->limited || !awl::gx::display().margin || !gSceneController ||
        gSceneController->currentScene != 6)
        return x;
    const CameraPreset& settings = view->settings;
    const f32 halfAngle = 0.017453292f * (settings.fieldOfView / 2.0f);
    const f32 halfWidth = settings.distance * settings.aspect * tan(halfAngle);
    const f32 extra = halfWidth * (awl::gx::display().scale() - 1.0f);
    const f32 left = view->minimum.x + extra;
    const f32 right = view->maximum.x - extra;
    if (left > right) return (view->minimum.x + view->maximum.x) * 0.5f;
    if (x < left) return left;
    if (x > right) return right;
    return x;
}
#else
typedef OrbitCamera ProjectionView;
Vec* ComputeOrbitCameraPosition(const OrbitCamera*, Vec*);
Vec* ClampOrbitCameraPosition(OrbitCamera*, Vec*);
Vec* ComputeOrbitCameraTarget(const OrbitCamera*, Vec*);
Vec* ComputeOrbitCameraUp(const OrbitCamera*, Vec*);
#endif

void BuildLookAtMatrix(Mtx, const Vec*, const Vec*, const Vec*);
void BuildPerspectiveMatrix(f32 projection[4][4], f32 fov, f32 aspect, f32 nearZ, f32 farZ);
u32 GetFrameClockMilliseconds();

void ApplyOrbitCameraProjection(ProjectionView* self) {
    f32 projection[4][4];
    const CameraPreset& settings = self->settings;
    BuildPerspectiveMatrix(projection, settings.fieldOfView, settings.aspect, settings.nearPlane,
                           settings.farPlane);
#ifdef AWL_HOST
    projection[0][0] /= awl::gx::display().scale();
#endif
    GXSetProjection(projection, GX_PERSPECTIVE);
}

void UpdateOrbitCameraView(ProjectionView* self) {
    Vec target, up;
#ifdef AWL_HOST
    Vec& eye = self->position.value;
    ComputeOrbitCameraPosition(self, &eye);
    ClampOrbitCameraPosition(self, &eye);
    ComputeOrbitCameraTarget(self, &target);
    ComputeOrbitCameraUp(self, &up);
    // Preserve the eye used by scripts and move only the rendered view.
    Vec renderEye = eye;
    renderEye.x = RoomCameraX(self, eye.x);
    target.x += renderEye.x - eye.x;
    BuildLookAtMatrix(self->view, &renderEye, &up, &target);
#else
    ComputeOrbitCameraPosition(self, &self->position);
    ClampOrbitCameraPosition(self, &self->position);
    ComputeOrbitCameraTarget(self, &target);
    ComputeOrbitCameraUp(self, &up);
    BuildLookAtMatrix(self->view, &self->position, &up, &target);
#endif
}

void SetMotionSequenceDuration(MotionSequence* self, u32 duration) {
    self->until = duration + GetFrameClockMilliseconds();
    self->cycles = 0;
}
}

#include "game/WorldLighting.h"
#include "dolphin/gx/GXStruct.h"

struct ScalarKey;

#ifndef AWL_HOST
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
#endif

struct Billboard {
    enum Mode { Fixed, Screen, LockY, LockX, Rolled, Facing, PivotY, PivotX };
    Mode mode;
};

extern "C" {
#ifdef AWL_HOST
u32 StartScalarTrack(ScalarTrack*, ScalarKeys);
#else
void StartColorTrack(LightCurve*, const void*);
void TickColorTrack(LightCurve*);
void SetColorTrackProgress(LightCurve*, f32);
void StartScalarTrack(LightCurve*, const void*);
void TickScalarTrack(LightCurve*);
void SetScalarTrackProgress(LightCurve*, f32);
void StartRotationTrack(LightCurve*, const void*);
void TickRotationTrack(LightCurve*);
void SetRotationTrackProgress(LightCurve*, f32);
#endif
void FindScalarTrackKeys(LightScalarCurve*, ScalarKey**, ScalarKey**, f32);
f32 InterpolateScalarKeys(LightScalarCurve*, const ScalarKey*, const ScalarKey*, f32);
void AlignBillboardAroundY(Billboard*, const Mtx, Mtx);
void AlignBillboardAroundX(Billboard*, const Mtx, Mtx);
void AlignBillboardToView(Billboard*, const Mtx, Mtx);
void BuildRolledBillboardMatrix(Billboard*, const Mtx, Mtx);

f32 SampleScalarTrack(LightScalarCurve* self) {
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

#ifdef AWL_HOST
// The console aliases the three callback signatures. On the host, dispatch
// through each track's own key type and retain the original optional channels.
template <class Action> static void ForLightTracks(LightAnimation* self, Action apply) {
    LightData* data = self->data;
    if (data->colorKeys) apply(self->color, data->colorKeys);
    if (data->angleKeys) apply(self->angle, data->angleKeys);
    if (data->widthKeys) apply(self->width, data->widthKeys);
    if (data->distanceKeys) apply(self->distance, data->distanceKeys);
    if (data->xKeys) apply(self->x, data->xKeys);
    if (data->yKeys) apply(self->y, data->yKeys);
    if (data->zKeys) apply(self->z, data->zKeys);
    if (data->rotationKeys) apply(self->rotation, data->rotationKeys);
}

struct StartLightTrack {
    template <class T> void operator()(T& curve, typename T::Data* data) const { curve.Start(data); }
};

struct TickLightTrack {
    template <class T> void operator()(T& curve, typename T::Data*) const { curve.Tick(); }
};

struct SetLightTrackProgress {
    f32 progress;
    template <class T> void operator()(T& curve, typename T::Data*) const {
        curve.time = curve.TimeAtProgress(progress);
    }
};

extern "C" {
void InitializeLightAnimation(LightAnimation* self, LightData* data) {
    self->data = data;
    ForLightTracks(self, StartLightTrack());
}

void TickLightAnimation(LightAnimation* self) {
    ForLightTracks(self, TickLightTrack());
}

void SetLightAnimationProgress(LightAnimation* self, f32 progress) {
    SetLightTrackProgress set = {progress};
    ForLightTracks(self, set);
}
#else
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

#endif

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
