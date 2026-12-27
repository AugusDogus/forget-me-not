#include "game/Agc.h"
#include "game/Gpl.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "wlp2/TelevisionDisplay.h"
#else
struct RoomDisplay {
    u8 field00[0x78];
    TextureEntry texture;
    u8 field80[0x24];
    u8 layers[3][0x9C];
    s32 count;
};
#endif

#ifdef AWL_HOST
#include "wlp2/RoomTelevision.h"
typedef RoomTelevision ChannelForecast;
#else
struct ChannelForecast {
    enum Region { First, Second };

    u8 field00[0x50];
    void* weather;
    void* reports;
    GplResource* model;
    u8 field5C[0x21C];
    Region region;
    s32 forecast;
};
#endif

extern "C" {
#ifdef AWL_HOST
s16 GetCurrentBroadcastProgram(const BroadcastSchedule*);
#else
s16 GetCurrentBroadcastProgram(void*);
void ConfigureAgcSprite(void*, Agc*, TexturePalette*, u8, u8, u32);
extern Agc televisionGraphics;
extern TexturePalette* televisionTextures;
extern RoomDisplay televisionDisplay;
extern const AgcKey televisionFrameKeys[];
#endif

static inline void ShowProgram(ChannelForecast* self, s32 index) {
#ifdef AWL_HOST
    TelevisionDisplay& televisionDisplay = TelevisionDisplay::Instance();
    televisionDisplay.count = 1;
    televisionDisplay.SetLayer(0, index < 22 ? televisionFrameKeys.programs[index]
                                            : televisionFrameKeys.backgrounds[index - 30]);
#else
    televisionDisplay.count = 1;
    ConfigureAgcSprite(televisionDisplay.layers[0], &televisionGraphics, televisionTextures, televisionFrameKeys[index].root,
                televisionFrameKeys[index].group, televisionFrameKeys[index].frame);
#endif
    self->model->Bind(0, &televisionDisplay.texture);
}

void BindTelevisionBottomChannelScreen(ChannelForecast* self) {
    s32 index = 20;
    if (GetCurrentBroadcastProgram(self->reports) == 4) {
        index = 32;
    }
    ShowProgram(self, index);
}

void BindTelevisionLeftChannelScreen(ChannelForecast* self) {
    ShowProgram(self, 21);
}

void BindTelevisionIdleScreen(ChannelForecast* self) {
    ShowProgram(self, 31);
}
}

struct RoomMessageBuffer {
    RoomMessageBuffer();
    virtual ~RoomMessageBuffer();
    u8* Data() const;
    void Set(const u8* text);

    u32 size;
    u8* data;
};

#ifdef AWL_HOST
typedef RoomTelevision ChannelMessages;
#else
struct ChannelWindow : VirtualSlots<0, 0x1C> {
    virtual void Open(s32, s32, s32, s32) = 0;
};

struct ChannelMessages {
    u8 field00[0x4C];
    ChannelWindow* dialog;
    void* weather;
    void* reports;
    u8 field58[0x220];
    s32 region;
    s32 forecast;
};
#endif

extern "C" {
extern void* gDialogTask;
extern void* gMessageBank;
// Each forecast region has 18 report messages.
extern const u32 lbl_3_rodata_1A54[36] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17,
    18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35,
};
#ifndef AWL_HOST
const u8* GetMessageText(void*, u8, u32);
#endif
void SetDialogueString(void*, s32, const u8*);
void FormatBroadcastReport(void*, RoomMessageBuffer&);
void GetBroadcastEpisodeText(void*, RoomMessageBuffer&);
void GetBroadcastSegmentText(void*, RoomMessageBuffer&);
}

static inline void OpenReport(ChannelMessages* self, void* messages, RoomMessageBuffer& report) {
    SetDialogueString(messages, 0, report.Data());
    self->dialog->Open(0xC6, 1, 1, 0x70);
}

#ifdef AWL_HOST
extern "C" void OpenRoomTelevisionReport(ChannelMessages* self, const MenuRequest& request) {
    const s32 channel = request.type;
#else
extern "C" void OpenRoomTelevisionReport(ChannelMessages* self, const s32& channel) {
#endif
    RoomMessageBuffer report;
    void* messages = gDialogTask;
    switch (channel) {
    case 0: {
        void* text = gMessageBank;
        s32 base = 0;
        switch (self->region) {
        case 0:
            break;
        case 1:
            base = 18;
            break;
        }
        base += self->forecast;
        report.Set(GetMessageText(text, 0x35, lbl_3_rodata_1A54[base]));
        OpenReport(self, messages, report);
        break;
    }
    case 1:
        FormatBroadcastReport(self->reports, report);
        OpenReport(self, messages, report);
        break;
    case 2:
        GetBroadcastEpisodeText(self->reports, report);
        OpenReport(self, messages, report);
        break;
    case 3:
        GetBroadcastSegmentText(self->reports, report);
        OpenReport(self, messages, report);
        break;
    }
}
