// Compiled with Aurora's Dolphin headers, separately from the original game.
#include "gx_renderer.h"
#include "gx_between_renderer.h"
#ifdef _WIN32
#include "../paths.h"
#endif

#include <aurora/aurora.h>
#include <aurora/event.h>
#include <aurora/gfx.hpp>
#include <dolphin/gx.h>
#include <dolphin/gx/GXAurora.h>
#include <dolphin/vi.h>
#include <png.h>

#include <array>
#include <atomic>
#include <bit>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace awl::gx {
namespace {
struct Renderer {
    Settings settings;
    std::string cache;
    std::string screenshot;
    unsigned resolution{};
    bool filtering{};
    bool pixelLighting{};
    bool started{}, frameOpen{}, quit{};
    std::chrono::steady_clock::time_point midpointDue;
    AuroraReadbackStream color{};
    u64 captureNumber{};
    std::vector<AuroraReadbackStream> depth;
    std::size_t peek{};
};
Renderer state;
std::atomic_bool shuttingDown{};

#ifdef __linux__
void windowIcon(AuroraConfig& config) {
    static constexpr u8 data[] = {
#include "awl_icon.inc"
    };
    constexpr unsigned edge = 256;
    static std::array<u8, edge * edge * 4> pixels;
    png_image icon{};
    icon.version = PNG_IMAGE_VERSION;
    if (png_image_begin_read_from_memory(&icon, data, sizeof(data))) {
        icon.format = PNG_FORMAT_RGBA;
        if (icon.width == edge && icon.height == edge &&
            png_image_finish_read(&icon, nullptr, pixels.data(), 0, nullptr)) {
            config.iconRGBA8 = pixels.data();
            config.iconWidth = icon.width;
            config.iconHeight = icon.height;
        }
        png_image_free(&icon);
    }
    if (!config.iconRGBA8) {
        std::fprintf(stderr, "Cannot read the embedded %ux%u window icon. %s\n", edge, edge, icon.message);
    }
}
#endif

void logMessage(AuroraLogLevel level, const char* module, const char* message, unsigned length) {
    // Dawn also reports intentional device destruction via the lost-device callback.
    if (level == LOG_WARNING && shuttingDown &&
        std::string_view(message, length) == "Device lost: Device was destroyed.") return;
    std::fprintf(stderr, "Aurora %s: %.*s\n", module, int(length), message);
    if (level == LOG_FATAL) unsupported("Aurora", "The graphics backend stopped");
}

void beginFrame() {
    do {
        for (const auto* event = aurora_update(); event && event->type != AURORA_NONE; ++event) {
            if (event->type == AURORA_EXIT) state.quit = true;
            if (event->type != AURORA_SDL_EVENT) continue;
            if (state.settings.event) state.settings.event(event->sdl);
        }
        // Use the same SDL pump for gameplay and options, even on desktops
        // where a minimized surface still accepts new frames.
        const bool paused = !state.settings.headless && !state.quit && state.settings.paused && state.settings.paused();
        state.frameOpen = !paused && aurora_begin_frame();
        if (state.frameOpen || state.quit) return;
        if (state.settings.headless) unsupported("aurora_begin_frame", "Cannot begin offscreen rendering");
        std::this_thread::sleep_for(std::chrono::milliseconds(paused ? 32 : 8));
    } while (!state.quit);
}

void saveFrame(const char* path, u32 width, u32 height) {
    std::vector<u8> rgba(std::size_t(width) * height * 4);
    AuroraReadbackDest result{state.captureNumber, rgba.data(), u32(rgba.size()), GX_FALSE};
    aurora::gfx::synchronize();
    auto instance = aurora::gfx::device().GetAdapter().GetInstance();
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(20);
    while (!AuroraReadbackGet(state.color, &result, 1)) {
        if (std::chrono::steady_clock::now() >= deadline)
            unsupported("GXCopyDisp", "Timed out waiting for the requested screen capture");
        instance.ProcessEvents();
        std::this_thread::yield();
    }
    // XFB scanout is opaque even when the EFB contains destination alpha.
    for (std::size_t i = 3; i < rgba.size(); i += 4) rgba[i] = 255;
    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    image.width = width;
    image.height = height;
    image.format = PNG_FORMAT_RGBA;
#ifdef _WIN32
    auto* output = _wfopen(fromUtf8(path).c_str(), L"wb");
#else
    auto* output = std::fopen(path, "wb");
#endif
    const bool written = output && png_image_write_to_stdio(&image, output, false, rgba.data(), 0, nullptr);
    const bool closed = output && std::fclose(output) == 0;
    if (!written || !closed) {
        const char* reason = image.message[0] ? image.message : std::strerror(errno);
        std::fprintf(stderr, "Could not save %s. %s\n", path, reason);
        unsupported("capture", "Check the destination directory and available disk space");
    }
}

void finishFrame(void* destination, u8 clear, const char* path) {
    u32 width{}, height{};
    if (*path && !AuroraReadbackCaptureColor(state.color, ++state.captureNumber, &width, &height))
        unsupported("GXCopyDisp", "Aurora could not read the embedded framebuffer");
    GXCopyDisp(destination, clear);
    aurora_end_frame();
    if (*path) saveFrame(path, width, height);
}
} // namespace

