#include "game/Agc.h"
#include "wlp1/ToolShelf.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
void ResetMenuAudio();
}

#ifndef AWL_HOST
inline MenuLabelStyle::~MenuLabelStyle() {}
#endif

SeedShelf::~SeedShelf() {}

ToolShelf::ToolShelf()
#ifdef AWL_HOST
    : left(1, NULL, 0, 0, 0, NULL), right(1, NULL, 0, 0, 0, NULL), table(entries), count(EntryCount),
      current(NULL), rack(&gSaveGame->toolRack), state(0), scroll(0.0f), remaining(0.0f) {
#else
    : left(1), right(1), table(entries), count(EntryCount),
      rack(reinterpret_cast<ToolRack*>(gSaveGame + 0x1550)), state(0), scroll(0.0f), remaining(0.0f) {
#endif
    result.current = 32;
    result.next = 32;
    result.status = 0;
    result.field0C = result.field10 = result.field14 = 0;
    closed = false;
    ResetMenuAudio();
    InitializeToolShelfWidgets(this);
}

ToolShelf::~ToolShelf() {}
