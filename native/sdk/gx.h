#pragma once

#include <chrono>
#include <cstdint>
#include <functional>

union SDL_Event;

namespace awl::gx {

enum class Aspect { Original, Wide, Wide16x10, UltraWide };

struct Settings {
    bool headless{};
    bool fullscreen{};
    Aspect aspect{Aspect::Original};
    const char* cachePath{};
    std::function<void(const SDL_Event&)> event;
    // Keep pumping events without advancing a live, hidden window.
    std::function<bool()> paused;
    // The extra picture is due one NTSC field into a two-field game tick.
    std::function<std::chrono::steady_clock::time_point()> midpoint;
};

struct Stats {
    std::uint64_t calls{}, draws{}, vertices{}, vertexBytes{}, displayLists{};
    std::uint64_t textures{}, copies{}, textureCopies{}, flips{};
    std::uint64_t unsupported{};
    const char* firstUnsupported{};
};

Stats stats();
void configure(Settings settings);
void configureDisplay(std::uint16_t width, std::uint16_t height);
void setAspect(Aspect aspect);
void setResolution(unsigned scale);
void setFiltering(bool enabled);
void setPixelLighting(bool enabled);
void setInterpolation(bool enabled);
void setFullscreen(bool fullscreen);
bool fullscreen();
// Save the next GXCopyDisp to a PNG before clearing the embedded framebuffer.
void capture(const char* pngPath);
void captureMidpoint(const char* pngPath);
bool shouldQuit();
void requestQuit();
void shutdown();
void present(void* xfb);

} // namespace awl::gx
