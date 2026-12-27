#include "game/MapWorld.h"
#include "game/SoundPlayback.h"

typedef ListNode<MapSound> TrackLink;
typedef IntrusiveList<MapSound> TrackList;

extern "C" {
void DetachMapSoundNode(TrackLink*);
void AppendMapSoundNode(TrackList*, TrackLink*);
void SetMapSoundListenerRoom(MapSoundListener*, s32);
void DetachMapSound(MapSoundListener*, MapSound*);

#ifdef AWL_HOST
MapSoundListener* SetMapSoundListenerPosition(MapSoundListener* self, Vec* position) {
    self->listener = *position;
    return self;
}
#endif

void SetMapSoundRoom(MapSoundListener* self, s32 room) {
    SetMapSoundListenerRoom(self, room);
    TrackLink* end = &self->sounds.tail;
    MapSound* track;
    for (TrackLink* link = self->sounds.head.next; link != end; link = link->next) {
        track = link->value;
        track->fade.Set(GetMapSoundRoomVolume(track, room), 0);
    }
}

void FadeMapSoundsToRoom(MapSoundListener* self, s32 room) {
    SetMapSoundListenerRoom(self, room);
    TrackLink* end = &self->sounds.tail;
    TrackLink* link = self->sounds.head.next;
    MapSound* track;
    MapSound* stream = NULL;
    for (TrackLink* it = link; it != end; it = it->next) {
        MapSound* candidate = it->value;
        if (candidate->key.type == SoundKey::Disc && candidate->playing) {
            stream = candidate;
            break;
        }
    }
    for (; link != end; link = link->next) {
        track = link->value;
        f32 volume;
        if (track->key.type == SoundKey::Disc) {
            if (stream && track != stream) {
                volume = 0.0f;
            } else {
                volume = GetMapSoundRoomVolume(track, room);
            }
        } else {
            volume = GetMapSoundRoomVolume(track, room);
        }
        track->fade.Set(volume, 800);
    }
}

void SetMapSoundListenerRoom(MapSoundListener* self, s32 room) {
    enum { Outside = 1 };
    self->room = room;
    if (room != Outside) {
        const Vec& position = gMapWorld->ListenerPosition(room);
        self->listener.x = position.x;
        self->listener.y = position.y;
        self->listener.z = position.z;
    }
}

void FadeMapSoundVolume(MapSoundListener* self, f32 volume, f32 seconds) {
    self->volume.initial = self->volume.Value();
    self->volume.target = volume;
    self->volume.start = NowMilliseconds();
    self->volume.duration = static_cast<u32>(1000.0f * seconds);
}

void AttachMapSound(MapSoundListener* self, MapSound* track) {
    DetachMapSound(self, track);
    track->fade.Set(GetMapSoundRoomVolume(track, self->room), 0);
    AppendMapSoundNode(&self->sounds, track);
}

void DetachMapSound(MapSoundListener*, MapSound* track) {
    if (track->playing) {
        track->StopPlayback();
    }
    DetachMapSoundNode(track);
}
}
