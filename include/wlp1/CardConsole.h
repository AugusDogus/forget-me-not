#ifndef WLP1_CARD_CONSOLE_H
#define WLP1_CARD_CONSOLE_H

#ifdef AWL_HOST
#include "game/ConsoleMovie.h"
#include "game/FrameSelection.h"
#include "game/IconGauge.h"
#include "game/MemoryCards.h"
#include "game/MenuAnchor.h"
#include "game/MenuRenderer.h"

struct SaveDataManager;
extern AgcKeys<19> frameKeys_Wlp1_3748;

inline void SelectCardMenuFrame(AgcFrame* frame, u32 index) {
    const AgcKey& key = frameKeys_Wlp1_3748.entries[index];
    frame->entry = frame->resource->Frame(key.root, key.group, key.frame);
}

struct CardChannelWidget {
    CardChannelWidget() : icon(NULL), highlight(NULL), name(0), present(false) {}
    ConsoleItem icon, highlight;
    MenuAnchor anchor;
    MenuTextLabel name;
    bool present;
};

struct CardSlotWidget {
    CardSlotWidget() : panel(NULL), player(1), chapter(1), farm(1), year(1), season(1), day(1), time(1) {}
    ConsoleItem panel;
    MenuTextLabel player, chapter, farm, year, season, day, time;
};
#endif

namespace CardConsole {
#ifdef AWL_HOST
struct Reply {
    s32 choice;
};
#endif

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
#ifdef AWL_HOST
    s32 previous, current, state;
    s32 message, channel, slot;
    bool pending;
#else
    u8 data[0x1C];
#endif
};

#ifndef AWL_HOST
struct Transition {
    s32 scene, mode, field08;
    s32 parameters[3];

    Transition() : scene(0x20), mode(0x20), field08(0) {
        parameters[0] = parameters[1] = parameters[2] = 0;
    }
};

#endif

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
#ifndef AWL_HOST
    virtual void Reserved13C();
    virtual void Reserved140();
#endif
    virtual void OnStart(const void*);
    virtual void OnFinish(const void*);
    virtual void Open(s32, s32, s32, s32);

#ifdef AWL_HOST
    using Dialog::Show;
    void Show(s32 message, s32 mode, s32 flag, s32 width) { Open(message, mode, flag, width); }
    void Ask(s32 kind, s32 number = 0) { Show(kind, channel, number); }
    void Choose(const Reply* reply, s32 yes, s32 no) {
        if (reply->choice == 0) {
            state = yes;
        } else if (reply->choice == 1) {
            state = no;
        }
    }
    bool Detached();

    Dialog* dialog;
    ConsoleItem background;
    ClippedLabel cursor;
    MenuTextLabel title;
    CardChannelWidget channels[2];
    CardSlotWidget slots[2];
    IconGauge gauge;
#else
    Sprite background;
    Cursor cursor;
    Label title;
    Channel channels[2];
    Slot slots[2];
    Panel panel;
#endif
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
#ifdef AWL_HOST
    ConsoleMovie::Transition transition;
#else
    Transition next;
#endif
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
} // namespace CardConsole

#endif
