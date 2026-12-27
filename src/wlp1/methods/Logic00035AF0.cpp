#include "game/SaveDataManager.h"
#include "game/MemoryCards.h"
#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/Memory.h"
#include "game/Task.h"

extern AgcKeys<19> frameKeys_Wlp1_3748;
extern Agc saveLoadGraphics;
extern const u32 labelBlack;
extern const u32 labelWhite;
extern void* gSoundManager;
extern u32 padCopyStatus[];

namespace CardConsole {
struct Point {
    f32 x, y;
};

struct Transform {
    u32 field00;
    virtual void SetPosition(const Point&);
    virtual void GetPosition(Point&);
    virtual void SetDepth(f32);
    virtual void Reserved14();
    virtual void Queue(TaskManager*);
};

struct Sprite : Transform {
    Sprite(Agc* agc = NULL, u16 root = 0, u16 group = 0, u16 frame = 0, void* parent = NULL);
    virtual ~Sprite();
    u8 data[0x154 - 8];
};

struct Label : Transform {
    Label(const void* text = NULL);
    ~Label();
    u8 data[0x98 - 8];
};

struct Text {
    ~Text();
    u8 data[12];
};

struct TextRenderer {
    virtual ~TextRenderer() {}

    virtual void Draw();
    u8 data[0x58];
};

struct LabelTask : DrawTask {
    virtual ~LabelTask() {}

    s32 Draw(u32);
    void* owner;
};

struct Cursor : Sprite {
    Cursor();

    virtual ~Cursor() {}

    Text text;
    Label label;
    TextRenderer renderer;
    u8 field254;
    bool visible;
    LabelTask task;
};

struct Panel : Transform {
    Panel();
    ~Panel();
    u8 data[0x1B08 - 8];
};

struct Channel {
    Channel();
    ~Channel();
    Sprite icon;
    Sprite highlight;
    u8 anchor[0x14];
    Label name;
    bool present;
};

struct Slot {
    Slot();
    ~Slot();
    Sprite panel;
    Label player;
    Label chapter;
    Label farm;
    Label year;
    Label season;
    Label day;
    Label time;
};

struct Dialog {
    Dialog();
    virtual ~Dialog();
    virtual void Show(s32 message, s32 channel, s32 slot);
    virtual void Close();
    virtual void Dispatch();
    virtual bool HandleInput(u32, u32);
    virtual void Open(s32, s32, s32, s32);
    virtual void OnStart(const void*);
    virtual void OnFinish(const void*);
    u8 data[0x1C];
};

struct Transition {
    s32 scene, mode, field08;
    s32 parameters[3];

