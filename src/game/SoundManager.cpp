#include "dolphin/thread.h"
#include "game/Dvd.h"
#include "game/Frame.h"
#include "game/Memory.h"
#include "game/ResourceArchive.h"
#ifdef AWL_HOST
#include "game/SoundStream.h"
#endif
#include "game/Task.h"

extern "C" {
s64 OSGetTime();
BOOL DVDCancelStreamAsync(DVDCommandBlock*, DVDCBCallback);
BOOL DVDGetStreamErrorStatusAsync(DVDCommandBlock*, DVDCBCallback);
BOOL DVDPrepareStreamAsync(DVDFileInfo*, u32, u32, DVDCallback);
u8 AIGetStreamVolLeft();
u8 AIGetStreamVolRight();
void AISetStreamVolLeft(u8);
void AISetStreamVolRight(u8);
void OnDiscStreamPrepared(s32, DVDFileInfo*);
void OnDiscStreamStatus(s32, DVDCommandBlock*);
}

static char soundDirectory[] = "sound";
#ifdef AWL_HOST
static const vu32* const busClock = &__OSBusClock;
#else
static const vu32* const busClock = reinterpret_cast<const vu32*>(0x800000F8);
#endif

static inline s64 Milliseconds() {
    return OSGetTime() / ((*busClock >> 2) / 1000);
}

struct VolumeFade {
    s64 started;
    u16 duration;
    u8 target;
    u8 initial;

    bool Finished() const {
        return Milliseconds() - started > duration;
    }
};

struct PendingStream {
    bool requested;
    const char* first;
    u32 firstLength;
    u32 firstOffset;
    const char* second;
    u32 secondLength;
    u32 secondOffset;
};

struct DiscStream;

extern "C" {
PendingStream pendingDiscStream;
VolumeFade* InitVolumeFade(VolumeFade*, u8);
void StartVolumeFade(VolumeFade*, u8, u16);
u8 GetFadedVolume(VolumeFade*);
bool RequestDiscStreamPlayback(DiscStream*, const char*, u32, u32, const char*, u32, u32);
bool CancelDiscStreamPlayback(DiscStream*);
void SetDiscStreamVolume(DiscStream*, u8, u16);
}

struct DiscStream {
    DVDFileInfo files[2];
    DVDCommandBlock status;
    DVDCommandBlock cancel;
    u32 nextPoll;
    bool playing;
    VolumeFade left;
    VolumeFade right;

    DiscStream() : nextPoll(0), playing(false) {
        InitVolumeFade(&left, 0);
        InitVolumeFade(&right, 0);
        pendingDiscStream.requested = false;
        status.userData = this;
        cancel.userData = this;
        DVDFileInfo* streams = files;
        for (u32 i = 0; i < 2; ++i) {
            streams[i].cb.userData = this;
        }
        Update();
    }

    ~DiscStream() {
        Stop();
    }

    void Update() {
        DiscStream* stream = this;
        u8 leftLevel = GetFadedVolume(&stream->left);
        if (leftLevel != AIGetStreamVolLeft()) {
            AISetStreamVolLeft(leftLevel);
        }
        u8 rightLevel = GetFadedVolume(&stream->right);
        if (rightLevel != AIGetStreamVolRight()) {
            AISetStreamVolRight(rightLevel);
        }

        PendingStream& pending = pendingDiscStream;
        if (!playing && pending.requested) {
            RequestDiscStreamPlayback(this, pending.first, pending.firstLength, pending.firstOffset,
                        pending.second, pending.secondLength, pending.secondOffset);
        }
        if (playing && nextPoll <= GetFrameTime() &&
            DVDGetCommandBlockStatus(&status) == DVD_STATE_END) {
            DVDGetStreamErrorStatusAsync(&status, OnDiscStreamStatus);
            nextPoll += 1000;
        }
    }

    void SetVolume(u8 volume, u16 duration) {
        StartVolumeFade(&left, volume, duration);
        StartVolumeFade(&right, volume, duration);
        Update();
    }

    bool Stop() {
        SetVolume(0, 0);
        if (DVDGetCommandBlockStatus(&cancel) != DVD_STATE_END) {
            return true;
        }
        pendingDiscStream.requested = false;
        return DVDCancelStreamAsync(&cancel, NULL) != 0;
    }
};

