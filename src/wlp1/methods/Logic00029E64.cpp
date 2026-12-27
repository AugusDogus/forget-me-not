#include "game/FrameSelection.h"
#include "wlp1/ToolShelf.h"

#ifndef AWL_HOST
struct ShelfFrame : ShelfFrameData {
    enum { FirstTool = 2, FirstArrow = FirstTool + ToolRack::Count, FirstTab = FirstArrow + 2 };

    ShelfFrame() : ShelfFrameData(&toolShelfGraphics) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation.x = angles.x;
        rotation.y = angles.y;
        rotation.z = angles.z;
        reinterpret_cast<AgcNode*>(this)->ResetAlpha();
        table = consoleStorageElementVtable;
        frame = NULL;
        table = __vt__8AgcFrame;
    }

    ~ShelfFrame() {
        table = __vt__8AgcFrame;
        table = consoleStorageElementVtable;
        table = consoleAgcNodeVtable;
    }

    void Position(u32 index, Point& point) {
        SelectFrame_Wlp1_2BD74(reinterpret_cast<AgcFrameSlot*>(this), index);
        point.x = frame->x;
        point.y = frame->y;
    }
};
#endif

extern AgcKeys<70> frameKeys_Wlp1_2C78;
extern Agc* activeMenu;
extern AgcKey consoleIconKeys[];
extern "C" {
extern ShelfEntry lbl_2_data_2770[];
void ConfigureConsoleItem(void*, Agc*, u16, u16, u8, void*);
void ConfigureIconElement(void*, Agc*, u16, u16, u8, void*);
#ifndef AWL_HOST
void ConfigureMenuTab(void*, Agc*, u16, u16);
#endif
}

static inline void InitBackground(MenuPicture& background, u32 index) {
    ConfigureConsoleItem(&background, &toolShelfGraphics, frameKeys_Wlp1_2C78.entries[index].root,
                frameKeys_Wlp1_2C78.entries[index].group, frameKeys_Wlp1_2C78.entries[index].frame,
                NULL);
    background.SetDepth(1000.0f);
}

static inline void InitArrow(MenuArrow& arrow, u32 index) {
    ConfigureIconElement(&arrow, activeMenu, consoleIconKeys[index].root, consoleIconKeys[index].group,
                consoleIconKeys[index].frame, NULL);
}

static inline ShelfEntry* GetEntry(ToolShelf* self, u8 id) {
    ShelfEntry* entry;
    for (u32 i = 0; i < self->count; i++) {
        entry = &self->table[i];
        if (entry->id == id) {
            return entry;
        }
    }
    return NULL;
}

static inline void CopyEntry(ShelfEntry& entry, const ShelfEntry& other) {
    entry.id = other.id;
    entry.widget = other.widget;
    entry.up = other.up;
    entry.down = other.down;
    entry.left = other.left;
    entry.right = other.right;
    entry.confirm = other.confirm;
    entry.cancel = other.cancel;
    entry.buttonX = other.buttonX;
    entry.buttonY = other.buttonY;
    entry.buttonZ = other.buttonZ;
    entry.previous = other.previous;
    entry.next = other.next;
    entry.category = other.category;
    entry.focus = other.focus;
    entry.labelKind = other.labelKind;
    entry.label = other.label;
    entry.help = other.help;
}

extern "C" void InitializeToolShelfWidgets(ToolShelf* self) {
    ShelfFrame frame;
    Point point;
    InitBackground(self->backgrounds[0], 0);
    InitBackground(self->backgrounds[1], 1);

    InitArrow(self->left, 2);
    frame.Position(ShelfFrame::FirstArrow, point);
    self->left.SetPosition(&point);
    self->left.SetDepth(900.0f);
    InitArrow(self->right, 3);
    frame.Position(ShelfFrame::FirstArrow + 1, point);
    self->right.SetPosition(&point);
    self->right.SetDepth(900.0f);

    for (s32 i = 0; i < ToolRack::Count; i++) {
        const AgcKey* keys = frameKeys_Wlp1_2C78.entries + i * 2;
#ifdef AWL_HOST
        self->tools[i].Set(&toolShelfGraphics, keys[ShelfFrame::FirstTab].root, keys[ShelfFrame::FirstTab].group);
#else
        ConfigureMenuTab(&self->tools[i], &toolShelfGraphics, keys[ShelfFrame::FirstTab].root,
                         keys[ShelfFrame::FirstTab].group);
#endif
        self->tools[i].SetDepth(900.0f);
        if (self->rack->Active(i)) {
            self->tools[i].selected = 1;
        }
    }
    PositionToolShelfContents(self, self->scroll);
    for (s32 i = 0; i < ToolShelf::EntryCount; i++) {
        CopyEntry(self->entries[i], lbl_2_data_2770[i]);
    }
    ShelfEntry* entries = GetEntry(self, 1);
    for (s32 i = 0; i < ToolRack::Count; i++) {
        (entries++)->widget = &self->tools[i];
    }
    self->current = GetEntry(self, 1);
    self->cursor.SetDepth(660.0f);
    SetToolShelfScrollTarget(self, self->current->id);
    UpdateToolShelfScroll(self);
    SelectToolShelfEntry(self, self->current->id);
}
