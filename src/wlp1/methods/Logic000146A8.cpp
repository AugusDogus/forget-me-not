#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameSelection.h"
#include "wlp1/NameEntry.h"

extern const Vec unitScaleVector;
extern u8 consoleAgcNodeVtable[];
extern u8 consoleStorageElementVtable[];
extern u8 __vt__8AgcFrame[];
extern Agc nameEntryGraphics;
extern AgcKeys<8> frameKeys_Wlp1_1AD0;
void SelectFrame_Wlp1_16868(AgcFrameSlot*, u32);

// The local name entry resource uses the AgcFrame layout with module-specific
// base tables during construction and destruction.
struct NameFrame {
    void* table;
    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alpha[4];
    AgcFrameData* frame;

    NameFrame()
        : table(consoleAgcNodeVtable), resource(&nameEntryGraphics), position(origin), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation = angles;
        reinterpret_cast<AgcNode*>(this)->ResetAlpha();
        table = consoleStorageElementVtable;
        frame = NULL;
        table = __vt__8AgcFrame;
    }

    ~NameFrame() {
        table = __vt__8AgcFrame;
        table = consoleStorageElementVtable;
        table = consoleAgcNodeVtable;
    }

    void Position(u32 index, Point& point) {
        SelectFrame_Wlp1_16868(reinterpret_cast<AgcFrameSlot*>(this), index);
        point.x = frame->x;
        point.y = frame->y;
    }
};

struct NameSubject {
    u32 id;
    u16 kind;
    s32 model;
};

extern "C" {
extern const u32 labelWhite;
extern const u32 labelBlack;
extern u8* gSaveGame;
extern RucksackButton lbl_2_data_1A28[NameEntry::ButtonCount];
extern NameSubject lbl_2_data_1770[];
void ConfigureConsoleItem(NameSprite*, Agc*, u16, u16, u8, AgcFrameSlot*);
void ConfigureMenuTab(NameTab*, Agc*, s32, u32);
void SetActorModelPreview(ModelPreview*, s32);
void SetItemModelPreview(ModelPreview*, s32);
void PlayPreviewActorMotion(ModelPreview*, s32, f32);
}

static inline RucksackButton* FindButton(NameEntry* self, u32 id) {
    for (u32 i = 0; i < self->entryCount; ++i) {
        if (self->entries[i].id == id) {
            return &self->entries[i];
        }
    }
    return NULL;
}

static inline void SetupFont(NameFont& font) {
    font.color = labelWhite;
    font.foreground = labelWhite;
    font.shadow = labelBlack;
    font.depth = 800.0f;
}

extern "C" void InitializeNameEntryLayout(NameEntry* self) {
    NameFrame frame;
    Point position;
    ConfigureConsoleItem(&self->background, &nameEntryGraphics, frameKeys_Wlp1_1AD0.entries[0].root,
                frameKeys_Wlp1_1AD0.entries[0].group, frameKeys_Wlp1_1AD0.entries[0].frame, NULL);
    position.x = position.y = 0.0f;
    self->background.SetPosition(&position);
    self->background.SetDepth(1000.0f);
    self->cursor.SetDepth(660.0f);
    // Field accesses for the cursor and preview preserve the module's constant relocations.
    Field<u8>(&self->cursor, 0x255) = 0;
    SetupFont(self->keyboardFont);
    Point origin;
    frame.Position(4, origin);
    self->keyboard = origin;
    SetupFont(self->nameFont);
    frame.Position(3, origin);
    self->nameFont.SetPosition(origin.x, origin.y);
    f32 x = origin.x;
    f32 y = origin.y;
    for (int i = 0; i < NameInput::Capacity; ++i) {
        ConfigureConsoleItem(&self->letters[i], &nameEntryGraphics, frameKeys_Wlp1_1AD0.entries[7].root,
                    frameKeys_Wlp1_1AD0.entries[7].group, frameKeys_Wlp1_1AD0.entries[7].frame,
                    NULL);
        position.x = 12.0f + (x + i * 24);
        position.y = 12.0f + y;
        self->letters[i].SetPosition(&position);
        self->letters[i].SetDepth(900.0f);
    }
    for (int i = 0; i < 1; ++i) {
        ConfigureMenuTab(&self->accept[i], &nameEntryGraphics, frameKeys_Wlp1_1AD0.entries[5].root, 6);
        self->accept[i].SetDepth(900.0f);
    }
    for (int i = 0; i < NameEntry::ButtonCount; ++i) {
        self->buttons[i] = lbl_2_data_1A28[i];
    }
    FindButton(self, NameEntry::AcceptButton)->icon = &self->accept[0];
    FindButton(self, NameEntry::KeyboardButton)->icon = NULL;
}

extern "C" bool InitializeNameEntryModel(NameEntry* self) {
    NameFrame frame;
    Point start, end;
    frame.Position(1, start);
    frame.Position(2, end);
    int width = end.x - start.x;
    int height = end.y - start.y;
    f32 x = start.x + (width >> 1);
    f32 y = start.y + (height >> 1);
    bool show = true;
    NameSubject& subject = lbl_2_data_1770[self->subject];
    switch (subject.kind) {
    case 1:
    case 2:
    case 3:
        SetActorModelPreview(&self->model, subject.model);
        break;
    case 4: {
        s32 dog = Field<s32>(gSaveGame, 0x29A60);
        if (dog != -1) {
            SetActorModelPreview(&self->model, dog);
        } else {
            show = false;
        }
        break;
    }
    case 5: {
        s32 cat = Field<s32>(gSaveGame, 0x29A64);
        if (cat != -1) {
            SetActorModelPreview(&self->model, cat);
        } else {
            show = false;
        }
        break;
    }
    case 6:
        SetItemModelPreview(&self->model, subject.model);
        break;
    case 0:
    case 7:
    default:
        show = false;
        break;
    }
    if (show) {
        Field<bool>(&self->model, 0xCE) = true;
        Field<f32>(&self->model, 0xC8) = width > height ? width : height;
        Point center = {0.0f, 0.0f};
        center.x = x;
        center.y = y;
        self->model.SetPosition(&center);
        self->model.SetDepth(720.0f);
        PlayPreviewActorMotion(&self->model, 0, 0.5f);
    }
    return true;
}
