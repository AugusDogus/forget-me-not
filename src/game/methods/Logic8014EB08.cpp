#include "game/List.h"
#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#endif

extern "C" {
extern u8 mapSoundPool[0x24];
void FreeRingBufferSlot(void*, void*);
}

struct SoundTrackSetup : ListNode<SoundTrackSetup> {
    s32 type;
    u16 sound;
    f32 volume, step;
    s32 mode;
    s32 interval, variation;
    u8 flags;
    s32 region;
    u8 field38[0x10];
    s32 condition, period;
    s32 roomGroup, modifier, room;
    u8 field5C[0xC];

    struct Fade {
        f32 initial, target;
        s64 start;
        u32 duration;
    } fade, playback;

    bool firstUpdate;

    SoundTrackSetup();

    virtual ~SoundTrackSetup() {}

    void operator delete(void* p) {
        FreeRingBufferSlot(mapSoundPool, p);
    }

    void Select(u32 code) {
        type = code >> 16;
        sound = static_cast<u16>(code);
    }

    void SetInterval(s32 frames, s32 spread) {
        mode = 3;
        interval = frames;
        variation = spread;
    }
};

#ifdef AWL_HOST
typedef MapSoundListener MapSoundBank;
#else
struct MapSoundBank {
    u8 fields[0x1A0];
    SoundTrackSetup second;
};
#endif

extern "C" {
extern u32 mapRecordTrackCode;
void ResetMapSound(SoundTrackSetup*);
void AddRoomMapSound(MapSoundBank*, u32, s32);
void AddMapSoundCopy(MapSoundBank*, const SoundTrackSetup*);
#ifdef AWL_HOST
void AttachMapSound(MapSoundBank*, MapSound*);
#else
void AttachMapSound(MapSoundBank*, SoundTrackSetup*);
#endif

void PopulateMapSoundBank(MapSoundBank* self) {
    SoundTrackSetup track;
    AddRoomMapSound(self, 0x40003, 0x1A);
    AddRoomMapSound(self, 0x40004, 0x0E);
    AddRoomMapSound(self, 0x40005, 0x29);
    AddRoomMapSound(self, 0x40008, 0x23);
    AddRoomMapSound(self, 0x40009, 0x24);
    AddRoomMapSound(self, 0x4000A, 0x25);
    AddRoomMapSound(self, 0x40010, 0x10);
    AddRoomMapSound(self, 0x40015, 0x27);
    AddRoomMapSound(self, 0x40011, 0x11);

    ResetMapSound(&track);
    track.Select(mapRecordTrackCode);
    track.mode = 2;
    track.region = 0;
    track.roomGroup = 1;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x40000);
    track.region = 1;
    track.roomGroup = 2;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x40001);
    track.condition = 8;
    track.region = 7;
    track.roomGroup = 3;
    track.modifier = 1;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x40002);
    track.condition = 9;
    track.region = 7;
    track.roomGroup = 3;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.roomGroup = 4;
    track.modifier = 2;
    track.Select(0x40017);
    track.mode = 1;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x4000C);
    track.mode = 5;
    track.condition = 1;
    track.region = 10;
    track.roomGroup = 5;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x4000F);
    track.mode = 1;
    track.condition = 2;
    track.region = 10;
    track.roomGroup = 5;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x40016);
    track.roomGroup = 6;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x4000B);
    track.roomGroup = 7;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x40006);
    track.roomGroup = 8;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.region = 14;
    track.Select(0x100E1);
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.region = 15;
    track.Select(0x100B8);
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x20018);
    track.region = 0x10001;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x10100);
    track.region = 3;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x1012F);
    track.region = 4;
    track.SetInterval(120, 4);
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x20015);
    track.region = 5;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x1012E);
    track.SetInterval(120, 0);
    track.region = 6;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x1012D);
    track.region = 8;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x20016);
    track.region = 9;
    track.condition = 3;
    track.step = 1.0f / 150.0f;
    AddMapSoundCopy(self, &track);
    track.Select(0x20017);
    track.condition = 7;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.SetInterval(300, 5);
    track.mode = 4;
    track.Select(0x100BE);
    track.region = 11;
    track.condition = 4;
    track.period = 0;
    AddMapSoundCopy(self, &track);
    track.Select(0x100C0);
    track.condition = 5;
    AddMapSoundCopy(self, &track);
    track.Select(0x100BA);
    track.condition = 6;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.SetInterval(600, 10);
    track.mode = 4;
    track.Select(0x100BC);
    track.region = 12;
    track.period = 0;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.SetInterval(210, 3);
    track.mode = 4;
    track.Select(0x100BD);
    track.region = 13;
    track.condition = 4;
    track.period = 0;
    AddMapSoundCopy(self, &track);
    track.Select(0x100BF);
    track.condition = 5;
    AddMapSoundCopy(self, &track);
    track.Select(0x100B9);
    track.condition = 6;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.Select(0x100BB);
    track.SetInterval(360, 12);
    track.mode = 4;
    track.region = 5;
    track.period = 1;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.condition = 6;
    track.period = 2;
    track.region = 0x10000;
    track.Select(0x100B6);
    track.SetInterval(240, 8);
    track.mode = 4;
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.condition = 5;
    track.region = 0x10002;
    track.period = 4;
    track.step = 1.0f / 150.0f;
    track.Select(0x20014);
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.region = 0x10004;
    track.roomGroup = 10;
    track.Select(0x100FF);
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.region = 0x10005;
    track.roomGroup = 10;
    track.Select(0x100FE);
    AddMapSoundCopy(self, &track);

    ResetMapSound(&track);
    track.SetInterval(900, 30);
    track.region = 0x10005;
    track.roomGroup = 10;
    track.Select(0x10108);
    AddMapSoundCopy(self, &track);

#ifdef AWL_HOST
    MapSound& second = self->second;
    second.Reset();
    second.key.Select(0x40006);
#else
    SoundTrackSetup& second = self->second;
    ResetMapSound(&second);
    second.Select(0x40006);
#endif
    second.roomGroup = 11;
    AttachMapSound(self, &second);
}
}
