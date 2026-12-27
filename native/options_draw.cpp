#include "options.h"

#include "dolphin/gx/GXImmediate.h"
#include "game/AgcWindow.h"
#include "game/ConsoleIcon.h"
#include "game/Frame.h"
#include "game/Preload.h"
#include "game/Screen.h"
#include "hints.h"
#include "input.h"
#include "sdk/audio.h"
#include "sdk/gx_display.h"
#include "wlp1/SystemScene.h"

#include <algorithm>
#include <chrono>
#include <string>
#include <thread>
#include <vector>

extern "C" {
void GXSetCullMode(GXCullMode mode);
void GXSetTevDirect(GXTevStageID stage);
void GXSetNumIndStages(u8 count);
void AwlDrawOptionText(const u8* text, int font, float x, float y, u32 color);
void DrawAgcWindowIfVisible(AgcWindow*);
void BeginAgcDrawPass();
void EndAgcDrawPass();
void SetConsoleIconPosition(ConsoleIcon*, const Point*);
extern Agc* activeMenu;
extern Agc* gWindowAtlas;
}

namespace awl {
namespace {
u32 bookshelfFrame;
constexpr u32 white = 0xffffffff, yellow = 0xffe878ff, mint = 0xc2ffdeff;

// Indices in the US font.tpl. Both the 24 and 16 pixel fonts use the same
// character order. A space is a single MES control, including between words.
int glyph(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'Z') return c - 'A' + 11;
    if (c >= 'a' && c <= 'z') return c - 'a' + 216;
    switch (c) {
    case '-': return 10;
    case '+': return 198;
    case '!': return 203;
    case '&': return 209;
    case '/': return 210;
    case '%': return 215;
    case '\'': return 242;
    case '<': return 243;
    case '>': return 244;
    case '(': return 245;
    case ')': return 246;
    case ',': return 252;
    case '.': return 200;
    case ':': return 262;
    default: return 202; // Question mark
    }
}

void text(std::string_view value, float x, float y, u32 color = white, int font = 1) {
    std::array<u8, 81> encoded{};
    std::size_t offset = 0;
    for (char letter : value.substr(0, 40)) {
        if (letter == ' ') {
            encoded[offset++] = 2;
        } else {
            const int index = glyph(letter);
            encoded[offset++] = 0x80 | (index >> 8);
            encoded[offset++] = index & 255;
        }
    }
    AwlDrawOptionText(encoded.data(), font, x, y, color);
}

void center(std::string_view value, float y, u32 color = white, int font = 1) {
    text(value, 320.f - (font == 0 ? 12.f : 8.f) * value.size(), y, color, font);
}

void cursor(float x, float y) {
    BeginAgcDrawPass();
    ConsoleIcon hand(0, 0.2f);
    hand.SetScale(0.75f, 0.75f);
    const Point position{x, y};
    SetConsoleIconPosition(&hand, &position);
    hand.Draw();
    EndAgcDrawPass();
}

void window(float x, float y, float width, float height) {
    AgcWindow panel{};
    panel.left = x;
    panel.top = y;
    panel.width = width;
    panel.height = height;
    panel.depth = 0.8f;
    panel.color = white;
    panel.root = 5;
    panel.state = Open;
    panel.visible = true;
    panel.timer = {1, 1, 0, 1};
    DrawAgcWindowIfVisible(&panel);
}

// The disc fonts omit several punctuation marks found in SDL key names.
// Keep the longest labels within the 15-character binding column.
std::string keyLabel(SDL_Scancode code) {
    std::string name(hints::keyName(code));
    if (name.size() == 1) {
        switch (name.front()) {
        case '=': return "Equals";
        case '[': return "Left bracket";
        case ']': return "Right bracket";
        case '\\': return "Backslash";
        case '#': return "Hash";
        case ';': return "Semicolon";
        case '`': return "Grave";
        case '"': return "Quote";
        case '$': return "Dollar";
        case '*': return "Asterisk";
        case '@': return "At";
        case '^': return "Caret";
        case '_': return "Underscore";
        case '{': return "Left brace";
        case '|': return "Bar";
        case '}': return "Right brace";
        case '~': return "Tilde";
        default: return name;
        }
    }
    switch (code) {
    case SDL_SCANCODE_KP_MULTIPLY: return "KP multiply";
    case SDL_SCANCODE_KP_EQUALS: return "KP equals";
    case SDL_SCANCODE_KP_EQUALSAS400: return "KP equals AS400";
    case SDL_SCANCODE_RETURN2: return "Return 2";
    case SDL_SCANCODE_THOUSANDSSEPARATOR: return "Thousands sep.";
    case SDL_SCANCODE_DECIMALSEPARATOR: return "Decimal sep.";
    case SDL_SCANCODE_KP_LEFTBRACE: return "KP left brace";
    case SDL_SCANCODE_KP_RIGHTBRACE: return "KP right brace";
    case SDL_SCANCODE_KP_POWER: return "KP power";
    case SDL_SCANCODE_KP_VERTICALBAR: return "KP bar";
    case SDL_SCANCODE_KP_DBLVERTICALBAR: return "KP double bar";
    case SDL_SCANCODE_KP_HASH: return "KP hash";
    case SDL_SCANCODE_KP_AT: return "KP at";
    case SDL_SCANCODE_MEDIA_FAST_FORWARD: return "Fast forward";
    case SDL_SCANCODE_MEDIA_PREVIOUS_TRACK: return "Previous track";
    default: break;
    }
    if (name.starts_with("Keypad ")) name.replace(0, 7, "KP ");
    return name;
}

std::string_view padLabel(SDL_GamepadButton button) {
    switch (button) {
    case SDL_GAMEPAD_BUTTON_SOUTH: return "South";
    case SDL_GAMEPAD_BUTTON_EAST: return "East";
    case SDL_GAMEPAD_BUTTON_WEST: return "West";
    case SDL_GAMEPAD_BUTTON_NORTH: return "North";
    case SDL_GAMEPAD_BUTTON_BACK: return "Back";
    case SDL_GAMEPAD_BUTTON_START: return "Start";
    case SDL_GAMEPAD_BUTTON_LEFT_STICK: return "Left stick";
    case SDL_GAMEPAD_BUTTON_RIGHT_STICK: return "Right stick";
    case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return "Left shoulder";
    case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return "Right shoulder";
    case SDL_GAMEPAD_BUTTON_DPAD_UP: return "D-pad up";
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return "D-pad down";
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return "D-pad left";
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return "D-pad right";
    default: return SDL_GetGamepadStringForButton(button);
    }
}

void project() {
    const auto& view = gx::display();
    GXSetViewport(view.margin, 0, view.contentWidth(), view.height, 0, 1);
    GXSetScissor(0, 0, view.width, view.height);
    f32 projection[4][4];
    C_MTXOrtho(projection, 0, 448, 0, 640, 0, -1);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
    GXSetCullMode(GX_CULL_NONE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_GREATER, 0);
    GXSetZCompLoc(GX_FALSE);
    GXSetNumIndStages(0);
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetFog(GX_FOG_NONE, 0, 1, 0, 1, {});
}

GXTexObj freeze() {
    // Aurora associates the GPU copy with the destination address. Keep it
    // alive across frames, including the original game's next screen copy.
    static std::vector<u8> buffer;
    const auto& view = gx::display();
    buffer.resize(GXGetTexBufferSize(view.width, view.height, GX_TF_RGBA8, GX_FALSE, 1));
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GXSetTexCopySrc(0, 0, view.width, view.height);
    GXSetTexCopyDst(view.width, view.height, GX_TF_RGBA8, GX_FALSE);
    GXCopyTex(buffer.data(), GX_TRUE);
    GXPixModeSync();
    GXInvalidateTexAll();
    GXTexObj image;
    GXInitTexObj(&image, buffer.data(), view.width, view.height, GX_TF_RGBA8, GX_CLAMP, GX_CLAMP, GX_FALSE);
    return image;
}

void backdrop(GXTexObj& image, u32 tint) {
    project();
    const auto& view = gx::display();
    const float frozenWidth = GXGetTexObjWidth(&image);
    // Keep the paused scene at its original scale while changing aspect ratio.
    const float width = std::min(float(view.width), frozenWidth);
    const float crop = (1.f - width / frozenWidth) * 0.5f;
    BeginAgcDrawPass();
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    Mtx identity;
    PSMTXIdentity(identity);
    GXLoadPosMtxImm(identity, GX_PNMTX0);
    GXLoadTexObj(&image, GX_TEXMAP0);
    auto quad = [&](u32 color) {
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        for (const auto [s, t] : {std::pair{0, 0}, {1, 0}, {1, 1}, {0, 1}}) {
            GXPosition2s16(s * 640, t * 448);
            GXColor1u32(color);
            GXTexCoord2f32(s ? 1.f - crop : crop, t);
        }
    };
    if (view.width > frozenWidth) {
        gx::FullFrame full;
        quad(0x000000ff);
    }
    GXSetViewport((view.width - width) / 2, 0, width, view.height, 0, 1);
    quad(tint);
    EndAgcDrawPass();
}

bool titleMenu() {
    if (!gSceneController || gSceneController->currentScene != 42 || !gSceneController->current) return false;
    auto* scene = static_cast<SystemScene*>(gSceneController->current);
    return scene->title && scene->title->state == 3;
}
} // namespace

