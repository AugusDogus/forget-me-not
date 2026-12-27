#include "game/Field.h"

struct ParticleHandle;
struct ParticleGenerator;
struct WindowTimer;
struct MessageLayout;
struct MessageLayoutVisitor;

struct GlyphSize {
    s32 width, height;
};

struct PathLinkScore {
    f32 distance;
    u32 index;
};

struct PathScoreList {
    virtual ~PathScoreList();
    u32 count;
    PathLinkScore items[8];
};

extern "C" {
extern const GlyphSize fontGlyphSizes[];

ParticleHandle* ConstructParticleHandle(ParticleHandle* self, ParticleGenerator* source) {
    Field<ParticleGenerator*>(self, 0) = source;
    bool infinite;
    if (source) {
        infinite = Field<u16>(source, 0x14) == 0;
    } else {
        infinite = false;
    }
    Field<bool>(self, 4) = infinite;
    ParticleGenerator* generator = Field<ParticleGenerator*>(self, 0);
    if (generator) {
        // Cache the initial velocity only for a live generator.
        Field<f32>(self, 8) = Field<f32>(generator, 0x30);
        Field<f32>(self, 0xC) = Field<f32>(Field<ParticleGenerator*>(self, 0), 0x34);
        Field<f32>(self, 0x10) = Field<f32>(Field<ParticleGenerator*>(self, 0), 0x38);
    }
    return self;
}

f32 GetWindowAnimationProgress(WindowTimer* timer) {
    return (100.0f * (f32)(Field<u32>(timer, 0) - Field<u32>(timer, 8))) /
           (100.0f * (f32)Field<u32>(timer, 0xC));
}

static inline void ApplyFontMetrics(MessageLayout* self) {
    const s32& font = Field<s32>(self, 0x44);
    Field<f32>(self, 0x38) = fontGlyphSizes[font].width;
    Field<f32>(self, 0x3C) = fontGlyphSizes[font].height;
}

MessageLayout* BeginMessageLayout(MessageLayout* self) {
    ApplyFontMetrics(self);
    Field<f32>(self, 0x48) = 0.0f;
    return self;
}

bool RestoreMessageFont(MessageLayoutVisitor* visitor) {
    MessageLayout* layout = Field<MessageLayout*>(visitor, 0x10);
    Field<s32>(layout, 0x44) = Field<s32>(layout, 0x40);
    ApplyFontMetrics(layout);
    return false;
}

void AppendPathScore(PathScoreList* self, const PathLinkScore* score) {
    PathLinkScore& entry = self->items[self->count];
    entry.distance = score->distance;
    entry.index = score->index;
    ++self->count;
}
}
