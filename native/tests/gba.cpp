#include "dolphin/vi.h"
#include "game/LinkProtocol.h"
#include "game/LinkWorker.h"

#include <cstdio>
#include <cstdlib>

namespace {

void check(bool ok, const char* message) {
    if (!ok) {
        std::fprintf(stderr, "%s\n", message);
        std::abort();
    }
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
    CableLink cable;
    cancelConnection(cable);
    cancelConnection(cable);
}
