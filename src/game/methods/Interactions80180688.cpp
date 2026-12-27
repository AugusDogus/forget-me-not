#include "game/Field.h"
#ifdef AWL_HOST
#include "game/RouteSearch.h"
#include "game/DialogText.h"
#include "game/Message.h"
#include "sdk/particles.h"
struct ParticleHandle {
    ParticleGenerator* generator;
    bool infinite;
    Vec initialVelocity;
};
#endif

struct ParticleHandle;
struct ParticleGenerator;
struct WindowTimer;
#ifdef AWL_HOST
typedef DialogText MessageLayout;
struct MessageLayoutVisitor : Message {
    bool result;
    MessageLayout* layout;
};
#else
struct MessageLayout;
struct MessageLayoutVisitor;
#endif

struct GlyphSize {
    s32 width, height;
};

#ifndef AWL_HOST
struct PathLinkScore {
    f32 distance;
    u32 index;
};

struct PathScoreList {
    virtual ~PathScoreList();
    u32 count;
    PathLinkScore items[8];
};
#endif

extern "C" {
extern const GlyphSize fontGlyphSizes[];

ParticleHandle* ConstructParticleHandle(ParticleHandle* self, ParticleGenerator* source) {
#ifdef AWL_HOST
    self->generator = source;
    self->infinite = source && source->lifetime == 0;
    if (source) self->initialVelocity = source->velocity;
#else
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
#endif
    return self;
}

f32 GetWindowAnimationProgress(WindowTimer* timer) {
    return (100.0f * (f32)(Field<u32>(timer, 0) - Field<u32>(timer, 8))) /
           (100.0f * (f32)Field<u32>(timer, 0xC));
}

static inline void ApplyFontMetrics(MessageLayout* self) {
#ifdef AWL_HOST
    self->glyphWidth = fontGlyphSizes[self->font].width;
    self->glyphHeight = fontGlyphSizes[self->font].height;
#else
    const s32& font = Field<s32>(self, 0x44);
    Field<f32>(self, 0x38) = fontGlyphSizes[font].width;
    Field<f32>(self, 0x3C) = fontGlyphSizes[font].height;
#endif
}

MessageLayout* BeginMessageLayout(MessageLayout* self) {
    ApplyFontMetrics(self);
#ifdef AWL_HOST
    self->offset = 0.0f;
#else
    Field<f32>(self, 0x48) = 0.0f;
#endif
    return self;
}

bool RestoreMessageFont(MessageLayoutVisitor* visitor) {
#ifdef AWL_HOST
    MessageLayout* layout = visitor->layout;
    layout->font = layout->initialFont;
#else
    MessageLayout* layout = Field<MessageLayout*>(visitor, 0x10);
    Field<s32>(layout, 0x44) = Field<s32>(layout, 0x40);
#endif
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
