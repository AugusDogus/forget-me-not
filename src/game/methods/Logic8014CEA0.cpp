#include "game/SoundPlayback.h"

inline void SoundKey::Play() {
    switch (type) {
    case Effect:
        PlaySoundEffect(gSoundManager, id, NULL);
        break;
    case Sequence:
        PlaySoundSequence(gSoundManager, id, 0, NULL);
        break;
    case Disc:
        RequestDiscStreamByIndex(gSoundManager, id);
        break;
    }
}

inline void SoundKey::SetVolume(f32 volume) const {
    switch (type) {
    case Effect: {
        u16 soundId = id;
        SoundManager* sound = gSoundManager;
        SoundVoice* voice = NULL;
        SoundVoice* next;
        while ((voice = next = FindNextSoundEffectVoice(sound->voices, soundId, voice)) != NULL) {
            sndFXCtrl(next->handle, 7, static_cast<u8>(127.0f * volume));
        }
        break;
    }
    case Sequence: {
        SoundVoice* voice = FindNextSongSequence(gSoundManager->voices, id, NULL);
        if (voice) {
            sndSeqVolume(static_cast<u8>(127.0f * volume), 8, voice->handle, 0);
        }
        break;
    }
    case 3:
        break;
    case Disc: {
        DiscStream* stream = &gSoundManager->stream;
        if (stream) {
            SetDiscStreamVolume(stream, static_cast<u8>(127.0f * volume), 0);
        }
        break;
    }
    }
}

extern "C" bool IsSoundKeyPlaying(SoundKey*);

extern "C" void SetSoundKeyVolume(SoundKey* key, f32 volume) {
    if (0.0f == volume) {
        if (IsSoundKeyPlaying(key))
            key->Stop();
    } else {
        if (!IsSoundKeyPlaying(key))
            key->Play();
        key->SetVolume(volume);
    }
}

inline bool SoundKey::Playing() {
    SoundManager* sound = gSoundManager;
    switch (type) {
    case Effect:
        return FindNextSoundEffectVoice(sound->voices, id, NULL) != NULL;
    case Sequence:
        return FindNextSongSequence(sound->voices, id, NULL) != NULL;
    case Disc:
        return sound->stream.playing;
    }
    return false;
}

extern "C" bool IsSoundKeyPlaying(SoundKey* key) {
    return key->Playing();
}
