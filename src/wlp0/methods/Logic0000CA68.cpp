#include "game/Gpl.h"
#include "game/MapWorld.h"
#include "game/Task.h"
#include "game/Texture.h"
#include "game/VectorMath.h"
#include "game/ActorModel.h"
#include "game/Field.h"

extern "C" {
extern const Vec lbl_1_rodata_294;
void ResolveFieldMovement(MapWorld*, Vec*, const Vec*, const Vec*);
}

#ifdef AWL_HOST
#include "wlp0/states/ObjectSyoMini.h"

extern "C" s32 UpdateTombGhost(MiniGhost*, StateEvent*);
extern "C" s32 DrawTombGhost(MiniGhost*);
s32 MiniGhost::BeginUpdate(u32) { return UpdateTombGhost(this, NULL); }
s32 MiniGhost::Draw(u32) { return DrawTombGhost(this); }

MiniGhost::MiniGhost() : active(false), timer(0), alpha(0) {
    state = 0;
#else
struct MiniBillboard {
    MiniBillboard();
    ~MiniBillboard();
    void SetBounds(f32 left, f32 top, f32 right, f32 bottom);

    s32 mode;
    Vec position;
    Vec rotation;
    Vec scale;
    f32 bounds[4];
    GXColor color;
    GXTexObj texture;
    f32 uv[4];
};

struct MiniGhost : Task {
    MiniGhost();
    ~MiniGhost();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);
    s32 state;
    s32 active;
    Vec position;
    s32 timer;
    MiniBillboard sprite;
    TexturePalette* palette;
    u8 alpha;
};

MiniGhost::MiniGhost() : state(0), active(0), alpha(0) {
#endif
    CopyVector(&position, &lbl_1_rodata_294);
    ResolveFieldMovement(gMapWorld, &position, &position, &position);
    sprite.mode = 4;
    position.y += 1.0f;
    CopyVector(&sprite.position, &position);
    f32 width = 0.5f;
    f32 height = 1.0f;
    sprite.SetBounds(-width, width, height, -height);
    u8 opacity = alpha;
    sprite.color.r = 255;
    sprite.color.g = 255;
    sprite.color.b = 255;
    sprite.color.a = opacity;
    LoadTexturePalette(&palette, "ghost_nina.tpl");
    palette->InitTexture(&sprite.texture, 0);
}

MiniGhost::~MiniGhost() {
    CloseTexturePalette(&palette);
}

#include "wlp0/MiniCostume.h"

struct DrinkGuide;
extern "C" {
extern const Vec lbl_1_rodata_488;
extern const Vec lbl_1_rodata_494;
extern const Vec lbl_1_rodata_4A0;
s32 EnterDrinkGuideState(DrinkGuide*, s32);
}

DrinkPlayer::~DrinkPlayer() {
    ReleaseDisplayObject(&item);
    ReleaseCharacterModel(&costume);
    delete[] motion.childStorage;
    motion.childStorage = NULL;
}

#ifdef AWL_HOST
extern "C" s32 UpdateDrinkPlayer(ObjectSyoDrink*, StateEvent*);
extern "C" s32 UpdateDrinkGuide(ObjectSyoDrink*, StateEvent*);
extern "C" s32 DrawDrinkPlayer(DrinkPlayer*);
extern "C" s32 DrawDrinkGuide(DrinkGuide*);

s32 DrinkPlayer::BeginUpdate(u32) { return UpdateDrinkPlayer(this, NULL); }
s32 DrinkPlayer::Draw(u32) { return DrawDrinkPlayer(this); }
s32 DrinkGuide::BeginUpdate(u32) { return UpdateDrinkGuide(this, NULL); }
s32 DrinkGuide::Draw(u32) { return DrawDrinkGuide(this); }

DrinkGuide::DrinkGuide() : ObjectSyoDrink(25), face(24), target(lbl_1_rodata_494), remaining(0.0f) {
#else
struct DrinkGuide : MiniActor, Task {
    DrinkGuide();
    virtual ~DrinkGuide();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);

    s32 state;
    MiniCostume costume;
    MiniMotion motion;
    MiniFace face;
    Vec target;
    f32 remaining;

    void ResetTarget() {
        Vec destination = lbl_1_rodata_494;
        CopyVector(&target, &destination);
    }
};

DrinkGuide::DrinkGuide() : MiniActor(25, 1, 0), state(0), face(24) {
#endif
    costume.Load(24);
    costume.Scale(24);
    const MotionStep* clip = drinkMotionSequences[2];
    StartModelMotionSequence(&motion, &costume.model, GetMotionSlots(), clip, NULL);
    Vec point = lbl_1_rodata_488;
#ifdef AWL_HOST
    SetPosition(point);
    direction = lbl_1_rodata_4A0;
#else
    ResetTarget();
    ActorLink<2>::SetPosition(point);
    Vec direction = lbl_1_rodata_4A0;
    CopyVector(&heading, &direction);
#endif
    EnterDrinkGuideState(this, state);
}

DrinkGuide::~DrinkGuide() {
    ReleaseCharacterModel(&costume);
}

extern "C" {
s32 DrawDrinkGuide(DrinkGuide* self) {
#ifdef AWL_HOST
    self->costume.SetDirection(self->direction);
    self->costume.UpdatePosition(self->position);
#else
    self->costume.SetDirection(self->Heading());
    self->costume.UpdatePosition(self->Position());
#endif
    self->costume.Draw();
    return 0;
}

s32 DrawDrinkPlayer(DrinkPlayer* self) {
#ifdef AWL_HOST
    self->costume.SetDirection(self->direction);
    self->costume.UpdatePosition(self->position);
#else
    self->costume.SetDirection(self->Heading());
    self->costume.UpdatePosition(self->Position());
#endif
    self->costume.ApplyFace(self->face);
    self->costume.Draw();
    return 0;
}
}