    Transition() : scene(0x20), mode(0x20), field08(0) {
        parameters[0] = parameters[1] = parameters[2] = 0;
    }
};

struct Menu : Task, virtual Dialog {
    Menu();
    virtual ~Menu();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    virtual void Queue();
    virtual s32 Begin();
    virtual s32 Probe();
    virtual s32 ShowChannels();
    virtual s32 SelectChannel(u32, u32);
    virtual s32 Mount();
    virtual s32 WaitMount(u32, u32);
    virtual s32 Check();
    virtual s32 WaitCheck(u32, u32);
    virtual s32 PromptFormat();
    virtual s32 Format();
    virtual s32 WaitFormat(u32, u32);
    virtual s32 OpenFile();
    virtual s32 WaitOpen(u32, u32);
    virtual s32 CheckSpace();
    virtual s32 WaitSpace(u32, u32);
    virtual s32 PromptCreate();
    virtual s32 Create();
    virtual s32 WaitCreate(u32, u32);
    virtual s32 SetAttributes();
    virtual s32 WaitAttributes(u32, u32);
    virtual s32 WriteFile();
    virtual s32 WaitWrite(u32, u32);
    virtual s32 SetStatus();
    virtual s32 WaitStatus(u32, u32);
    virtual s32 ReadFile();
    virtual s32 WaitRead(u32, u32);
    virtual s32 Verify();
    virtual s32 WaitVerify(u32, u32);
    virtual s32 ResetFile();
    virtual s32 WaitReset(u32, u32);
    virtual s32 ShowSlots();
    virtual s32 SelectSlot(u32, u32);
    virtual s32 BeginSave();
    virtual s32 WaitSave(u32, u32);
    virtual s32 WriteSlot();
    virtual s32 WaitWriteSlot(u32, u32);
    virtual s32 ReadSlot();
    virtual s32 WaitReadSlot(u32, u32);
    virtual s32 LoadSlot();
    virtual s32 WaitLoadSlot(u32, u32);
    virtual s32 SaveSlot();
    virtual s32 WaitSaveSlot(u32, u32);
    virtual s32 Confirm();
    virtual s32 WaitConfirm(u32, u32);
    virtual s32 Finalize();
    virtual s32 WaitFinalize(u32, u32);
    virtual s32 WaitDialog(u32, u32);
    virtual s32 Shutdown(u32, u32);
    virtual s32 MountError(s32);
    virtual s32 FormatError(s32);
    virtual s32 OpenError(s32);
    virtual s32 CreateError(s32);
    virtual s32 WriteError(s32);
    virtual s32 AttributeError(s32);
    virtual s32 StatusError(s32);
    virtual s32 ReadError(s32);
    virtual s32 SaveError(s32);
    virtual void Reserved13C();
    virtual void Reserved140();
    virtual void OnStart(const void*);
    virtual void OnFinish(const void*);
    virtual void Open(s32, s32, s32, s32);

