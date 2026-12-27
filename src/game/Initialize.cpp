#include "game/Camera.h"
#include "game/Dvd.h"
#include "game/FileManager.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/MapWorld.h"
#include "game/Memory.h"
#include "game/Screen.h"
#include "game/ScreenEffect.h"
#include "game/Task.h"
#include "hsd/Controller.h"

extern char mainSource[];
void InitializeReset();
void InitializeGraphics();

#ifdef AWL_HOST
#include "game/DvdErrorScreen.h"
#include "sdk/boot.h"
#else
struct DvdErrorScreen { DvdErrorScreen(); u8 state[12]; };
struct Task8014E150 : Task {
    Task8014E150();
    s32 BeginUpdate(u32 events);
    u8 state[0x224];
};
struct ParticleManager { ParticleManager(); u8 state[0x804]; };
struct SoundManager { SoundManager(); u8 state[0x180]; };
struct Text { Text(int); u8 state[0x11EC0]; };
#endif

#ifdef AWL_HOST
#include "game/ItemGroups.h"
#else
struct ItemGroup;
struct ItemGroup14;
struct ItemGroup59;

template <class T> struct GroupList : IntrusiveList<T> {};

template <class T, int count> struct GroupTable {
    GroupList<T> groups[count];
    virtual ~GroupTable() {}
};

struct ItemGroups;
extern ItemGroups* gItemGroups;

struct GroupRoot {
    GroupList<ItemGroup> all;
    virtual ~GroupRoot() {}
};

struct ItemGroups : Singleton<ItemGroups, &gItemGroups> {
    ItemGroups() : Singleton<ItemGroups, &gItemGroups>(this) {}
    GroupRoot root;
    GroupTable<ItemGroup14, 14> first;
    GroupTable<ItemGroup59, 59> second;
};
#endif

void InitializeGame() {
    InitializeReset();
    DVDInit();
    Memory::Initialize();

    new (mainSource, 277) DvdErrorScreen;
    new (mainSource, 278) FileManager;
    new (mainSource, 280) TaskManager;
    new (mainSource, 281) Screen;
    InitializeGraphics();

    HSD_PadInit(8, new (mainSource, 286) PadSample[8],
                5, new (mainSource, 286) RumbleEntry[5]);
    HSD_PadLibData.repeatStart = 15;
    HSD_PadLibData.repeatInterval = 2;
    HSD_PadLibData.stickType = 0;
    HSD_PadLibData.stickShift = 1;
    HSD_PadLibData.stickMax = 82;
    HSD_PadLibData.stickMin = 10;
    HSD_PadLibData.stickScale = 72;
    HSD_PadLibData.triggerShift = 1;
    HSD_PadLibData.triggerMax = 255;
    HSD_PadLibData.triggerMin = 10;
    HSD_PadLibData.threshold = 120;

    new (mainSource, 298) ItemGroups;
    new (mainSource, 299) Camera;
    new (mainSource, 300) MapWorld;
#ifdef AWL_HOST
    AwlCreateSoundListener(mainSource, 301);
#else
    new (mainSource, 301) Task8014E150;
#endif
    GameClock* clock = new (mainSource, 302) GameClock;
    clock->Set(0, 0, 0, 0, 5, 0, 0);

#ifdef AWL_HOST
    AwlCreateParticleManager(mainSource, 307);
#else
    new (mainSource, 307) ParticleManager;
#endif
    new (mainSource, 309) ScreenEffectTask;
#ifdef AWL_HOST
    AwlCreateSoundManager(mainSource, 310);
    AwlCreateText(mainSource, 311, 0);
#else
    new (mainSource, 310) SoundManager;
    new (mainSource, 311) Text(0);
#endif
}
