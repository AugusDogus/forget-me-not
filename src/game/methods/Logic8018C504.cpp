#include "game/Field.h"
#include "game/SoundVoiceLayout.h"

struct SoundVector {
    f32 x, y, z;
};

struct SoundListener {
    u8 listener[0x90];
    SoundVector* position;
    SoundVector* direction;
    SoundVector* heading;
    SoundVector* up;
    u8 active;
};

extern "C" {
extern SoundVector unitZ;
extern SoundVector origin;
extern SoundVector axisUp;
u32 sndAddEmitterEx(void*, SoundVector*, SoundVector*, f32, f32, u32, u16, u16, u8, u8, void*);
u8 sndAddListenerEx(SoundListener*, SoundVector*, SoundVector*, SoundVector*, SoundVector*, f32,
                    f32, f32, f32, u32, u8, void*);
u8 sndUpdateListener(SoundListener*, SoundVector*, SoundVector*, SoundVector*, SoundVector*, u8,
                     void*);
void RemoveSoundListener(SoundListener*);

bool StartSoundEmitter(void* self, SoundVector* position, u8 maxVolume, u8 minVolume, f32 distance) {
    using namespace SoundVoiceLayout;
    if (Field<u32>(self, Id) != -1U) {
        return 0;
    }
    u32 voice = sndAddEmitterEx(NULL, position, &origin, distance, 0.0f, 0, Field<u16>(self, Effect),
                                0, maxVolume, minVolume, NULL);
    Field<u32>(self, Id) = voice;
    *Field<u32*>(self, Output) = voice;
    return Field<u32>(self, Id) != -1U;
}

void ResetSoundListener(SoundListener* self) {
    self->position = &origin;
    self->direction = &origin;
    self->heading = &unitZ;
    self->up = &axisUp;
    RemoveSoundListener(self);
    self->active = 1;
    sndAddListenerEx(self, self->position, self->direction, self->heading, self->up, 10.0f, 10.0f,
                     0.0f, 0.0f, 0, 127, NULL);
}

u8 UpdateSoundListener(SoundListener* self) {
    if (self->active == 0) {
        return 0;
    }
    return sndUpdateListener(self, self->position, self->direction, self->heading, self->up, 127,
                             NULL);
}
}
