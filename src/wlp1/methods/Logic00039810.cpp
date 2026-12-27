#include "game/Directions.h"
#include "game/FrameSelection.h"

extern Agc saveLoadGraphics;
#ifdef AWL_HOST
#include "game/Agc.inl"
#include "wlp1/CardConsole.h"
#else
extern AgcKeys<19> frameKeys_Wlp1_3748;
extern const u32 labelBlack;
extern const u32 labelWhite;
#endif
extern void* gMessageBank;

namespace CardLayout {
#ifdef AWL_HOST
typedef CardChannelWidget Channel;
typedef ConsoleItem Sprite;
typedef MenuTextLabel Label;
typedef AgcFrame Frame;
#else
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

#endif

struct Layout {
    u32 icon;
    u32 anchor;
    u32 label;
    u32 message;
};

extern "C" const Layout lbl_2_rodata_16C8[];

#ifdef AWL_HOST
extern "C" {
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
#else
#include "game/AgcElement.h"

extern "C" {
void SelectCardMenuFrame(Frame*, u32);
#endif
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
#ifdef AWL_HOST
    MenuPoint anchor = {point.x, point.y};
    channel->anchor.SetPosition(anchor);
#else
    channel->anchor.SetPosition(point);
#endif
    channel->anchor.SetDepth(300.0f);

    SetSprite(&channel->icon, frameKeys_Wlp1_3748.entries[13]);
    SelectCardMenuFrame(&frame, lbl_2_rodata_16C8[index].icon);
    point.x = frame.entry->x;
    point.y = frame.entry->y;
#ifdef AWL_HOST
    channel->icon.SetPosition(&point);
#else
    channel->icon.SetPosition(point);
#endif
    channel->icon.SetDepth(300.0f);

    SetSprite(&channel->highlight, frameKeys_Wlp1_3748.entries[15]);
#ifdef AWL_HOST
    channel->highlight.SetPosition(&point);
#else
    channel->highlight.SetPosition(point);
#endif
    channel->highlight.SetDepth(200.0f);

    SelectCardMenuFrame(&frame, lbl_2_rodata_16C8[index].label);
    f32 x = frame.entry->x;
    f32 y = frame.entry->y;
    point.x += x;
    point.y += y;
#ifdef AWL_HOST
    SetMenuLabelText(&channel->name, GetMessageText(gMessageBank, 0x41, lbl_2_rodata_16C8[index].message));
    channel->name.SetPosition(&point);
    channel->name.SetDepth(200.0f);
    SetMenuLabelColors(&channel->name, labelBlack, labelWhite);
#else
    SetMenuLabelText(&channel->label, GetMessageText(gMessageBank, 0x41, lbl_2_rodata_16C8[index].message));
    channel->label.SetPosition(point);
    channel->label.SetDepth(200.0f);
    SetMenuLabelColors(&channel->label, labelBlack, labelWhite);
#endif
    channel->present = 0;
}
} // namespace CardLayout
