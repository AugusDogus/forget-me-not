#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/MapWorld.h"
#include "game/Memory.h"
#include "game/Scene.h"
#include "game/Virtual.h"

struct ConsoleResult {
    s32 current, next, status;
    s32 args[3];

    ConsoleResult() : current(0x20), next(0x20), status(0) {
        args[0] = args[1] = args[2] = 0;
    }
};

struct ConsoleBase {
    u8 data[0x14];
    ConsoleBase(s32);

    virtual ~ConsoleBase() {}

    virtual s32 Leave();
    virtual void BeginFrame(u32);
    virtual void EndFrame(u32);
};

struct ConsoleTool {
    u8 data[0x18];
    ConsoleTool();
    ~ConsoleTool();
};

// Storage pages have a virtual base which is the task to register.
// Other pages have their task at the beginning of the object.
struct ConsoleTask : Polymorphic<0x10> {
    u8 fields[0x4C - 0x14];
};

struct ConsoleControl {
    virtual ~ConsoleControl();
    u8 fields[0x1C];
};

struct ConsoleBody : ConsoleTask, virtual ConsoleControl {
    virtual ~ConsoleBody();
};

struct StorageBody : ConsoleBody {
    u8 storage[0x4DF4 - 0x50];
};

struct StorageInterface : virtual StorageBody {
    virtual ~StorageInterface();
};

template <int State, int Size>
struct StoragePage : StorageInterface, VirtualPrefix<Size - sizeof(StorageInterface)> {
    StoragePage();
    virtual ~StoragePage();
};

template <int State, int Size> struct ConsolePage : ConsoleBody {
    u8 fields[Size - sizeof(ConsoleBody)];
    ConsolePage();
    explicit ConsolePage(s32);
    virtual ~ConsolePage();
};

template <int State, int Size> struct SystemPage : ConsoleTask {
    u8 fields[Size - sizeof(ConsoleTask)];
    SystemPage();
    virtual ~SystemPage();
};

inline void RegisterPage(ConsoleTask* page) {
    gTasks->Register(reinterpret_cast<Task*>(page), 0xE001);
}

template <class T> inline void ReleasePage(T*& page) {
    if (page != NULL) {
        delete page;
        page = NULL;
    }
}

extern "C" {
void LoadFoodStorageMenuResources();
void LoadShopMenuResources();
void LoadCropShipmentMenuResources();
void LoadDairyShipmentMenuResources();
void LoadOrderMenuResources();
void LoadStallMenuGraphics();
void ReleaseFoodStorageMenuResources();
void ReleaseShopMenuResources();
void ReleaseCropShipmentMenuResources();
void ReleaseDairyShipmentMenuResources();
void ReleaseOrderMenuResources();
void ReleaseFeedBoxResources();
void LoadSeedShelfGraphics();
void LoadCropOutMenuResources();
void LoadSeedInMenuResources();
void LoadStoreShelfMenuResources();
void LoadToolShelfGraphics();
void ReleaseSeedShelfResources();
void ReleaseCropOutMenuResources();
void ReleaseSeedInMenuResources();
void ReleaseStoreShelfMenuResources();
void ReleaseToolShelfResources();
u8 GetSeedShelfResult(ConsoleTask*, ConsoleResult*);
u8 PollRucksackMenuResult(ConsoleTask*, ConsoleResult*);
u8 PollStorageWindowResult(StorageBody&, ConsoleResult*);
u8 GetToolShelfResult(ConsoleTask*, ConsoleResult*);
void LoadCardMenuGraphics();
void LoadAssetsMenuGraphics();
void LoadCalendarGraphics(u32 season);
void LoadAlarmMenuGraphics();
void LoadRoomTelevisionResources();
void LoadBreedingMenuResources();
void ReleaseAlarmMenuGraphics();
void ReleaseCalendarGraphics();
void ReleaseAssetsMenuGraphics();
void ReleaseCardMenuGraphics();
void ReleaseBreedingMenuResources();
void LoadRefrigeratorMenuResources();
void LoadCookingMenuResources();
void ReleaseRefrigeratorMenuResources();
void ReleaseCookingMenuResources();
void LoadLogoScreenAssets();
void LoadTitleScreenAssets();
void ReleaseLogoScreenAssets();
void ReleaseTitleScreenAssets();
extern SceneController* gSceneController;
}

struct FoodStockRoomScene : ConsoleBase {
    FoodStockRoomScene(s32 scene, s32 mode);
    virtual ~FoodStockRoomScene();
    virtual s32 Leave();
    u8 Select(s32 state);

