#include "disc.h"
#include "game/DvdErrorScreen.h"
#include "game/EventCommands.h"
#include "game/Frame.h"
#include "game/LoadQueue.h"
#include "game/Memory.h"
#include "game/SoundPlayback.h"
#include "sdk/ai.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"
#include "sdk/os.h"

#include <array>
#include <cstdio>
#include <cstdlib>

extern "C" DiscStream* GetEventDiscStream(SoundManager*);

namespace {
void check(bool ok, const char* message) {
    if (!ok) {
        std::fprintf(stderr, "%s\n", message);
        std::abort();
    }
}

void advance(int fields) {
    for (int i = 0; i < fields; ++i) awl::os::waitForRetrace();
}

void silence() {
    std::array<u8, 32768> range{};
    AIInit(nullptr);
    AISetStreamSampleRate(0);
    AISetStreamVolLeft(255);
    AISetStreamVolRight(255);
    awl::ai::prepareDisc(range);
    AISetStreamPlayState(1);
    advance(60);
    const auto state = awl::ai::stats();
    check(state.discLoops == 1 && state.discSamples == 32032,
          "The single silent range did not loop at 32 kHz");
    awl::ai::stopDisc();
}

void ranges() {
    AIInit(nullptr);
    AISetStreamSampleRate(1);
    DVDFileInfo first{}, repeat{};
    constexpr u32 block = 32768;
    check(DVDOpen("sound/ART.adp", &first) && DVDOpen("sound/ART.adp", &repeat),
          "Could not open the disc stream");
    check(!DVDPrepareStreamAsync(&first, block - 1, 0, nullptr) &&
              !DVDPrepareStreamAsync(&first, 0, first.length, nullptr),
          "The drive accepted a partial or empty streaming range");
    check(DVDPrepareStreamAsync(&first, block, 0, nullptr) &&
              DVDPrepareStreamAsync(&repeat, 2 * block, block, nullptr),
          "Could not queue the opening and repeat ranges");
    advance(2);
    check(!awl::ai::stats().discSamples, "A prepared stream started before the audio interface");
    AISetStreamPlayState(1);
    advance(36);
    // A 32 KiB range holds 1024 DTK packets of 28 stereo samples each.
    auto state = awl::ai::stats();
    check(state.discLoops == 1 && state.discSamples == 36 * 48000 * 1001 / 60000 / 28 * 28,
          "The opening range did not advance at 48 kHz on the NTSC field clock");
    AISetStreamPlayState(0);
    advance(10);
    check(awl::ai::stats().discSamples == state.discSamples, "A paused stream advanced");
    AISetStreamPlayState(1);
    advance(36);
    check(awl::ai::stats().discLoops == 1, "The player repeated the opening range");
    advance(36);
    check(awl::ai::stats().discLoops == 2, "The repeat range did not loop");
    DVDCommandBlock cancel{};
    check(DVDCancelStreamAsync(&cancel, nullptr), "Could not stop the disc stream");
    state = awl::ai::stats();
    advance(3);
    check(awl::ai::stats().discSamples == state.discSamples && DVDClose(&first) && DVDClose(&repeat),
          "A canceled disc stream continued decoding");
}

void managed() {
    Memory::Initialize();
    DvdErrorScreen errors;
    FileManager files;
    auto* tasks = new ("test", 1) TaskManager;
    auto* sound = AwlCreateSoundManager("test", 2);
    AwlCreateEraseManager("test", 3);
    EventInterpreter event;
    event.shift = 0;
    const auto command = [&](s32 id, s32 value = 0) {
        EventArgs args{};
        args.values[0].integer = value;
        check(DispatchEventCommand(&event, id, &args) == 0 && event.depth == 1,
              "A disc stream command returned without a script result");
        event.Drop();
        return event.stack[1];
    };
    check(!RequestDiscStreamByIndex(sound, -1) && !RequestDiscStreamByIndex(sound, 24),
          "The sound manager accepted an invalid disc stream index");
    check(GetEventDiscStream(sound) == &sound->stream && command(52, 6),
          "The map sound failed to request its two DVD ranges");
    check(command(60) && command(64) && sound->stream.playing && !awl::ai::stats().streamStarts,
          "The map sound started before the drive callback");
    EventArgs volume{};
    volume.values[0].integer = 127;
    volume.values[1].number = 0.0f;
    check(DispatchEventCommand(&event, 63, &volume) == 0 && !event.depth,
          "The volume command changed the script stack");
    advance(2);
    auto state = awl::ai::stats();
    check(!command(64) && state.streamStarts == 1 && state.discSamples && state.left == 127 && state.right == 127,
          "The drive callback did not start audio at the requested volume");
    check(command(56), "Could not cancel the map sound");
    for (int i = 0; i < 70; ++i) {
        advance(1);
        AdvanceFrame();
        tasks->BeginUpdate(0);
        tasks->UpdateQueue::Update(0);
        tasks->UpdateQueue::Clear();
    }
    check(!command(60) && !sound->stream.playing && state.discSamples == awl::ai::stats().discSamples,
          "The map sound did not stop after its status poll");
}
} // namespace

int main(int argc, char** argv) {
    check(argc == 2, "Expected a path to the GYWEE9 revision 0 ISO");
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    DVDInit();
    silence();
    ranges();
    managed();
}
