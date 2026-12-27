#include "game/ConsoleItem.h"
#include "game/Field.h"
#include "game/Message.h"
#include "game/Rucksack.h"

struct FileManager;
struct DialogWindow;
struct MessageFormat;

struct MeasureMessage : Message {
    u32 size;
    MessageFormat* format;
};

struct MenuDialog {
    virtual ~MenuDialog();
    s32 previous;
    s32 current;
    s32 mode;
    s32 type;
    s32 message;
    s32 value;
    bool pending;
};

struct MenuTransition {
    s32 current, next, state;
    s32 field0C, field10, field14;
};

static inline void CopyPosition(Point* output, Point& position) {
    output->x = position.x;
    output->y = position.y;
}

extern "C" {
u32 GetRucksackPageCapacity(const Rucksack*, u32);
void ReleaseAlternateMenuGraphics();
void ReleaseMenuShadows();
void UpdateConsoleItemAnimation(ConsoleItem*);
void DrawConsoleItem(ConsoleItem*);
void UpdateMenuArrowAnimation(void*);
void UpdateModelPreviewActors(void*);
void ReleaseMenuDateLabels();
u32 MeasureFormattedMessageBytes(MessageFormat*, const u8*);
const u8* GetItemName(s32);
const u8* GetFarmCropName(u32);
bool TryOpenDialogueWindow(DialogWindow*, s32, s32, u32, s32, s32, u8, void (*)(u32));
void CloseDialogueWindow(DialogWindow*);
u32 GetMessageTokenLength(const Message*, const u8*);
u32 GetMessageTokenArgument(const Message*, const u8*, s32);
void ReleaseManagedFile(FileManager*, void*);
void CloseDisplayTexturePalette(TexturePalette**);
extern FileManager* gFilesAlias;
extern DialogWindow* gDialogTask;
extern AgcHeader* rucksackHeader;
extern TexturePalette* rucksackTextures;
extern AgcHeader* mapMenuAgcHeader;
extern TexturePalette* mapMenuTexturePalette;

void GetMenuLabelPosition(ConsoleElement* label, Point* output) {
    CopyPosition(output, Field<Point>(label, 8));
}

void DrawConsoleItemIcon(ConsoleItem* item) {
    DrawConsoleItem(item);
}

void GetIconGaugePosition(ConsoleElement* gauge, Point* output) {
    CopyPosition(output, Field<Point>(gauge, 8));
}

void GetListMenuPosition(ConsoleElement* menu, Point* output) {
    CopyPosition(output, Field<Point>(menu, 0x2A4));
}

void GetSpinnerPosition(ConsoleElement* spinner, Point* output) {
    CopyPosition(output, Field<Point>(spinner, 8));
}

void GetNumberPickerPosition(ConsoleElement* picker, Point* output) {
    CopyPosition(output, Field<Point>(picker, 0x514));
}

void GetMenuTabPosition(ConsoleElement* tab, Point* output) {
    CopyPosition(output, Field<Point>(tab, 8));
}

void GetMenuIconPosition(ConsoleElement* icon, Point* output) {
    CopyPosition(output, Field<Point>(icon, 0x1A4));
}

void GetModelPreviewPosition(ConsoleElement* preview, Point* output) {
    CopyPosition(output, Field<Point>(preview, 8));
}

void GetClockLabelPosition(ConsoleElement* clock, Point* output) {
    CopyPosition(output, Field<Point>(clock, 0x1D0));
}

void GetNumberCounterPosition(ConsoleElement* counter, Point* output) {
    CopyPosition(output, Field<Point>(counter, 0x58));
}

void GetMoneyCounterPosition(ConsoleElement* counter, Point* output) {
    CopyPosition(output, Field<Point>(counter, 0xF0));
}

void GetIconElementPosition(ConsoleElement* icon, Point* output) {
    CopyPosition(output, Field<Point>(icon, 0x15C));
}

void GetSplitLabelPosition(ConsoleElement* label, Point* output) {
    CopyPosition(output, Field<Point>(label, 0xC8));
}

void GetCounterLabelPosition(ConsoleElement* label, Point* output) {
    CopyPosition(output, Field<Point>(label, 0x60));
}

void GetConsoleItemPosition(ConsoleItem* item, Point* output) {
    CopyPosition(output, item->position);
}

void QueueMenuDialog(MenuDialog* dialog, s32 type, s32 message, s32 value) {
    dialog->type = type;
    dialog->message = message;
    dialog->value = value;
    dialog->pending = true;
}

void CancelMenuDialog(MenuDialog* dialog) {
    CloseDialogueWindow(gDialogTask);
    dialog->current = -1;
}

void ShowMenuDialog(MenuDialog* dialog, s32 message, u8 flags, s32 mode, s32 y) {
    TryOpenDialogueWindow(gDialogTask, 1, 0x29, message, -1, y, flags, NULL);
    dialog->mode = mode;
}

bool PollRucksackMenuResult(void* menu, MenuTransition* result) {
    if (result) {
        *result = Field<MenuTransition>(menu, 0x549C);
    }
    return Field<bool>(menu, 0x5498);
}

u32 GetRucksackPageCount(void* menu) {
    return (GetRucksackPageCapacity(Field<Rucksack*>(menu, 0x547C), Field<u32>(menu, 0x548C)) + 24) / 25;
}

void ReleaseRucksackResources() {
    if (rucksackTextures) {
        CloseDisplayTexturePalette(&rucksackTextures);
        rucksackTextures = NULL;
    }
    if (rucksackHeader) {
        ReleaseManagedFile(gFilesAlias, rucksackHeader);
        rucksackHeader = NULL;
    }
    ReleaseMenuDateLabels();
    ReleaseAlternateMenuGraphics();
    ReleaseMenuShadows();
}

void UpdateRucksackWindowWidgets(u8* menu) {
    UpdateConsoleItemAnimation(&Field<ConsoleItem>(menu, 0x47C8));
    UpdateModelPreviewActors(menu + 0x53AC);
    UpdateMenuArrowAnimation(menu + 0x4A4C);
    UpdateMenuArrowAnimation(menu + 0x4BDC);
}

void ReleaseMapMenuResources() {
    if (mapMenuTexturePalette) {
        CloseDisplayTexturePalette(&mapMenuTexturePalette);
        mapMenuTexturePalette = NULL;
    }
    if (mapMenuAgcHeader) {
        ReleaseManagedFile(gFilesAlias, mapMenuAgcHeader);
        mapMenuAgcHeader = NULL;
    }
    ReleaseAlternateMenuGraphics();
}

bool PollMapMenuResult(void* menu, MenuTransition* result) {
    if (result) {
        *result = Field<MenuTransition>(menu, 0xD24);
    }
    return Field<bool>(menu, 0xD20);
}

void UpdateMapCursorAnimation(void* menu) {
    UpdateConsoleItemAnimation(&Field<ConsoleItem>(menu, 0x1A4));
}

bool MeasureLiteralMessageToken(MeasureMessage* reader, const u8* token) {
    reader->size += GetMessageTokenLength(reader, token);
    return false;
}

bool MeasureFarmCropNameToken(MeasureMessage* reader, const u8* token) {
    u32 crop = GetMessageTokenArgument(reader, token, 0);
    u32 size = MeasureFormattedMessageBytes(reader->format, GetFarmCropName(crop));
    u32 length = size;
    if (size) {
        length = size - 1;
    }
    reader->size += length;
    return false;
}

bool MeasureItemNameToken(MeasureMessage* reader, const u8* token) {
    s32 item = GetMessageTokenArgument(reader, token, 0);
    u32 size = MeasureFormattedMessageBytes(reader->format, GetItemName(item));
    u32 length = size;
    if (size) {
        length = size - 1;
    }
    reader->size += length;
    return false;
}
}