// The bookshelf uses a separate choice menu, outside the title scene. Only
// show its hint if that menu drew this frame and the launcher has live input.
extern "C" void AwlOfferBookshelfOptions() { bookshelfFrame = GetFrameCount() + 1; }

void Options::draw() const {
    if (!active()) return;
    project();
    std::string_view title;
    switch (page) {
    case Page::Disconnected:
        window(52, 148, 536, 152);
        center("Game paused", 166, mint, 0);
        center("Controller disconnected", 210);
        center("Press Enter or Start to resume", 254, yellow);
        return;
    case Page::Home: title = "Options"; break;
    case Page::Display: title = "Display"; break;
    case Page::Sound: title = "Sound & Rumble"; break;
    case Page::Keyboard: title = "Keyboard"; break;
    case Page::Gamepad: title = "Gamepad"; break;
    case Page::Quit: title = "Quit Game?"; break;
    case Page::QuitError:
    case Page::SaveError: title = "Could not save"; break;
    case Page::Closed: return;
    }
    const int count = rows();
    const int visible = std::min(count, 8);
    const bool binding = page == Page::Keyboard || page == Page::Gamepad;
    const int first = std::clamp(row - visible / 2, 0, count - visible);
    const int top = 224 - (visible * 32 + 104) / 2;
    const int bottom = 448 - top;
    window(52, top, 536, bottom - top);
    center(title, top + 10, mint, 0);
    if (binding) text(std::to_string(row + 1) + "/" + std::to_string(count), 486, top + 16);
    for (int i = first; i < first + visible; ++i) {
        const float y = top + 51 + (i - first) * 32;
        const u32 color = i == row ? yellow : white;
        std::string_view label;
        std::string value;
        if (page == Page::Home) {
            label = destinations[i].label;
        } else if (page == Page::Quit) {
            label = i == 0 ? "No" : "Yes";
        } else if (page == Page::SaveError || page == Page::QuitError) {
            label = i == 0 ? "Retry" : page == Page::QuitError ? "Quit without saving" : "This session only";
        } else if (i == count - 1) {
            label = "Back";
        } else if (i == count - 2) {
            label = "Defaults";
        } else if (page == Page::Display) {
            constexpr std::array names{"Fullscreen", "Aspect ratio", "Resolution", "Motion", "Filtering", "Lighting"};
            static_assert(names.size() == DisplayCount);
            label = names[i];
            switch (i) {
            case Fullscreen: value = settings.fullscreen ? "On" : "Off"; break;
            case AspectRatio: value = formatAspect(settings.aspect); break;
            case Resolution: value = settings.resolution ? std::to_string(settings.resolution) + "x" : "Auto"; break;
            case Motion: value = settings.interpolate ? "Smooth 60 fps" : "Original"; break;
            case Filtering: value = settings.filtering ? "Anisotropic" : "Original"; break;
            case Lighting: value = settings.pixelLighting ? "Per-pixel" : "Original"; break;
            }
        } else if (page == Page::Sound) {
            constexpr std::array names{"Master", "Music", "Effects", "Rumble"};
            const int levels[]{settings.master, settings.music, settings.effects, settings.controls.rumble};
            label = names[i];
            value = std::to_string(levels[i]) + "%";
        } else {
            label = controlName(i);
            value = page == Page::Keyboard ? keyLabel(settings.controls.keys[i])
                                           : padLabel(settings.controls.buttons[i]);
        }
        const float x = value.empty() ? 320.f - 12.f * label.size() : 108.f;
        const bool small = !value.empty() && binding;
        text(label, x, y + (small ? 4 : 0), color, small ? 1 : 0);
        if (!value.empty()) {
            if (i == row && mode == Mode::Capture) value = page == Page::Keyboard ? "Press a key" : "Press a button";
            if (!binding && i == row) value = "< " + value + " >";
            text(value, 570.f - 16.f * value.size(), y + 4, color);
        }
        if (i == row) cursor(x - 7, y - 7);
    }
    std::string_view guide = usingPad ? "D-pad Move  South OK  East Back" : "Arrows Move  Enter OK  Esc Back";
    if (mode == Mode::Capture) guide = page == Page::Keyboard ? "Used keys swap   Esc Cancel" : "Buttons swap   Guide/Esc Cancel";
    else if (mode == Mode::Reset) guide = usingPad ? "Reset page?  South Yes  East No" : "Reset page?  Enter Yes  Esc No";
    else if (page == Page::Quit) guide = "Unsaved progress will be lost.";
    else if (page == Page::SaveError || page == Page::QuitError) guide = "Check settings.ini permissions";
    center(guide, bottom - 30, mint);
}

