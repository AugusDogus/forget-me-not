#include "game/Agc.h"
#include "game/Directions.h"
#include "game/VectorMath.h"
#include "game/Virtual.h"
#include "game/Field.h"

#ifdef AWL_HOST
#include "game/Agc.inl"
#include "game/Weather.h"
#include "wlp2/RoomTelevision.h"
#include "wlp2/TelevisionDisplay.h"
typedef Point RoomIconPosition;
typedef MenuTab RoomIcon;
typedef RoomTelevision ChannelMenu;
#else
struct RoomIconPosition {
    f32 x, y;
};

struct RoomIcon : VirtualPrefix<4> {
    virtual void SetPosition(const RoomIconPosition&);
    virtual void GetPosition(RoomIconPosition&);
    virtual void SetDepth(f32);
    u8 data[0x7C];
};

struct ChannelMenu {
    u8 field00[0x5C];
    RoomIcon icons[4];
};
#endif

extern "C" {
#ifndef AWL_HOST
extern Agc televisionGraphics;
extern const Vec unitScaleVector;

struct RoomKeyTable {
    AgcKey programs[22];
    AgcKey channels[4][2];
    AgcKey backgrounds[3];
};
#endif

RoomKeyTable televisionFrameKeys = {
    {
        {0, 0, 1},  {1, 0, 1},  {2, 0, 1},  {3, 0, 1},  {4, 0, 0},  {5, 0, 0},
        {6, 0, 0},  {7, 0, 0},  {8, 0, 0},  {9, 0, 1},  {10, 0, 1}, {11, 0, 1},
        {12, 0, 1}, {13, 0, 1}, {14, 0, 1}, {15, 0, 1}, {16, 0, 1}, {17, 0, 1},
        {18, 0, 1}, {19, 0, 1}, {20, 0, 1}, {21, 0, 1},
    },
    {
        {{22, 0, 0}, {22, 1, 0}},
        {{22, 2, 0}, {22, 3, 0}},
        {{22, 4, 0}, {22, 5, 0}},
        {{22, 6, 0}, {22, 7, 0}},
    },
    {{23, 0, 0}, {24, 0, 0}, {25, 0, 1}},
};

extern const RoomIconPosition lbl_3_rodata_19E8[4] = {
    {-230.0f, -172.0f}, {-198.0f, -140.0f}, {-230.0f, -108.0f}, {-262.0f, -140.0f},
};

void ConfigureMenuTab(RoomIcon*, Agc*, u32, u32);
}

#ifndef AWL_HOST
struct RoomAgcNode {
    virtual ~RoomAgcNode() {}

    virtual void Draw() = 0;
    Agc* resource;
    Vec position, rotation, scale;
    s16 alphaOffset[4];

    explicit RoomAgcNode(Agc* agc) : resource(agc), position(origin), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        CopyVector(&rotation, &angles);
        ResetAlpha();
    }

    void ResetAlpha();
};

struct RoomAgcElement : RoomAgcNode {
    explicit RoomAgcElement(Agc* agc) : RoomAgcNode(agc), entry(NULL) {}

    virtual ~RoomAgcElement() {}

    AgcFrameData* entry;
};

struct RoomAgcFrame : RoomAgcElement {
    explicit RoomAgcFrame(Agc* agc) : RoomAgcElement(agc) {}

    virtual ~RoomAgcFrame() {}

    void Draw();
};
#endif

extern "C" void InitializeTelevisionChannelIcons(ChannelMenu* self) {
    s32 i;
#ifdef AWL_HOST
    Agc& televisionGraphics = TelevisionDisplay::Instance().graphics;
    AgcFrame frame(&televisionGraphics);
#else
    RoomAgcFrame frame(&televisionGraphics);
#endif
    for (i = 0; i < 4; ++i) {
        ConfigureMenuTab(&self->icons[i], &televisionGraphics, televisionFrameKeys.channels[i][0].root,
                    televisionFrameKeys.channels[i][0].group);
#ifdef AWL_HOST
        self->icons[i].SetPosition(&lbl_3_rodata_19E8[i]);
#else
        self->icons[i].SetPosition(lbl_3_rodata_19E8[i]);
#endif

        self->icons[i].SetDepth(20.0f);
    }
}

