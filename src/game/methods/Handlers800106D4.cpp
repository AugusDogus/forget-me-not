#include "game/DrawModifier.h"
#include "game/SaveDataManager.h"
#include "game/Weather.h"

struct ScreenFade;

struct AlarmSettings : SaveRecord {
    u8 hour;
    u8 minute;
    u8 enabled;
};

extern const GXColor invalidWeatherFlash;

extern "C" {
void StartScreenFadeToColor(ScreenFade*, GXColor, f32, bool, bool);
extern ScreenFade* gScreenEffectsAlias;
}

void Weather::Transfer(void* data) {
    SaveStream* stream = static_cast<SaveStream*>(data);
    stream->TransferInt(reinterpret_cast<s32*>(&firstChangeTime.ticks));
    stream->TransferInt(reinterpret_cast<s32*>(&secondChangeTime.ticks));
    stream->TransferInt(reinterpret_cast<s32*>(&transitionEnd.ticks));
    stream->Transfer(&forecast, sizeof(forecast));
    stream->Transfer(&state, sizeof(state));
    stream->Transfer(&previous, sizeof(previous));
    stream->Transfer(&firstViewed, sizeof(firstViewed));
    stream->Transfer(&secondViewed, sizeof(secondViewed));
    stream->Transfer(&firstForecast, sizeof(firstForecast));
    stream->Transfer(&secondForecast, sizeof(secondForecast));
    if (stream->mode != SaveStream::Read) {
        return;
    }
    if (state >= 6 || state < 0) {
        StartScreenFadeToColor(gScreenEffectsAlias, invalidWeatherFlash, 0.2f, true, false);
        state = 0;
    }
}

extern "C" {
void TransferAlarmSettings(AlarmSettings* self, SaveStream* stream) {
    stream->Transfer(&self->hour, sizeof(self->hour));
    stream->Transfer(&self->minute, sizeof(self->minute));
    stream->Transfer(&self->enabled, sizeof(self->enabled));
}

void BeginDrawModifier(DrawModifier* self) {
    self->Apply();
}

void EndDrawModifier(DrawModifier* self) {
    self->Reset();
}
}
