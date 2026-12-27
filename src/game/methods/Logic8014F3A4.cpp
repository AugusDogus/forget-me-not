#include "game/DayTimer.h"
#include "game/MapWorld.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#include "game/SoundPlayback.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
#include "game/RecordPlayer.h"
#include "game/SaveGame.h"
#else
struct TrackSelection {
    u32 field00;
    s32 index;
    bool enabled;
};

struct ListenerLocations {
    u8 fields[0x29C78];
    Vec positions[65];
};
#endif

inline void SoundLevel::Set(f32 amount) {
    value = amount;
    if (value < minimum) {
        value = minimum;
    } else if (maximum < value) {
        value = maximum;
    }
}

inline void SoundLevel::Add(f32 amount) {
    if (amount < 0.0f) {
        if (minimum - amount <= value) {
            value += amount;
        } else {
            value = minimum;
        }
    } else {
        if (amount <= maximum - value) {
            value += amount;
        } else {
            value = maximum;
        }
    }
}

inline void SoundLevel::Subtract(f32 amount) {
    if (amount < 0.0f) {
        if (value <= maximum - amount) {
            value -= amount;
        } else {
            value = maximum;
        }
    } else {
        if (amount <= value - minimum) {
            value -= amount;
        } else {
            value = minimum;
        }
    }
}

extern "C" {
#ifdef AWL_HOST
u16 GetSelectedRecordSong(const RecordPlayer*);
#else
extern TrackSelection** gRecordPlayer;
extern ListenerLocations* gSaveGame;
u16 GetSelectedRecordSong(TrackSelection**);
#endif
extern u32 lbl_803487E8, lbl_803487EC;
extern f32 lbl_803487F0, lbl_803487F4, lbl_803487F8, lbl_803487FC;
MapSound* FindMapSoundByRegion(MapSoundListener*, s32);
void AttachMapSound(MapSoundListener*, MapSound*);
void DetachMapSound(MapSoundListener*, MapSound*);
bool CheckMapSoundCondition(MapSoundListener*, s32);
bool CheckMapSoundPeriod(MapSoundListener*, s32);
f32 InterpolateRangeValue(f32, f32, f32, f32, f32);
void ResolveMapSoundArea(MapSoundListener*, AreaResult*, const MapSound*, Vec*);
void UpdateMapSoundPlayback(MapSound*, AreaResult*, s32, f32);

static inline void ReplaceTrack(MapSound* track, u32 code) {
    if (track->playing) {
        track->StopPlayback();
    }
    track->key.type = code >> 16;
    track->key.id = static_cast<u16>(code);
}

void UpdateMapSoundListener(MapSoundListener* self) {
    if (!self->enabled) {
        return;
    }
    f32 volume = self->volume.Value();
    if (!self->playing && 0.0f == self->volume.Value()) {
        return;
    }
    if (self->playing && 0.0f == volume) {
        self->playing = false;
    } else {
        self->playing = true;
    }
    u32 minimum;
    MapSound* track;
    ListNode<MapSound>* end;
    ListNode<MapSound>* link;
    Vec* listener = &self->listener;
#ifdef AWL_HOST
    u16 sound = GetSelectedRecordSong(gRecordPlayer);
    bool selected = gRecordPlayer->selection->enabled && sound != 0xFFFF;
#else
    TrackSelection** selection = gRecordPlayer;
    u16 sound = GetSelectedRecordSong(selection);
    bool selected = (*selection)->enabled && sound != 0xFFFF;
#endif
    u32 code = selected ? (SoundKey::Sequence << 16) | sound : 0;
    if (mapRecordTrackCode != code) {
        mapRecordTrackCode = code;
        MapSound* selectedTrack = FindMapSoundByRegion(self, 0);
        if (selectedTrack) {
            ReplaceTrack(selectedTrack, code);
        }
    }

    bool special = roomActors->Check20_12();
    if (lbl_80349444 != special) {
        lbl_80349444 = special;
        if (special) {
            minimum = lbl_803487E8;
            u32 choice = minimum + NextRandom() % (lbl_803487EC - minimum + 1);
            u32 stream = choice == 0 ? 0x40012 : 0x40013;
            Vec position = gSaveGame->positions[20];
            MapSound& event = self->special;
            event.Reset();
            event.key.Select(stream);
            event.category = MapSound::Positional;
            CopyVector(&event.position, &position);
            event.radius = 10.0f;
            AttachMapSound(self, &event);
        } else {
            DetachMapSound(self, &self->special);
        }
    }

    s32 seconds = gDayTimer->Seconds();
    if (CheckMapSoundCondition(self, 8)) {
        if (seconds < 64499.996f) {
            daytimeMapVolume.Set(lbl_803487F0);
        } else {
            daytimeMapVolume.Set(InterpolateRangeValue(1.0f, 0.0f, 64499.996f, 64800.0f, seconds));
        }
    } else {
        daytimeMapVolume.Set(lbl_803487F4);
    }

    if (CheckMapSoundCondition(self, 0)) {
        residentMapSoundAttenuation.Add(lbl_803487F8);
    } else {
        residentMapSoundAttenuation.Subtract(lbl_803487FC);
    }

    for (s32 i = 0; i < 16; ++i) {
        gMapWorld->SoundLevel(listener, i, &self->levels[i]);
    }
    end = &self->sounds.tail;
    for (link = self->sounds.head.next; link != end; link = link->next) {
        track = link->value;
        AreaResult level;
        ResolveMapSoundArea(self, &level, track, listener);
        bool audible = CheckMapSoundCondition(self, track->condition) && CheckMapSoundPeriod(self, track->period);
        UpdateMapSoundPlayback(track, &level, self->room, audible ? volume : 0.0f);
        if (!self->playing) {
            track->firstUpdate = true;
        }
    }
}
}
