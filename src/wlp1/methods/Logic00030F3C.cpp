#include "game/ActorModel.h"
#include "game/Agc.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/Screen.h"
#include "game/ScreenEffect.h"

#ifdef AWL_HOST
#include "game/Memory.h"
#include "wlp1/SystemScreens.h"
#else
struct DiaryPoint {
    f32 x, y;
};

struct DiarySprite {
    u32 field00;
    virtual void SetPosition(const DiaryPoint&);
    virtual void GetPosition(DiaryPoint&);
    virtual void SetDepth(f32);
    virtual void Reserved14();
    virtual void Register(TaskManager*);
    u8 data[0x154 - 8];
    ~DiarySprite();
};
#endif

struct DiaryPage : Task {
#ifdef AWL_HOST
    DiaryPage();
#endif
    virtual ~DiaryPage();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);
    void Initialize();
    void Load();
    void Release();
    void Render();
    void SetupCamera();
    void SetDate(s32 season, s32 day);
    void Update(s32 state);
    void SetState(s32 state);

#ifdef AWL_HOST
    ConsoleItem background;
#else
    DiarySprite background;
#endif
    f32 projection[4][4];
    Mtx view;
    ActorModel* model;
    AnimationPose* pose;
    AnimationBank* animation;
    Vec rotation;
    s32 current, next, status;
    s32 args[3];
    u8 finished;
    s32 state;
};

extern "C" {
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
#ifndef AWL_HOST
void ConfigureConsoleItem(DiarySprite*, Agc*, u16, u16, u16, void*);
#endif
extern Agc lbl_2_bss_364;
extern TexturePalette* calendarDayTextures;
extern u8 menuLight[];
extern GXColor menuDiffuseLightColor, lbl_803477BC;
void TransformLightToView(void*, const Mtx);
void SetLightSpotParameters(void*, s32, f32);
void SetLightDistanceAttenuation(void*, s32, f32, f32);
void SetLightColor(void*, const GXColor*);
void ClearDisplayLights();
void AddDiffuseLight(void*);
#ifdef AWL_HOST
void SetAmbientLighting(GXColor);
#else
void SetAmbientLighting(const GXColor*);
#endif
void GXGetViewportv(f32*);
void C_MTXFrustum(f32 projection[4][4], f32, f32, f32, f32, f32, f32);
f64 tan(f64);
}

DiaryPage::~DiaryPage() {
    Release();
}

s32 DiaryPage::BeginUpdate(u32 events) {
    Update(state);
    if (finished != 1) {
        TaskManager* manager = TaskManager::Instance();
        QueueMenuBlending(manager);
        QueueMenuAgcPass(manager);
        background.Register(manager);
        manager->DrawQueue::Register(this, 0x2001);
    }
    return 0;
}

void DiaryPage::Initialize() {
    ConfigureConsoleItem(&background, &lbl_2_bss_364, 0, 0, 0, NULL);
#ifdef AWL_HOST
    Point point = {-320.0f, -240.0f};
    background.SetPosition(&point);
#else
    DiaryPoint point = {-320.0f, -240.0f};
    background.SetPosition(point);
#endif
    background.SetDepth(1000.0f);
    Load();
    SetupCamera();
}

void DiaryPage::Load() {
    Release();
    LoadModel(&model, "calender.act");
    LoadAnimation(&animation, "calender.anm");
    pose = model->Pose();
    pose->flags = 0;
    model->SetAnimation(animation, 0, 0, 0.0f);
    model->SetLoop(0);
    GameClock* clock = gClock;
    SetDate(clock->Season(), clock->Day());
}