    StoragePage<2, 0x4E24>* food;
    ConsolePage<3, 0x79F0>* registerPage;
    StoragePage<4, 0x51E4>* cropShipment;
    StoragePage<5, 0x50CC>* dairyShipment;
    ConsolePage<6, 0x47D4>* order;
    ConsolePage<7, 0x1BCC>* feedBox;
    s32 mode, active;
    ConsoleResult foodResult;
    ConsoleResult registerPageResult;
    ConsoleResult cropShipmentResult;
    ConsoleResult dairyShipmentResult;
    ConsoleResult orderResult;
    ConsoleResult feedBoxResult;
};

FoodStockRoomScene::FoodStockRoomScene(s32 scene, s32 mode)
    : ConsoleBase(scene), food(NULL), registerPage(NULL), cropShipment(NULL), dairyShipment(NULL),
      order(NULL), feedBox(NULL) {
    switch (mode) {
    case 0:
        Select(2);
        break;
    case 1:
        Select(3);
        break;
    case 2:
        Select(4);
        break;
    case 3:
        Select(5);
        break;
    case 4:
        Select(6);
        break;
    case 5:
        Select(7);
        break;
    default:
        return;
    }
    this->mode = mode;
}

FoodStockRoomScene::~FoodStockRoomScene() {
    ReleaseFoodStorageMenuResources();
    ReleaseShopMenuResources();
    ReleaseCropShipmentMenuResources();
    ReleaseDairyShipmentMenuResources();
    ReleaseOrderMenuResources();
    ReleaseFeedBoxResources();
    ReleasePage(food);
    ReleasePage(registerPage);
    ReleasePage(cropShipment);
    ReleasePage(dairyShipment);
    ReleasePage(order);
    ReleasePage(feedBox);
}

u8 FoodStockRoomScene::Select(s32 state) {
    switch (state) {
    case 2:
        LoadFoodStorageMenuResources();
        food = new ("SceneConsoleFoodStockRoom.cpp", 0xE7) StoragePage<2, 0x4E24>;
        RegisterPage(food);
        active = 2;
        break;
    case 3:
        LoadShopMenuResources();
        registerPage = new ("SceneConsoleFoodStockRoom.cpp", 0xEE) ConsolePage<3, 0x79F0>;
        RegisterPage(registerPage);
        active = 3;
        break;
    case 4:
        LoadCropShipmentMenuResources();
        cropShipment = new ("SceneConsoleFoodStockRoom.cpp", 0xF5) StoragePage<4, 0x51E4>;
        RegisterPage(cropShipment);
        active = 4;
        break;
    case 5:
        LoadDairyShipmentMenuResources();
        dairyShipment = new ("SceneConsoleFoodStockRoom.cpp", 0xFC) StoragePage<5, 0x50CC>;
        RegisterPage(dairyShipment);
        active = 5;
        break;
    case 6:
        LoadOrderMenuResources();
        order = new ("SceneConsoleFoodStockRoom.cpp", 0x103) ConsolePage<6, 0x47D4>;
        RegisterPage(order);
        active = 6;
        break;
    case 7:
        LoadStallMenuGraphics();
        feedBox = new ("SceneConsoleFoodStockRoom.cpp", 0x10A) ConsolePage<7, 0x1BCC>;
        RegisterPage(feedBox);
        active = 7;
        break;
    case 0x20:
        return 1;
    }
    return 0;
}

struct ToolRoomScene : ConsoleBase {
    ToolRoomScene(s32 scene, s32 mode);
    virtual ~ToolRoomScene();
    virtual s32 Leave();
    u8 Select(s32 state);

    ConsolePage<8, 0x2224>* seedShelf;
    ConsolePage<9, 0x5884>* cropOut;
    ConsolePage<10, 0x5F54>* seedIn;
    StoragePage<11, 0x4F3C>* storeShelf;
    ConsolePage<12, 0x1958>* toolShelf;
    ConsoleTool* tool;
    s32 mode, active;
    ConsoleResult seedShelfResult;
    ConsoleResult cropOutResult;
    ConsoleResult seedInResult;
    ConsoleResult storeShelfResult;
    ConsoleResult toolShelfResult;
};

ToolRoomScene::ToolRoomScene(s32 scene, s32 mode)
    : ConsoleBase(scene), seedShelf(NULL), cropOut(NULL), seedIn(NULL), storeShelf(NULL),
      toolShelf(NULL) {
    tool = new ("SceneConsoleToolRoom.cpp", 0x23) ConsoleTool;
    switch (mode) {
    case 0:
        Select(8);
        break;
    case 1:
        Select(11);
        break;
    case 2:
        Select(12);
        break;
    default:
        return;
    }
    this->mode = mode;
}

