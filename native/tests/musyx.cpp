#include "sdk/ai.h"
#include "sdk/musyx.h"

#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace {
void check(bool ok, const char* message) {
    if (!ok) {
        std::fprintf(stderr, "%s\n", message);
        std::abort();
    }
}

void unexpectedDma() { check(false, "The silent device requested audio samples"); }
} // namespace

int main() {
    AIInit(nullptr);
    int buffer{};
    AIInitDMA(&buffer, sizeof(buffer));
    check(AIGetDMAStartAddr() == reinterpret_cast<uaddr>(&buffer), "DMA address was truncated");
    check(!AIRegisterDMACallback(unexpectedDma), "New device had an existing DMA callback");
    AIStartDMA();
    check(AIRegisterDMACallback(nullptr) == unexpectedDma, "DMA callback replacement failed");
    AISetStreamSampleRate(1);
    AISetStreamVolLeft(101);
    AISetStreamVolRight(99);
    AISetStreamPlayState(1);
    AISetStreamPlayState(0);
    const auto ai = awl::ai::stats();
    check(ai.sampleRate == 1 && ai.streamStarts == 1 && ai.dmaStarts == 1 && !ai.playState,
          "Silent stream register state is incorrect");
    check(AIGetStreamVolLeft() == 101 && AIGetStreamVolRight() == 99, "Lost a stereo level");

    check(!sndInit(64, 48, 16, 1, 0, 0xa00000), "Sound initialization failed");
    sndMasterVolume(80, 0, 1, 0);
    sndMasterVolume(60, 0, 0, 1);
    check(sndPushGroup(&buffer, 2, nullptr, &buffer, &buffer, sizeof(buffer), sizeof(buffer),
                       sizeof(buffer)) && sndPopGroup() && !sndPopGroup(),
          "Group tracking underflowed");
    check(sndFXStartEx(1, 127, 64, 0) == awl::musyx::invalidId &&
          sndFXCheck(0) == awl::musyx::invalidId, "Unavailable effect created a live voice");
    check(sndSeqPlayEx(0, 0, nullptr, nullptr, 0) == awl::musyx::invalidId && !sndSeqGetValid(0),
          "Unavailable sequence created a live voice");
    const auto state = awl::musyx::stats();
    check(state.musicVolume == 80 && state.effectsVolume == 60 && state.unavailable == 2 &&
          state.firstUnavailable && std::string_view(state.firstUnavailable) == "sndFXStartEx",
          "Unsupported audio services were not accounted for");
    sndQuit();
    check(!awl::musyx::stats().initialized, "Sound device stayed active after shutdown");

    awl::musyx::configure(awl::musyx::Output::Offline);
    check(!sndInit(64, 48, 16, 1, 0, 0xa00000) &&
              awl::musyx::stats().output == awl::musyx::Output::Offline,
          "Cannot reinitialize the sound device with the offline mixer");
    check(!sndPushGroup(&buffer, 2, nullptr, &buffer, &buffer, sizeof(buffer), sizeof(buffer),
                        sizeof(buffer)) && !sndPopGroup(),
          "The offline mixer accepted a truncated group or left an entry on the stack");
    s16 partialFrame[]{123};
    check(!awl::musyx::render(partialFrame) && partialFrame[0] == 123,
          "The mixer wrote a partial stereo frame");
    sndQuit();
}