extern "C" bool RequestDiscStreamPlayback(DiscStream* self, const char* first, u32 firstLength, u32 firstOffset,
                            const char* second, u32 secondLength, u32 secondOffset) {
    BOOL interrupts;
    bool success = false;
    PendingStream& pending = pendingDiscStream;
    pending.requested = true;
    pending.first = first;
    pending.firstLength = firstLength;
    pending.firstOffset = firstOffset;
    pending.second = second;
    pending.secondLength = secondLength;
    pending.secondOffset = secondOffset;
    if (!first) {
        return false;
    }
    if (self->playing) {
        return false;
    }

    interrupts = OSDisableInterrupts();
    DVDChangeDir(soundDirectory);
    const char* names[2] = {NULL, NULL};
    names[0] = first;
    names[1] = second;
    for (u32 i = 0; i < 2; ++i) {
        if (names[i]) {
            if (DVDGetCommandBlockStatus(&self->files[i].cb) != DVD_STATE_END ||
                !DVDOpen(names[i], &self->files[i])) {
                goto done;
            }
        }
    }

    if (!DVDPrepareStreamAsync(&self->files[0], firstLength, firstOffset, OnDiscStreamPrepared)) {
        goto done;
    }
    self->playing = true;
    if (second && !DVDPrepareStreamAsync(&self->files[1], secondLength, secondOffset, NULL)) {
        CancelDiscStreamPlayback(self);
        goto done;
    }
    success = true;
done:
    LeaveDvdDirectory(soundDirectory);
    OSRestoreInterrupts(interrupts);
    return success;
}

extern "C" bool CancelDiscStreamPlayback(DiscStream* stream) {
    SetDiscStreamVolume(stream, 0, 0);
    if (DVDGetCommandBlockStatus(&stream->cancel) != DVD_STATE_END) {
        return true;
    }
    pendingDiscStream.requested = false;
    return DVDCancelStreamAsync(&stream->cancel, NULL) != 0;
}

extern "C" void SetDiscStreamVolume(DiscStream* self, u8 volume, u16 duration) {
    self->SetVolume(volume, duration);
}

extern "C" bool IsDiscStreamVolumeFading(const DiscStream* self) {
    bool active = true;
    if (self->left.Finished() && self->right.Finished()) {
        active = false;
    }
    return active;
}

struct SoundStudio {
    u8 state[0x3E8];

    SoundStudio(u32 aramSize);
    ~SoundStudio();
};

struct SoundGroup;
struct SoundBank;
struct BankInfo;

struct SoundArchives {
    IntrusiveList<SoundBank> banks;
    IntrusiveList<SoundGroup> groups;
    BankInfo* entries;

    SoundArchives();
    ~SoundArchives();
};

#ifdef AWL_HOST
struct SoundControlManager;
typedef SoundControlManager SoundControl;
extern "C" SoundControl* AwlCreateSoundControl(const char*, int);
extern "C" void AwlDestroySoundControl(SoundControl*);
#else
struct SoundControl {
    u8 state[0x128];

    SoundControl();
    ~SoundControl();
};
#endif

struct SoundManager;
extern SoundManager* gSoundManager;

struct SoundManager : Task, Singleton<SoundManager, &gSoundManager> {
    SoundStudio* studio;
    SoundArchives* archives;
    SoundControl* voices;
    ResourceArchive archive;
    DiscStream stream;

    SoundManager();
    virtual ~SoundManager();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);
};

extern "C" {
u32 ARInit(u32*, u32);
void ARQInit();
void AIInit(void*);
void AISetStreamSampleRate(u32);
bool SetStudioReverb(SoundStudio*, u8, s32, f32, f32, f32, f32, f32, f32);
void SetSoundGroupVolume(SoundStudio*, u8, u8, u16);
extern BankInfo lbl_802544A0[];
void AssignSoundEffectVolumeGroups();
void OnSoundManagerShutdown(SoundManager*);
void ReapFinishedSounds(SoundControl*);
}

SoundManager::SoundManager() : Singleton<SoundManager, &gSoundManager>(this) {
    ARInit(NULL, 0);
    ARQInit();
    AIInit(NULL);
    studio = new ("SoundManager.cpp", 418) SoundStudio(0xA00000);
    archives = new ("SoundManager.cpp", 419) SoundArchives();
#ifdef AWL_HOST
    voices = AwlCreateSoundControl("SoundManager.cpp", 420);
#else
    voices = new ("SoundManager.cpp", 420) SoundControl();
#endif
    SetStudioReverb(studio, 0, 0, 1.5f, 0.0f, 0.5f, 0.5f, 0.0f, 0.8f);
    for (s32 i = 0; i < 5; ++i) {
        SetSoundGroupVolume(studio, (u8)i, 127, 0);
    }
    archives->entries = lbl_802544A0;
    gTasks->Register(this, 3);
    AISetStreamSampleRate(1);
    AssignSoundEffectVolumeGroups();
}

SoundManager::~SoundManager() {
    OnSoundManagerShutdown(this);
#ifdef AWL_HOST
    AwlDestroySoundControl(voices);
#else
    delete voices;
#endif
    delete archives;
    delete studio;
}