ToolRoomScene::~ToolRoomScene() {
    ReleaseSeedShelfResources();
    ReleaseCropOutMenuResources();
    ReleaseSeedInMenuResources();
    ReleaseStoreShelfMenuResources();
    ReleaseToolShelfResources();
    ReleasePage(seedShelf);
    ReleasePage(cropOut);
    ReleasePage(seedIn);
    ReleasePage(storeShelf);
    ReleasePage(toolShelf);
    ReleasePage(tool);
}

s32 ToolRoomScene::Leave() {
    u8 finished = 0;
    s32 next = 0x20;
    if (seedShelf && GetSeedShelfResult(seedShelf, &seedShelfResult)) {
        delete seedShelf;
        seedShelf = NULL;
        finished = 1;
        next = seedShelfResult.next;
    }
    if (cropOut && PollRucksackMenuResult(cropOut, &cropOutResult)) {
        delete cropOut;
        cropOut = NULL;
        finished = 1;
        next = cropOutResult.next;
    }
    if (seedIn && PollRucksackMenuResult(seedIn, &seedInResult)) {
        delete seedIn;
        seedIn = NULL;
        finished = 1;
        next = seedInResult.next;
    }
    if (storeShelf && PollStorageWindowResult(*storeShelf, &storeShelfResult)) {
        delete storeShelf;
        storeShelf = NULL;
        finished = 1;
        next = storeShelfResult.next;
    }
    if (toolShelf && GetToolShelfResult(toolShelf, &toolShelfResult)) {
        delete toolShelf;
        toolShelf = NULL;
        finished = 1;
        next = toolShelfResult.next;
    }
    if (finished && Select(next)) {
        gSceneController->Return();
    }
    return 0;
}

u8 ToolRoomScene::Select(s32 state) {
    switch (state) {
    case 8:
        LoadSeedShelfGraphics();
        seedShelf = new ("SceneConsoleToolRoom.cpp", 0xCA) ConsolePage<8, 0x2224>;
        RegisterPage(seedShelf);
        active = 8;
        break;
    case 9:
        LoadCropOutMenuResources();
        cropOut = new ("SceneConsoleToolRoom.cpp", 0xD1) ConsolePage<9, 0x5884>;
        RegisterPage(cropOut);
        active = 9;
        break;
    case 10:
        LoadSeedInMenuResources();
        seedIn = new ("SceneConsoleToolRoom.cpp", 0xD8) ConsolePage<10, 0x5F54>;
        RegisterPage(seedIn);
        active = 10;
        break;
    case 11:
        LoadStoreShelfMenuResources();
        storeShelf = new ("SceneConsoleToolRoom.cpp", 0xDF) StoragePage<11, 0x4F3C>;
        RegisterPage(storeShelf);
        active = 11;
        break;
    case 12:
        LoadToolShelfGraphics();
        toolShelf = new ("SceneConsoleToolRoom.cpp", 0xE6) ConsolePage<12, 0x1958>;
        RegisterPage(toolShelf);
        active = 12;
        break;
    case 0x20:
        return 1;
    }
    return 0;
}

struct LivingScene : ConsoleBase {
    LivingScene(s32 scene, s32 mode);
    virtual ~LivingScene();
    virtual s32 Leave();
    u8 Select(s32 state);

    ConsolePage<17, 0xC80>* alarm;
    ConsolePage<16, 0x2EF4>* calendar;
    ConsolePage<15, 0x3BAC>* assets;
    ConsolePage<13, 0x31E0>* save;
    ConsolePage<30, 0x2C0>* television;
    ConsolePage<18, 0x597C>* breed;
    s32 channel;
    s32 mode, active;
    ConsoleResult alarmResult;
    ConsoleResult calendarResult;
    ConsoleResult assetsResult;
    ConsoleResult saveResult;
    ConsoleResult televisionResult;
    ConsoleResult breedResult;
};

LivingScene::LivingScene(s32 scene, s32 mode)
    : ConsoleBase(scene), alarm(NULL), calendar(NULL), assets(NULL), save(NULL), television(NULL),
      breed(NULL), channel(0) {
    switch (mode) {
    case 0:
        Select(13);
        break;
    case 1:
        Select(15);
        break;
    case 3:
        Select(16);
        break;
    case 2:
        Select(17);
        break;
    case 4:
        Select(30);
        break;
    case 5:
        Select(18);
        break;
    default:
        return;
    }
    this->mode = mode;
}

