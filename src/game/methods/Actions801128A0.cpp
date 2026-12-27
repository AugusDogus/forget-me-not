#include "game/Dvd.h"
#include "game/Field.h"
#include "game/GameTime.h"
#include "game/Item.h"
#include "game/OrbitCamera.h"
#include "game/PackedArray.h"
#include "game/VectorMath.h"
#ifdef AWL_HOST
#include "game/BirdRecord.h"
#include "game/EventInterpreter.h"
#include "game/RoomObjects.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/SoundVoiceLayout.h"
#endif

struct SoundVoice {
#ifdef AWL_HOST
    u8 data[SoundVoiceLayout::Id];
#else
    u8 data[0x18];
#endif
    u32 id;
};

struct SoundStudio;
struct SoundArchives;
struct SoundManager;
struct SoundGroup;

struct SoundSystem {
#ifdef AWL_HOST
    u8 data[sizeof(Task)];
#else
    u8 data[0x4C];
#endif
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

#ifdef AWL_HOST
void ResetManagedEventScript(EventManager* manager) {
    manager->script.Reset();
}
#else
void ResetManagedEventScript(u8* manager) {
    ResetEventScene(manager + 0x60);
}
#endif

f32 GetEventStepPerFrame(f32 perSecond) {
    return perSecond / 30.0f;
}

#ifdef AWL_HOST
u8 TestGreetingAndLinkFlag(const EventFlags* flags, u32 index) { return flags->greetings.Test(index); }
u8 IsEventCompleted(const EventFlags* flags, u32 index) { return flags->completed.Test(index); }
u8 TestActiveEventFlag(const EventFlags* flags, u32 index) { return flags->active.Test(index); }
#else
u8 TestGreetingAndLinkFlag(const void* flags, u32 index) {
    return GetPackedArrayValue(&Field<PackedArray>(flags, 0x31C), index) != 0;
}

u8 IsEventCompleted(const void* flags, u32 index) {
    return GetPackedArrayValue(&Field<PackedArray>(flags, 0x2C), index) != 0;
}

u8 TestActiveEventFlag(const void* flags, u32 index) {
    return GetPackedArrayValue(&Field<PackedArray>(flags, 0xC4), index) != 0;
}
#endif

Vec* CopyEventVector(Vec* dst, Vec* src) {
    CopyVector(dst, src);
    return dst;
}

#ifdef AWL_HOST
void SetSavedCatId(SaveGame* save, s32 id) { save->catId = id; }
void SetSavedDogId(SaveGame* save, s32 id) { save->dogId = id; }
void SetCalfFeedPending(SaveGame* save, s8 pending) { save->calfFeedPending = pending != 0; }
void SetCalfAreaActive(SaveGame* save, s8 active) { save->calfAreaActive = active != 0; }
#else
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
#endif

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

#ifdef AWL_HOST
s32 IsResidentAction27Active(const RuntimeState* state) { return state->field580 >= 0; }
s32 IsResidentAction22Active(const RuntimeState* state) { return state->field57C >= 0; }
u8 TestEventRoomObjectFlag(const RoomPiece* object, u32 index) { return object->flags.Get(index) != 0; }
#else
s32 IsResidentAction27Active(const void* state) {
    return (Field<u32>(state, 0x580) >> 31) ^ 1;
}

s32 IsResidentAction22Active(const void* state) {
    return (Field<u32>(state, 0x57C) >> 31) ^ 1;
}

u8 TestEventRoomObjectFlag(const void* object, u32 index) {
    return GetPackedArrayValue(&Field<PackedArray>(object, 0xD8), index) != 0;
}
#endif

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
#ifdef AWL_HOST
    return file->ReadArchive(buffer, "event sound archive");
#else
    return file->Read(buffer, file->Size(), 0);
#endif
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

#ifdef AWL_HOST
void ClearBirdEggTimer(BirdData* bird) { UnsetGameTime(&bird->incubationTimer); }
#else
void ClearBirdEggTimer(void* bird) {
    UnsetGameTime(&Field<GameTime>(bird, 0xA0));
}
#endif
}
