#include "dolphin/types.h"

struct VolumeFade {
    s64 started;
    u16 duration;
    u8 target;
    u8 initial;
};

extern "C" s64 OSGetTime();

#ifdef AWL_HOST
static vu32* const busClock = &__OSBusClock;
#else
static vu32* const busClock = reinterpret_cast<vu32*>(0x800000F8);
#endif

static inline s64 Milliseconds() {
    return OSGetTime() / ((*busClock >> 2) / 1000);
}

extern "C" u8 GetFadedVolume(VolumeFade* fade);

extern "C" VolumeFade* InitVolumeFade(VolumeFade* fade, u8 volume) {
    fade->started = Milliseconds();
    fade->duration = 0;
    fade->target = volume;
    fade->initial = 0;
    return fade;
}

extern "C" void StartVolumeFade(VolumeFade* fade, u8 volume, u16 duration) {
    fade->initial = GetFadedVolume(fade);
    fade->started = Milliseconds();
    fade->target = volume;
    fade->duration = duration;
}

extern "C" u8 GetFadedVolume(VolumeFade* fade) {
    f64 progress =
        fade->duration == 0 ? 1.0 : (f64)(Milliseconds() - fade->started) / fade->duration;
    if (progress >= 1.0) {
        return fade->target;
    }
    return fade->initial + progress * (fade->target - fade->initial);
}
