#include "disc.h"
#include "game/Camera.h"
#include "game/DisplayCache.h"
#include "game/DvdErrorScreen.h"
#include "game/Light.h"
#include "game/Memory.h"
#include "game/Screen.h"
#include "game/SkyTasks.h"
#include "game/Texture.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"

#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>

extern "C" {
void InitializeGameGraphics();
void DrawDvdErrorScreen(DvdErrorScreen*);
void SubmitSkySample(SkySample*, s32, s32);
u8 IsSkySampleReady(const SkySample*);
}

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void checkErrors(const awl::Disc& disc, DvdErrorScreen& screen) {
    auto* palette = screen.palette;
    check(gDvdErrorScreen == &screen && screen.status == DVD_STATE_END && !screen.HasError(),
          "DVD error screen was not registered with the drive ready");
    check(palette && palette->Count() == 5 && palette->Unpack() == palette,
          "Missing or invalid DVD error palette");
    constexpr u16 widths[]{576, 576, 528, 504, 288};
    constexpr u16 heights[]{72, 48, 72, 96, 24};
    constexpr s32 states[]{DVD_STATE_COVER_OPEN, DVD_STATE_NO_DISK, DVD_STATE_RETRY,
                           DVD_STATE_FATAL_ERROR, DVD_STATE_BUSY};
    // Independent physical location of the first image on GYWEE9 revision 0.
    std::size_t offset = 0x273600;
    const auto before = awl::gx::stats();
    for (u32 i = 0; i < palette->Count(); ++i) {
        const auto* image = palette->Entry(i)->image;
        check(image && image->width == widths[i] && image->height == heights[i] &&
                  image->format == GX_TF_I4 && image->unpacked && image->data &&
                  reinterpret_cast<std::uintptr_t>(image->data) % 32 == 0,
              "Invalid DVD error texture header");
        const auto data = awl::slice(disc.bytes(), offset, widths[i] * heights[i] / 2);
        check(std::memcmp(data.data(), image->data, data.size()) == 0,
              "DVD error image differs from the original I4 bytes");
        offset += data.size();
        screen.status = states[i];
        DrawDvdErrorScreen(&screen);
    }
    const auto after = awl::gx::stats();
    check(after.draws - before.draws == 15 && after.vertices - before.vertices == 60 &&
              after.textures - before.textures == 5 && !after.unsupported,
          "Expected a background, a frame and one textured quad per DVD error");
}

struct Sample : SkySample {
    int reads{};
    void Read() override { ++reads; }
};

void checkFrame(Screen& screen) {
    check(gScreen == &screen && screen.mode == &screen.adjusted && screen.mode->fbWidth == 640 &&
              screen.mode->efbHeight == 448 && screen.drawBuffer == screen.frameBuffers[1],
          "Screen did not initialize the adjusted NTSC mode and back buffer");
    Sample a, b;
    SubmitSkySample(&a, 639, 447);
    SubmitSkySample(&b, 640, 447);
    screen.ReadDrawSync(0);
    check(IsSkySampleReady(&a) && !IsSkySampleReady(&b) && a.reads == 1 && !b.reads &&
              !a.owner && !b.owner && screen.drawToken == 2,
          "Draw sync did not process the pending samples and detach their links");
    screen.UpdateFrameBuffer();
    screen.BeginFrame();
    screen.SetDrawSync();
    SubmitSkySample(&a, 639, 448);
    SubmitSkySample(&b, 0, 0);
    screen.ReadDrawSync(0);
    check(!IsSkySampleReady(&a) && IsSkySampleReady(&b) && a.reads == 1 && b.reads == 1 &&
              screen.drawToken == 1 && screen.drawBuffer == screen.frameBuffers[0],
          "Second draw sync did not update the sample bounds and switch buffers");
}

void checkCamera() {
    Camera camera;
    check(gCamera == &camera && !camera.active && !camera.View() && camera.Direction()->z == 1,
          "Camera started with an invalid view");
    Mtx view;
    PSMTXIdentity(view);
    view[0][3] = -2;
    view[2][3] = -5;
    camera.SetView(view);
    const Vec target{2, 0, 1};
    check(camera.active && camera.View() == view && camera.Position()->x == 2 &&
              camera.Position()->z == 5 && camera.Direction()->z == -1 && camera.Depth(&target) == 4,
          "Camera did not use the inverse view to compute position and depth");
    camera.Reset();
    check(!camera.active, "Camera did not deactivate on reset");
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Expected the path to a GYWEE9 revision 0 ISO");
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    DVDInit();
    Memory::Initialize();
    DvdErrorScreen errors;
    Screen screen;
    displayCacheEnabled = true;
    InitializeGameGraphics();
    check(!displayCacheEnabled && lightingEnabled && ambientLight.a == 255 && !lightCount,
          "Graphics did not initialize the display cache and lights");
    checkCamera();
    check(!gCamera, "The camera singleton survived destruction");
    checkErrors(disc, errors);
    checkFrame(screen);
} catch (const std::exception& error) {
    std::cerr << "Graphics startup test failed. " << error.what() << '\n';
    return 1;
}
