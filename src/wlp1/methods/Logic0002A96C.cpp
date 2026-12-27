#include "game/Field.h"
#include "game/FrameSelection.h"
#include "wlp1/ToolShelf.h"

#ifdef AWL_HOST
static inline void PositionTools(ToolShelf* self, f32 scroll) {
    PositionToolShelfContents(self, scroll);
}
#else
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

static inline void PositionTools(ToolShelf* self, f32 scroll) {
    ShelfFrame frame;
    Point point;
    Point base;
    s32 x = scroll;
    base.x = -320 - x;
    base.y = -240.0f;
    self->backgrounds[0].SetPosition(&base);
    point.x = 320 - x;
    point.y = -240.0f;
    self->backgrounds[1].SetPosition(&point);
    for (s32 i = 0; i < ToolRack::Count; i++) {
        frame.Position(i + ShelfFrame::FirstTool, point);
        point.x += base.x;
        point.y += base.y;
        self->tools[i].SetPosition(&point);
    }
}

#endif
extern "C" void UpdateToolShelfScroll(ToolShelf* self) {
    f32 remaining = self->remaining;
    f32 step = 0.0f;
    if (remaining > 0.05f || remaining < -0.05f) {
        step = 0.15f * remaining;
        self->remaining -= step;
    }
    self->scroll += step;
    if (self->scroll > 640.0f) {
        self->scroll = 640.0f;
    }
    if (self->scroll < 0.0f) {
        self->scroll = 0.0f;
    }
    PositionTools(self, self->scroll);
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

struct SoundManager;
struct MenuPad;

extern "C" {
extern MenuPad padCopyStatus;
extern SoundManager* gSoundManager;
s32 PlaySoundEffect(SoundManager*, s32, s32);
}

static inline SoundManager* GetSound() {
    return gSoundManager;
}

static inline void ChangePage(ToolShelf* self, f32 offset, u8 id) {
    self->scroll += offset;
    if (self->scroll > 640.0f) {
        self->scroll = 640.0f;
    }
    if (self->scroll < 0.0f) {
        self->scroll = 0.0f;
    }
    PositionTools(self, self->scroll);
    self->current = GetEntry(self, id);
    SelectToolShelfEntry(self, self->current->id);
    self->remaining = 0.0f;
}

extern "C" void HandleToolShelfNavigation(ToolShelf* self, u32 held, u32 pressed) {
    enum Button { Z = 0x10, A = 0x100, B = 0x200, X = 0x400, Y = 0x800, Start = 0x1000 };
    enum Direction { Left = 1, Right = 2, Down = 4, Up = 8 };
    enum Page { Exit = 32 };
    SoundManager* sound = GetSound();
    u8 left = Field<u8>(&padCopyStatus, 0x1C);
    u8 right = Field<u8>(&padCopyStatus, 0x1D);
    if (pressed & Start) {
        PlaySoundEffect(sound, 3, 0);
        self->result.status = 0;
        self->result.next = Exit;
        self->result.field0C = 0;
        self->state = 4;
        return;
    }
    if (pressed & B) {
        PlaySoundEffect(sound, 2, 0);
        self->result.status = 1;
        self->result.next = Exit;
        self->result.field0C = 0;
        self->state = 4;
        return;
    }
    if (pressed & A) {
        self->current->confirm(self, self->current);
        return;
    }
    if (pressed & X) {
        self->current->buttonX(self, self->current);
        return;
    }
    if (pressed & Y) {
        self->current->buttonY(self, self->current);
        return;
    }
    if (pressed & Z) {
        self->current->buttonZ(self, self->current);
        return;
    }
    if ((pressed & 0x01000000) || ((held & 0x01000000) && left >= 0x91)) {
        PlaySoundEffect(sound, 7, 0);
        ChangePage(self, -640.0f, 1);
        return;
    }
    if ((pressed & 0x02000000) || ((held & 0x02000000) && right >= 0x91)) {
        PlaySoundEffect(sound, 7, 0);
        ChangePage(self, 640.0f, 16);
        return;
    }
    if (held & 0x400000) {
        self->current->category(self, 2, self->current);
        return;
    }
    if (held & 0x800000) {
        self->current->category(self, 3, self->current);
        return;
    }

    ShelfEntry* entry = self->current;
    u32 id;
    do {
        if ((held & 0x10000) || (held & Up)) {
            id = entry->up;
        } else if ((held & 0x20000) || (held & Down)) {
            id = entry->down;
        } else if ((held & 0x40000) || (held & Left)) {
            id = entry->left;
        } else if ((held & 0x80000) || (held & Right)) {
            id = entry->right;
        } else {
            return;
        }
        entry = &self->entries[id];
    } while (entry->widget == NULL);

    if (id != 0) {
        SetToolShelfScrollTarget(self, id);
        SelectToolShelfEntry(self, id);
        PlaySoundEffect(sound, 1, 0);
    }
}
