#include "game/Directions.h"
#include "game/FrameSelection.h"

extern AgcKeys<19> frameKeys_Wlp1_3748;
extern Agc saveLoadGraphics;
extern const u32 labelBlack;
extern const u32 labelWhite;
extern void* gMessageBank;

namespace CardLayout {
struct Point {
    f32 x, y;
};

struct Transform {
    u32 field00;
    virtual void SetPosition(const Point& position);
    virtual void ReservedC();
    virtual void SetDepth(f32 depth);
};

struct Sprite : Transform {
    u8 data[0x154 - 8];
};

struct Label : Transform {
    u8 data[0x98 - 8];
};

struct Channel {
    Sprite icon;
    Sprite highlight;
    Transform anchor;
    u8 data[0xC];
    Label label;
    u8 present;
};

struct Layout {
    u32 icon;
    u32 anchor;
    u32 label;
    u32 message;
};

extern "C" const Layout lbl_2_rodata_16C8[];

#include "game/AgcElement.h"

extern "C" {
void SelectCardMenuFrame(Frame*, u32);
void SetMenuLabelText(Label*, const void*);
void SetMenuLabelColors(Label*, u32, u32);
const void* GetMessageText(void*, s32, s32);
}

inline void SetSprite(Sprite* sprite, const AgcKey& key) {
    ConfigureConsoleItem(sprite, &saveLoadGraphics, key.root, key.group, key.frame, NULL);
}

extern "C" void InitializeCardChannelLayout(void*, Channel* channel, s32 index) {
    Frame frame(&saveLoadGraphics);
    Point point;

    SelectCardMenuFrame(&frame, lbl_2_rodata_16C8[index].anchor);
    point.x = frame.entry->x;
    point.y = frame.entry->y;
    channel->anchor.SetPosition(point);
    channel->anchor.SetDepth(300.0f);

    SetSprite(&channel->icon, frameKeys_Wlp1_3748.entries[13]);
    SelectCardMenuFrame(&frame, lbl_2_rodata_16C8[index].icon);
    point.x = frame.entry->x;
    point.y = frame.entry->y;
    channel->icon.SetPosition(point);
    channel->icon.SetDepth(300.0f);

    SetSprite(&channel->highlight, frameKeys_Wlp1_3748.entries[15]);
    channel->highlight.SetPosition(point);
    channel->highlight.SetDepth(200.0f);

    SelectCardMenuFrame(&frame, lbl_2_rodata_16C8[index].label);
    f32 x = frame.entry->x;
    f32 y = frame.entry->y;
    point.x += x;
    point.y += y;
    SetMenuLabelText(&channel->label, GetMessageText(gMessageBank, 0x41, lbl_2_rodata_16C8[index].message));
    channel->label.SetPosition(point);
    channel->label.SetDepth(200.0f);
    SetMenuLabelColors(&channel->label, labelBlack, labelWhite);
    channel->present = 0;
}
} // namespace CardLayout
