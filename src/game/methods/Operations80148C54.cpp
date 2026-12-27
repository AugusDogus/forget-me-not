#include "game/Field.h"
#include "game/List.h"
#include "game/ResidentLocations.h"
#include "game/ResidentTargetActions.h"
#include "game/Virtual.h"
#include "game/Wind.h"
#ifdef AWL_HOST
#include <new>
#endif

struct WindSway;

namespace {
using ResidentTargetActions::Rule;
using ResidentTargetActions::Group;

template <class T> struct TargetActionView : Polymorphic<0> {
    const T* data;

    TargetActionView* Init(s32* vtable, const T* const& entry) {
        Field<s32*>(this, 0) = vtable;
        data = entry;
        return this;
    }
};

typedef TargetActionView<Rule> TargetActionRule;
typedef TargetActionView<Group> TargetActionGroup;
typedef TargetActionView<const u8*> TargetActionSet;

struct MotionRouteData;

struct MotionRoute;

#ifdef AWL_HOST
struct ResidentLocationInfo {
    virtual ~ResidentLocationInfo() {}
#else
struct ResidentLocationInfo : Polymorphic<0> {
#endif
    const ResidentLocationData::Record* location;
};

enum { SwayPeriodic, SwaySpatial };

struct SoundFade {
    f32 initial;
    f32 target;
    s64 start;
    u32 duration;

    void Reset() {
        initial = 0.0f;
        target = 0.0f;
        start = 0;
        duration = 0;
    }
};

struct MapSound : ListNode<MapSound> {
    u8 settings[0x68 - 0x14];
    SoundFade fade;
    SoundFade playback;
};
} // namespace

extern "C" {
MotionRoute* SelectMotionRoute(MotionRoute*, s32);
void ResetMapSound(MapSound*);
WindSway* SetWindSwayMode(WindSway*, s32);
extern const ResidentLocationData::Record lbl_802942A0[];
extern s32 lbl_802A8E9C[];
extern s32 lbl_802A9684[];
extern s32 lbl_802A9898[];
extern s32 lbl_802A98A4[];
extern s32 lbl_802A9900[];
extern s32 lbl_802C54B4[];
extern s32 lbl_802C54C0[];
extern WindSway plantWindSway;
extern WindSway grassWindSway;

TargetActionRule* CopyTargetActionRule(TargetActionRule* self, const TargetActionRule* other) {
    return self->Init(lbl_802A9900, other->data);
}

TargetActionRule* InitTargetActionRule(TargetActionRule* self, const Rule* rule) {
    return self->Init(lbl_802A9900, rule);
}

TargetActionGroup* CopyTargetActionGroup(TargetActionGroup* self, const TargetActionGroup* other) {
    return self->Init(lbl_802A98A4, other->data);
}

TargetActionGroup* InitTargetActionGroup(TargetActionGroup* self, const Group* group) {
    return self->Init(lbl_802A98A4, group);
}

TargetActionSet* CopyTargetActionSet(TargetActionSet* self, const TargetActionSet* other) {
    return self->Init(lbl_802A9898, other->data);
}

TargetActionSet* InitTargetActionSet(TargetActionSet* self, const u8* const* set) {
    return self->Init(lbl_802A9898, set);
}

MotionRoute* ConstructMotionRoute(MotionRoute* self, s32 index) {
    Field<s32*>(self, 0) = lbl_802A9684;
    Field<const MotionRouteData*>(self, 4) = NULL;
    SelectMotionRoute(self, index);
    return self;
}
}

Wind::Manager::Manager() : Singleton<Wind::Manager, &gWind>(this)
#ifdef AWL_HOST
    // The diary includes interpolation state even before the first wind change.
    , speed(), direction()
#endif
{
    SetWindSwayMode(&plantWindSway, SwayPeriodic);
    SetWindSwayMode(&grassWindSway, SwaySpatial);
}

extern "C" {
ResidentLocationInfo* ConstructResidentLocationInfo(ResidentLocationInfo* self, s32 index) {
#ifdef AWL_HOST
    new (self) ResidentLocationInfo();
    self->location = &residentLocations[index];
#else
    Field<s32*>(self, 0) = lbl_802A8E9C;
    self->location = &lbl_802942A0[index];
#endif
    return self;
}

#ifndef AWL_HOST
MapSound* ConstructMapSound(MapSound* self) {
    Field<s32*>(self, 0x10) = lbl_802C54C0;
    self->prev = NULL;
    self->next = NULL;
    self->owner = NULL;
    self->value = self;
    Field<s32*>(self, 0x10) = lbl_802C54B4;
    self->fade.Reset();
    self->playback.Reset();
    ResetMapSound(self);
    return self;
}
#endif
}