void DiaryPage::Render() {
    pose->SetEuler(rotation.x, rotation.y, rotation.z);
    model->Update();
    TransformLightToView(menuLight, view);
    SetLightSpotParameters(menuLight, 0, 0.0f);
    SetLightDistanceAttenuation(menuLight, 0, 0.0f, 0.0f);
    GXColor light = menuDiffuseLightColor;
    SetLightColor(menuLight, &light);
    ClearDisplayLights();
    AddDiffuseLight(menuLight);
    GXColor ambient = lbl_803477BC;
#ifdef AWL_HOST
    SetAmbientLighting(ambient);
#else
    SetAmbientLighting(&ambient);
#endif

    f32 savedProjection[7], viewport[6];
    GXGetProjectionv(savedProjection);
    GXGetViewportv(viewport);
    GXSetProjection(projection, GX_PERSPECTIVE);
#ifdef AWL_HOST
    gScreen->UpdateViewport(0.0f, 0.703125f);
#else
    GXSetViewport(viewport[0], viewport[1], viewport[2], viewport[3], 0.0f, 0.703125f);
#endif
    model->Draw(view, 0);
    GXSetProjectionv(savedProjection);
    GXSetViewport(viewport[0], viewport[1], viewport[2], viewport[3], viewport[4], viewport[5]);
}

void DiaryPage::SetupCamera() {
    Vec center = origin;
    Vec target = center;
    Vec position = center;
    Vec up = {0.0f, 1.0f, 0.0f};
    const f32 halfFov = 0.34906584f; // 20 degrees in radians
    f32 distance = 240.0f * (1.0f / (f32)tan(halfFov));
    position.z = 1.3f * distance / 150.0f;
    C_MTXLookAt(view, &position, &up, &target);
    GXRenderModeObj* mode = gScreen->mode;
    s32 x = mode->fbWidth;
    x = (640 - x) / 2;
    s32 y = (480 - mode->efbHeight) / 2;
    C_MTXFrustum(projection, -((y - 240) - 75.0f) / distance, -((240 - y) - 75.0f) / distance,
                 (x - 320) / distance, (320 - x) / distance, 1.0f, 1024.0f);
}

void DiaryPage::SetDate(s32 season, s32 day) {
    // Each season uses one cover texture and ten day textures.
    s32 first = season * 11;
    s32 index = day + first;
    s32 previous = index;
    s32 current = index + 1;
    if (index == 0) {
        previous = 43;
    } else if (index % 11 == 0) {
        previous = index - 1;
    }
    model->SetTexture(1, calendarDayTextures->Entry(first));
    model->SetTexture(2, calendarDayTextures->Entry(current));
    model->SetTexture(3, calendarDayTextures->Entry(previous));
}

inline void DiaryPage::SetState(s32 state) {
    switch (state) {
    case 0: {
        this->state = 0;
        GXColor from = {0, 0, 0, 255};
        GXColor to = {0, 0, 0, 0};
        gScreenEffects->fade.Start(from, to, 0.25f, false, false);
        break;
    }
    case 1:
        this->state = 1;
        break;
    case 2: {
        this->state = 2;
        GXColor from = {0, 0, 0, 0};
        GXColor to = {0, 0, 0, 255};
        gScreenEffects->fade.Start(from, to, 0.25f, true, false);
        break;
    }
    }
}

#ifdef AWL_HOST
// The RecordsScreen constructor and DiaryPage vtable describe the same task.
// Its three selection words are the calendar model's initial Euler angles.
DiaryPage::DiaryPage()
    : background(NULL), model(NULL), pose(NULL), animation(NULL), rotation(),
      current(32), next(32), status(0), args(), finished(0), state(0) {
    Initialize();
    SetState(0);
}

Task* CreateDiaryPage() {
    return new ("SceneConsoleDiary.cpp", 0x2C) DiaryPage;
}

bool IsDiaryPageFinished(const Task* task) {
    return static_cast<const DiaryPage*>(task)->finished != 0;
}

void DiaryPage::Release() {
    if (animation) CloseAnimation(&animation);
    if (model) ReleaseModel(&model);
}

s32 DiaryPage::Draw(u32) {
    Render();
    return 0;
}
#endif

void DiaryPage::Update(s32 state) {
    switch (state) {
    case 0:
        if (!gScreenEffects->fade.IsFading()) {
            SetState(1);
        }
        break;
    case 1:
        if (model->Advance()) {
            SetState(2);
        }
        break;
    case 2:
        if (!gScreenEffects->fade.IsFading()) {
            current = 22;
            next = 0x20;
            args[0] = 0;
            finished = 1;
        }
        break;
    }
}
