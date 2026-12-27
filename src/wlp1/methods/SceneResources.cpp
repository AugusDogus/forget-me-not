#include "game/Agc.h"
#include "game/GameTime.h"

#ifdef AWL_HOST
#include <new>

typedef void (*Destructor)(void*, s32);
struct DestructorEntry {
    DestructorEntry* next;
    Destructor destroy;
    void* object;
};

// Keep storage uninitialized until the original module prolog constructs
// each screen's atlas. A static Agc would also be constructed by dlopen.
struct AgcStorage {
    u8 bytes[sizeof(Agc)] __attribute__((aligned(__alignof__(Agc))));
};
#define SCENE_AGC(name, entry) AgcStorage name; DestructorEntry entry
#else
#define SCENE_AGC(name, entry) Agc name
#endif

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
SCENE_AGC(treasureGraphics, lbl_2_bss_8);

AgcHeader* seedInputHeader;
TexturePalette* seedInputTextures;
SCENE_AGC(seedInputGraphics, lbl_2_bss_30);

AgcHeader* cropOutputHeader;
TexturePalette* cropOutputTextures;
SCENE_AGC(cropOutputGraphics, lbl_2_bss_58);

AgcHeader* cookingHeader;
TexturePalette* cookingTextures;
SCENE_AGC(cookingGraphics, lbl_2_bss_80);

AgcHeader* breedHeader;
TexturePalette* breedTextures;
SCENE_AGC(breedGraphics, lbl_2_bss_A8);

SCENE_AGC(refrigeratorGraphics, lbl_2_bss_C8);
AgcHeader* refrigeratorHeader;
TexturePalette* refrigeratorTextures;

SCENE_AGC(foodStorageGraphics, lbl_2_bss_F0);
AgcHeader* foodStorageHeader;
TexturePalette* foodStorageTextures;

SCENE_AGC(storeShelfGraphics, lbl_2_bss_118);
AgcHeader* storeShelfHeader;
TexturePalette* storeShelfTextures;

SCENE_AGC(dairyShipmentGraphics, lbl_2_bss_140);
AgcHeader* dairyShipmentHeader;
TexturePalette* dairyShipmentTextures;

SCENE_AGC(cropShipmentGraphics, lbl_2_bss_168);
AgcHeader* cropShipmentHeader;
TexturePalette* cropShipmentTextures;

AgcHeader* nameEntryHeader;
SCENE_AGC(nameEntryGraphics, lbl_2_bss_194);
TexturePalette* nameEntryTextures;

AgcHeader* registerHeader;
SCENE_AGC(registerGraphics, lbl_2_bss_1BC);
TexturePalette* registerTextures;
AgcHeader* registerIconHeader;
SCENE_AGC(registerIconGraphics, lbl_2_bss_1E4);
TexturePalette* registerIconTextures;

AgcHeader* commonIconHeader;
TexturePalette* commonIconTextures;
SCENE_AGC(commonIconGraphics, lbl_2_bss_210);

AgcHeader* orderHeader;
TexturePalette* orderTextures;
SCENE_AGC(orderGraphics, lbl_2_bss_238);

AgcHeader* seedShelfHeader;
SCENE_AGC(seedShelfGraphics, lbl_2_bss_25C);
TexturePalette* seedShelfTextures;

AgcHeader* toolShelfHeader;
TexturePalette* toolShelfTextures;
SCENE_AGC(toolShelfGraphics, lbl_2_bss_288);

AgcHeader* feedBoxHeader;
SCENE_AGC(feedBoxGraphics, lbl_2_bss_2AC);
TexturePalette* feedBoxTextures;
AgcHeader* feedBoxIconHeader;
SCENE_AGC(feedBoxIconGraphics, lbl_2_bss_2D4);
TexturePalette* feedBoxIconTextures;

AgcHeader* alarmHeader;
SCENE_AGC(alarmGraphics, lbl_2_bss_2FC);
TexturePalette* alarmTextures;

SCENE_AGC(calendarGraphics, lbl_2_bss_320);
AgcHeader* calendarHeader;
TexturePalette* calendarTextures;

AgcHeader* diaryHeader;
TexturePalette* diaryTextures;
SCENE_AGC(diaryGraphics, lbl_2_bss_358);

AgcHeader* assetsHeader;
TexturePalette* assetsTextures;
SCENE_AGC(assetsGraphics, lbl_2_bss_388);

AgcHeader* saveLoadHeader;
TexturePalette* saveLoadTextures;
SCENE_AGC(saveLoadGraphics, lbl_2_bss_3B4);

AgcHeader* titleHeader;
TexturePalette* titleTextures;
SCENE_AGC(titleGraphics, lbl_2_bss_3E0);

AgcHeader* logoHeader;
TexturePalette* logoTextures;
SCENE_AGC(logoGraphics, lbl_2_bss_408);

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

#ifdef AWL_HOST
void* RegisterModuleDestructor(void*, Destructor, DestructorEntry*);

void* RegisterConsoleModuleDestructor(void* object, Destructor destroy, DestructorEntry* entry) {
    return RegisterModuleDestructor(object, destroy, entry);
}

Agc* AwlConstructAgcResource(void* storage) {
    return new (storage) Agc;
}

void DestroyConsoleAgc(void* object, s32) {
    static_cast<Agc*>(object)->~Agc();
}

void InitializeTitleAtlas() {
    RegisterConsoleModuleDestructor(AwlConstructAgcResource(&titleGraphics), DestroyConsoleAgc, &lbl_2_bss_3E0);
}
#endif
}
#undef SCENE_AGC
