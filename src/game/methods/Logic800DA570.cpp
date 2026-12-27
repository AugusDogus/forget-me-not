#include "game/DayTimer.h"
#include "game/WeatherParticles.h"
#include "game/Wind.h"

extern "C" {
void GetDayTimerWeatherSettings(DayTimer*, WeatherSettings*);
bool UpdateCloudParticle(CloudTask*, Particle*);
}

s32 CloudTask::BeginUpdate(u32) {
    f32 speed = GetInterpolatedWindSpeed(&Wind::Manager::Instance()->speed);
    GetWindDirectionVector(&Wind::Manager::Instance()->direction, &wind);
    PSVECScale(&wind, &wind, speed / 3.0f);

    WeatherSettings settings;
    GetDayTimerWeatherSettings(gDayTimer, &settings);
    WeatherSettings& previous = this->settings;
    if (refresh || previous.start != settings.start || previous.end != settings.end) {
        refresh = false;
        previous = settings;
        FinishTransition();
        Configure(&settings);
    }
    previous = settings;

    Node* tail = &active.tail;
    Node* node = active.head.next;
    while (node != tail) {
        if (UpdateCloudParticle(this, node->value)) {
            Node* expired = node;
            node = node->next;
            Release(expired);
        } else {
            node = node->next;
        }
    }
    gTasks->DrawQueue::Register(this, 0x1005);
    return 0;
}
