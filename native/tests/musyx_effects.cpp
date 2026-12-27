#include "disc.h"
#include "game/DvdErrorScreen.h"
#include "game/LoadQueue.h"
#include "game/Memory.h"
#include "game/RecordPlayer.h"
#include "game/SoundPlayback.h"
#include "game/Task.h"
#include "sdk/audio.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"
#include "sdk/musyx.h"

#include <array>
#include <cstdio>
#include <cstdlib>

extern "C" {
s32 PlayPositionalSoundEffect(SoundManager*, u16, const Vec*, u8, u8, u32*, f32);
s32 PlaySoundSequenceWithVolume(SoundManager*, u16, s32, u8, u32*);
bool SetStudioReverb(void*, u8, s32, f32, f32, f32, f32, f32, f32);
bool LoadSelectedRecordArchive(RecordPlayer*);
u16 GetSelectedRecordSong(const RecordPlayer*);
s32 PushSoundArchiveGroup(void*, u16, void*);
u16 PopSoundArchiveGroup(void*);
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

struct Energy {
    u64 left{}, right{};
};

Energy mix(unsigned ticks) {
    Energy result;
    // One MusyX control tick is 5 ms at 32 kHz, in interleaved stereo.
    std::array<s16, 320> pcm{};
    for (unsigned i = 0; i < ticks; ++i) {
        check(awl::musyx::render(pcm), "The offline MusyX renderer rejected a stereo buffer");
        for (std::size_t j = 0; j < pcm.size(); j += 2) {
            result.left += std::abs(pcm[j]);
            result.right += std::abs(pcm[j + 1]);
        }
    }
    return result;
}

Energy positional(TaskManager* tasks, SoundManager* sound, f32 x) {
    const Vec point{x, 0, 2};
    u32 voice{};
    check(PlayPositionalSoundEffect(sound, 2, &point, 127, 0, &voice, 10) != -1 &&
              voice != awl::musyx::invalidId, "The game could not start a positional effect");
    const auto result = mix(60);
    update(tasks);
    check(voice == awl::musyx::invalidId, "The sound manager did not release the emitter");
    return result;
}

void checkRecordSwaps(TaskManager* tasks, SoundManager* sound) {
    // The record player reuses one archive buffer. Only inspect handles here,
    // without advancing the offline mixer.
    RecordPlayerSelection selection;
    RecordPlayer player{};
    ConstructRecordPlayer(&player, &selection);
    u32 handle = awl::musyx::invalidId;
    for (int i = 0; i < 12; ++i) {
        selection.recordIndex = i;
        check(LoadSelectedRecordArchive(&player), "Could not replace the record archive");
        update(tasks);
        check(handle == awl::musyx::invalidId, "The previous record survived an archive change");
        check(PlaySoundSequence(sound, GetSelectedRecordSong(&player), 0, &handle) != -1 &&
                  sndSeqGetValid(handle), "The current record was unavailable");
        sndSeqPause(handle);
    }
    DestroyRecordPlayer(&player, 0);
    update(tasks);
    check(handle == awl::musyx::invalidId, "The record player left a live sequence");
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
    awl::audio::setLevels(100, 0, 100);
    awl::musyx::configure(awl::musyx::Output::Offline);
    auto* sound = AwlCreateSoundManager("test", 2);
    void* archives = AwlGetSoundArchives(sound);
    check(awl::musyx::stats().output == awl::musyx::Output::Offline, "Offline mixer initialization failed");
    auto* studio = AwlGetSoundStudio(sound);
    check(!SetStudioReverb(studio, 0, -1, 1.5f, 0, 0.5f, 0.5f, 0, 0.8f) &&
              !SetStudioReverb(studio, 0, 0, 0, 0, 0.5f, 0.5f, 0, 0.8f) &&
              SetStudioReverb(studio, 0, 0, 1.5f, 0, 0.5f, 0.5f, 0, 0.8f),
          "The game could not reject an invalid bus or replace a failed reverb");
    using awl::musyx::invalidId;
    check(sndFXStartEx(1, 127, 64, 0) == invalidId, "An unloaded effect created a voice");
    check(PushSoundArchiveGroup(archives, 21, nullptr), "Cannot load the common effects");
    u32 voice{};
    check(PlaySoundEffect(sound, 1, &voice) != -1 && voice != invalidId && sndFXCheck(voice) == voice,
          "The game could not start its menu sound");
    update(tasks);
    check(FindNextSoundEffectVoice(sound->voices, 1, nullptr), "The game reaped a live voice");
    const auto menu = mix(45);
    check(menu.left && menu.right && sndFXCheck(voice) == invalidId,
          "The menu effect did not play in stereo and finish");
    update(tasks);
    check(voice == invalidId && !FindNextSoundEffectVoice(sound->voices, 1, nullptr),
          "The sound manager did not release the finished menu voice");

    awl::audio::setLevels(100, 100, 0);
    check(PlaySoundEffect(sound, 1, &voice) != -1, "Muting effects prevented playback");
    awl::audio::pause(true);
    const auto paused = mix(45);
    check(!paused.left && !paused.right && sndFXCheck(voice) == voice,
          "The options menu advanced a paused voice");
    awl::audio::pause(false);
    const auto disabled = mix(45);
    check(!disabled.left && !disabled.right && sndFXCheck(voice) == invalidId,
          "Muting effects did not let the sound finish silently");
    update(tasks);
    awl::audio::setLevels(50, 0, 50);
    check(PlaySoundEffect(sound, 1, nullptr) != -1, "Could not play a reduced effect");
    const auto reduced = mix(45);
    check(reduced.left * 5 > menu.left && reduced.left * 3 < menu.left &&
              reduced.right * 5 > menu.right && reduced.right * 3 < menu.right,
          "Master and effects gains did not combine");
    update(tasks);
    awl::audio::setLevels(100, 100, 100);
    sndMasterVolume(0, 0, 0, 1);
    mix(5);
    check(PlaySoundEffect(sound, 1, nullptr) != -1, "Muted effect failed to start");
    const auto muted = mix(45);
    check(!muted.left && !muted.right, "The effects master volume did not mute the mixer");
    update(tasks);
    sndMasterVolume(127, 0, 0, 1);
    mix(5);
    const auto a = positional(tasks, sound, 2);
    const auto b = positional(tasks, sound, -2);
    check(a.left > a.right && b.right > b.left, "Mirrored emitters did not reverse the stereo balance");

    // The title's song and effects are separate groups in one archive.
    check(PushSoundArchiveGroup(archives, 41, nullptr) && PushSoundArchiveGroup(archives, 36, nullptr),
          "Cannot load both title groups");
    check(PlaySoundSequenceWithVolume(sound, 0x1d, 32, 0, nullptr) == -1,
          "An out-of-range track volume group reached the sequencer");
    update(tasks);
    // Inspect its handle without rendering the disc sequence.
    const auto cue = PlaySoundSequence(sound, 0x1d, 0, nullptr);
    check(cue != -1 && sndSeqGetValid(cue), "The loaded sequence did not get a handle");
    sndSeqPause(cue);
    const auto silent = mix(20);
    check(sndSeqGetValid(cue) && !silent.left && !silent.right,
          "A paused sequence must be silent and remain visible to scripts");
    check(PlaySoundEffect(sound, 168, &voice) != -1 && mix(10).left, "Missing title effect");
    check(PopSoundArchiveGroup(archives) == 36 && sndFXCheck(voice) == invalidId &&
              sndFXStartEx(168, 127, 64, 0) == invalidId, "Popping the title effects left a live voice");
    update(tasks);
    check(voice == invalidId && sndSeqGetValid(cue) && PopSoundArchiveGroup(archives) == 41 &&
              !sndSeqGetValid(cue), "Popping the wrong group retired the title cue");

    check(PushSoundArchiveGroup(archives, 43, nullptr) && PushSoundArchiveGroup(archives, 44, nullptr),
          "Cannot load the field and special effect banks together");
    check(PlaySoundEffect(sound, 263, &voice) != -1 && sndFXCtrl(voice, 7, 100) && mix(20).right,
          "Field pickup effect or its volume control failed");
    check(PopSoundArchiveGroup(archives) == 44 && sndFXCheck(voice) == voice,
          "Popping the special bank interrupted an unrelated effect");
    check(sndFXKeyOff(voice) && PopSoundArchiveGroup(archives) == 43, "Failed to release the field bank");
    update(tasks);
    check(voice == invalidId && PopSoundArchiveGroup(archives) == 21 && !awl::musyx::stats().groups,
          "The effect stack or voice pool stayed occupied");
    checkRecordSwaps(tasks, sound);
    sndQuit();
}