LivingScene::~LivingScene() {
    ReleaseAlarmMenuGraphics();
    ReleaseCalendarGraphics();
    ReleaseAssetsMenuGraphics();
    ReleaseCardMenuGraphics();
    ReleaseBreedingMenuResources();
    ReleasePage(alarm);
    ReleasePage(calendar);
    ReleasePage(assets);
    ReleasePage(save);
    ReleasePage(breed);
    ReleasePage(television);
}

u8 LivingScene::Select(s32 state) {
    switch (state) {
    case 13:
        LoadCardMenuGraphics();
        save = new ("SceneConsoleLiving.cpp", 0xEE) ConsolePage<13, 0x31E0>;
        RegisterPage(save);
        active = 13;
        break;
    case 15:
        LoadAssetsMenuGraphics();
        assets = new ("SceneConsoleLiving.cpp", 0xF5) ConsolePage<15, 0x3BAC>;
        RegisterPage(assets);
        active = 15;
        break;
    case 16:
        LoadCalendarGraphics(gClock->Season());
        calendar = new ("SceneConsoleLiving.cpp", 0xFC) ConsolePage<16, 0x2EF4>;
        RegisterPage(calendar);
        active = 16;
        break;
    case 17:
        LoadAlarmMenuGraphics();
        alarm = new ("SceneConsoleLiving.cpp", 0x103) ConsolePage<17, 0xC80>;
        RegisterPage(alarm);
        active = 17;
        break;
    case 30:
        LoadRoomTelevisionResources();
        television = new ("SceneConsoleLiving.cpp", 0x121) ConsolePage<30, 0x2C0>(channel);
        RegisterPage(television);
        active = 30;
        break;
    case 18:
        LoadBreedingMenuResources();
        breed = new ("SceneConsoleLiving.cpp", 0x128) ConsolePage<18, 0x597C>;
        RegisterPage(breed);
        active = 18;
        break;
    case 0x20:
        return 1;
    }
    return 0;
}

struct KitchenScene : ConsoleBase {
    KitchenScene(s32 scene, s32 mode);
    virtual ~KitchenScene();
    virtual s32 Leave();
    u8 Select(s32 state);

    StoragePage<19, 0x4E24>* refrigerator;
    ConsolePage<20, 0x5F20>* cooking;
    s32 mode, active;
    ConsoleResult refrigeratorResult;
    ConsoleResult cookingResult;
};

KitchenScene::KitchenScene(s32 scene, s32 mode)
    : ConsoleBase(scene), refrigerator(NULL), cooking(NULL) {
    switch (mode) {
    case 1:
        Select(20);
        break;
    case 0:
        Select(19);
        break;
    default:
        return;
    }
    this->mode = mode;
}

KitchenScene::~KitchenScene() {
    ReleaseRefrigeratorMenuResources();
    ReleaseCookingMenuResources();
    ReleasePage(refrigerator);
    ReleasePage(cooking);
}

u8 KitchenScene::Select(s32 state) {
    switch (state) {
    case 19:
        LoadRefrigeratorMenuResources();
        refrigerator = new ("SceneConsoleKitchen.cpp", 0x85) StoragePage<19, 0x4E24>;
        RegisterPage(refrigerator);
        active = 19;
        break;
    case 20:
        LoadCookingMenuResources();
        cooking = new ("SceneConsoleKitchen.cpp", 0x8C) ConsolePage<20, 0x5F20>;
        RegisterPage(cooking);
        active = 20;
        break;
    case 0x20:
        return 1;
    }
    return 0;
}

struct SystemScene : ConsoleBase {
    SystemScene(s32 scene, s32 mode);
    virtual ~SystemScene();
    virtual s32 Leave();
    u8 Select(s32 state);

    SystemPage<24, 0x1D8>* logo;
    SystemPage<25, 0x5D4>* title;
    SystemPage<28, 0xC4>* demo;
    ConsolePage<26, 0x31E0>* load;
    ConsolePage<27, 0x31E0>* save;
    SystemPage<29, 0xC8>* staff;
    s32 mode, active;
    ConsoleResult logoResult;
    ConsoleResult titleResult;
    ConsoleResult demoResult;
    ConsoleResult loadResult;
    ConsoleResult saveResult;
    ConsoleResult staffResult;
};

SystemScene::SystemScene(s32 scene, s32 mode)
    : ConsoleBase(scene), logo(NULL), title(NULL), demo(NULL), load(NULL), save(NULL), staff(NULL) {
    switch (mode) {
    case 0:
        Select(24);
        break;
    case 1:
        Select(25);
        break;
    case 2:
        Select(28);
        break;
    case 3:
        Select(26);
        break;
    case 4:
        Select(27);
        break;
    case 5:
        Select(29);
        break;
    default:
        return;
    }
    this->mode = mode;
}

