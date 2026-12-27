#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/MapWorld.h"
#include "game/Memory.h"
#include "game/Scene.h"
#include "game/Virtual.h"
#ifdef AWL_HOST
#include "game/FileUpdater.h"
#include "sdk/modules.h"
#include "sdk/world.h"
#include "wlp1/Alarm.h"
#include "wlp1/BreedingMenu.h"
#include "wlp1/Calendar.h"
#include "wlp1/CardMenu.h"
#include "wlp1/CookingMenu.h"
#include "wlp1/OrderScreen.h"
#include "wlp1/SeedMakerMenus.h"
#include "wlp1/SystemScene.h"
#include "wlp1/ShopMenu.h"
#include "wlp1/StallMenu.h"
#include "wlp1/StatusBook.h"
#include "wlp1/ToolShelf.h"
#include "wlp1/StorageWindow.h"
#endif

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
#ifdef AWL_HOST
struct StoragePage : StorageInterface, VirtualPrefix<Size - 0x4E24> {
#else
struct StoragePage : StorageInterface, VirtualPrefix<Size - sizeof(StorageInterface)> {
#endif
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

#ifdef AWL_HOST
inline void RegisterPage(Task* page) {
    gTasks->Register(page, 0xE001);
}
#endif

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
#ifdef AWL_HOST
u8 GetSeedShelfResult(SeedShelf*, ShelfResult*);
u8 PollStorageWindowResult(StorageWindow&, ConsoleResult*);
#else
u8 GetSeedShelfResult(ConsoleTask*, ConsoleResult*);
u8 PollRucksackMenuResult(ConsoleTask*, ConsoleResult*);
u8 PollStorageWindowResult(StorageBody&, ConsoleResult*);
#endif
#ifdef AWL_HOST
u8 GetToolShelfResult(ToolShelf*, ShelfResult*);
#else
u8 GetToolShelfResult(ConsoleTask*, ConsoleResult*);
#endif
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

#ifdef AWL_HOST
struct FoodStockRoomScene : Scene {
#else
struct FoodStockRoomScene : ConsoleBase {
#endif
    FoodStockRoomScene(s32 scene, s32 mode);
    virtual ~FoodStockRoomScene();
    virtual s32 Leave();
    u8 Select(s32 state);

#ifdef AWL_HOST
    FoodStockPage* food;
#else
    StoragePage<2, 0x4E24>* food;
#endif
#ifdef AWL_HOST
    ShopMenu* registerPage;
    CropPage* cropShipment;
#else
    ConsolePage<3, 0x79F0>* registerPage;
    StoragePage<4, 0x51E4>* cropShipment;
#endif
#ifdef AWL_HOST
    DairyPage* dairyShipment;
    OrderChoices::OrderMenu* order;
    BarnMenu* feedBox;
#else
    StoragePage<5, 0x50CC>* dairyShipment;
    ConsolePage<6, 0x47D4>* order;
    ConsolePage<7, 0x1BCC>* feedBox;
#endif
    s32 mode, active;
    ConsoleResult foodResult;
#ifndef AWL_HOST
    ConsoleResult registerPageResult;
#endif
    ConsoleResult cropShipmentResult;
    ConsoleResult dairyShipmentResult;
#ifndef AWL_HOST
    ConsoleResult orderResult;
    ConsoleResult feedBoxResult;
#endif
};

#ifdef AWL_HOST
Scene* CreateFoodStockRoomScene(s32 scene, s32 mode) {
    return new ("RelocationConsole.cpp", 96 + scene - 0x13) FoodStockRoomScene(scene, mode);
}

s32 FoodStockRoomScene::Leave() {
    bool finished = false;
    s32 next = 0x20;
    if (food && PollStorageWindowResult(*food, &foodResult)) {
        ReleasePage(food);
        finished = true;
        next = foodResult.next;
    }
    if (registerPage && registerPage->finished) {
        next = registerPage->result.next;
        ReleasePage(registerPage);
        finished = true;
    }
    if (cropShipment && PollStorageWindowResult(*cropShipment, &cropShipmentResult)) {
        ReleasePage(cropShipment);
        finished = true;
        next = cropShipmentResult.next;
    }
    if (dairyShipment && PollStorageWindowResult(*dairyShipment, &dairyShipmentResult)) {
        ReleasePage(dairyShipment);
        finished = true;
        next = dairyShipmentResult.next;
    }
    if (order && order->finished) {
        next = order->next.mode;
        ReleasePage(order);
        finished = true;
    }
    if (feedBox && feedBox->finished) {
        next = feedBox->next;
        ReleasePage(feedBox);
        finished = true;
    }
    if (finished && Select(next)) gSceneController->Return();
    return 0;
}
#endif

FoodStockRoomScene::FoodStockRoomScene(s32 scene, s32 mode)
#ifdef AWL_HOST
    : Scene(scene), food(NULL), registerPage(NULL), cropShipment(NULL), dairyShipment(NULL),
      order(NULL), feedBox(NULL) {
#else
    : ConsoleBase(scene), food(NULL), registerPage(NULL), cropShipment(NULL), dairyShipment(NULL),
      order(NULL), feedBox(NULL) {
#endif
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
#ifdef AWL_HOST
        food = new ("SceneConsoleFoodStockRoom.cpp", 0xE7) FoodStockPage;
#else
        food = new ("SceneConsoleFoodStockRoom.cpp", 0xE7) StoragePage<2, 0x4E24>;
#endif
        RegisterPage(food);
        active = 2;
        break;
    case 3:
        LoadShopMenuResources();
#ifdef AWL_HOST
        registerPage = new ("SceneConsoleFoodStockRoom.cpp", 0xEE) ShopMenu;
#else
        registerPage = new ("SceneConsoleFoodStockRoom.cpp", 0xEE) ConsolePage<3, 0x79F0>;
#endif
        RegisterPage(registerPage);
        active = 3;
        break;
    case 4:
        LoadCropShipmentMenuResources();
#ifdef AWL_HOST
        cropShipment = new ("SceneConsoleFoodStockRoom.cpp", 0xF5) CropPage;
#else
        cropShipment = new ("SceneConsoleFoodStockRoom.cpp", 0xF5) StoragePage<4, 0x51E4>;
#endif
        RegisterPage(cropShipment);
        active = 4;
        break;
    case 5:
        LoadDairyShipmentMenuResources();
#ifdef AWL_HOST
        dairyShipment = new ("SceneConsoleFoodStockRoom.cpp", 0xFC) DairyPage;
#else
        dairyShipment = new ("SceneConsoleFoodStockRoom.cpp", 0xFC) StoragePage<5, 0x50CC>;
#endif
        RegisterPage(dairyShipment);
        active = 5;
        break;
    case 6:
        LoadOrderMenuResources();
#ifdef AWL_HOST
        order = new ("SceneConsoleFoodStockRoom.cpp", 0x103) OrderChoices::OrderMenu;
#else
        order = new ("SceneConsoleFoodStockRoom.cpp", 0x103) ConsolePage<6, 0x47D4>;
#endif
        RegisterPage(order);
        active = 6;
        break;
    case 7:
        LoadStallMenuGraphics();
#ifdef AWL_HOST
        feedBox = new ("SceneConsoleFoodStockRoom.cpp", 0x10A) BarnMenu;
#else
        feedBox = new ("SceneConsoleFoodStockRoom.cpp", 0x10A) ConsolePage<7, 0x1BCC>;
#endif
        RegisterPage(feedBox);
        active = 7;
        break;
    case 0x20:
        return 1;
    }
    return 0;
}

#ifdef AWL_HOST
struct ToolRoomScene : Scene {
#else
struct ToolRoomScene : ConsoleBase {
#endif
    ToolRoomScene(s32 scene, s32 mode);
    virtual ~ToolRoomScene();
    virtual s32 Leave();
    u8 Select(s32 state);

#ifdef AWL_HOST
    SeedShelf* seedShelf;
    CropOutMenu* cropOut;
    SeedInMenu* seedIn;
    ShelfPage* storeShelf;
#else
    ConsolePage<8, 0x2224>* seedShelf;
    ConsolePage<9, 0x5884>* cropOut;
    ConsolePage<10, 0x5F54>* seedIn;
    StoragePage<11, 0x4F3C>* storeShelf;
#endif
#ifdef AWL_HOST
    ToolShelf* toolShelf;
    EffectManager* tool;
#else
    ConsolePage<12, 0x1958>* toolShelf;
    ConsoleTool* tool;
#endif
    s32 mode, active;
#ifdef AWL_HOST
    ShelfResult seedShelfResult;
#else
    ConsoleResult seedShelfResult;
    ConsoleResult cropOutResult;
    ConsoleResult seedInResult;
#endif
    ConsoleResult storeShelfResult;
#ifdef AWL_HOST
    ShelfResult toolShelfResult;
#else
    ConsoleResult toolShelfResult;
#endif
};

#ifdef AWL_HOST
Scene* CreateToolRoomScene(s32 scene, s32 mode) {
    return new ("RelocationConsole.cpp", 102 + mode) ToolRoomScene(scene, mode);
}
#endif

ToolRoomScene::ToolRoomScene(s32 scene, s32 mode)
#ifdef AWL_HOST
    : Scene(scene), seedShelf(NULL), cropOut(NULL), seedIn(NULL), storeShelf(NULL),
      toolShelf(NULL), tool(AwlCreateWorldEffects()) {
#else
    : ConsoleBase(scene), seedShelf(NULL), cropOut(NULL), seedIn(NULL), storeShelf(NULL),
      toolShelf(NULL) {
    tool = new ("SceneConsoleToolRoom.cpp", 0x23) ConsoleTool;
#endif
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
#ifdef AWL_HOST
    AwlDestroyWorldEffects(tool);
#else
    ReleasePage(tool);
#endif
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
#ifdef AWL_HOST
    if (cropOut && cropOut->closing) {
        next = cropOut->transition.destination;
        ReleasePage(cropOut);
        finished = 1;
    }
    if (seedIn && seedIn->closing) {
        next = seedIn->transition.destination;
        ReleasePage(seedIn);
        finished = 1;
    }
#else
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
#endif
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
#ifdef AWL_HOST
        seedShelf = new ("SceneConsoleToolRoom.cpp", 0xCA) SeedShelf;
#else
        seedShelf = new ("SceneConsoleToolRoom.cpp", 0xCA) ConsolePage<8, 0x2224>;
#endif
        RegisterPage(seedShelf);
        active = 8;
        break;
    case 9:
        LoadCropOutMenuResources();
#ifdef AWL_HOST
        cropOut = new ("SceneConsoleToolRoom.cpp", 0xD1) CropOutMenu;
#else
        cropOut = new ("SceneConsoleToolRoom.cpp", 0xD1) ConsolePage<9, 0x5884>;
#endif
        RegisterPage(cropOut);
        active = 9;
        break;
    case 10:
        LoadSeedInMenuResources();
#ifdef AWL_HOST
        seedIn = new ("SceneConsoleToolRoom.cpp", 0xD8) SeedInMenu;
#else
        seedIn = new ("SceneConsoleToolRoom.cpp", 0xD8) ConsolePage<10, 0x5F54>;
#endif
        RegisterPage(seedIn);
        active = 10;
        break;
    case 11:
        LoadStoreShelfMenuResources();
#ifdef AWL_HOST
        storeShelf = new ("SceneConsoleToolRoom.cpp", 0xDF) ShelfPage;
#else
        storeShelf = new ("SceneConsoleToolRoom.cpp", 0xDF) StoragePage<11, 0x4F3C>;
#endif
        RegisterPage(storeShelf);
        active = 11;
        break;
    case 12:
        LoadToolShelfGraphics();
#ifdef AWL_HOST
        toolShelf = new ("SceneConsoleToolRoom.cpp", 0xE6) ToolShelf;
#else
        toolShelf = new ("SceneConsoleToolRoom.cpp", 0xE6) ConsolePage<12, 0x1958>;
#endif
        RegisterPage(toolShelf);
        active = 12;
        break;
    case 0x20:
        return 1;
    }
    return 0;
}

#ifdef AWL_HOST
struct LivingScene : Scene {
#else
struct LivingScene : ConsoleBase {
#endif
    LivingScene(s32 scene, s32 mode);
    virtual ~LivingScene();
    virtual s32 Leave();
    u8 Select(s32 state);

#ifdef AWL_HOST
    AlarmScreen* alarm;
    CalendarScreen* calendar;
    StatusBook::Menu* assets;
#else
    ConsolePage<17, 0xC80>* alarm;
    ConsolePage<16, 0x2EF4>* calendar;
    ConsolePage<15, 0x3BAC>* assets;
#endif
#ifdef AWL_HOST
    Task* save;
    Task* television;
    BreedingMenu* breed;
#else
    ConsolePage<13, 0x31E0>* save;
    ConsolePage<30, 0x2C0>* television;
    ConsolePage<18, 0x597C>* breed;
#endif
#ifdef AWL_HOST
    GplResource* channel;
#else
    s32 channel;
#endif
    s32 mode, active;
#ifdef AWL_HOST
    MenuTransition alarmResult;
    CalendarResult calendarResult;
    StatusBook::Result assetsResult;
#else
    ConsoleResult alarmResult;
    ConsoleResult calendarResult;
    ConsoleResult assetsResult;
#endif
#ifdef AWL_HOST
    ConsoleMovie::Transition saveResult;
#else
    ConsoleResult saveResult;
#endif
    ConsoleResult televisionResult;
#ifdef AWL_HOST
    MenuTransition breedResult;
#else
    ConsoleResult breedResult;
#endif
};

#ifdef AWL_HOST
Scene* CreateLivingRoomScene(s32 scene, s32 mode) {
    return new ("RelocationConsole.cpp", 108 + scene - 0x1F) LivingScene(scene, mode);
}

extern "C" {
bool GetCardMenuResult(Task*, ConsoleMovie::Transition*);
bool PollRoomTelevisionResult(Task*, ConsoleResult*);
void OnConsoleSceneExit();
}

s32 LivingScene::Leave() {
    const s32* next = NULL;
    if (alarm && alarm->phase == Closing) {
        alarmResult = alarm->transition;
        ReleasePage(alarm);
        next = &alarmResult.destination;
    }
    if (calendar && GetCalendarResult(calendar, &calendarResult)) {
        ReleasePage(calendar);
        next = &calendarResult.next;
    }
    if (assets && GetAssetsMenuResult(assets, &assetsResult)) {
        ReleasePage(assets);
        next = &assetsResult.next;
    }
    if (save && GetCardMenuResult(save, &saveResult)) {
        ReleasePage(save);
        next = &saveResult.mode;
        OnConsoleSceneExit();
    }
    if (television && PollRoomTelevisionResult(television, &televisionResult)) {
        ReleasePage(television);
        next = &televisionResult.next;
    }
    if (breed && breed->closing) {
        breedResult = breed->transition;
        ReleasePage(breed);
        next = &breedResult.destination;
    }
    if (next && Select(*next)) gSceneController->Return();
    return 0;
}
#endif

LivingScene::LivingScene(s32 scene, s32 mode)
#ifdef AWL_HOST
    : Scene(scene), alarm(NULL), calendar(NULL), assets(NULL), save(NULL), television(NULL),
#else
    : ConsoleBase(scene), alarm(NULL), calendar(NULL), assets(NULL), save(NULL), television(NULL),
#endif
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
#ifdef AWL_HOST
        save = CreateCardSaveMenu("SceneConsoleLiving.cpp", 0xEE);
#else
        save = new ("SceneConsoleLiving.cpp", 0xEE) ConsolePage<13, 0x31E0>;
#endif
        RegisterPage(save);
        active = 13;
        break;
    case 15:
        LoadAssetsMenuGraphics();
#ifdef AWL_HOST
        assets = new ("SceneConsoleLiving.cpp", 0xF5) StatusBook::Menu;
#else
        assets = new ("SceneConsoleLiving.cpp", 0xF5) ConsolePage<15, 0x3BAC>;
#endif
        RegisterPage(assets);
        active = 15;
        break;
    case 16:
        LoadCalendarGraphics(gClock->Season());
#ifdef AWL_HOST
        calendar = new ("SceneConsoleLiving.cpp", 0xFC) CalendarScreen;
#else
        calendar = new ("SceneConsoleLiving.cpp", 0xFC) ConsolePage<16, 0x2EF4>;
#endif
        RegisterPage(calendar);
        active = 16;
        break;
    case 17:
        LoadAlarmMenuGraphics();
#ifdef AWL_HOST
        alarm = new ("SceneConsoleLiving.cpp", 0x103) AlarmScreen;
#else
        alarm = new ("SceneConsoleLiving.cpp", 0x103) ConsolePage<17, 0xC80>;
#endif
        RegisterPage(alarm);
        active = 17;
        break;
    case 30:
        LoadRoomTelevisionResources();
#ifdef AWL_HOST
        television = AwlCreateRoomTelevision(channel);
#else
        television = new ("SceneConsoleLiving.cpp", 0x121) ConsolePage<30, 0x2C0>(channel);
#endif
        RegisterPage(television);
        active = 30;
        break;
    case 18:
        LoadBreedingMenuResources();
#ifdef AWL_HOST
        breed = new ("SceneConsoleLiving.cpp", 0x128) BreedingMenu;
#else
        breed = new ("SceneConsoleLiving.cpp", 0x128) ConsolePage<18, 0x597C>;
#endif
        RegisterPage(breed);
        active = 18;
        break;
    case 0x20:
        return 1;
    }
    return 0;
}

#ifdef AWL_HOST
struct KitchenScene : Scene {
#else
struct KitchenScene : ConsoleBase {
#endif
    KitchenScene(s32 scene, s32 mode);
    virtual ~KitchenScene();
    virtual s32 Leave();
    u8 Select(s32 state);

#ifdef AWL_HOST
    RefrigeratorPage* refrigerator;
    CookingMenu* cooking;
#else
    StoragePage<19, 0x4E24>* refrigerator;
    ConsolePage<20, 0x5F20>* cooking;
#endif
    s32 mode, active;
    ConsoleResult refrigeratorResult;
#ifdef AWL_HOST
    MenuTransition cookingResult;
#else
    ConsoleResult cookingResult;
#endif
};

#ifdef AWL_HOST
Scene* CreateKitchenScene(s32 scene, s32 mode) {
    return new ("RelocationConsole.cpp", 113 + mode) KitchenScene(scene, mode);
}

s32 KitchenScene::Leave() {
    bool finished = false;
    s32 next = 0x20;
    if (refrigerator && PollStorageWindowResult(*refrigerator, &refrigeratorResult)) {
        ReleasePage(refrigerator);
        finished = true;
        next = refrigeratorResult.next;
    }
    if (cooking && cooking->closing) {
        cookingResult = cooking->transition;
        ReleasePage(cooking);
        finished = true;
        next = cookingResult.destination;
    }
    if (finished && Select(next)) gSceneController->Return();
    return 0;
}
#endif

KitchenScene::KitchenScene(s32 scene, s32 mode)
#ifdef AWL_HOST
    : Scene(scene), refrigerator(NULL), cooking(NULL) {
#else
    : ConsoleBase(scene), refrigerator(NULL), cooking(NULL) {
#endif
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
#ifdef AWL_HOST
        refrigerator = new ("SceneConsoleKitchen.cpp", 0x85) RefrigeratorPage;
#else
        refrigerator = new ("SceneConsoleKitchen.cpp", 0x85) StoragePage<19, 0x4E24>;
#endif
        RegisterPage(refrigerator);
        active = 19;
        break;
    case 20:
        LoadCookingMenuResources();
#ifdef AWL_HOST
        cooking = new ("SceneConsoleKitchen.cpp", 0x8C) CookingMenu;
#else
        cooking = new ("SceneConsoleKitchen.cpp", 0x8C) ConsolePage<20, 0x5F20>;
#endif
        RegisterPage(cooking);
        active = 20;
        break;
    case 0x20:
        return 1;
    }
    return 0;
}

#ifndef AWL_HOST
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
#endif

SystemScene::SystemScene(s32 scene, s32 mode)
#ifdef AWL_HOST
    : Scene(scene), logo(NULL), title(NULL), demo(NULL), load(NULL), save(NULL), staff(NULL) {
#else
    : ConsoleBase(scene), logo(NULL), title(NULL), demo(NULL), load(NULL), save(NULL), staff(NULL) {
#endif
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

#ifdef AWL_HOST
extern "C" {
bool GetConsoleMovieTransition(ConsoleMovie::Movie*, ConsoleMovie::Transition*);
}

s32 SystemScene::Leave() {
    const ConsoleMovie::Transition* result = NULL;
    if (logo && GetLogoScreenTransition(logo, &logoResult)) {
        ReleasePage(logo);
        result = &logoResult;
    }
    if (title && GetTitleScreenTransition(title, &titleResult)) {
        ReleasePage(title);
        result = &titleResult;
    }
    if (demo && GetConsoleMovieTransition(demo, &demoResult)) {
        ReleasePage(demo);
        result = &demoResult;
    }
    if (load && GetCardMenuResult(load, &loadResult)) {
        ReleasePage(load);
        result = &loadResult;
    }
    if (save && GetCardMenuResult(save, &saveResult)) {
        ReleasePage(save);
        result = &saveResult;
    }
    if (staff && GetConsoleMovieTransition(staff, &staffResult)) {
        ReleasePage(staff);
        result = &staffResult;
    }
    if (result && Select(result->mode)) {
        if (result->mode == 0x21) {
            gSceneController->Request(0, false);
        } else if (result->mode != 0x22) {
            gSceneController->Return();
        }
    }
    return 0;
}
#endif

u8 SystemScene::Select(s32 state) {
    switch (state) {
    case 24:
        LoadLogoScreenAssets();
#ifdef AWL_HOST
        logo = new ("SceneConsoleSystem.cpp", 0xE9) ConsoleLogo::Screen;
#else
        logo = new ("SceneConsoleSystem.cpp", 0xE9) SystemPage<24, 0x1D8>;
#endif
        RegisterPage(logo);
        active = 24;
        break;
    case 25:
        LoadTitleScreenAssets();
#ifdef AWL_HOST
        title = new ("SceneConsoleSystem.cpp", 0xF0) TitleScreen::Screen;
#else
        title = new ("SceneConsoleSystem.cpp", 0xF0) SystemPage<25, 0x5D4>;
#endif
        RegisterPage(title);
        active = 25;
        break;
    case 28:
#ifdef AWL_HOST
        demo = CreateDemoMovie();
#else
        demo = new ("SceneConsoleSystem.cpp", 0xF6) SystemPage<28, 0xC4>;
#endif
        RegisterPage(demo);
        active = 28;
        break;
    case 26:
        LoadCardMenuGraphics();
#ifdef AWL_HOST
        load = CreateCardLoadMenu();
#else
        load = new ("SceneConsoleSystem.cpp", 0xFD) ConsolePage<26, 0x31E0>;
#endif
        RegisterPage(load);
        active = 26;
        break;
    case 27:
        LoadCardMenuGraphics();
#ifdef AWL_HOST
        save = CreateSystemSaveMenu();
#else
        save = new ("SceneConsoleSystem.cpp", 0x104) ConsolePage<27, 0x31E0>;
#endif
        RegisterPage(save);
        active = 27;
        break;
    case 29:
#ifdef AWL_HOST
        staff = CreateStaffRoll();
#else
        staff = new ("SceneConsoleSystem.cpp", 0x10A) SystemPage<29, 0xC8>;
#endif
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

#ifdef AWL_HOST
struct DiaryScene : Scene {
#else
struct DiaryScene : ConsoleBase {
#endif
    DiaryScene(s32 scene);
    virtual ~DiaryScene();
    virtual s32 Leave();
    virtual void BeginFrame(u32);
    virtual void EndFrame(u32);

#ifdef AWL_HOST
    Task* diary;
#else
    SystemPage<22, 0x248>* diary;
#endif
    DiaryFrames frames;
};

extern "C" {
void ReleaseDigsiteMenuResources();
void ReleaseNameEntryMenuResources();
void AdvanceGameClock(GameClock*);
void LoadRecordsScreenGraphics();
void ReleaseRecordsScreenGraphics();
#ifdef AWL_HOST
void ApplyConsoleDayChange();
void ConfigureDiaryBeginFrameBlocks();
void ConfigureDiaryEndFrameBlocks();
void PrepareChapterEnding(SceneController*);
#else
void ApplyConsoleDayChange(DiaryFrames*);
#endif
void OnDreamDayChange();
void ApplyDreamDayChangeOnce();
#ifndef AWL_HOST
void StartFileUpdater(void*);
void FinishFileUpdater(void*);
extern void* gFileUpdater;
#endif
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

#ifdef AWL_HOST
Task* CreateDiaryPage();
bool IsDiaryPageFinished(const Task*);

Scene* CreateDiaryScene(s32 scene) {
    return new ("RelocationConsole.cpp", 116) DiaryScene(scene);
}

s32 DiaryScene::Leave() {
    if (diary && IsFileUpdateDone(gFileUpdater) && IsDiaryPageFinished(diary)) {
        SetFrameCallback(NULL);
        ReleasePage(diary);
        if (gClock->flag0C) {
            gClock->flag0C = false;
            PrepareChapterEnding(gSceneController);
        } else {
            gSceneController->Return();
        }
    }
    return 0;
}

void DiaryScene::BeginFrame(u32) { ConfigureDiaryBeginFrameBlocks(); }
void DiaryScene::EndFrame(u32) { ConfigureDiaryEndFrameBlocks(); }

DiaryScene::DiaryScene(s32 scene) : Scene(scene), diary(NULL) {
#else
DiaryScene::DiaryScene(s32 scene) : ConsoleBase(scene), diary(NULL) {
#endif
    GameClock* clock = gClock;
    clock->flag09 = true;
    clock->running = true;
    AdvanceGameClock(clock);
    clock->running = false;
    clock->flag09 = false;

    LoadRecordsScreenGraphics();
#ifdef AWL_HOST
    diary = CreateDiaryPage();
#else
    diary = new ("SceneConsoleDiary.cpp", 0x2C) SystemPage<22, 0x248>;
#endif
    RegisterPage(diary);
    if (!gClock->flag0C) {
#ifdef AWL_HOST
        ApplyConsoleDayChange();
#else
        ApplyConsoleDayChange(&frames);
#endif
        OnDreamDayChange();
        SetFrameCallback(ApplyDreamDayChangeOnce);
    }
#ifdef AWL_HOST
    gFileUpdater->Start();
#else
    StartFileUpdater(gFileUpdater);
#endif
}

DiaryScene::~DiaryScene() {
    gMapWorld->Release();
    ReleaseRecordsScreenGraphics();
    SetFrameCallback(NULL);
    ReleasePage(diary);
#ifdef AWL_HOST
    gFileUpdater->Finish();
#else
    FinishFileUpdater(gFileUpdater);
#endif
}
