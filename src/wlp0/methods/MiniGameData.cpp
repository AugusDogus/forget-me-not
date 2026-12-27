#include "game/CameraPreset.h"

struct TimerBounds {
    f32 x, y, width, height;
};

extern const TimerBounds timerBounds[] = {
    {-64.0f, -192.0f, 112.0f, 64.0f},
    {-32.0f, -192.0f, 64.0f, 64.0f},
};
extern const f32 timerTextX[] = {-56.0f, -16.0f};
extern const f32 timerTextY[] = {-176.0f, -176.0f};
extern const u16 timerDigits[] = {
    0x8000, 0x8001, 0x8002, 0x8003, 0x8004,
    0x8005, 0x8006, 0x8007, 0x8008, 0x8009,
};

extern const Vec tombCameraEye = {128.61f, 14.0f, 212.94f};
extern const Vec tombCameraTarget = {115.91f, 6.5f, 216.16f};
extern const Vec tombSoundPosition = {115.91f, 7.0f, 216.16f};
extern const Vec tombCameraUp = {0.0f, 1.0f, 0.0f};

CameraPreset boardCamera = {
    {0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f},
    12.0f, 4.0f / 3.0f, 20.0f, 1.0f, 1024.0f,
};

extern const Vec drinkPlayerPosition = {0.7533f, 0.0f, -5.1f};
extern const Vec drinkPartnerPosition = {0.7533f, 0.0f, -4.2405f};
extern const Vec drinkHostPosition = {0.9533f, 0.0f, -6.8f};
extern const Vec drinkHostTarget = {0.9533f, 0.0f, -6.0f};
extern const u32 drinkStageThresholds[] = {1, 10, 9, 8, 7, 1000};

extern const Vec miniPlayerPosition = {115.91f, 0.0f, 212.19f};
extern const Vec miniPlayerHeading = {0.0f, 0.0f, 1.0f};
extern const Vec miniOpponentPosition = {115.91f, 9.0f, 216.02f};
extern const Vec miniGuidePosition = {115.45f, 0.0f, 219.32f};
extern const Vec miniGhostPosition = {117.29f, 0.0f, 217.13f};

extern const Vec miniPlayerPath[] = {
    {115.91f, 0.0f, 216.82f},
    {115.52f, 0.0f, 216.70f},
    {115.36f, 0.0f, 216.12f},
    {115.50f, 0.0f, 215.55f},
    {115.96f, 0.0f, 215.35f},
    {116.39f, 0.0f, 215.65f},
    {116.44f, 0.0f, 216.24f},
    {116.26f, 0.0f, 216.70f},
    {115.91f, 0.0f, 216.82f},
};

extern const s32 drinkActorIds[] = {0, 14, 26, 13};
extern const Vec drinkGuidePosition = {0.0f, 0.0f, 0.0f};
extern const Vec drinkGuideTarget = {0.0f, 0.0f, 0.0f};
extern const Vec drinkGuideHeading = {0.0f, 0.0f, 0.0f};

// The random choice bounds and the empty supply count live in initialized data.
#ifdef __MWERKS__
#pragma push
#pragma section data_type ".data" ".data"
#endif
u8 drinkChoiceFirst = 0;
u8 drinkChoiceLast = 2;
s32 emptySupplyCount = 0;
#ifdef __MWERKS__
#pragma pop
#endif
