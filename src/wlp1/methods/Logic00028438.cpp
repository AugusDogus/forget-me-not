#include "game/SeedMaker.h"
#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/CropItem.h"
#include "game/Field.h"
#include "game/Rucksack.h"
#include "game/ScreenEffect.h"
#include "game/ConsoleItem.h"
#include "wlp1/ToolShelf.h"
#ifdef AWL_HOST
#include "game/MessagePlayer.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif

inline void SeedShelf::CloseShelf() {
    result.current = SeedMakerPage;
    result.next = Exit;
    result.field0C = 0;
    state = 4;
}

namespace SeedShelfMenu {

enum ShelfMessage {
    NoRoom,
    NoCrops,
    ConfirmOutput,
    ConfirmInput,
    FirstStage,
    SecondStage,
    ThirdStage,
    InputAccepted,
    Description
};

struct ShelfState {
    s32 field00;
    ShelfResult result;
};

extern "C" {
extern u32 padCopyStatus[];
#ifdef AWL_HOST
extern ConversationWindow* gDialogTask;
#else
extern ShelfState* gRuntimeState;
extern void* gDialogTask;
extern u8* gSaveGame;
#endif

void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
#ifndef AWL_HOST
s32 PlaySoundEffect(void*, u16, s32);
#endif
void HandleSeedShelfNavigation(SeedShelf*, u32, u32);
void SelectSeedShelfSlot(SeedShelf*, u32);
void RefreshSeedShelfCaption(SeedShelf*);

s32 UpdateSeedShelfInput(SeedShelf* self) {
    u32 repeat = padCopyStatus[3];
    u32 pressed = padCopyStatus[2];
    self->Dispatch();
    if (!self->HandleInput(repeat, pressed)) {
        HandleSeedShelfNavigation(self, repeat, pressed);
    }
    return 0;
}

s32 FinishSeedShelfExit(SeedShelf* self) {
    if (!gScreenEffects->fade.IsFading()) {
#ifdef AWL_HOST
        gRuntimeState->field04 = self->result.current;
        gRuntimeState->field08 = self->result.next;
        gRuntimeState->field0C = self->result.status;
        gRuntimeState->coordinates.x = self->result.field0C;
        gRuntimeState->coordinates.y = self->result.field10;
        gRuntimeState->coordinates.z = self->result.field14;
#else
        gRuntimeState->result = self->result;
#endif
        self->finished = true;
        self->state = 6;
        return 1;
    }
    return 0;
}

void HandleSeedShelfNavigation(SeedShelf* self, u32 repeat, u32 pressed) {
    if (pressed & 0x1000) {
        PlaySoundEffect(self->audio, 3, 0);
        self->CloseShelf();
    } else if (pressed & 0x200) {
        PlaySoundEffect(self->audio, 2, 0);
        self->CloseShelf();
    } else if (pressed & 0x100) {
        self->selected->confirm(self, self->selected);
    } else if (pressed & 0x800) {
        self->Queue(Description, 0, 0);
    } else if (repeat & 0x400000) {
        self->selected->category(self, 2, self->selected);
    } else if (repeat & 0x800000) {
        self->selected->category(self, 3, self->selected);
    } else {
        ShelfSlot* slot = self->selected;
        u32 id;
        do {
            if ((repeat & 0x10000) || (repeat & 8)) {
                id = slot->up;
            } else if ((repeat & 0x20000) || (repeat & 4)) {
                id = slot->down;
            } else if ((repeat & 0x40000) || (repeat & 1)) {
                id = slot->left;
            } else if ((repeat & 0x80000) || (repeat & 2)) {
                id = slot->right;
            } else {
                return;
            }
            slot = &self->slots[id];
        } while (slot->widget == NULL);
        if (id != 13) {
            SelectSeedShelfSlot(self, id);
            RefreshSeedShelfCaption(self);
            PlaySoundEffect(self->audio, 1, 0);
        }
    }
}

void RegisterSeedShelfWidgets(SeedShelf* self) {
    TaskManager* tasks = TaskManager::Instance();
    QueueMenuBlending(tasks);
    QueueMenuAgcPass(tasks);
    self->label.Register(tasks);
    for (s32 i = 0; i < 12; ++i) {
        self->models[i].Register(tasks);
        s16 stage = GetSeedMakerProgressStage(self->storage, i);
        if (stage > 0) {
            self->icons[i].Register(tasks);
        }
    }
    self->cursor.Register(tasks);
}

void SelectSeedShelfSlot(SeedShelf* self, u32 id) {
    ShelfSlot* previous = self->selected;
    if (id < 12) {
        self->selected = &self->slots[id];
        Point point;
        self->selected->widget->GetPosition(&point);
        self->label.SetPosition(&point);
    }
    if (self->selected != previous) {
        if (previous)
            previous->focus(self, previous->widget, false);
        if (self->selected)
            self->selected->focus(self, self->selected->widget, true);
    }
}

void PromptSeedShelfAction(SeedShelf* self, ShelfSlot*) {
#ifdef AWL_HOST
    Rucksack& rucksack = gSaveGame->rucksack;
#else
    Rucksack& rucksack = Field<Rucksack>(gSaveGame, 0x50);
#endif
    s32 id = self->selected->id;
    if (IsSeedMakerSlotEmpty(self->storage, id)) {
        if (rucksack.Count(3) != 0U) {
            PlaySoundEffect(self->audio, 3, 0);
            self->Queue(ConfirmInput, 0, 0);
        } else {
            PlaySoundEffect(self->audio, 2, 0);
            self->Queue(NoCrops, 0, 0);
        }
    } else if (GetSeedMakerTimeRemaining(self->storage, id) <= 0) {
        if (rucksack.CanChange(GetSeedMakerItem(self->storage, id), 1)) {
            PlaySoundEffect(self->audio, 3, 0);
            self->Queue(ConfirmOutput, 0, 0);
        } else {
            PlaySoundEffect(self->audio, 2, 0);
            self->Queue(NoRoom, 0, 0);
        }
    } else {
        s16 stage = GetSeedMakerProgressStage(self->storage, id);
        switch (stage) {
        case 1:
            self->Queue(FirstStage, 0, 0);
            break;
        case 2:
            self->Queue(SecondStage, 0, 0);
            break;
        case 3:
            self->Queue(ThirdStage, 0, 0);
            break;
        }
    }
}

void ShowSeedShelfMessage(SeedShelf* self, const ShelfMessage* message) {
    switch (*message) {
    case NoRoom:
        self->Open(0x52, 0, 1, 0x70);
        break;
    case NoCrops:
        self->Open(0x53, 0, 1, 0x70);
        break;
    case ConfirmOutput:
        self->Open(0x54, 0, 1, 0x70);
        break;
    case ConfirmInput:
        self->Open(0x55, 0, 1, 0x70);
        break;
    case FirstStage:
        self->Open(0x56, 0, 1, 0x70);
        break;
    case SecondStage:
        self->Open(0x57, 0, 1, 0x70);
        break;
    case ThirdStage:
        self->Open(0x58, 0, 1, 0x70);
        break;
    case InputAccepted:
        self->Open(0x59, 0, 1, 0x70);
        break;
    case Description:
        if (self->selected->help != 0) {
#ifdef AWL_HOST
            gDialogTask->dialog.kind = 2;
#else
            Field<s32>(gDialogTask, 0x58) = 2;
#endif
            self->Open(self->selected->help, 0, 0, 0x70);
        }
        break;
    }
}
}

#ifdef AWL_HOST
typedef TemporaryMenuText ShelfText;
typedef MenuFormatter ShelfFormatter;
#else
struct ShelfText {
    ShelfText();
    explicit ShelfText(const u8* text);
    virtual ~ShelfText();
    u32 capacity;
    u8* data;
};

struct ShelfFormatter {
    ShelfFormatter();

