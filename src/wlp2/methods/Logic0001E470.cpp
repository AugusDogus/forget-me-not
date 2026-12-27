#include "game/Agc.h"
#include "game/Task.h"
#include "game/Item.h"
#include "game/Random.h"

#ifdef AWL_HOST
#include "wlp2/TelevisionDisplay.h"

TelevisionDisplay& TelevisionDisplay::Instance() {
    // WLP0 and WLP1 import this library even in scenes that never use the TV.
    static TelevisionDisplay display;
    return display;
}

void TelevisionDisplay::SetLayer(u32 index, const AgcKey& key) {
    ConfigureAgcSprite(&layers[index], &graphics, graphics.textures, key.root, key.group, key.frame);
}
#else
struct ScreenLayer {
    ScreenLayer();
    ~ScreenLayer();
    u8 data[0x9C];
};

struct TextureDisplay : DrawTask {
    TextureDisplay();
    virtual ~TextureDisplay();
    s32 Draw(u32);
    virtual void Render() = 0;
    u8 fields[0x8C];
};

struct TelevisionDisplay : TextureDisplay {
    virtual ~TelevisionDisplay();
    void Render();
    ScreenLayer layers[3];
    s32 count;
};

extern "C" {
AgcHeader* televisionHeader;
Agc televisionGraphics;
TexturePalette* televisionTextures;
TelevisionDisplay televisionDisplay;
}
#endif

struct GiftItem {
    explicit GiftItem(s32 id) : data(itemTable) {
        data = &itemTable[id];
    }

    s32 Group() const;

    const ItemInfo* data;
};

#ifdef AWL_HOST
#include "wlp2/states/RoomStates8040E9F8.h"
typedef RoomStates8040E9F8 RoomGreeting;
#else
struct RoomGreeting {
    enum Speaker { First = 0x21, Second, Third };

    u8 field00[0x16C];
    s32 item;
    Speaker speaker;
};
#endif

extern "C" {
extern void* gDialogTask;
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
// Each speaker has ten greeting lines and three responses per gift group.
u32 lbl_3_data_75F0 = 9, lbl_3_data_75F4 = 9, lbl_3_data_75F8 = 9;
u32 lbl_3_data_75FC = 2, lbl_3_data_7600 = 2, lbl_3_data_7604 = 2;
u32 lbl_3_data_7608 = 2, lbl_3_data_760C = 2, lbl_3_data_7610 = 2;
u32 lbl_3_data_7614 = 2, lbl_3_data_7618 = 2, lbl_3_data_761C = 2;
u32 lbl_3_data_7620 = 2, lbl_3_data_7624 = 2, lbl_3_data_7628 = 2;
u32 lbl_3_data_762C = 2, lbl_3_data_7630 = 2, lbl_3_data_7634 = 2;
u32 lbl_3_data_7638 = 2, lbl_3_data_763C = 2, lbl_3_data_7640 = 2;

static inline u32 PickOffset(const u32& lastOffset) {
    return NextRandom() % (lastOffset + 1);
}

void ShowRoomCharacterGreeting(RoomGreeting* self) {
    void* messages = gDialogTask;
    s32 page, line;
    switch (self->speaker) {
    case RoomGreeting::Second:
        page = 6;
        line = 80 + PickOffset(lbl_3_data_75F0);
        break;
    case RoomGreeting::First:
        page = 5;
        line = 77 + PickOffset(lbl_3_data_75F4);
        break;
    case RoomGreeting::Third:
        page = 7;
        line = 88 + PickOffset(lbl_3_data_75F8);
        break;
    }
    TryOpenDialogueWindow(messages, 0, page, line, -1, 0x70, 0, 0);
}

// This handler only runs for a held gift. Group zero has no rucksack page.
void ShowRoomCharacterGiftReaction(RoomGreeting* self) {
    void* messages = gDialogTask;
    s32 page, line;
    switch (self->speaker) {
    case RoomGreeting::Second:
        page = 6;
        switch (GiftItem(self->item).Group()) {
        case 0:
            break;
        case 1:
            line = 96 + PickOffset(lbl_3_data_75FC);
            break;
        case 2:
            line = 93 + PickOffset(lbl_3_data_7600);
            break;
        case 3:
            line = 99 + PickOffset(lbl_3_data_7604);
            break;
        case 4:
            line = 102 + PickOffset(lbl_3_data_7608);
            break;
        case 5:
            line = 90 + PickOffset(lbl_3_data_760C);
            break;
        case 6:
            line = 105 + PickOffset(lbl_3_data_7610);
            break;
        }
        break;
    case RoomGreeting::First:
        page = 5;
        switch (GiftItem(self->item).Group()) {
        case 0:
            break;
        case 1:
            line = 93 + PickOffset(lbl_3_data_7614);
            break;
        case 2:
            line = 90 + PickOffset(lbl_3_data_7618);
            break;
        case 3:
            line = 96 + PickOffset(lbl_3_data_761C);
            break;
        case 4:
            line = 99 + PickOffset(lbl_3_data_7620);
            break;
        case 5:
            line = 87 + PickOffset(lbl_3_data_7624);
            break;
        case 6:
            line = 102 + PickOffset(lbl_3_data_7628);
            break;
        }
        break;
    case RoomGreeting::Third:
        page = 7;
        switch (GiftItem(self->item).Group()) {
        case 0:
            break;
        case 1:
            line = 104 + PickOffset(lbl_3_data_762C);
            break;
        case 2:
            line = 101 + PickOffset(lbl_3_data_7630);
            break;
        case 3:
            line = 107 + PickOffset(lbl_3_data_7634);
            break;
        case 4:
            line = 110 + PickOffset(lbl_3_data_7638);
            break;
        case 5:
            line = 98 + PickOffset(lbl_3_data_763C);
            break;
        case 6:
            line = 113 + PickOffset(lbl_3_data_7640);
            break;
        }
        break;
    }
    TryOpenDialogueWindow(messages, 0, page, line, -1, 0x70, 0, 0);
}
}

TelevisionDisplay::~TelevisionDisplay() {}