bool between::canDrawMidpoint() {
    if (!state.frameOpen || state.quit) return false;
    if (state.settings.headless) return true;
    if (!state.settings.midpoint) return false;
    // Prepare GX commands before the deadline. If this field has already
    // passed, leave the remaining time to the next original game picture.
    state.midpointDue = state.settings.midpoint();
    return std::chrono::steady_clock::now() < state.midpointDue;
}

void between::presentMidpoint(const char* path) {
    if (!state.settings.headless) std::this_thread::sleep_until(state.midpointDue);
    finishFrame(nullptr, GX_TRUE, path);
    // Event pumping, depth samples and pending game captures belong to the
    // original frame. Only pump again if the surface needs to be restored.
    state.frameOpen = aurora_begin_frame();
    if (!state.frameOpen) beginFrame();
}

void configure(Settings settings) {
    if (state.started) unsupported("configure", "Configure Aurora before GXInit");
    setAspect(settings.aspect);
    state.cache = settings.cachePath ? settings.cachePath : "";
    state.settings = std::move(settings);
}

void setResolution(unsigned scale) {
    if (scale > 4) unsupported("setResolution", "Use 0 to fit the window or a scale from 1 to 4");
    state.resolution = scale;
    if (state.started) VISetFrameBufferScale(float(scale));
}

void setFiltering(bool enabled) { state.filtering = enabled; }
bool filteringEnabled() noexcept { return state.filtering; }

void setPixelLighting(bool enabled) {
    state.pixelLighting = enabled;
    if (state.started) AuroraSetPixelLighting(enabled);
}

void setFullscreen(bool value) {
    if (state.started && !state.settings.headless) VISetWindowFullscreen(value);
}

bool fullscreen() { return state.started && !state.settings.headless && VIGetWindowFullscreen(); }

void renderer::resize(const Display& picture) {
    if (!state.started) return;
    GXRenderModeObj mode = GXNtsc480IntDf;
    mode.fbWidth = picture.width;
    mode.efbHeight = mode.xfbHeight = picture.height;
    VIConfigure(&mode);
    if (state.settings.headless) aurora_set_surface_size(picture.width, picture.height, 1);
    GXSetDispCopySrc(0, 0, picture.width, picture.height);
    GXSetScissor(0, 0, picture.width, picture.height);
}

void capture(const char* path) {
    if (!path || !*path) unsupported("capture", "Missing PNG destination");
    if (!state.screenshot.empty()) unsupported("capture", "A screen capture is already pending");
    state.screenshot = path;
}

bool shouldQuit() { return state.quit; }
void requestQuit() { state.quit = true; }