    virtual ~ShelfFormatter() {}

    const u8* text[8];
    s32 numbers[8];
    u32 arguments[8];
    u32 actor;
};
#endif

extern "C" {
extern void* gMessageBank;
#ifndef AWL_HOST
void FormatMenuItemName(ShelfText*, s32);
#endif
s32 ShowClippedLabel(void*);
void HideClippedLabel(void*);
void SetMenuCaptionName(void*, const ShelfText*);
void ApplyMenuCaptionName(void*);
const u8* GetMessageText(void*, u32, u32);
#ifndef AWL_HOST
u32 MeasureFormattedMessageBytes(ShelfFormatter*, const u8*);
u8* FormatMessageIntoBuffer(ShelfFormatter*, u8*, const u8*);
u8* GetTextBufferData(const ShelfText*);
void ReserveTextBuffer(ShelfText*, u32);
#endif

static inline void SetLabel(SeedShelf* self, const ShelfText& text) {
    SetMenuCaptionName(&self->label, &text);
    ApplyMenuCaptionName(&self->label);
#ifdef AWL_HOST
    self->label.enabled = true;
#else
    Field<bool>(&self->label, 0x255) = true;
#endif
    ShowClippedLabel(&self->label);
}

void RefreshSeedShelfCaption(SeedShelf* self) {
    void* messages = gMessageBank;
    s32 id = self->selected->id;
    if (!IsSeedMakerSlotEmpty(self->storage, id)) {
        s32 item = GetSeedMakerItem(self->storage, id);
        CropItem crop(item);
        ShelfFormatter format;
        ShelfText name;
        ShelfText label;
        if (IsSeedMakerSlotReady(self->storage, id)) {
            s32 amount;
            ReadSeedMakerOutput(self->storage, &item, &amount, id);
            const u8* pattern = GetMessageText(messages, 0x41, 0x3F);
            FormatMenuItemName(&name, item);
            format.text[0] = GetTextBufferData(&name);
            format.numbers[0] = amount;
            ReserveTextBuffer(&label, MeasureFormattedMessageBytes(&format, pattern));
            FormatMessageIntoBuffer(&format, GetTextBufferData(&label), pattern);
        } else {
            FormatMenuItemName(&label, item);
        }
        SetLabel(self, label);
    } else if (self->selected->label) {
        ShelfText label(GetMessageText(messages, 0x41, self->selected->label));
        SetLabel(self, label);
    } else {
#ifdef AWL_HOST
        self->label.enabled = false;
#else
        Field<bool>(&self->label, 0x255) = false;
#endif
        HideClippedLabel(&self->label);
    }
}
}

extern const Vec unitScaleVector;
extern Agc seedShelfGraphics;
extern AgcKeys<16> frameKeys_Wlp1_2658;

#ifdef AWL_HOST
struct ShelfFrame {
    explicit ShelfFrame(Agc* agc) : resource(agc), entry(NULL) {}
    Agc* resource;
    AgcFrameData* entry;
};

static inline void SelectSeedShelfFrame(ShelfFrame* frame, u32 index) {
    const AgcKey& key = frameKeys_Wlp1_2658.entries[index];
    frame->entry = frame->resource->Frame(key.root, key.group, key.frame);
}
#else
struct ShelfNode {
    virtual ~ShelfNode() {}

