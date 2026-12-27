#include "game/Field.h"
#include "game/SoundPlayback.h"

extern "C" void ResetMapSoundPlayback(MapSound* sound) {
    sound->playing = false;
    sound->elapsed = 0;
    sound->delay = 0;
    Field<SoundFade>(sound, 0x80).Reset();
    sound->firstUpdate = true;
    Field<SoundFade>(sound, 0x68).Reset();
}