#ifdef AWL_HOST
typedef MenuDialog ChannelDialog;
typedef RoomTelevision ChannelSelection;
#else
struct ChannelDialog : VirtualSlots<0, 0x10> {
    virtual void Close() = 0;
};

struct RoomAudio {
    u8 field00[0x4C];
    void* master;
    u8 field50[4];
    void* tracks;
};

struct ChannelButton {
    u8 field00[0x64];
    bool selected;
    u8 rest[0x1F];
};

struct ChannelSelection {
    u8 field00[0x4C];
    ChannelDialog* dialog;
    void* weather;
    void* reports;
    u8 field58[0x218];
    s32 current;
    s32 next;
    s32 region;
};
#endif

extern "C" {
extern RoomAudio* gSoundManager;
void BindTelevisionWeatherScreen(void*);
void BindTelevisionRightChannelScreen(void*);
void BindTelevisionBottomChannelScreen(void*);
void BindTelevisionLeftChannelScreen(void*);
void BindTelevisionIdleScreen(void*);
void QueueTelevisionChannelReport(void*, s32*);
#ifdef AWL_HOST
void MarkCurrentBroadcastWatched(BroadcastSchedule*, bool);
bool IsDialogueWindowActive();
#else
void* MarkWeatherForecastViewed(void*, s32);
void MarkCurrentBroadcastWatched(void*, s32);
s32 GetSoundStreamPrefix(s32);
void* FindNextStreamGroupByName(void*, s32, s32);
bool IsDialogueWindowActive(ChannelDialog*);
#endif
void SetStreamChannelVolume(void*, s32, s16);

void SelectRoomTelevisionChannel(ChannelSelection* self, s32 channel) {
    RoomAudio* audio;
    s16 selected;
    switch (channel) {
    case 0:
        BindTelevisionWeatherScreen(self);
        MarkWeatherForecastViewed(self->weather, self->region);
        selected = 0;
        break;
    case 1:
        BindTelevisionRightChannelScreen(self);
        MarkCurrentBroadcastWatched(self->reports, 1);
        selected = 1;
        break;
    case 2:
        BindTelevisionBottomChannelScreen(self);
        selected = 2;
        break;
    case 3:
        BindTelevisionLeftChannelScreen(self);
        selected = 3;
        break;
    case 5:
    default:
        BindTelevisionIdleScreen(self);
        selected = 4;
        break;
    }

#ifdef AWL_HOST
    // Channel 5 is the idle screen. It has no icon.
    for (s32 i = 0; i < 4; ++i) {
        self->icons[i].SetSelected(i == channel);
    }
    self->channel = self->nextChannel = channel;
#else
    Field<ChannelButton>(reinterpret_cast<u8*>(self) + self->current * sizeof(ChannelButton), 0x5C)
        .selected = false;
    (&Field<ChannelButton>(self, 0x5C))[channel].selected = true;
    self->current = channel;
    self->next = channel;
#endif

#ifdef AWL_HOST
    if (IsDialogueWindowActive()) {
#else
    if (IsDialogueWindowActive(self->dialog)) {
#endif
        self->dialog->Close();
    }
#ifdef AWL_HOST
    QueueTelevisionChannelReport(self, &self->nextChannel);
#else
    QueueTelevisionChannelReport(self, &self->next);
#endif

    audio = gSoundManager;
    for (s16 i = 0; i < 4; ++i) {
        void* track = FindNextStreamGroupByName(audio->tracks, GetSoundStreamPrefix(5), 0);
        if (track) {
            SetStreamChannelVolume(track, i == selected ? 127 : 0, i);
        }
    }
}
}