    Sprite background;
    Cursor cursor;
    Label title;
    Channel channels[2];
    Slot slots[2];
    Panel panel;
    MemoryCards::Manager* cards;
    SaveDataManager* file;
    void* sound;
    s32 phase;
    s32 mode;
    s32 state;
    s32 selection;
    s32 channel;
    s32 slot;
    u16 changes;
    u16 changedChannels;
    Transition next;
    bool finished;
    s32 transferred;
    s32 total;
    bool active;
    s32 mountResult;
    bool selected;
    bool mounted;
    bool formatting;
    bool creating;
    bool skipStatus;
};

#include "game/AgcElement.h"

extern "C" {
extern Menu* activeCardMenu;
void UnblockSystemReset();
bool IsSystemResetReady();
void ResetMenuAudio();
void MuteMapAudioForMenu();
void OnConsoleSceneExit();
void SetMenuLabelColors(Label*, u32, u32);
void HideClippedLabel(Cursor*);
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
void InitializeCardMenuLayout(Menu*);
void QueueCardTransferGauge(Menu*, TaskManager*);
void SelectCardMenuFrame(Frame*, u32);
void SetCardChannelPresence(Menu*, Channel*, bool);
}

Menu::Menu()
    : cards(NULL), file(NULL), sound(gSoundManager), phase(0), mode(4), state(0), selection(0),
      channel(0), slot(0), finished(false), active(false), selected(false), skipStatus(false) {
    ResetMenuAudio();
    MuteMapAudioForMenu();
    InitializeCardMenuLayout(this);
    cards = new ("ConsoleMcBase.cpp", 149) MemoryCards::Manager;
    file = new ("ConsoleMcBase.cpp", 151) SaveDataManager;
    activeCardMenu = this;
}

Menu::~Menu() {
    UnblockSystemReset();
    OnConsoleSceneExit();
    if (cards) {
        delete cards;
        cards = NULL;
    }
    if (file) {
        delete file;
        file = NULL;
    }
    activeCardMenu = NULL;
}

enum MenuState {
    ShowChannels = 3,
    SelectChannel = 4,
    Mount = 5,
    SelectSlot = 30,
    WriteSlot = 37,
    WaitDialog = 47,
    Shutdown = 48
};

extern "C" s32 UpdateCardMenuActions(Menu* menu) {
    u32 pressed = padCopyStatus[3];
    u32 held = padCopyStatus[2];
    if (IsSystemResetReady()) {
        menu->state = Shutdown;
    }
    menu->Dispatch();
    switch (menu->state) {
    case 0:
    case 1:
        menu->state = menu->Begin();
        // fall through
    case 2:
        menu->state = menu->Probe();
        break;
    case ShowChannels:
        menu->state = menu->ShowChannels();
        // fall through
    case SelectChannel:
        menu->state = menu->SelectChannel(held, pressed);
        break;
    case Mount:
        menu->state = menu->Mount();
        break;
    case 6:
        menu->state = menu->WaitMount(held, pressed);
        break;
    case 7:
        menu->state = menu->Check();
        break;
    case 8:
        menu->state = menu->WaitCheck(held, pressed);
        break;
    case 9:
        menu->state = menu->PromptFormat();
        break;
    case 10:
        menu->state = menu->WaitFormat(held, pressed);
        break;
    case 11:
        menu->state = menu->OpenFile();
        break;
    case 12:
        menu->state = menu->WaitOpen(held, pressed);
        break;
    case 13:
        menu->state = menu->CheckSpace();
        break;
    case 14:
        menu->state = menu->WaitSpace(held, pressed);
        break;
    case 15:
        menu->state = menu->PromptCreate();
        break;
    case 16:
        menu->state = menu->WaitCreate(held, pressed);
        break;
    case 17:
        menu->state = menu->WriteFile();
        break;
    case 18:
        menu->state = menu->WaitWrite(held, pressed);
        break;
    case 19:
        menu->state = menu->SetAttributes();
        break;
    case 20:
        menu->state = menu->WaitAttributes(held, pressed);
        break;
    case 21:
        menu->state = menu->SetStatus();
        break;
    case 22:
        menu->state = menu->WaitStatus(held, pressed);
        break;
    case 23:
        menu->state = menu->ReadFile();
        break;
    case 24:
        menu->state = menu->WaitRead(held, pressed);
        break;
    case 25:
        menu->state = menu->Verify();
        break;
    case 26:
        menu->state = menu->WaitVerify(held, pressed);
        break;
    case 27:
        menu->state = menu->ResetFile();
        break;
    case 28:
        menu->state = menu->WaitReset(held, pressed);
        break;
    case 29:
        menu->state = menu->ShowSlots();
        break;
    case SelectSlot:
        menu->state = menu->SelectSlot(held, pressed);
        break;
    case 31:
        menu->state = menu->Confirm();
        break;
    case 32:
        menu->state = menu->WaitConfirm(held, pressed);
        break;
    case 33:
        menu->state = menu->Finalize();
        break;
    case 34:
        menu->state = menu->WaitFinalize(held, pressed);
        break;
    case 35:
        menu->state = menu->BeginSave();
        break;
    case 36:
        menu->state = menu->WaitSave(held, pressed);
        break;
    case WriteSlot:
        menu->state = menu->WriteSlot();
        break;
    case 38:
        menu->state = menu->WaitWriteSlot(held, pressed);
        break;
    case 39:
        menu->state = menu->ReadSlot();
        break;
    case 40:
        menu->state = menu->WaitReadSlot(held, pressed);
        break;
    case 41:
        menu->state = menu->LoadSlot();
        break;
    case 42:
        menu->state = menu->WaitLoadSlot(held, pressed);
        break;
    case 43:
        menu->state = menu->SaveSlot();
        break;
    case 44:
        menu->state = menu->WaitSaveSlot(held, pressed);
        break;
    case WaitDialog:
        menu->state = menu->WaitDialog(held, pressed);
        break;
    case Shutdown:
        menu->state = menu->Shutdown(held, pressed);
        break;
    case 45:
        menu->next.mode = 0x22;
        menu->next.parameters[0] = 0;
        menu->phase = 4;
        break;
    default:
        if (menu->mode == 1) {
            menu->next.mode = 0x20;
        } else {
            menu->next.mode = 0x21;
        }
        menu->next.parameters[0] = 0;
        menu->phase = 4;
        break;
    }
    return 0;
}

extern "C" void InitializeCardMenuLayout(Menu* menu) {
    Frame frame(&saveLoadGraphics);
    const AgcKey& key = frameKeys_Wlp1_3748.entries[0];
    ConfigureConsoleItem(&menu->background, &saveLoadGraphics, key.root, key.group, key.frame, &frame);
    menu->background.SetDepth(400.0f);
    SetMenuLabelColors(&menu->title, labelWhite, labelBlack);
    SelectCardMenuFrame(&frame, 11);
    Point point;
    point.x = frame.entry->x;
    point.y = frame.entry->y;
    menu->title.SetPosition(point);
    menu->title.SetDepth(300.0f);
    menu->cursor.SetDepth(60.0f);
    menu->cursor.visible = false;
    HideClippedLabel(&menu->cursor);
    Point start = {-160.0f, 0.0f};
    menu->panel.SetPosition(start);
    menu->panel.SetDepth(60.0f);
}

extern "C" void QueueCardMenuDraw(Menu* menu) {
    TaskManager* tasks = TaskManager::Instance();
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    QueueCardTransferGauge(menu, tasks);
    if (menu->state >= SelectChannel && menu->state < Mount) {
        menu->cursor.Queue(tasks);
        for (int i = 0; i < 2; ++i) {
            if (menu->channels[i].present) {
                menu->channels[i].highlight.Queue(tasks);
            }
            menu->channels[i].icon.Queue(tasks);
            menu->channels[i].name.Queue(tasks);
        }
    }
    if (menu->state >= SelectSlot && menu->state < WriteSlot) {
        menu->cursor.Queue(tasks);
        for (int i = 0; i < 2; ++i) {
            menu->slots[i].panel.Queue(tasks);
            menu->slots[i].player.Queue(tasks);
            menu->slots[i].chapter.Queue(tasks);
            menu->slots[i].farm.Queue(tasks);
            menu->slots[i].year.Queue(tasks);
            menu->slots[i].season.Queue(tasks);
            menu->slots[i].day.Queue(tasks);
            menu->slots[i].time.Queue(tasks);
        }
    }
    menu->title.Queue(tasks);
    menu->background.Queue(tasks);
}

extern "C" s32 ProbeCardMenuChannels(Menu* menu) {
    enum ProbeResult { FatalError = -128, NoCard = -3, WrongDevice = -2, Busy = -1 };
    const s32 noChannel = 99;
    s32 state = menu->state;
    s32 i;
    s32 selected = noChannel;
    ProbeMemoryCards(menu->cards);
    for (i = 1; i >= 0; --i) {
        if (menu->cards->channels[i].present) {
            SetCardChannelPresence(menu, &menu->channels[i], true);
            selected = i;
        } else {
            SetCardChannelPresence(menu, &menu->channels[i], false);
        }
    }
    if (selected == noChannel) {
        for (i = 0; i < 2; ++i) {
            switch (menu->cards->channels[i].result) {
            case WrongDevice:
                menu->Show(10, i, 0);
                return WaitDialog;
            case FatalError:
                switch (menu->mode) {
                case 0:
                case 1:
                    menu->Show(15, i, 0);
                    break;
                case 2:
                    menu->Show(0x2C, i, 0);
                    break;
                }
                return WaitDialog;
            case Busy:
                return menu->state;
            case NoCard:
                break;
            }
        }
        switch (menu->mode) {
        case 0:
        case 1:
            state = ShowChannels;
            break;
        case 2:
            menu->Show(0x18, 0, 0);
            state = WaitDialog;
            break;
        }
    } else {
        for (i = 0; i < 2; ++i) {
            if (menu->cards->channels[i].result == WrongDevice) {
                menu->Show(10, i, 0);
            }
        }
        switch (menu->mode) {
        case 0:
        case 1:
            state = ShowChannels;
            break;
        case 2:
            menu->channel = selected;
            state = Mount;
            break;
        }
    }
    return state;
}
} // namespace CardConsole
