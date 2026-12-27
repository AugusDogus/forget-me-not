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
    costume.Load(24);
    costume.Scale(24);
    const MotionStep* clip = drinkMotionSequences[2];
    StartModelMotionSequence(&motion, &costume.model, GetMotionSlots(), clip, NULL);
    Vec point = lbl_1_rodata_488;
    ResetTarget();
    ActorLink<2>::SetPosition(point);
    Vec direction = lbl_1_rodata_4A0;
    CopyVector(&heading, &direction);
    EnterDrinkGuideState(this, state);
}

DrinkGuide::~DrinkGuide() {
    ReleaseCharacterModel(&costume);
}

extern "C" {
s32 DrawDrinkGuide(DrinkGuide* self) {
    self->costume.SetDirection(self->Heading());
    self->costume.UpdatePosition(self->Position());
    self->costume.Draw();
    return 0;
}

s32 DrawDrinkPlayer(DrinkPlayer* self) {
    self->costume.SetDirection(self->Heading());
    self->costume.UpdatePosition(self->Position());
    self->costume.ApplyFace(self->face);
    self->costume.Draw();
    return 0;
}
}
