#include "game/Agc.h"
#include "game/GameTime.h"

namespace CardConsole {
struct Menu;
}

namespace ConsoleDream {
struct SleepResources;
}

// Each screen owns its animation file, texture palette and AGC controller.
// CodeWarrior also reserves a destructor entry for each global controller.
extern "C" {
AgcHeader* treasureHeader;
TexturePalette* treasureTextures;
Agc treasureGraphics;

AgcHeader* seedInputHeader;
TexturePalette* seedInputTextures;
Agc seedInputGraphics;

AgcHeader* cropOutputHeader;
TexturePalette* cropOutputTextures;
Agc cropOutputGraphics;

AgcHeader* cookingHeader;
TexturePalette* cookingTextures;
Agc cookingGraphics;

AgcHeader* breedHeader;
TexturePalette* breedTextures;
Agc breedGraphics;

Agc refrigeratorGraphics;
AgcHeader* refrigeratorHeader;
TexturePalette* refrigeratorTextures;

Agc foodStorageGraphics;
AgcHeader* foodStorageHeader;
TexturePalette* foodStorageTextures;

Agc storeShelfGraphics;
AgcHeader* storeShelfHeader;
TexturePalette* storeShelfTextures;

Agc dairyShipmentGraphics;
AgcHeader* dairyShipmentHeader;
TexturePalette* dairyShipmentTextures;

Agc cropShipmentGraphics;
AgcHeader* cropShipmentHeader;
TexturePalette* cropShipmentTextures;

AgcHeader* nameEntryHeader;
Agc nameEntryGraphics;
TexturePalette* nameEntryTextures;

AgcHeader* registerHeader;
Agc registerGraphics;
TexturePalette* registerTextures;
AgcHeader* registerIconHeader;
Agc registerIconGraphics;
TexturePalette* registerIconTextures;

AgcHeader* commonIconHeader;
TexturePalette* commonIconTextures;
Agc commonIconGraphics;

AgcHeader* orderHeader;
TexturePalette* orderTextures;
Agc orderGraphics;

AgcHeader* seedShelfHeader;
Agc seedShelfGraphics;
TexturePalette* seedShelfTextures;

AgcHeader* toolShelfHeader;
TexturePalette* toolShelfTextures;
Agc toolShelfGraphics;

AgcHeader* feedBoxHeader;
Agc feedBoxGraphics;
TexturePalette* feedBoxTextures;
AgcHeader* feedBoxIconHeader;
Agc feedBoxIconGraphics;
TexturePalette* feedBoxIconTextures;

AgcHeader* alarmHeader;
Agc alarmGraphics;
TexturePalette* alarmTextures;

Agc calendarGraphics;
AgcHeader* calendarHeader;
TexturePalette* calendarTextures;

AgcHeader* diaryHeader;
TexturePalette* diaryTextures;
Agc diaryGraphics;

AgcHeader* assetsHeader;
TexturePalette* assetsTextures;
Agc assetsGraphics;

AgcHeader* saveLoadHeader;
TexturePalette* saveLoadTextures;
Agc saveLoadGraphics;

AgcHeader* titleHeader;
TexturePalette* titleTextures;
Agc titleGraphics;

AgcHeader* logoHeader;
TexturePalette* logoTextures;
Agc logoGraphics;

s32 calendarState;
TexturePalette* calendarDayTextures;
CardConsole::Menu* activeCardMenu;

bool wakeTimeReached;
bool sleepChangesDay;
bool sleepChangesChapter;
GameTime wakeTime;
ConsoleDream::SleepResources* sleepResources;
bool dayChangeApplied;

u32 crcTable[256] __attribute__((aligned(8)));
}