void shutdown() {
    if (!state.started) return;
    if (state.frameOpen) aurora_end_frame();
    // synchronize() drains Aurora's render worker. Its last frame can still
    // have GPU staging-buffer maps pending when the backend destroys them.
    aurora::gfx::synchronize();
    const auto submitted = aurora::gfx::queue().OnSubmittedWorkDone(
        wgpu::CallbackMode::WaitAnyOnly, [](wgpu::QueueWorkDoneStatus status, wgpu::StringView) {
            if (status != wgpu::QueueWorkDoneStatus::Success)
                std::fprintf(stderr, "Aurora could not finish the final GPU submission.\n");
        });
    const auto wait = aurora::gfx::device().GetAdapter().GetInstance().WaitAny(submitted, 5'000'000'000);
    if (wait != wgpu::WaitStatus::Success)
        std::fprintf(stderr, "Aurora shutdown could not confirm completion of the last frame.\n");
    AuroraReadbackDestroyStream(state.color);
    for (auto stream : state.depth) AuroraReadbackDestroyStream(stream);
    shuttingDown = true;
    aurora_shutdown();
    shuttingDown = false;
    state = {};
}

namespace renderer {
void initialize() {
    if (state.started) return;
    AuroraConfig config{};
    config.appName = "Harvest Moon: A Wonderful Life";
    config.userPath = config.cachePath = state.cache.empty() ? nullptr : state.cache.c_str();
    config.logCallback = logMessage;
    config.logLevel = LOG_WARNING;
    config.gxProcessingMode = GX_PROCESSING_INLINE;
    config.allowCpuAdapter = true;
    config.emulateXfb = true;
    config.vsync = !state.settings.headless;
    config.windowWidth = display().width;
    config.windowHeight = display().margin ? display().height : 480;
#ifdef __linux__
    if (!state.settings.headless) windowIcon(config);
#endif
    if (state.settings.headless) {
        config.surface.type = AURORA_SURFACE_HEADLESS;
        config.surface.width = config.windowWidth;
        config.surface.height = config.windowHeight;
        config.surface.scale = 1;
    }
    auto info = aurora_initialize(0, nullptr, &config);
    if (info.backend == BACKEND_NULL)
        unsupported("GXInit", "Aurora found no usable graphics adapter. Check the graphics driver");
    if (state.settings.fullscreen) VISetWindowFullscreen(true);
    GXInit(nullptr, 0);
    AuroraSetViewportPolicy(AURORA_VIEWPORT_FIT);
    VISetFrameBufferScale(float(state.resolution));
    AuroraSetDrawsBlocking(true);
    AuroraSetPixelLighting(state.pixelLighting);
    state.color = AuroraReadbackCreateStream();
    state.started = true;
    beginFrame();
}

void copyDisplay(void* destination, std::uint8_t clear) {
    if (!state.started) unsupported("GXCopyDisp", "GXInit has not run");
    if (!state.frameOpen && state.quit) return;
    if (!state.screenshot.empty()) GXDrawDone();
    finishFrame(destination, clear, state.screenshot.c_str());
    state.screenshot.clear();
    state.peek = 0;
    beginFrame();
}

void loadTexture(const Texture& t, std::uint32_t map) {
    alignas(8) GXTexObj obj{};
    if (t.format >= GX_TF_C4 && t.format <= GX_TF_C14X2) {
        GXInitTexObjCI(&obj, t.data, t.width, t.height, GXCITexFmt(t.format), GXTexWrapMode(t.wrapS),
                       GXTexWrapMode(t.wrapT), t.mipmap, t.tlut);
    } else {
        GXInitTexObj(&obj, t.data, t.width, t.height, GXTexFmt(t.format), GXTexWrapMode(t.wrapS),
                     GXTexWrapMode(t.wrapT), t.mipmap);
    }
    GXInitTexObjLOD(&obj, GXTexFilter(t.minFilter), GXTexFilter(t.magFilter),
                    t.minLOD / 16.f, t.maxLOD / 16.f, t.bias / 32.f,
                    t.flags & 1, (t.flags >> 1) & 1, GXAnisotropy(t.flags >> 2));
    GXLoadTexObj(&obj, GXTexMapID(map));
}

void loadPalette(const void* data, std::uint32_t format, std::uint16_t entries, std::uint32_t index) {
    alignas(8) GXTlutObj obj{};
    GXInitTlutObj(&obj, data, GXTlutFmt(format), entries);
    GXLoadTlut(&obj, index);
}

void setArray(std::uint32_t attr, const void* data, std::uint32_t bytes, std::uint8_t stride) {
    GXSetArray(GXAttr(attr), data, bytes, stride, std::endian::native == std::endian::little);
}

void write(const void* value, std::uint32_t size) {
    // These scalar Aurora entry points emit a raw big-endian FIFO word.
    switch (size) {
    case 1: return GXPosition1x8(*static_cast<const u8*>(value));
    case 2: {
        u16 bits;
        std::memcpy(&bits, value, sizeof(bits));
        return GXPosition1x16(bits);
    }
    case 4: {
        u32 bits;
        std::memcpy(&bits, value, sizeof(bits));
        return GXColor1u32(bits);
    }
    case 8: {
        u64 bits;
        std::memcpy(&bits, value, sizeof(bits));
        GXColor1u32(u32(bits >> 32));
        return GXColor1u32(u32(bits));
    }
    default: unsupported("AWLGXWrite", "Invalid scalar size");
    }
}

std::uint32_t depth(std::uint16_t x, std::uint16_t y) {
    // Aurora exposes asynchronous GPU peeks. Sky visibility uses the last
    // completed value per sample, starting at the far plane.
    if (state.peek == state.depth.size()) state.depth.push_back(AuroraReadbackCreateStream());
    const auto stream = state.depth[state.peek++];
    u32 value = GX_MAX_Z24;
    AuroraReadbackDest dest{0, &value, sizeof(value), GX_FALSE};
    AuroraReadbackGet(stream, &dest, 1);
    const AuroraReadbackPeekRequest point{0, AURORA_READBACK_PEEK_Z, x, y};
    if (!AuroraReadbackCapturePeeks(stream, &point, 1))
        unsupported("GXPeekZ", "Aurora could not sample depth on this graphics adapter");
    return value;
}
} // namespace renderer
} // namespace awl::gx
