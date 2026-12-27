#include "game/RucksackPages.h"

namespace RucksackPages {
extern "C" u8* gSaveGame;

Digsite::Digsite() : digsite(gSaveGame + 0x1188C) {
    BuildSlots();
    UpdateItems();
    UpdatePageArrows();
    Select(0);
}
} // namespace RucksackPages