#ifdef AWL_HOST
extern "C" {
u8* ConstructSoundStudio(u8*, u32);
SoundStudio* DestroySoundStudio(SoundStudio*, s16);
s32 UpdateSoundManagerListener(SoundManager*);

SoundManager* AwlCreateSoundManager(const char* source, int line) {
    return new (source, line) SoundManager;
}

void* AwlGetSoundArchives(void* manager) {
    return static_cast<SoundManager*>(manager)->archives;
}

void* AwlGetSoundStudio(void* manager) {
    return static_cast<SoundManager*>(manager)->studio;
}

bool IsEventDiscStreamPlaying(const SoundManager* manager) { return manager->stream.playing; }

DiscStream* GetEventDiscStream(SoundManager* manager) { return &manager->stream; }
}

SoundStudio::SoundStudio(u32 aramSize) { ConstructSoundStudio(state, aramSize); }
SoundStudio::~SoundStudio() { DestroySoundStudio(this, 0); }

// Let the host compiler emit the adjusting thunk for the UpdateTask base.
s32 SoundManager::LateUpdate(u32) { return UpdateSoundManagerListener(this); }
#endif

s32 SoundManager::BeginUpdate(u32 events) {
    ReapFinishedSounds(voices);
    stream.Update();
    gTasks->UpdateQueue::Register(this, 4);
    return 0;
}

struct SequenceInfo {
    u16 sequence;
    u16 group;
#ifdef AWL_HOST
    u32 bytes;
#endif
    void* data;
};

struct ChannelLevel {
    u8 channel;
    u8 level;
};

struct SequenceVoice {
    u8 link[sizeof(ListNode<void>)];
    u16 group;
    u16 sequence;
    u32 id;
    u32* output;
    void* data;
    u32 flags;
    u32 start;
    u32 end;
    u16 speed;
    u16 time;
    u8 active;
    u8 pad35;
    u8 count;
    ChannelLevel* levels;
};

struct StreamHeader;
struct AudioGroup;

extern "C" {
bool FindLoadedSong(SoundArchives*, u16, SequenceInfo*);
SequenceVoice* CreateSequenceVoice(SoundControl*, SequenceInfo*, u32*);
#ifdef AWL_HOST
bool StartSongSequence(SequenceVoice*, u32);
#else
bool StartSongSequence(SequenceVoice*);
#endif
const char* GetSoundStreamPrefix(s32);
AudioGroup* CreateAudioStreamGroup(SoundControl*, const char*, const StreamHeader*, u32*);
void AllocateStreamChannels(AudioGroup*, s32, void**);
bool StartStreamChannels(AudioGroup*);
#ifdef AWL_HOST
bool StopStreamChannels(AudioGroup*);
#endif
s32 GetFirstStreamId(AudioGroup*);

s32 PlaySoundSequenceWithVolume(SoundManager* self, u16 song, s32 volume, u8 active, u32* output) {
    SequenceInfo info;
    ChannelLevel levels[64];
    if (!FindLoadedSong(self->archives, song, &info)) {
        return -1;
    }
    SequenceVoice* voice = CreateSequenceVoice(self->voices, &info, output);
    if (!voice) {
        return -1;
    }
    voice->flags |= 4;
    voice->time = 0;
    voice->active = active;
    if (volume != 255) {
        for (u8 i = 0; i < 64; ++i) {
            levels[i].channel = i;
            levels[i].level = volume;
        }
        voice->flags |= 8;
        voice->count = 64;
        voice->levels = levels;
    }
#ifdef AWL_HOST
    StartSongSequence(voice, info.bytes);
#else
    StartSongSequence(voice);
#endif
    return voice->id;
}

s32 StartBufferedSoundStream(SoundManager* self, s32 index, s32 size, s32, u32* output, void** buffers) {
#ifdef AWL_HOST
    if (output) *output = 0xFFFFFFFF;
    const char* name = GetSoundStreamPrefix(index);
    ARCHandle* handle = self->archive.Handle();
    if (!name || !handle || index + 1 >= handle->entryNum) return -1;
    const StreamHeader* header = static_cast<const StreamHeader*>(self->archive.At(index + 1));
    if (!header || size != 2 * header->blockSize) return -1;
    AudioGroup* group = CreateAudioStreamGroup(self->voices, name, header, output);
#else
    AudioGroup* group =
        CreateAudioStreamGroup(self->voices, GetSoundStreamPrefix(index),
                    static_cast<const StreamHeader*>(self->archive.At(index + 1)), output);
#endif
    if (!group) {
        return -1;
    }
    AllocateStreamChannels(group, size, buffers);
#ifdef AWL_HOST
    if (!StartStreamChannels(group)) {
        StopStreamChannels(group);
        if (output) *output = 0xFFFFFFFF;
        return -1;
    }
#else
    StartStreamChannels(group);
#endif
    return GetFirstStreamId(group);
}

bool StopManagedDiscStream(SoundManager* self) {
    return self->stream.Stop();
}
}
