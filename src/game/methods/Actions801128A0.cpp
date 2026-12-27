#include "game/Dvd.h"
#include "game/Field.h"
#include "game/GameTime.h"
#include "game/Item.h"
#include "game/OrbitCamera.h"
#include "game/PackedArray.h"
#include "game/VectorMath.h"

struct SoundVoice {
    u8 data[0x18];
    u32 id;
};

struct SoundStudio;
struct SoundArchives;
struct SoundManager;
struct SoundGroup;

struct SoundSystem {
    u8 data[0x4C];
    SoundStudio* studio;
    SoundArchives* archives;
    SoundManager* manager;
};

extern "C" {
void ResetEventScene(u8*);
u32 GetPackedArrayValue(const PackedArray*, u32);
void UnsetGameTime(GameTime*);
bool TryOpenDialogueWindow(u8*, s32, s32, u32, s32, s32, u8, void (*)(u32));
void SetMusicAndEffectsVolume(SoundStudio*, s32, s32);
void SetSoundGroupVolume(SoundStudio*, u8, u8, s32);
s32 PushSoundArchiveGroup(SoundArchives*, u16, void*);
u16 PopSoundArchiveGroup(SoundArchives*);
int FormatSoundArchivePath(SoundArchives*, u16, char*);
SoundGroup* FindLoadedSoundGroup(SoundArchives*, u16);
u8 ReleaseSoundEffectVoice(SoundVoice*);
SoundVoice* FindEffectVoiceById(SoundManager*, u32);
SoundVoice* FindSequenceVoiceById(SoundManager*, u32);
SoundGroup* FindStreamGroupById(SoundManager*, u32);
u32 sndFXCheck(u32);
u8 sndSeqGetValid(u32);

void ResetManagedEventScript(u8* manager) {
    ResetEventScene(manager + 0x60);
}

f32 GetEventStepPerFrame(f32 perSecond) {
    return perSecond / 30.0f;
}

u8 TestGreetingAndLinkFlag(const void* flags, u32 index) {
    return GetPackedArrayValue(&Field<PackedArray>(flags, 0x31C), index) != 0;
}

u8 IsEventCompleted(const void* flags, u32 index) {
    return GetPackedArrayValue(&Field<PackedArray>(flags, 0x2C), index) != 0;
}

u8 TestActiveEventFlag(const void* flags, u32 index) {
    return GetPackedArrayValue(&Field<PackedArray>(flags, 0xC4), index) != 0;
}

Vec* CopyEventVector(Vec* dst, Vec* src) {
    CopyVector(dst, src);
    return dst;
}

void SetSavedCatId(void* save, s32 id) {
    Field<s32>(save, 0x29A64) = id;
}

void SetSavedDogId(void* save, s32 id) {
    Field<s32>(save, 0x29A60) = id;
}

void SetCalfFeedPending(void* save, s8 pending) {
    Field<s8>(save, 0x299B0) = pending;
}

void SetCalfAreaActive(void* save, s8 active) {
    Field<s8>(save, 0x299AF) = active;
}

// The event price calculations read ItemInfo::price as unsigned.
s32 GetDialogueItemPrice(const ItemInfo** item) {
    return Field<u16>(*item, 0xC) * 5;
}

s32 GetEventItemPrice(const ItemInfo** item) {
    return Field<u16>(*item, 0xC) * 10;
}

bool TestEventItemGroup(const ItemInfo** item, s32 bit) {
    return ((*item)->group & static_cast<u8>(1u << bit)) != 0;
}

s32 IsResidentAction27Active(const void* state) {
    return (Field<u32>(state, 0x580) >> 31) ^ 1;
}

s32 IsResidentAction22Active(const void* state) {
    return (Field<u32>(state, 0x57C) >> 31) ^ 1;
}

u8 TestEventRoomObjectFlag(const void* object, u32 index) {
    return GetPackedArrayValue(&Field<PackedArray>(object, 0xD8), index) != 0;
}

f32* SwapEventBounds(f32* lower, f32* upper) {
    f32 value = *lower;
    *lower = *upper;
    *upper = value;
    return lower;
}

void SetEventSoundGroupVolume(SoundSystem* sound, s32 group, u8 volume, s32 durationMs) {
    SetSoundGroupVolume(sound->studio, group, volume, durationMs);
}

void SetEventMasterVolume(SoundSystem* sound, s32 volume, s32 durationMs) {
    SetMusicAndEffectsVolume(sound->studio, volume, durationMs);
}

SoundGroup* FindEventStreamGroup(SoundSystem* sound, u32 id) {
    return FindStreamGroupById(sound->manager, id);
}

SoundVoice* FindEventSoundSequence(SoundSystem* sound, u32 id) {
    return FindSequenceVoiceById(sound->manager, id);
}

SoundVoice* FindEventSoundEffect(SoundSystem* sound, u32 id) {
    return FindEffectVoiceById(sound->manager, id);
}

s32 LoadEventSoundGroup(SoundSystem* sound, u16 id, void* memory) {
    return PushSoundArchiveGroup(sound->archives, id, memory);
}

void GetEventSoundGroupPath(SoundSystem* sound, u16 id, char* path) {
    FormatSoundArchivePath(sound->archives, id, path);
}

void PopEventSoundGroup(SoundSystem* sound) {
    PopSoundArchiveGroup(sound->archives);
}

bool IsEventSoundGroupLoaded(SoundSystem* sound, u16 id) {
    return FindLoadedSoundGroup(sound->archives, id) != NULL;
}

u8 IsEventSequenceValid(SoundVoice* voice) {
    return sndSeqGetValid(voice->id);
}

bool IsEventEffectPlaying(SoundVoice* voice) {
    return sndFXCheck(voice->id) != -1U;
}

u8 StopEventSoundEffect(SoundVoice* voice) {
    return ReleaseSoundEffectVoice(voice);
}

s32 ReadEventDvdFile(DvdFile* file, void* buffer) {
    return file->Read(buffer, file->Size(), 0);
}

void AdjustEventCameraDistance(OrbitCamera* camera, f32 delta) {
    SetOrbitCameraDistance(camera, camera->distance + delta);
}

void SetEventCameraOffset(OrbitCamera* camera, Vec* offset) {
    CopyVector(&camera->offset, offset);
}

void SetEventCameraEye(OrbitCamera* camera, Vec* eye) {
    CopyVector(&camera->eye, eye);
    RecomputeCameraOrbit(*camera);
}

bool StartEventMessage(u8* dialogue, s32 group, u32 index, s32 speaker, void (*callback)(u32)) {
    return TryOpenDialogueWindow(dialogue, 0, group, index, speaker, 0x70, 0, callback);
}

void ClearBirdEggTimer(void* bird) {
    UnsetGameTime(&Field<GameTime>(bird, 0xA0));
}
}
