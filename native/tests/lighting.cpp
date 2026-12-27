#include "data/formats.h"
#include "disc.h"
#include "game/Camera.h"
#include "game/CameraPreset.h"
#include "game/DayTimer.h"
#include "game/DvdErrorScreen.h"
#include "game/FileManager.h"
#include "game/FrameEvents.h"
#include "game/Light.h"
#include "game/LightingTask.h"
#include "game/Memory.h"
#include "game/Weather.h"
#include "sdk/aram.h"
#include "sdk/dvd.h"
#include "sdk/lighting.h"
#include "sdk/modules.h"

#include <iostream>
#include <stdexcept>

extern "C" {
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
extern GXColor sunlight;
float GetEnvironmentBrightness();
void RelocateLightTable(LightTable*);
void RelocateAmbientLightData(AmbientData*);
void RelocateFogData(FogData*);
void InitializeLightAnimation(LightAnimation*, LightData*);
void TickLightAnimation(LightAnimation*);
void SetLightAnimationProgress(LightAnimation*, f32);
void SampleColorTrackAtProgress(LightCurve*, GXColor*, f32);
void SampleLightColorAtProgress(LightAnimation*, GXColor*, f32);
void SampleFogAnimation(FogAnimation*, GXColor*, GXFogType*, f32*, f32*, f32);
}

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void checkTracks() {
    ColorTrack::Data color{1, 2, {}};
    ScalarTrack::Data scalar{1, 4, {}};
    RotationTrack::Data rotation{1, 8, {}};
    LightData data{};
    data.colorKeys = &color;
    data.angleKeys = data.yKeys = &scalar;
    data.rotationKeys = &rotation;
    LightAnimation light{};
    InitializeLightAnimation(&light, &data);
    SetLightAnimationProgress(&light, 0.25f);
    check(light.color.time == 0.5f && light.angle.time == 1 && light.y.time == 1 &&
              light.rotation.time == 2 && !light.width.data,
          "Lighting channels ignored their durations or initialized a missing channel");
    TickLightAnimation(&light);
    check(light.color.time == 0 && light.angle.time == 0 && light.y.time == 0 &&
              light.rotation.time == 0,
          "A lighting channel advanced before the first frame");
}

void sample(LightingTask& task, float time, GXColor ambient, GXColor sun, float start, float end) {
    GXColor color{};
    SampleColorTrackAtProgress(&task.ambientColor, &color, time);
    check(color.r == ambient.r && color.g == ambient.g && color.b == ambient.b && color.a == 255,
          "Ambient color differs from mapenv.lam");
    SampleLightColorAtProgress(&task.animations[0], &color, time);
    check(color.r == sun.r && color.g == sun.g && color.b == sun.b && color.a == 255,
          "Sun color differs from mapenv.llt");
    GXFogType type{};
    float nearZ, farZ;
    SampleFogAnimation(&task.fogAnimation, &color, &type, &nearZ, &farZ, time);
    check(type == GX_FOG_LIN && color.r == 119 && color.g == 144 && color.b == 191 &&
              nearZ == start && farZ == end,
          "Fog color or clip distances differ from mapenv.lfg");
}

void checkTask(GXColor sun, float brightness) {
    auto* base = AwlCreateLightingTask("lighting", 1, "mapenv.llt", "mapenv.lam", "mapenv.lfg");
    check(base, "Failed to allocate the world lighting task");
    auto& task = *static_cast<LightingTask*>(base);
    check(task.count == 2 && task.animations[1].data == task.table->Entry(1),
          "World lighting table has the wrong native stride");
    RelocateLightTable(task.table);
    RelocateAmbientLightData(task.ambient);
    RelocateFogData(task.fog);
    check(task.animations[0].color.data == task.table->Entry(0)->colorKeys &&
              task.ambientColor.data == task.ambient->colorKeys &&
              task.fogAnimation.start.data == task.fog->start,
          "Second relocation changed lighting tracks");
    sample(task, 0.0f, {67, 72, 82, 255}, {110, 125, 255, 255}, 0, 160);
    sample(task, 0.3125f, {128, 131, 131, 255}, {207, 207, 175, 255}, 50, 225);
    sample(task, 0.5f, {170, 170, 170, 255}, {255, 255, 200, 255}, 80, 250);
    gTasks->Register(base, 0x3003);
    gTasks->BeginUpdate(0);
    check(task.UpdateTask::priority == 0xFF && task.UpdateTask::owner == static_cast<UpdateQueue*>(gTasks),
          "World lighting did not register for the late update");
    gTasks->UpdateQueue::Update(0);
    check(task.DrawTask::priority == 0x2000 && task.DrawTask::owner == static_cast<DrawQueue*>(gTasks),
          "World lighting did not queue a draw");
    gTasks->DrawQueue::Draw(0);
    check(ambientLight.r == 170 && ambientLight.g == 170 && ambientLight.b == 170 &&
              sunlight.r == sun.r && sunlight.g == sun.g && sunlight.b == sun.b &&
              GetEnvironmentBrightness() == brightness,
          "Noon lighting does not match the weather and light tracks");
    check(lightCount == 3 && diffuseLightMask == 1 && specularLightMask == 2 && alphaLightMask == 4,
          "World lighting did not install diffuse, specular and alpha lights");
    AwlReleaseLightingTask(base);
    check(!task.count && !task.table && !task.fog && !task.ambient,
          "Released lighting task retained a file buffer");
    delete base;
}

void checkMalformed(const awl::Disc& disc) {
    auto reject = [](awl::Bytes raw, const char* name) {
        try {
            awl::data::convert(raw, name);
        } catch (const std::runtime_error&) {
            return;
        }
        throw std::runtime_error(std::string("Accepted malformed lighting data in ") + name);
    };
    for (const char* name : {"mapenv.llt", "mapenv.lam", "mapenv.lfg"}) {
        auto raw = disc.file(name);
        reject(raw.first(raw.size() - 1), name);
    }
    const auto fog = disc.file("mapenv.lfg");
    const auto track = awl::be32(fog, 8);
    // Invalid mode, offset, count, duration, timestamp or scalar key.
    for (auto offset : {4u, 8u, track, track + 4, track + 12, track + 8}) {
        awl::data::Buffer bad(fog.begin(), fog.end());
        bad.at(offset) = 0xff;
        bad.at(offset + 1) = 0xff;
        reject(bad, "mapenv.lfg");
    }
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Expected a path to the GYWEE9 revision 0 ISO");
    checkTracks();
    const awl::Disc disc(argv[1]);
    checkMalformed(disc);
    awl::dvd::mount(disc);
    DVDInit();
    ARInit(nullptr, 0);
    ARQInit();
    Memory::Initialize();
    DvdErrorScreen errors;
    check(new ("lighting", 1) FileManager, "Cannot initialize the file manager");
    TaskManager tasks;
    DayTimer day;
    gDayTimer = &day;
    GameClock clock;
    clock.Set(0, 0, 0, 0, 12, 0, 0);
    Weather weather;
    Mtx view;
    PSMTXIdentity(view);
    Camera camera;
    camera.SetView(view);
    CameraPreset preset;
    auto* field = AwlCreateFieldView("lighting", 1, &preset);
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    checkTask({255, 255, 200, 255}, 1.0f);
    SetWeatherImmediately(&weather, 2);
    checkTask({127, 127, 100, 255}, 0.75f);
    check(low == lowArenaAllocationCount && high == highArenaAllocationCount,
          "Reloading world lighting leaked game arena allocations");
    delete field;
    gDayTimer = nullptr;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