void Options::run(Input& input) {
    if (!gWindowAtlas || !activeMenu || !gPreloadManager || !gPreloadManager->groups[0].textures) return;
    if (input.takeGamepadLoss()) open(Page::Disconnected);
    const bool title = titleMenu();
    const bool bookshelf = bookshelfFrame && bookshelfFrame == GetFrameCount();
    if (!saved && !title && !bookshelf) return;
    f32 projection[GX_PROJECTION_SZ];
    GXGetProjectionv(projection);
    if (saved) {
        input.suspend(true);
        if (active()) {
            audio::pause(true);
            auto image = freeze();
            while (active() && !gx::shouldQuit()) {
                const auto next = std::chrono::steady_clock::now() + std::chrono::milliseconds(16);
                backdrop(image, 0xaaaaaaff);
                draw();
                GXCopyDisp(gScreen->drawBuffer, GX_TRUE);
                std::this_thread::sleep_until(next);
            }
            if (!gx::shouldQuit()) backdrop(image, white);
        }
        input.configure(settings.controls);
        input.resumeFromMenu(usingPad);
        audio::setLevels(settings.master, settings.music, settings.effects);
        audio::pause(false);
        saved.reset();
    }
    if ((title || bookshelf) && !gx::shouldQuit()) {
        project();
        center("Options  (Esc or Back + Start)", title ? 398 : 296, yellow);
    }
    GXSetProjectionv(projection);
}

} // namespace awl