SystemScene::~SystemScene() {
    ReleaseLogoScreenAssets();
    ReleaseTitleScreenAssets();
    ReleaseCardMenuGraphics();
    ReleaseCardMenuGraphics();
    ReleasePage(logo);
    ReleasePage(title);
    ReleasePage(demo);
    ReleasePage(load);
    ReleasePage(save);
    ReleasePage(staff);
}

u8 SystemScene::Select(s32 state) {
    switch (state) {
    case 24:
        LoadLogoScreenAssets();
        logo = new ("SceneConsoleSystem.cpp", 0xE9) SystemPage<24, 0x1D8>;
        RegisterPage(logo);
        active = 24;
        break;
    case 25:
        LoadTitleScreenAssets();
        title = new ("SceneConsoleSystem.cpp", 0xF0) SystemPage<25, 0x5D4>;
        RegisterPage(title);
        active = 25;
        break;
    case 28:
        demo = new ("SceneConsoleSystem.cpp", 0xF6) SystemPage<28, 0xC4>;
        RegisterPage(demo);
        active = 28;
        break;
    case 26:
        LoadCardMenuGraphics();
        load = new ("SceneConsoleSystem.cpp", 0xFD) ConsolePage<26, 0x31E0>;
        RegisterPage(load);
        active = 26;
        break;
    case 27:
        LoadCardMenuGraphics();
        save = new ("SceneConsoleSystem.cpp", 0x104) ConsolePage<27, 0x31E0>;
        RegisterPage(save);
        active = 27;
        break;
    case 29:
        staff = new ("SceneConsoleSystem.cpp", 0x10A) SystemPage<29, 0xC8>;
        RegisterPage(staff);
        active = 29;
        break;
    case 0x20:
    case 0x21:
    case 0x22:
        return 1;
    }
    return 0;
}

struct DigsiteScene : ConsoleBase {
    DigsiteScene(s32 scene);
    virtual ~DigsiteScene();
    virtual s32 Leave();

    ConsolePage<21, 0x54DC>* digsite;
    ConsoleTool* tool;
};

struct NameEntryScene : ConsoleBase {
    NameEntryScene(s32 scene);
    virtual ~NameEntryScene();
    virtual s32 Leave();

    ConsolePage<23, 0x1194>* entry;
    ConsoleResult result;
};

struct DiaryFrames {
    DiaryFrames();
};

struct DiaryScene : ConsoleBase {
    DiaryScene(s32 scene);
    virtual ~DiaryScene();
    virtual s32 Leave();
    virtual void BeginFrame(u32);
    virtual void EndFrame(u32);

    SystemPage<22, 0x248>* diary;
    DiaryFrames frames;
};

extern "C" {
void ReleaseDigsiteMenuResources();
void ReleaseNameEntryMenuResources();
void AdvanceGameClock(GameClock*);
void LoadRecordsScreenGraphics();
void ReleaseRecordsScreenGraphics();
void ApplyConsoleDayChange(DiaryFrames*);
void OnDreamDayChange();
void ApplyDreamDayChangeOnce();
void StartFileUpdater(void*);
void FinishFileUpdater(void*);
extern void* gFileUpdater;
}

DigsiteScene::~DigsiteScene() {
    ReleaseDigsiteMenuResources();
    ReleasePage(digsite);
    ReleasePage(tool);
}

NameEntryScene::~NameEntryScene() {
    ReleasePage(entry);
    ReleaseNameEntryMenuResources();
}

DiaryScene::DiaryScene(s32 scene) : ConsoleBase(scene), diary(NULL) {
    GameClock* clock = gClock;
    clock->flag09 = true;
    clock->running = true;
    AdvanceGameClock(clock);
    clock->running = false;
    clock->flag09 = false;

    LoadRecordsScreenGraphics();
    diary = new ("SceneConsoleDiary.cpp", 0x2C) SystemPage<22, 0x248>;
    RegisterPage(diary);
    if (!gClock->flag0C) {
        ApplyConsoleDayChange(&frames);
        OnDreamDayChange();
        SetFrameCallback(ApplyDreamDayChangeOnce);
    }
    StartFileUpdater(gFileUpdater);
}

DiaryScene::~DiaryScene() {
    gMapWorld->Release();
    ReleaseRecordsScreenGraphics();
    SetFrameCallback(NULL);
    ReleasePage(diary);
    FinishFileUpdater(gFileUpdater);
}
