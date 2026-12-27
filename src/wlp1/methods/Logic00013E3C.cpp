#ifdef AWL_HOST
#include "game/Memory.h"
#include "game/MessagePlayer.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "sdk/libc.h"
#include "wlp1/NameEntry.h"

extern "C" {
void LoadNameEntryMenuResources();
void ReleaseNameEntryMenuResources();
void ResetMenuAudio();
void InitializeNameEntryLayout(NameEntry*);
bool InitializeNameEntryModel(NameEntry*);
void ResetNameEntryBuffer(NameEntry*);
void SelectNameEntryButton(NameEntry*, u32);
void RefreshNameEntryLetterSlots(NameEntry*);
void LoadNameEntryKeyboardLabels(NameEntry*, s32);
s32 UpdateNameEntryMenu(NameEntry*);
s32 DrawNameEntryText(NameTextTask*);
void StartNameEntryPrompt(NameEntry*, const MenuRequest&);
void FinishNameEntryPrompt(NameEntry*, const s32&);
bool PollNameEntryResult(NameEntry*, NameEntryResult*);
}

NameEntry::NameEntry()
    : model(500.0f), nameFont(0, labelWhite, labelTransparent),
      keyboardFont(0, labelWhite, labelTransparent), tabs(accept), entries(buttons),
      entryCount(ButtonCount), selected(NULL), audio(gSoundManager), names(&gSaveGame->names),
      drawText(this), index(0), subject(gRuntimeState->field1C), page(0), previousPage(0),
      keys(nameKeys), state(BeginFadeIn), finished(false), result() {
    result.action = result.choice = 32;
    ResetMenuAudio();
    limit = subject >= 4 && subject <= 36 ? 4 : NameInput::Capacity;
    InitializeNameEntryLayout(this);
    InitializeNameEntryModel(this);
    ResetNameEntryBuffer(this);
    SelectNameEntryButton(this, KeyboardButton);
    RefreshNameEntryLetterSlots(this);
    LoadNameEntryKeyboardLabels(this, page);
}

s32 NameEntry::BeginUpdate(u32) { return UpdateNameEntryMenu(this); }
s32 NameTextTask::Draw(u32) { return DrawNameEntryText(this); }
void NameEntry::OnStart(const MenuRequest& request) { StartNameEntryPrompt(this, request); }
void NameEntry::OnFinish(const s32& event) { FinishNameEntryPrompt(this, event); }

NameEditorScene::NameEditorScene(s32 id) : Scene(id), entry(NULL), result() {
    if (!gRuntimeState || gRuntimeState->field1C < 0 || gRuntimeState->field1C >= SavedNames::Count) {
        AwlGameAssert(__FILE__, __LINE__, "Name entry requires a valid saved-name slot");
    }
    result.action = result.choice = 32;
    LoadNameEntryMenuResources();
    entry = new ("SceneConsoleNameEntry.cpp", 33) NameEntry;
    gTasks->Register(entry, 0xE001);
}

NameEditorScene::~NameEditorScene() {
    delete entry;
    ReleaseNameEntryMenuResources();
}

s32 NameEditorScene::Leave() {
    if (entry && PollNameEntryResult(entry, &result)) {
        delete entry;
        entry = NULL;
        gSceneController->Return();
    }
    return 0;
}
#else
#include "game/Field.h"
#include "game/Task.h"

struct MenuRequest;

struct MenuController {
    MenuController();
    virtual ~MenuController();
    virtual void Queue(s32, s32, s32);
    virtual void Close();
    virtual void Dispatch();
    virtual bool HandleInput(u32, u32);
    virtual void Open(s32, s32, s32, s32);
    virtual void OnStart(const MenuRequest&) = 0;
    virtual void OnFinish(const s32&) = 0;

    u8 data[0x1C];
};

struct SceneConsoleNameEntry;

extern "C" {
extern u32 labelWhite;
extern u32 labelTransparent;
extern void* gSoundManager;
extern u8* gSaveGame;
extern void* gRuntimeState;
extern u8 nameKeys[];
void* memset(void*, int, u32);
void SelectMenuTab(void*, s32);
void ResetMenuAudio();
void InitializeNameEntryLayout(SceneConsoleNameEntry*);
bool InitializeNameEntryModel(SceneConsoleNameEntry*);
void ResetNameEntryBuffer(SceneConsoleNameEntry*);
void SelectNameEntryButton(SceneConsoleNameEntry*, u32);
void RefreshNameEntryLetterSlots(SceneConsoleNameEntry*);
void LoadNameEntryKeyboardLabels(SceneConsoleNameEntry*, s32);
}

