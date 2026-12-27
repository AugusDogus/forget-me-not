#include "game/Animation.h"
#include "game/DisplayCache.h"

static char playbackName[] = "AMDCreate";

void CreatePlayback(Playback** out) {
    *out = static_cast<Playback*>(DisplayAlloc(sizeof(Playback), playbackName));
    (*out)->Reset();
}

void DestroyPlayback(Playback** out) {
    if (*out) {
        delete[] reinterpret_cast<u8*>(*out);
        *out = 0;
    }
}

void Playback::Reset() {
    clip = 0;
    next = 0;
    position = 0.0f;
    rate = 1.0f;
}

void Playback::SetClip(AnimationClip* data, f32 time) {
    clip = data;
    position = time;
    loop = 0;
    duration = data->Find(0)->duration;
}

bool Playback::HasClip() const {
    return clip != 0;
}

void Playback::SetFraction(f32 t) {
    position = duration * t;
}

void Playback::Rewind() {
    if (rate >= 0.0f) {
        position = 0.0f;
    } else {
        position = duration - 0.0001f;
    }
}

void Playback::SetRate(f32 speed) {
    rate = speed;
}

void Playback::SetLoop(u8 repeat) {
    loop = repeat;
}

u32 Playback::Looping() const {
    return static_cast<u8>(loop != 0);
}

void Playback::CopyTo(Playback* target) const {
    target->position = position;
    target->rate = rate;
    target->loop = loop;
    target->duration = duration;
    target->clip = clip;
    target->next = 0;
    target->weight = 0.0f;
}

// The end frame is inclusive. A single step can wrap at most once.
bool Playback::Advance() {
    position += rate;
    if (position > duration) {
        if (!loop) {
            position = duration - 0.0001f;
        } else {
            position -= duration;
        }
        return true;
    }
    if (position < 0.0f) {
        if (!loop) {
            position = 0.0f;
        } else {
            position += duration;
        }
        return true;
    }
    return false;
}

void Playback::BlendNode(u32 node, AnimationPose* target, f32 factor) {
    AnimationPose pose;
    if (SampleNode(node, &pose)) {
        target->Blend(target, &pose, factor);
        if (next) {
            next->BlendNode(node, target, weight);
        }
    }
}

bool Playback::Sample(u32 node, AnimationPose* target) {
    if (!SampleNode(node, target)) {
        return false;
    }
    if (next) {
        next->BlendNode(node, target, weight);
    }
    return true;
}

bool Playback::SampleNode(u32 node, AnimationPose* target) {
    if (!clip) {
        return false;
    }
    AnimationSection* data = clip->Find(node);
    if (!data) {
        return false;
    }
    target->flags = 0;
    AnimationSample sample;
    sample.section = data;
    sample.pose = target;
    sample.time = position;
    sample.loop = loop;
    sample.Sample();
    return true;
}

void Playback::Link(Playback* blend, f32 factor) {
    next = blend;
    weight = factor;
}

void Playback::Unlink() {
    if (next) {
        next->Unlink();
        next = 0;
    }
}
