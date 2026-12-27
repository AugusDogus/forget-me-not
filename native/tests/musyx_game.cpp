#include "disc.h"
#include "game/DvdErrorScreen.h"
#include "game/LoadQueue.h"
#include "game/Memory.h"
#include "game/RecordPlayer.h"
#include "game/SoundPlayback.h"
#include "game/Task.h"
#include "sdk/ai.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"
#include "sdk/musyx.h"
#include "sdk/os.h"

#include <cstdio>
#include <cstdlib>

extern "C" {
s32 PlayPositionalSoundEffect(SoundManager*, u16, const Vec*, u8, u8, u32*, f32);
void ResetMenuAudio();
s32 PushMenuSoundGroup(u16);
void PlayMenuSequence(SoundManager*, u16);
void FadeOutMenuSequence(SoundManager*, u16, u16);
u8 StopAllSongSequences(SoundControl*);
SoundVoice* FindEventSoundSequence(SoundManager*, u32);
u8 IsEventSequenceValid(SoundVoice*);
void PopMenuSoundGroups();
extern MapSoundListener* gMapSoundListener;
void InitializeMapSoundListener(MapSoundListener*);
void ShutdownMapSoundListener(MapSoundListener*);
MapSoundListener* SetMapSoundListenerPosition(MapSoundListener*, Vec*);
MapSound* FindMapSoundByRegion(MapSoundListener*, s32);
bool LoadSelectedRecordArchive(RecordPlayer*);
u16 GetSelectedRecordSong(const RecordPlayer*);
u16 GetTopSoundGroupId(void*);
bool LoadStreamHeaderArchive(SoundManager*);
s32 PlaySoundStream(SoundManager*, s32, s32, u32*, void**);
const char* GetSoundStreamPrefix(s32);
void* FindNextStreamGroupByName(SoundControl*, const char*, void*);
bool AreAllStreamChannelsNonIdle(void*);
void ResolveMapSoundArea(MapSoundListener*, AreaResult*, const MapSound*, Vec*);
}