namespace NameEntryScene {

struct SpritePrefix {
    u32 field00;
};

struct Sprite : SpritePrefix {
    Sprite(void* agc = NULL, s32 root = 0, s32 group = 0, s32 frame = 0, void* target = NULL);
    virtual ~Sprite();
    u8 data[0x14C];
};

struct Model {
    Model(f32);
    ~Model();
    u8 data[0xD0];
};

struct Text {
    Text();
    ~Text();
    u8 data[12];
};

struct Label {
    Label();
    ~Label();
    u8 data[0x98];
};

struct Style {
    virtual ~Style() {}

    u8 data[0x5C];
};

struct CursorTask : DrawTask {
    s32 Draw(u32);
    void* owner;
};

struct Cursor : Sprite {
    Cursor();

    virtual ~Cursor() {}

    Text text;
    Label label;
    Style style;
    CursorTask task;
};

struct FontBase {
    virtual ~FontBase() {}

    u8 data[0x48];
};

struct Font : FontBase {
    Font(s32, u32, u32);

    virtual ~Font() {}
};

struct Tab {
    Tab();
    ~Tab();
    u8 data[0x84];
};

struct TabGroup {
    virtual ~TabGroup() {}

    Tab* tabs;
    s32 count;
    s32 current;

    TabGroup(Tab* array, s32 size) : tabs(array), count(size), current(0) {
        SelectMenuTab(this, current);
    }
};

struct Button {
    u8 id;
    u8 data[0x37];
};

struct ButtonList {
    Button storage[3];
    Button* entries;
    u32 count;
    Button* selected;

    ButtonList() : entries(storage), count(3) {}

    Button* Find(u32 id) {
        for (u32 i = 0; i < count; ++i) {
            if (entries[i].id == id) {
                return &entries[i];
            }
        }
        return NULL;
    }
};

struct Input {
    u8 name[15];
    u8 glyphs[7];
    u8* end;
    s16 length;

    Input() {
        length = 0;
        end = name;
        memset(name, 0, sizeof(name));
        memset(glyphs, 0, sizeof(glyphs));
    }
};

struct TextTask : DrawTask {
    TextTask(SceneConsoleNameEntry* scene) : owner(scene) {}

    s32 Draw(u32);
    SceneConsoleNameEntry* owner;
};

struct Point {
    f32 x, y;
};

extern "C" Point lbl_2_rodata_814;

} // namespace NameEntryScene

struct SceneConsoleNameEntry : Task, virtual MenuController {
    SceneConsoleNameEntry();
    virtual ~SceneConsoleNameEntry();
    s32 BeginUpdate(u32);
    s32 Draw(u32);
    void OnStart(const MenuRequest&);
    void OnFinish(const s32&);

    NameEntryScene::Sprite letters[7];
    NameEntryScene::Sprite background;
    NameEntryScene::Model model;
    NameEntryScene::Cursor cursor;
    NameEntryScene::Font nameFont;
    NameEntryScene::Font keyboardFont;
    NameEntryScene::Text labels[18];
    NameEntryScene::Tab tabs[1];
    NameEntryScene::TabGroup group;
    NameEntryScene::ButtonList buttons;
    void* audio;
    NameEntryScene::Input input;
    void* messages;
    NameEntryScene::TextTask text;
    NameEntryScene::Point keyboard;
    s32 index;
    s32 limit;
    s32 subject;
    s32 page;
    s32 previous;
    u8* characters;
    s32 state;
    bool finished;
    s32 action;
    s32 choice;
    s32 field1160;
    s32 result[3];
};

SceneConsoleNameEntry::SceneConsoleNameEntry()
    : model(500.0f), nameFont(0, labelWhite, labelTransparent),
      keyboardFont(0, labelWhite, labelTransparent), group(tabs, 1), audio(gSoundManager),
      messages(gSaveGame + 0x11D00), text(this), keyboard(NameEntryScene::lbl_2_rodata_814),
      index(0), subject(Field<s32>(gRuntimeState, 0x1C)), page(0), previous(0),
      characters(nameKeys), state(0), finished(false), action(32), choice(32), field1160(0) {
    result[0] = result[1] = result[2] = 0;
    ResetMenuAudio();
    if (subject >= 4 && subject <= 0x24) {
        limit = 4;
    } else {
        limit = 7;
    }
    InitializeNameEntryLayout(this);
    InitializeNameEntryModel(this);
    ResetNameEntryBuffer(this);
    buttons.selected = buttons.Find(2);
    SelectNameEntryButton(this, buttons.selected->id);
    RefreshNameEntryLetterSlots(this);
    LoadNameEntryKeyboardLabels(this, page);
}

SceneConsoleNameEntry::~SceneConsoleNameEntry() {}
#endif
