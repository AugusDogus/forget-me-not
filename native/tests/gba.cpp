#include "dolphin/vi.h"
#include "game/FrameEvents.h"
#include "game/LinkProtocol.h"
#include "game/LinkWorker.h"
#include "game/Memory.h"
#include "game/SaveGame.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

void check(bool ok, const char* message) {
    if (!ok) {
        std::fprintf(stderr, "%s\n", message);
        std::abort();
    }
}

// The retail virtual entries are bound to C implementations in game.o.
[[gnu::noinline]] void checkProfile(LinkSource& source, SaveGame& save) {
    save.seed = 0x12345678;
    source.SetId(0x789abcde);
    source.SetPoints(21);
    check(source.Id() == save.seed && source.PeerId() == 0x789abcde && save.linkPeerId == 0x789abcde &&
              source.Points() == 21 && save.linkPoints == 21,
          "The GBA profile did not use the saved game ID, peer ID and link points");
    source.SetFlag(21, true);
    check(save.eventFlags.pending.Test(21), "The incoming link flag was not saved");
    source.SetFlag(21, false);
    check(!save.eventFlags.pending.Test(21), "The incoming link flag was not cleared");

    const auto& names = save.names;
    const u8 player[] = "Alex", farm[] = "Valley", pet[] = "Scout";
    source.SetName(player);
    source.SetFarm(farm);
    source.SetPet(pet);
    check(source.PeerName() == names.names[57] && source.PeerFarm() == names.names[55] &&
              source.PeerPet() == names.names[56],
          "GBA peer names did not reference the expected save slots");
    check(!std::memcmp(source.PeerName(), player, sizeof(player)) &&
              !std::memcmp(source.PeerFarm(), farm, sizeof(farm)) &&
              !std::memcmp(source.PeerPet(), pet, sizeof(pet)),
          "GBA peer names did not survive the save round trip");
}

void cancelConnection(LinkInterface& cable) {
    alignas(4) u8 header[12]{};
    u8 outgoing[8]{};
    u8 incoming[8]{0x71};
    check(cable.Done(), "Link was busy before the handshake");
    cable.Start(1, 2, 3, header, outgoing, sizeof(outgoing), incoming, sizeof(incoming));
    check(!cable.Done(), "Starting the handshake did not enter the connection stage");
    cable.Step();
    for (int i = 0; i < 12; ++i) {
        VIWaitForRetrace();
        cable.Step();
        cable.Draw();
        check(!cable.Done() && !cable.IsReady() && !cable.Failed(),
              "The disconnected GBA stopped retrying before cancellation");
    }
    cable.Cancel();
    for (int i = 0; i < 4 && !cable.Done(); ++i) {
        VIWaitForRetrace();
        cable.Step();
    }
    check(cable.Done() && cable.Result() == 1 && !gGbaLinkWorker->running,
          "The link did not complete cancellation and stop the transfer worker");
    check(incoming[0] == 0x71, "The disconnected GBA modified the incoming buffer");
}

} // namespace

int main() {
    Memory::Initialize();
    TaskManager tasks;
    GameClock clock;
    SaveGame save;
    LinkSource source;
    checkProfile(source, save);
    CableLink cable;
    cancelConnection(cable);
    cancelConnection(cable);
}