    virtual void Draw() = 0;

    Agc* resource;
    Vec position, rotation, scale;
    s16 alphaOffset[4];

    void ResetAlpha();

    explicit ShelfNode(Agc* agc) : resource(agc), position(origin), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation.x = angles.x;
        rotation.y = angles.y;
        rotation.z = angles.z;
        ResetAlpha();
    }
};

struct ShelfElement : ShelfNode {
    explicit ShelfElement(Agc* agc) : ShelfNode(agc), entry(NULL) {}

    virtual ~ShelfElement() {}

    AgcFrameData* entry;
};

struct ShelfFrame : ShelfElement {
    explicit ShelfFrame(Agc* agc) : ShelfElement(agc) {}

    virtual ~ShelfFrame() {}

    void Draw();
};
#endif

extern "C" {
extern ShelfSlot lbl_2_data_23B8[12];
extern const f32 lbl_2_rodata_135C[];
extern const f32 lbl_2_rodata_1370[];
#ifdef AWL_HOST
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
void SetConsoleItemMovement(ConsoleItem*, bool, f32);
void SetModelPreviewRotation(ModelPreview*, f32, f32, f32);
void SetItemModelPreview(ModelPreview*, s32);
void ClearModelPreview(ModelPreview*);
#else
void SelectSeedShelfFrame(ShelfFrame*, u32);
void ConfigureConsoleItem(MenuPicture*, Agc*, u16, u16, u8, void*);
void SetConsoleItemMovement(void*, u8, f32);
void SetModelPreviewRotation(ShelfNumber*, f32, f32, f32);
void SetItemModelPreview(ShelfNumber*, s32);
void ClearModelPreview(ShelfNumber*);
#endif
void RefreshSeedShelfIcons(SeedShelf*);
void RefreshSeedShelfModels(SeedShelf*);

static inline ShelfSlot* FindSlot(SeedShelf* self, u8 id) {
    for (u32 i = 0; i < self->count; ++i) {
        ShelfSlot* slot = &self->entries[i];
        if (slot->id == id) {
            return slot;
        }
    }
    return NULL;
}

static inline void SetPicture(MenuPicture* picture, const AgcKey& key) {
    u8 root = key.root;
    u8 group = key.group;
    u8 frame = key.frame;
    ConfigureConsoleItem(picture, &seedShelfGraphics, root, group, frame, NULL);
}

static inline void InitLabel(ShelfLabel& label) {
    label.SetDepth(660.0f);
    SetConsoleItemMovement(&label, 1, lbl_2_rodata_135C[0]);
}

void InitializeSeedShelfWidgets(SeedShelf* self) {
    ShelfFrame frame(&seedShelfGraphics);
    for (s32 i = 0; i < 12; ++i) {
        self->slots[i] = lbl_2_data_23B8[i];
    }
    ShelfSlot* slot = FindSlot(self, 0);
    for (s32 i = 0; i < 12; ++i, ++slot) {
        slot->widget = &self->icons[i];
    }
    enum FrameKey { Cursor = 0 };
    SetPicture(&self->cursor, frameKeys_Wlp1_2658.entries[Cursor]);
    self->cursor.SetDepth(1000.0f);
    for (s32 i = 0; i < 12; ++i) {
        ClearModelPreview(&self->models[i]);
    }
    RefreshSeedShelfIcons(self);
    RefreshSeedShelfModels(self);
    InitLabel(self->label);
    self->selected = FindSlot(self, 0);
}

void RefreshSeedShelfIcons(SeedShelf* self) {
    ShelfFrame frame(&seedShelfGraphics);
    Point point;
    const u32 firstSlot = 1;
    const u32 firstStageIcon = 13;
    for (s32 i = 0; i < 12; ++i) {
        s16 stage = GetSeedMakerProgressStage(self->storage, i);
        if (stage > 0) {
            const AgcKey* keys = &frameKeys_Wlp1_2658.entries[stage - 1];
            SetPicture(&self->icons[i], keys[firstStageIcon]);
        }
        SelectSeedShelfFrame(&frame, i + firstSlot);
        point.x = frame.entry->x;
        point.y = frame.entry->y;
        self->icons[i].SetPosition(&point);
        self->icons[i].SetDepth(900.0f);
    }
}

void RefreshSeedShelfModels(SeedShelf* self) {
    enum FrameKey { FirstSlot = 1 };
    enum { SlotCount = 12 };
    ShelfFrame frame(&seedShelfGraphics);
    Point point;
    for (s32 i = 0; i < SlotCount; ++i) {
        if (IsSeedMakerSlotReady(self->storage, i)) {
            ClearModelPreview(&self->models[i]);
            SetItemModelPreview(&self->models[i], GetSeedMakerItem(self->storage, i));
            self->models[i].radius = lbl_2_rodata_1370[0];
            SelectSeedShelfFrame(&frame, i + FirstSlot);
            point.x = frame.entry->x;
            point.y = frame.entry->y;
            self->models[i].SetPosition(&point);
            SetModelPreviewRotation(&self->models[i], -0.5235988f, 0.2617994f, 0.0f);
            self->models[i].SetDepth(720.0f);
        } else {
            ClearModelPreview(&self->models[i]);
        }
    }
}
}
} // namespace SeedShelfMenu
