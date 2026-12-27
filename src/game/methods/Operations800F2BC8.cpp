#include "game/Message.h"
#include "game/Rucksack.h"
#include "game/RucksackPages.h"
#ifdef AWL_HOST
#include "game/TextBuffer.h"
#include "game/RucksackWindow.h"
#include "game/MapMenu.h"
#include <new>
#endif

struct Agc;
struct AgcHeader;
struct TexturePalette;
struct FileManager;
struct SoundManager;
struct MapMenu;

using RucksackPages::Menu;

struct MessageFormat {
#ifdef AWL_HOST
    virtual ~MessageFormat() {}
#else
    const void* vtable;
#endif
    const u8* strings[8];
    s32 numbers[8];
    u32 arguments[8];
    u32 flags;
};

struct MeasureMessage : Message {
    u32 size;
#ifdef AWL_HOST
    MenuFormatter* format;
#else
    MessageFormat* format;
#endif
};

struct NumberFormatter {
    const void* vtable;
    s32 digits;
    u8 pad;
};

#ifndef AWL_HOST
struct TextBuffer {
    const void* vtable;
    u32 capacity;
    u8* data;
};
#endif

extern "C" {
void __register_global_object(void*, void (*)(void*, s32), void*);
void DestroyAgc(void*, s32);
void OnMenuGraphicsLoaded();
void InitializeMenuShadows();
void CacheConsoleDateLabels();
void UpdateMapCursorAnimation(MapMenu*);
void StartMapMenuFadeIn(MapMenu*);
s32 PollMapMenuFadeIn(MapMenu*);
void ActivateMapMenuInput(MapMenu*);
s32 DispatchMapMenuInput(MapMenu*);
void StartMapMenuFadeOut(MapMenu*);
#ifdef AWL_HOST
s32 PollMapMenuFadeOut(MapMenu*);
#else
u8 PollMapMenuFadeOut(MapMenu*);
#endif
void ScheduleMapMenuElements(MapMenu*);
void ResetMessageFormat(MessageFormat*);
#ifndef AWL_HOST
u32 MeasureFormattedMessageBytes(MessageFormat*, const u8*);
#endif
void SetTextBufferMessage(TextBuffer*, const u8*);
const u8* GetLineMessage(u8);
const u8* GetStructureMessage(u8);
s32 PlaySoundEffect(SoundManager*, s32, s32);
Agc* ConstructAgcResource(Agc*);
void SetAgcResources(Agc*, AgcHeader*, TexturePalette*);
u32 GetMessageTokenArgument(const Message*, const u8*, s32);
AgcHeader* LoadManagedFile(FileManager*, const char*);
void LoadDisplayTexturePalette(TexturePalette**, const char*);
extern s32 lbl_80297A8C[];
extern u8 lbl_802ADC6C[];
extern s32 lbl_802BCB8C[];
extern u8 lbl_802F3878[];
extern Agc rucksackMenuAgc;
extern u8 lbl_802F3898[];
extern Agc mapMenuAgc;
extern FileManager* gFilesAlias;
extern AgcHeader* rucksackHeader;
extern TexturePalette* rucksackTextures;
extern AgcHeader* mapMenuAgcHeader;
extern TexturePalette* mapMenuTexturePalette;

#ifdef AWL_HOST
void ShowRucksackSlotHelp(RucksackMenu* menu) {
    s32 item = menu->cursor.item;
#else
void ShowRucksackSlotHelp(Menu* menu) {
    s32 item = reinterpret_cast<const s32&>(menu->fields[0x4A04 - 0x804]);
#endif
    if (s32(menu->selected->labelKind) != RucksackButton::FixedLabel) {
        if (item) {
            menu->Queue(item | 0x10000000, 0, 0);
        }
        return;
    }
    u16 help = menu->selected->help;
    if (help) {
        menu->Queue(help | 0x20000000, 0, 0);
    }
}

void LoadRucksackResources() {
    if (!rucksackHeader) {
        rucksackHeader = LoadManagedFile(gFilesAlias, "rucksack2.agc");
        LoadDisplayTexturePalette(&rucksackTextures, "rucksack2.tpl");
        SetAgcResources(&rucksackMenuAgc, rucksackHeader, rucksackTextures);
        CacheConsoleDateLabels();
        OnMenuGraphicsLoaded();
        InitializeMenuShadows();
    }
}

}

#include "game/Field.h"

extern "C" {
#ifdef AWL_HOST
void CancelRucksackWindowSelection(RucksackMenu* menu) {
    s32& source = menu->source;
    SoundManager* sound = menu->sound;
    if (source == 0) {
        PlaySoundEffect(sound, 2, 0);
        menu->transition.exitMode = 1;
        menu->transition.destination = 32;
        menu->transition.savedCursor = menu->selected->id;
        menu->phase = StartFadeOut;
#else
void CancelRucksackWindowSelection(Menu* menu) {
    s32& source = Field<s32>(menu, 0x5494);
    SoundManager*& sound = Field<SoundManager*>(menu, 0x5484);
    if (source == 0) {
        PlaySoundEffect(sound, 2, 0);
        Field<s32>(menu, 0x54A4) = 1;
        Field<s32>(menu, 0x54A0) = 32;
        u8 selected = menu->selected->id;
        Field<s32>(menu, 0x54A8) = selected;
        Field<s32>(menu, 0x5488) = 4;
#endif
        return;
    }
    if (source == 1) {
        source = 0;
        menu->UpdateFocus();
    } else if (source >= 2 && source < Rucksack::Capacity + 2) {
        source = 0;
        menu->UpdateFocus();
    }
    PlaySoundEffect(sound, 2, 0);
}

void InitializeRucksackAgc() {
    __register_global_object(ConstructAgcResource(&rucksackMenuAgc), &DestroyAgc, lbl_802F3878);
}

void LoadMapMenuResources() {
    if (!mapMenuAgcHeader) {
        mapMenuAgcHeader = LoadManagedFile(gFilesAlias, "map.agc");
        LoadDisplayTexturePalette(&mapMenuTexturePalette, "map.tpl");
        SetAgcResources(&mapMenuAgc, mapMenuAgcHeader, mapMenuTexturePalette);
        OnMenuGraphicsLoaded();
    }
}

s32 BeginMapMenuUpdate(MapMenu* menu, u32) {
    bool draw = true;
    UpdateMapCursorAnimation(menu);
#ifdef AWL_HOST
    u32 phase = menu->state;
#else
    u32 phase = Field<u32>(menu, 0xD1C);
#endif
    switch (phase) {
    case 0:
        StartMapMenuFadeIn(menu);
        draw = false;
        /* fallthrough */
    case 1:
        PollMapMenuFadeIn(menu);
        break;
    case 2:
        ActivateMapMenuInput(menu);
        /* fallthrough */
    case 3:
        DispatchMapMenuInput(menu);
        break;
    case 4:
        StartMapMenuFadeOut(menu);
        /* fallthrough */
    case 5:
        if (PollMapMenuFadeOut(menu)) {
            draw = false;
        }
        break;
    case 6:
    default:
        draw = false;
        break;
    }
    if (draw) {
        ScheduleMapMenuElements(menu);
    }
    return 0;
}

void InitializeMapMenuAgc() {
    __register_global_object(ConstructAgcResource(&mapMenuAgc), &DestroyAgc, lbl_802F3898);
}

MessageFormat* ConstructMessageFormatter(MessageFormat* format) {
#ifdef AWL_HOST
    new (format) MessageFormat;
#else
    format->vtable = lbl_802ADC6C;
#endif
    ResetMessageFormat(format);
    return format;
}

bool MeasureLineMessageToken(MeasureMessage* reader, const u8* token) {
    u8 index = GetMessageTokenArgument(reader, token, 0);
    u32 size = MeasureFormattedMessageBytes(reader->format, GetLineMessage(index));
    u32 length = size;
    if (size) {
        length = size - 1;
    }
    reader->size += length;
    return false;
}

bool MeasureStructureMessageToken(MeasureMessage* reader, const u8* token) {
    u8 index = GetMessageTokenArgument(reader, token, 0);
    u32 size = MeasureFormattedMessageBytes(reader->format, GetStructureMessage(index));
    u32 length = size;
    if (size) {
        length = size - 1;
    }
    reader->size += length;
    return false;
}

NumberFormatter* ConstructNumberFormatter(NumberFormatter* format, s32 digits, u8 pad) {
    format->vtable = lbl_80297A8C;
    format->digits = digits;
    format->pad = pad;
    return format;
}

TextBuffer* ConstructTextBuffer(TextBuffer* buffer) {
#ifdef AWL_HOST
    return new (buffer) TextBuffer;
#else
    buffer->vtable = lbl_802BCB8C;
    buffer->capacity = 0;
    buffer->data = NULL;
    return buffer;
#endif
}

TextBuffer* ConstructTextBufferFromMessage(TextBuffer* buffer, const u8* message) {
    ConstructTextBuffer(buffer);
    SetTextBufferMessage(buffer, message);
    return buffer;
}
}

typedef void (*ModuleInitializer)();
__declspec(section ".ctors") extern ModuleInitializer const init_fn_800F50D8 = InitializeRucksackAgc;
__declspec(section ".ctors") extern ModuleInitializer const init_fn_800F7170 = InitializeMapMenuAgc;

#ifdef AWL_HOST
void RucksackMenu::ShowHelp() { ShowRucksackSlotHelp(this); }
void RucksackMenu::CancelSelection() { CancelRucksackWindowSelection(this); }
s32 MapMenu::BeginUpdate(u32 events) { return BeginMapMenuUpdate(this, events); }
#endif
