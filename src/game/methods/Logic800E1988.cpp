#include "game/ConsoleItem.h"
#include "game/TextureBlocks.h"
#include "game/Agc.inl"
#include "game/VectorMath.h"

static const Vec initialDirection = {0.2f, -1.0f, -1.0f};
static const Vec initialUp = {0.0f, 1.0f, 0.0f};
static const Vec iconRotation = {0.0f, 0.0f, 0.0f};
static const Vec iconScale = {1.0f, 1.0f, 1.0f};
static const Vec savedIconScale = {1.0f, 1.0f, 1.0f};
static const Vec initialAngularStep = {0.0f, 0.0f, 0.0f};
static const Vec initialScaleStep = {0.0f, 0.0f, 0.0f};

extern "C" {
extern Point lbl_8034CDA0;
extern Point lbl_8034CDA8;
extern Point lbl_8034CDB0;
extern const u32 lbl_8034AD20;

void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void SetConsoleItemMovement(ConsoleItem*, bool, f32);
void ConfigureConsoleItemFade(ConsoleItem*, bool, s32, f32, f32, bool);
void ConfigureConsoleItemScaling(ConsoleItem*, bool, s32, f32, f32, bool);
void SetConsoleItemSpinZ(ConsoleItem*, bool, s32);
void SetConsoleItemSpinY(ConsoleItem*, bool, s32);
}

ConsoleItem::ConsoleItem(Agc* data, u16 root, u16 groupIndex, u8 selected, AgcFrame* source)
    : group(NULL), animation(NULL), rotation(iconRotation), angularStep(initialAngularStep),
      scale(iconScale), savedScale(savedIconScale), scaleStep(initialScaleStep),
      position(lbl_8034CDA0), target(lbl_8034CDA8), remaining(lbl_8034CDB0), icon(NULL),
      first(NULL), second(NULL), depth(500.0f), firstKind(3), secondKind(1), flags(0), rate(1.0f),
      alpha(0.0f), alphaStep(0.0f), fadeCounter(0), scaleCounter(0), frame(selected), active(false),
      draw(this) {
    if (data) {
        ConfigureConsoleItem(this, data, root, groupIndex, selected, source);
    }
    SetDepth(depth);
    SetConsoleItemMovement(this, false, 0.0f);
    ConfigureConsoleItemFade(this, false, 0, -255.0f, 0.0f, false);
    ConfigureConsoleItemScaling(this, false, 0, 0.1f, 2.0f, false);
    SetConsoleItemSpinZ(this, false, 0);
    SetConsoleItemSpinY(this, false, 0);
}

extern "C" void ConfigureConsoleItemScaling(ConsoleItem* self, bool enabled, s32 frames, f32 start, f32 end,
                            bool mode) {
    if (enabled) {
        self->flags |= lbl_8034AD20;
        CopyVector(&self->savedScale, &self->scale);
        Vec scale = {start, start, start};
        CopyVector(&self->scale, &scale);
        f32 delta = end - start;
        f32 increment;
        if (0.0f != delta) {
            increment = delta / frames;
        } else {
            increment = 0.0f;
        }
        Vec step = {increment, increment, increment};
        CopyVector(&self->scaleStep, &step);
        self->scaleCounter = frames;
        self->active = mode;
        self->scaling = enabled;
        self->scaleFrames = frames;
        self->startScale = start;
        self->finalScale = end;
        self->scaleMode = mode;
    } else {
        self->flags &= ~4;
        if (self->restore) {
            CopyVector(&self->scale, &self->savedScale);
        }
        Vec stopped = {0.0f, 0.0f, 0.0f};
        CopyVector(&self->scaleStep, &stopped);
        self->scaleCounter = 0;
        self->active = false;
    }
}

static const Vec defaultZRotation = {0.0f, 0.0f, 0.0f};
static const Vec defaultYRotation = {0.0f, 0.0f, 0.0f};

extern "C" void UpdateConsoleItemScale(ConsoleItem* self) {
    --self->scaleCounter;
    if (self->scaleCounter >= 0) {
        Vec scale = {self->scale.x + self->scaleStep.x, self->scale.y + self->scaleStep.y,
                     self->scale.z + self->scaleStep.z};
        CopyVector(&self->scale, &scale);
    } else {
        if (self->restore) {
            CopyVector(&self->scale, &self->savedScale);
        }
        if (self->repeat) {
            ConfigureConsoleItemScaling(self, self->scaling, self->scaleFrames, self->startScale, self->finalScale,
                        self->scaleMode);
        } else {
            self->flags &= ~4;
            Vec stopped = {0.0f, 0.0f, 0.0f};
            CopyVector(&self->scaleStep, &stopped);
            self->scaleCounter = 0;
            self->active = false;
        }
    }
}
