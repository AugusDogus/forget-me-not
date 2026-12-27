#include "dolphin/gx.h"
#include "game/WorldLighting.h"

struct FrameKey;
struct FrameTrack;

struct IndexTrack {
    FrameTrack* track;
    u32 start;
    f32 time;
    f32 speed;
};

extern "C" {
void SampleColorTrackAtProgress(LightCurve*, GXColor*, f32);
void FindFrameKeyPair(FrameTrack*, FrameKey**, FrameKey**, f32);

void FindIndexTrackKeys(IndexTrack* self, FrameKey** first, FrameKey** second, f32 time) {
    FindFrameKeyPair(self->track, first, second, time);
}

void SampleLightColorAtProgress(LightAnimation* self, GXColor* color, f32 progress) {
    SampleColorTrackAtProgress(&self->color, color, progress);
}
}
