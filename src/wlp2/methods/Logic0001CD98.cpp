#include "game/Agc.h"
#include "game/Task.h"
#include "game/Gpl.h"

struct RoomLayer {
    u8 fields[0x9C];
};

struct ChannelDisplay {
    u8 field00[0x78];
    TextureEntry texture;
    u8 field80[0x24];
    RoomLayer layers[3];
    s32 count;
};

extern "C" {
s32 GetAgcSpriteFrameCount(RoomLayer*);
s32 GetAgcSpriteQuadCount(RoomLayer*, s32);
void* GetAgcSpriteQuadTexture(RoomLayer*, s32, s32);
void DrawAgcSpriteQuad(RoomLayer*, s32, s32);
void UpdateAgcSpriteAnimation(RoomLayer*);
void SetupTextureDisplayStage(ChannelDisplay*, void*);

static inline void DrawLayer(ChannelDisplay* self, s32 i, s32& col) {
    s32 rows = GetAgcSpriteFrameCount(&self->layers[i]);
    for (s32 row = 0; row < rows; ++row) {
        s32 count = GetAgcSpriteQuadCount(&self->layers[i], row);
        for (col = 0; col < count; ++col) {
            void* item = GetAgcSpriteQuadTexture(&self->layers[i], row, col);
            if (item) {
                SetupTextureDisplayStage(self, item);
                DrawAgcSpriteQuad(&self->layers[i], row, col);
            }
        }
    }
    UpdateAgcSpriteAnimation(&self->layers[i]);
}

void RenderRoomTelevisionLayers(ChannelDisplay* self) {
    s32 i, col;
    for (i = 0; i < self->count; ++i) {
        DrawLayer(self, i, col);
    }
}
}

struct MenuRequest;

struct MenuController {
    MenuController();
    virtual ~MenuController();
    virtual void Queue(s32, s32, s32);
    virtual void Close();
    virtual void Dispatch();
    virtual bool HandleInput(u32, u32);
    virtual void Open(s32, s32, s32, s32);
    virtual void OnStart(const MenuRequest&) = 0;
    virtual void OnFinish(const s32&) = 0;

    u8 data[0x1C];
};

struct RoomChannelIcon {
    RoomChannelIcon();
    ~RoomChannelIcon();
    u8 header[0x64];
    bool selected;
    u8 rest[0x1F];
};

struct RoomTelevision : Task, virtual MenuController {
    RoomTelevision(GplResource* model);
    virtual ~RoomTelevision();
    s32 BeginUpdate(u32);
    s32 Draw(u32);
    void OnStart(const MenuRequest&);
    void OnFinish(const s32&);

    void* weather;
    void* reports;
    GplResource* model;
    RoomChannelIcon icons[4];
    s32 state;
    s32 channel, nextChannel;
    s32 region, forecast;
    s32 timer, duration, field288;
    s32 previous, field290, field294;
    bool field298;
};

struct RoomAudio {
    u8 field00[0x4C];
    void* master;
    u8 field50[4];
    void* tracks;
};

extern "C" {
extern RoomAudio* gSoundManager;
extern void* gWeather;
extern u8* gSaveGame;
void SetMusicMasterVolume(void*, s32, s32);
s32 PlaySoundStream(RoomAudio*, s32, s32, s32, s32);
s32 GetSoundStreamPrefix(s32);
void* FindNextStreamGroupByName(void*, s32, s32);
void SetAllStreamChannelVolumes(void*, u8);
void EnableStreamLooping(void*);
void StopAllStreamGroups(void*);
void InitializeTelevisionChannelIcons(RoomTelevision*);
void RollTelevisionForecastRegion(RoomTelevision*);
}

RoomTelevision::RoomTelevision(GplResource* resource)
    : weather(gWeather), reports(gSaveGame + 0x27DE4), model(resource), state(0), channel(5),
      nextChannel(5), timer(32), duration(32), field288(0) {
    previous = field290 = field294 = 0;
    field298 = false;
    RoomAudio* const audio = gSoundManager;
    SetMusicMasterVolume(audio->master, 16, 250);
    PlaySoundStream(audio, 5, 0x8000, 0, 0);
    void* track = FindNextStreamGroupByName(audio->tracks, GetSoundStreamPrefix(5), 0);
    if (track) {
        SetAllStreamChannelVolumes(track, 0);
        EnableStreamLooping(track);
    }
    InitializeTelevisionChannelIcons(this);
    RollTelevisionForecastRegion(this);
}

RoomTelevision::~RoomTelevision() {
    Close();
    StopAllStreamGroups(gSoundManager->tracks);
    SetMusicMasterVolume(gSoundManager->master, 127, 250);
}
