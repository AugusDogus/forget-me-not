#ifndef WLP1_NAME_ENTRY_H
#define WLP1_NAME_ENTRY_H

#include "game/ConsoleElement.h"
#include "game/RucksackNavigation.h"

struct NameEntry;
struct Names;

struct NameKey {
    u16 code;
    bool disabled;
};

struct MenuRequest {
    s32 type, message, value;
    bool pending;
};

struct NameDialog {
    virtual ~NameDialog();
    virtual void Queue(s32, s32, s32);
    virtual void Close();
    virtual void Dispatch();
    virtual bool HandleInput(u32, u32);
    virtual void Show(s32, s32, s32, s32);
    virtual void OnStart(const MenuRequest&) = 0;
    virtual void OnFinish(const s32&) = 0;

    s32 previous, current, mode;
    MenuRequest request;
};

struct NameTab : ConsoleElement {
    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);
    u8 data[0x84 - 8];
};

struct NameTabGroup {
    virtual ~NameTabGroup();
    NameTab* tabs;
    s32 count, index;
};

struct NameText {
    virtual ~NameText();
    u32 capacity;
    u8* data;
};

struct NameInput {
    enum Limit { Capacity = 7 };
    u8 text[Capacity * 2 + 1];
    s8 widths[Capacity]; // Encoded bytes per character
    u8* end;
    s16 length;
};

struct NameFont {
    virtual ~NameFont();
    Point pos;
    f32 depth;
    u8 field10[0x10];
    u32 color, shadow, foreground;
    u8 field2C[0x20];

    void SetPosition(f32 x, f32 y) {
        pos.x = x;
        pos.y = y;
    }
};

// Only the ConsoleElement interface and ConsoleItem stride are needed here.
struct NameSprite : ConsoleElement {
    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);
    u8 data[0x154 - 8];
};

struct ModelPreview : ConsoleElement {
    void SetPosition(const Point*);
    void GetPosition(Point*);
    void SetDepth(f32);

    u8 data08[0xB4 - 8];
    f32 depth, width, height, scale, angle, radius;
    bool active, dataCD, visible;
};

struct NameCursor : NameSprite {
    u8 label[0x255 - 0x154];
    bool enabled;
    DrawTask draw;
    NameCursor* owner;
};

struct NameTextTask : DrawTask {
    NameEntry* owner;
};

struct NameEntryResult {
    s32 action;
    s32 choice;
    s32 field08;
    s32 button;
    s32 field10, field14;
};

struct NameEntry : Task, virtual NameDialog {
    enum State {
        BeginFadeIn, FadingIn, BeginInput, ReadingInput, BeginFadeOut, FadingOut, Finished
    };
    enum Button { AcceptButton = 1, KeyboardButton = 2, ButtonCount = 3 };
    enum KeyboardLayout {
        Rows = 6, Columns = 15, KeysPerLabel = 5,
        LabelsPerRow = Columns / KeysPerLabel, KeyCount = Columns * Rows
    };

    NameSprite letters[NameInput::Capacity];
    NameSprite background;
    ModelPreview model;
    NameCursor cursor;
    NameFont nameFont, keyboardFont;
    NameText labels[LabelsPerRow * Rows];
    NameTab accept[1];
    NameTabGroup tabs;
    RucksackButton buttons[ButtonCount];
    RucksackButton* entries;
    u32 entryCount;
    RucksackButton* selected;
    void* audio;
    NameInput input;
    Names* names;
    NameTextTask drawText;
    Point keyboard;
    s32 index;
    s32 limit;
    s32 subject;
    s32 page, previousPage;
    const NameKey* keys;
    State state;
    bool finished;
    NameEntryResult result;
};

extern "C" {
extern NameKey nameKeys[NameEntry::KeyCount];
extern void* gMessageBank;
void SetConsoleItemAlphaOffset(NameSprite*, s16);
void SetConsoleItemSpinZ(NameSprite*, bool, s32);
const u8* GetMessageText(void*, u32, u32);
NameText* AssignTextBufferMessage(NameText*, const u8*);
s32 PlaySoundEffect(void*, s32, s32);
}

#endif
