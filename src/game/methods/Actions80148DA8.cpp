#include "game/Field.h"
#include "game/Task.h"
#include "game/VectorMath.h"
#include "game/Wind.h"

struct MotionRoute {
    s32 count;
    const Vec* points;
};

struct WindTask;
struct AnimalFilter;

struct AnimalDistance {
    s32 actor;
    f32 squared;
};

struct DistanceList {
    virtual ~DistanceList();
    u32 count;
    AnimalDistance entries[8];
};

struct EventTrack;

struct AnimationPlayer {
    EventTrack* track;
    f32 current;
    f32 previous;
    Vec* position;
    Vec* direction;
    void* model;
};

struct SoundTrack : ListNode<SoundTrack> {
    s32 type;
    u16 sound;
    f32 volume, step;
    s32 mode;
    s32 interval, variation;
    u8 flags;
    s32 region;
    Vec center;
    f32 radius;
    s32 condition, period;
    s32 roomGroup, modifier, room;
};

struct MapSoundListener {
    u8 data[0x240];
    Vec listener;
};

struct MapWorld;
struct SoundSystem;

extern "C" {
u32 GetMapGroundFlags(MapWorld*, const Vec*);
s32 PlaySoundEffect(SoundSystem*, s32, s32);
void SetWindSpeedLevel(Wind::Speed*, s32);
void SetWindDirection(Wind::Direction*, s32);
void SortAnimalDistanceRange(DistanceList*, u32, u32, bool);
SoundTrack* ResetMapSoundPlayback(SoundTrack*);
void RegisterDrawTask(DrawQueue*, DrawTask*, u32);
extern SoundSystem* gSoundManager;
extern MapWorld* gMapWorldAlias;
extern TaskManager* gTasksAlias;

u16 GetTargetActionSetIndex(const void* self) {
    const u16* index = Field<const u16*>(self, 4);
    if (index) {
        return *index;
    }
    return 0;
}

s32 GetMotionRoutePointCount(const void* self) {
    const MotionRoute* route = Field<const MotionRoute*>(self, 4);
    if (route) {
        return route->count;
    }
    return 0;
}

const Vec* GetMotionRoutePoints(const void* self) {
    const MotionRoute* route = Field<const MotionRoute*>(self, 4);
    if (route) {
        return route->points;
    }
    return NULL;
}

AnimalDistance* ConstructAnimalDistance(AnimalDistance* entry) {
    entry->actor = -1;
    entry->squared = 0.0f;
    return entry;
}

void SortAnimalDistances(DistanceList* list, bool descending) {
    if (list->count > 1) {
        SortAnimalDistanceRange(list, 0, list->count - 1, descending);
    }
}

bool MatchesDucklingLocation(AnimalFilter*, s32 kind) {
    return kind == 4;
}

bool MatchesDuckLocation(AnimalFilter*, s32 kind) {
    return kind == 3;
}

bool MatchesChickLocation(AnimalFilter*, s32 kind) {
    return kind == 2;
}

bool MatchesHorseLocation(AnimalFilter*, s32 kind) {
    return kind == 27;
}

bool MatchesSheepLocation(AnimalFilter*, s32 kind) {
    return kind == 24;
}

AnimationPlayer* SetAnimationEventTrack(AnimationPlayer* player, EventTrack* track) {
    if (track != player->track) {
        player->track = track;
        player->current = 0.0f;
        player->previous = 0.0f;
    }
    return player;
}

AnimationPlayer* SetAnimationEventTime(AnimationPlayer* player, f32 time) {
    if (player->track != NULL) {
        player->previous = player->current;
        player->current = time;
    }
    return player;
}

s32 PlayGroundStepVariant(AnimationPlayer* player, u8 variant) {
    u32 flags = GetMapGroundFlags(gMapWorldAlias, player->position);
    s32 effect;
    if (flags & 1) {
        effect = variant != 0 ? 0x11E : 0x121;
    } else if (flags & 2) {
        effect = 0x124;
    } else if (flags & 4) {
        effect = variant != 0 ? 0x11F : 0x122;
    } else if (flags & 8) {
        effect = variant != 0 ? 0x11F : 0x122;
    } else if (flags & 0x10) {
        effect = variant != 0 ? 0x11F : 0x122;
    } else if (flags & 0x20) {
        effect = variant != 0 ? 0x11F : 0x122;
    } else if (flags & 0x40) {
        effect = 0x129;
    } else {
        effect = 0xFFFF;
    }
    return PlaySoundEffect(gSoundManager, effect, 0);
}

#ifndef AWL_HOST
MapSoundListener* SetMapSoundListenerPosition(MapSoundListener* self, Vec* position) {
    CopyVector(&self->listener, position);
    return self;
}
#endif

void ResetMapSound(SoundTrack* track) {
    track->type = 0;
    track->mode = 1;
    track->volume = 0.0f;
    track->step = 1.0f;
    track->region = 0x20000;
    track->condition = 12;
    track->period = 6;
    track->roomGroup = 0;
    track->modifier = 0;
    track->room = 0;
    ResetMapSoundPlayback(track);
}

s32 ScheduleTerrainPartDraw(Task* part, u32) {
    DrawTask* draw = part;
    DrawQueue& queue = *gTasksAlias;
    RegisterDrawTask(&queue, draw, 0x2001);
    return 0;
}
}

void Wind::Manager::SetSpeed(int level) {
    SetWindSpeedLevel(&speed, level);
}

void Wind::Manager::SetDirection(int value) {
    SetWindDirection(&direction, value);
}

extern "C" s32 BeginWindTaskUpdate(WindTask*, u32) {
    UpdateWindEffects(Wind::Manager::Instance());
    return 0;
}
