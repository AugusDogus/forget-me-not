#include "game/Agc.h"
#include "wlp1/ToolShelf.h"

extern "C" {
extern u8* gSaveGame;
void ResetMenuAudio();
}

inline MenuLabelStyle::~MenuLabelStyle() {}

SeedShelf::~SeedShelf() {}

ToolShelf::ToolShelf()
    : left(1), right(1), table(entries), count(EntryCount),
      rack(reinterpret_cast<ToolRack*>(gSaveGame + 0x1550)), state(0), scroll(0.0f), remaining(0.0f) {
    result.current = 32;
    result.next = 32;
    result.status = 0;
    result.field0C = result.field10 = result.field14 = 0;
    closed = false;
    ResetMenuAudio();
    InitializeToolShelfWidgets(this);
}

ToolShelf::~ToolShelf() {}
