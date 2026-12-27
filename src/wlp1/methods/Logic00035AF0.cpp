#include "game/SaveDataManager.h"
#include "game/MemoryCards.h"
#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/Memory.h"
#include "game/Task.h"

extern Agc saveLoadGraphics;
#ifndef AWL_HOST
extern AgcKeys<19> frameKeys_Wlp1_3748;
extern const u32 labelBlack;
extern const u32 labelWhite;
#endif
extern void* gSoundManager;
extern u32 padCopyStatus[];

#ifdef AWL_HOST
#include "game/Agc.inl"
#include "wlp1/CardConsole.h"
#endif

namespace CardConsole {
#ifdef AWL_HOST
typedef AgcFrame Frame;
typedef MenuTextLabel Label;
typedef ClippedLabel Cursor;
typedef CardChannelWidget Channel;
#else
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

#include "game/AgcElement.h"
#endif
} // namespace CardConsole

#include "wlp1/CardConsole.h"

namespace CardConsole {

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
#ifdef AWL_HOST
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
#else
void SelectCardMenuFrame(Frame*, u32);
#endif
void SetCardChannelPresence(Menu*, Channel*, bool);
}

Menu::Menu()
#ifdef AWL_HOST
    : dialog(this), background(NULL), title(0), cards(NULL), file(NULL), sound(gSoundManager),
      phase(0), mode(4), state(0), selection(0), channel(0), slot(0), changes(0), changedChannels(0),
      finished(false), transferred(0), total(0), active(false), mountResult(0), selected(false),
      mounted(false), formatting(false), creating(false), skipStatus(false) {
#else
    : cards(NULL), file(NULL), sound(gSoundManager), phase(0), mode(4), state(0), selection(0),
      channel(0), slot(0), finished(false), active(false), selected(false), skipStatus(false) {
#endif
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
#ifdef AWL_HOST
        menu->transition.mode = 0x22;
        menu->transition.arg0 = 0;
        menu->phase = 4;
        break;
    default:
        menu->transition.mode = menu->mode == 1 ? 0x20 : 0x21;
        menu->transition.arg0 = 0;
#else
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
#endif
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
#ifdef AWL_HOST
    menu->title.SetPosition(&point);
    menu->title.SetDepth(300.0f);
    menu->cursor.SetDepth(60.0f);
    menu->cursor.enabled = false;
    HideClippedLabel(&menu->cursor);
    Point start = {-160.0f, 0.0f};
    menu->gauge.SetPosition(&start);
    menu->gauge.SetDepth(60.0f);
#else
    menu->title.SetPosition(point);
    menu->title.SetDepth(300.0f);
    menu->cursor.SetDepth(60.0f);
    menu->cursor.visible = false;
    HideClippedLabel(&menu->cursor);
    Point start = {-160.0f, 0.0f};
    menu->panel.SetPosition(start);
    menu->panel.SetDepth(60.0f);
#endif
}

extern "C" void QueueCardMenuDraw(Menu* menu) {
    TaskManager* tasks = TaskManager::Instance();
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    QueueCardTransferGauge(menu, tasks);
#ifdef AWL_HOST
    if (menu->state == SelectChannel) {
        menu->cursor.Register(tasks);
        for (int i = 0; i < 2; ++i) {
            CardChannelWidget& channel = menu->channels[i];
            if (channel.present) {
                channel.highlight.Register(tasks);
            }
            channel.icon.Register(tasks);
            channel.name.Register(tasks);
        }
    }
    if (menu->state >= SelectSlot && menu->state < WriteSlot) {
        menu->cursor.Register(tasks);
        for (int i = 0; i < 2; ++i) {
            CardSlotWidget& slot = menu->slots[i];
            slot.panel.Register(tasks);
            slot.player.Register(tasks);
            slot.chapter.Register(tasks);
            slot.farm.Register(tasks);
            slot.year.Register(tasks);
            slot.season.Register(tasks);
            slot.day.Register(tasks);
            slot.time.Register(tasks);
        }
    }
    menu->title.Register(tasks);
    menu->background.Register(tasks);
#else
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
#endif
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