namespace {
void check(bool ok, const char* message) {
    if (!ok) {
        std::fprintf(stderr, "%s\n", message);
        std::abort();
    }
}
void update(TaskManager* tasks) {
    tasks->BeginUpdate(0);
    tasks->UpdateQueue::Update(0);
    tasks->UpdateQueue::Clear();
}

void checkVoiceLimits(TaskManager* tasks, SoundManager* sound) {
    constexpr int capacity = 16;
    for (int pass = 0; pass < 2; ++pass) {
        const auto before = awl::musyx::stats();
        for (int i = 0; i <= capacity; ++i) {
            PlaySoundEffect(sound, 1, nullptr);
            const auto id = PlaySoundSequence(sound, 0x1d, 0, nullptr);
            check((id != -1) == (i < 8), "MusyX sequence slot limit changed");
        }
        const Vec point{};
        check(PlayPositionalSoundEffect(sound, 2, &point, 127, 0, nullptr, 1) == -1,
              "Exhausted effect pool accepted an emitter");
        const auto after = awl::musyx::stats();
        check(after.effects == before.effects + capacity && after.sequences == before.sequences + capacity,
              "Effect or sequence pool exceeded capacity or failed to recycle its slots");
        check(StopAllSongSequences(sound->voices), "Could not stop the sequence pool");
        update(tasks);
        check(!FindNextSoundEffectVoice(sound->voices, 1, nullptr) &&
                  !FindNextSongSequence(sound->voices, 0x1d, nullptr),
              "The sound manager kept stopped voices after a full frame");
    }
}

void checkTitle(TaskManager* tasks, SoundManager* sound) {
    const auto before = awl::musyx::stats();
    ResetMenuAudio();
    check(PushMenuSoundGroup(0x29) && awl::musyx::stats().groups == before.groups + 1,
          "Cannot load the title sound group metadata");
    PlayMenuSequence(sound, 0x1d);
    check(awl::musyx::stats().sequences == before.sequences + 1,
          "The title sequence was missing from the loaded group");
    update(tasks);
    // Event command 58 polls the handle on the update after command 50.
    // Returning a failed handle leaves the Blue Feather script waiting forever.
    const auto* title = FindNextSongSequence(sound->voices, 0x1d, nullptr);
    check(title && title->handle != awl::musyx::invalidId, "Cue was lost before the next update");
    const auto id = title->handle;
    auto* cue = FindEventSoundSequence(sound, id);
    check(cue == title && IsEventSequenceValid(cue), "Event could not see the active cue");
    FadeOutMenuSequence(sound, 0x1d, 500);
    check(sndSeqGetValid(id), "Fade retired the cue immediately");
    for (int i = 0; i < 31; ++i) awl::os::waitForRetrace();
    update(tasks);
    check(!FindNextSongSequence(sound->voices, 0x1d, nullptr),
          "The title sequence survived its stop fade");
    checkVoiceLimits(tasks, sound);
    const auto next = PlaySoundSequence(sound, 0x1d, 127, nullptr);
    check(next != -1 && sndSeqGetValid(next) && !sndSeqGetValid(id), "A stale cue became valid again");
    PopMenuSoundGroups();
    update(tasks);
    check(!sndSeqGetValid(next) && !FindNextSongSequence(sound->voices, 0x1d, nullptr),
          "Removing the archive left a live cue");
    check(awl::musyx::stats().groups == before.groups, "Title sound group was left on the stack");
}

void checkRecords(SoundManager* sound) {
    const auto before = awl::musyx::stats().groups;
    void* archives = AwlGetSoundArchives(sound);
    RecordPlayerSelection selection;
    RecordPlayer player{};
    ConstructRecordPlayer(&player, &selection);
    check(selection.enabled && selection.recordIndex == 10 && player.archive == 0 &&
              GetSelectedRecordSong(&player) == 0 && GetTopSoundGroupId(archives) == 0,
          "The default record failed to open its in-memory bank");
    selection.recordIndex = 0;
    check(LoadSelectedRecordArchive(&player) && player.archive == 10 &&
              GetSelectedRecordSong(&player) == 10 && GetTopSoundGroupId(archives) == 10 &&
              awl::musyx::stats().groups == before + 1,
          "Switching records failed to replace the loaded bank");
    DestroyRecordPlayer(&player, 0);
    check(!selection.enabled && selection.recordIndex == 0 && !gRecordPlayer &&
              awl::musyx::stats().groups == before,
          "Record player cleanup changed the selection or leaked a sound group");
}

void checkStreams(TaskManager* tasks, SoundManager* sound) {
    check(LoadStreamHeaderArchive(sound), "Failed to open the stream header archive");
    const char* name = GetSoundStreamPrefix(0);
    for (int attempt = 0; attempt < 9; ++attempt) {
        const auto before = awl::musyx::stats().streams;
        u32 output{};
        check(PlaySoundStream(sound, 0, 0x8000, &output, nullptr) == -1 &&
                  output == awl::musyx::invalidId && awl::musyx::stats().streams > before,
              "The silent SDK did not reject a stream channel cleanly");
        auto* group = FindNextStreamGroupByName(sound->voices, name, nullptr);
        check(group && !AreAllStreamChannelsNonIdle(group), "Failed stream appeared to be playing");
        update(tasks);
        check(!FindNextStreamGroupByName(sound->voices, name, nullptr),
              "The control task did not recycle the failed stream group");
    }
}

void checkMap(MapSoundListener* listener) {
    InitializeMapSoundListener(listener);
    check(listener->enabled && listener->playing && listener->room == 1 &&
              listener->second.owner == &listener->sounds && listener->second.key.type == SoundKey::Disc &&
              listener->second.key.id == 6 && listener->second.roomGroup == 11,
          "Map sound listener or its embedded disc track failed to initialize");
    Vec position{42, 10, -13};
    SetMapSoundListenerPosition(listener, &position);
    check(listener->listener.x == 42 && listener->listener.z == -13, "Listener position was lost");
    const auto* track = FindMapSoundByRegion(listener, 14);
    check(track && track->key.type == SoundKey::Effect && track->key.id == 225 && track->firstUpdate,
          "Missing regional map sound");
    listener->levels[14] = {AreaResult::Near, 0.75f};
    AreaResult result{};
    ResolveMapSoundArea(listener, &result, track, &position);
    check(result.zone == AreaResult::Near && result.weight == 0.75f,
          "Map sound resolved the wrong listener region");
    int count = 0;
    for (auto* node = listener->sounds.head.next; node != &listener->sounds.tail; node = node->next) {
        check(++count <= 43 && node && node->value && !node->value->playing &&
                  !node->value->fade.duration && !node->value->playback.duration,
              "Invalid or active track in the initial map sound list");
    }
    check(count == 43, "Map sound list is incomplete");
    ShutdownMapSoundListener(listener);
    check(!listener->enabled, "Map sound listener was left enabled");
}
} // namespace

int main(int argc, char** argv) {
    check(argc == 2, "Expected a path to the GYWEE9 revision 0 ISO");
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    DVDInit();
    Memory::Initialize();
    DvdErrorScreen errors;
    FileManager files;
    auto* tasks = new ("test", 1) TaskManager;
    auto* sound = AwlCreateSoundManager("test", 2);
    check(sound && AwlGetSoundArchives(sound), "Sound manager did not initialize its archives");
    const auto initial = awl::musyx::stats();
    check(initial.initialized && initial.aramBytes == 0xa00000 &&
          initial.musicVolume == 127 && initial.effectsVolume == 127 && initial.groupAssignments &&
          awl::ai::stats().sampleRate == 1, "Sound manager skipped part of the studio setup");

    // Simultaneous requests exercise the actual pool stride. The original
    // task must reap and recycle the nodes for more than one full pool.
    constexpr int frames = 32;
    const Vec origin{};
    for (int i = 0; i < frames; ++i) {
        u32 effect{}, emitter{};
        PlaySoundEffect(sound, 1, &effect);
        PlayPositionalSoundEffect(sound, 2, &origin, 127, 0, &emitter, 1);
        check(effect == awl::musyx::invalidId && emitter == awl::musyx::invalidId,
              "The game retained a live voice for an unavailable effect");
        update(tasks);
    }
    const auto state = awl::musyx::stats();
    check(state.listenerUpdates == frames && state.effects == 2 * frames,
          "Voice pool recycling or the late-update listener failed");
    checkTitle(tasks, sound);
    checkTitle(tasks, sound);
    checkRecords(sound);
    checkStreams(tasks, sound);
    AwlCreateSoundListener("test", 3);
    checkMap(gMapSoundListener);
    checkMap(gMapSoundListener);
}
