// Adapted from Jibolba's src/options/button_pictures.cpp (GPLv3).
#include "button_pictures.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace awl::hints {
namespace {
struct Colour { float r, g, b; };
struct Box {
    float left, top, right, bottom;
    Box inset(float d) const { return {left + d, top + d, right - d, bottom - d}; }
};
constexpr Colour outline{.10f, .08f, .07f}, white{1, 1, 1}, dark{.20f, .21f, .25f};

Colour mix(Colour a, Colour b, float t) {
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
}

float length(float x, float y) { return std::sqrt(x * x + y * y); }

struct alignas(32) Texture { unsigned char bytes[size * size * 4]; };

struct Canvas {
    struct Pixel { Colour colour; float alpha; };
    // Keep the outline colour in transparent pixels for bilinear filtering.
    std::vector<Pixel> pixels;
    Canvas() : pixels(size * size, {outline, 0}) {}

    // Coordinates run from 0 to 1. A negative distance is inside the shape.
    void fill(Box bounds, Colour top, Colour bottom, auto distance) {
        const int x0 = std::max(0, int(bounds.left * size) - 1);
        const int y0 = std::max(0, int(bounds.top * size) - 1);
        const int x1 = std::min(int(size), int(bounds.right * size) + 2);
        const int y1 = std::min(int(size), int(bounds.bottom * size) + 2);
        for (int y = y0; y < y1; ++y) {
            const float v = (y + .5f) / size;
            const auto colour = mix(top, bottom, v);
            for (int x = x0; x < x1; ++x) {
                const float d = distance((x + .5f) / size, v);
                const float cover = std::clamp(.5f - d * size, 0.f, 1.f);
                if (!cover) continue;
                auto& pixel = pixels[y * size + x];
                pixel.colour = mix(pixel.colour, colour, cover);
                pixel.alpha += (1 - pixel.alpha) * cover;
            }
        }
    }

    void rounded(Box b, float radius, Colour top, Colour bottom) {
        fill(b, top, bottom, [=](float x, float y) {
            const float dx = std::max(b.left - x, x - b.right) + radius;
            const float dy = std::max(b.top - y, y - b.bottom) + radius;
            return length(std::max(dx, 0.f), std::max(dy, 0.f)) + std::min(std::max(dx, dy), 0.f) - radius;
        });
    }

    void store(Texture& image) const {
        // GX_TF_RGBA8 stores each 4x4 tile as 16 AR pairs followed by 16 GB pairs.
        auto byte = [](float value) { return static_cast<unsigned char>(value * 255 + .5f); };
        for (unsigned y = 0; y < size; ++y) {
            for (unsigned x = 0; x < size; ++x) {
                const auto& p = pixels[y * size + x];
                const unsigned tile = (y / 4) * (size / 4) + x / 4;
                auto* out = image.bytes + tile * 64 + ((y % 4) * 4 + x % 4) * 2;
                out[0] = byte(p.alpha);
                out[1] = byte(p.colour.r);
                out[32] = byte(p.colour.g);
                out[33] = byte(p.colour.b);
            }
        }
    }
};

// Pairs of digits are points on a 4 by 6 grid. A slash lifts the pen.
const char* glyph(char c) {
    static constexpr const char* letters[] = {
        "06 01 10 30 41 46/03 43", "06 00 30 41 42 33 03/33 44 45 36 06", "41 30 10 01 05 16 36 45",
        "00 30 41 45 36 06 00", "40 00 06 46/03 33", "40 00 06/03 33",
        "41 30 10 01 05 16 36 45 43 23", "00 06/40 46/03 43", "10 30/20 26/16 36",
        "40 45 36 16 05", "00 06/40 03 46", "00 06 46",
        "06 00 23 40 46", "06 00 46 40", "10 30 41 45 36 16 05 01 10",
        "06 00 30 41 42 33 03", "10 30 41 45 36 16 05 01 10/24 46", "06 00 30 41 42 33 03/23 46",
        "41 30 10 01 02 13 33 44 45 36 16 05", "00 40/20 26", "00 05 16 36 45 40",
        "00 26 40", "00 16 23 36 40", "00 46/40 06",
        "00 23 40/23 26", "00 40 06 46"
    };
    static constexpr const char* digits[] = {
        "10 30 41 45 36 16 05 01 10/32 14", "11 20 26/16 36", "01 10 30 41 42 06 46",
        "01 10 30 41 42 33 44 45 36 16 05/13 33", "36 30 04 44", "40 00 03 33 44 45 36 06",
        "41 30 10 01 05 16 36 45 44 33 03", "00 40 16", "13 02 01 10 30 41 42 33 13 04 05 16 36 45 44 33",
        "43 13 02 01 10 30 41 45 36 16 05"
    };
    static constexpr struct { char sign; const char* lines; } signs[] = {
        {'-', "13 33"}, {'=', "02 42/04 44"}, {'+', "21 25/03 43"}, {'*', "21 25/02 44/42 04"},
        {'/', "40 06"}, {'\\', "00 46"}, {'[', "30 10 16 36"}, {']', "10 30 36 16"},
        {'(', "30 11 15 36"}, {')', "10 31 35 16"}, {';', "22 22/25 17"}, {':', "22 22/25 25"},
        {'\'', "20 22"}, {'`', "10 21"}, {',', "25 17"}, {'.', "26 26"},
        {'#', "10 16/30 36/02 42/04 44"}, {'<', "41 03 45"}, {'>', "01 43 05"}, {'!', "20 24/26 26"},
        {'"', "10 12/30 32"}, {'$', "41 30 10 01 02 13 33 44 45 36 16 05/20 26"}, {'&', "46 11 20 31 04 15 26 44"},
        {'^', "02 20 42"}, {'_', "06 46"}, {'~', "03 12 33 42"}, {'|', "20 26"},
        {'{', "30 20 12 03 14 26 36"}, {'}', "10 20 32 43 34 26 16"}, {'%', "40 06/01 01/45 45"},
        {'@', "35 44 41 30 10 01 05 16 36/35 32 12 14 34"}, {'?', "01 10 30 41 42 23 24/26 26"}
    };
    if (c >= 'a' && c <= 'z') return letters[c - 'a'];
    if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
    if (c >= '0' && c <= '9') return digits[c - '0'];
    for (const auto& sign : signs) if (c == sign.sign) return sign.lines;
    return nullptr;
}

void draw(Canvas& canvas, const char* path, Box box, float thickness, Colour colour) {
    struct Line { float x, y, dx, dy, inverse; };
    std::vector<Line> lines;
    const float w = (box.right - box.left - thickness) / 4;
    const float h = (box.bottom - box.top - thickness) / 6;
    const float r = thickness / 2;
    float ax = 0, ay = 0;
    bool start = true;
    for (const char* p = path; *p;) {
        if (*p == ' ' || *p == '/') {
            start = *p++ == '/';
            continue;
        }
        const float bx = box.left + r + (p[0] - '0') * w;
        const float by = box.top + r + (p[1] - '0') * h;
        if (!start) {
            const float dx = bx - ax, dy = by - ay, squared = dx * dx + dy * dy;
            lines.push_back({ax, ay, dx, dy, squared ? 1 / squared : 0});
        }
        ax = bx;
        ay = by;
        start = false;
        p += 2;
    }
    box.bottom += h; // Punctuation can descend one step below the baseline.
    // Thin strokes need a softer edge to survive bilinear sampling at 28 to 32 pixels.
    const float edge = thickness * size < 6 ? .35f : 1.f;
    canvas.fill(box, colour, colour, [&](float x, float y) {
        float nearest = 1;
        for (auto [x0, y0, dx, dy, inverse] : lines) {
            const float t = std::clamp(((x - x0) * dx + (y - y0) * dy) * inverse, 0.f, 1.f);
            const float u = x - x0 - dx * t, v = y - y0 - dy * t;
            nearest = std::min(nearest, u * u + v * v);
        }
        return (std::sqrt(nearest) - r) * edge;
    });
}

// Split SDL names such as Left Shift and PageUp into centred lines.
std::vector<std::string_view> words(std::string_view label) {
    if (label == "Backspace") return {"Back", "Space"};
    if (label == "Numlock") return {"Num", "Lock"};
    std::vector<std::string_view> lines;
    std::size_t start = 0;
    for (std::size_t i = 0; i < label.size(); ++i) {
        const bool space = label[i] == ' ';
        if (space || (i && label[i] >= 'A' && label[i] <= 'Z' && label[i - 1] >= 'a' && label[i - 1] <= 'z')) {
            if (i > start) lines.push_back(label.substr(start, i - start));
            start = space ? i + 1 : i;
        }
    }
    if (start < label.size()) lines.push_back(label.substr(start));
    return lines;
}

void write(Canvas& canvas, std::string_view label, Box box, Colour colour) {
    const auto lines = words(label);
    std::size_t longest = 1;
    for (auto line : lines) longest = std::max(longest, line.size());
    constexpr float spacing = 1.28f;
    auto span = [](std::size_t count) { return 1 + (count - 1) * spacing; };
    float h = (box.bottom - box.top) / span(lines.size());
    const float w = std::min((box.right - box.left) / span(longest), h * .72f);
    h = std::min(h, w * 2.35f);
    const float thickness = std::min(w * .28f, h * .17f);
    float y = (box.top + box.bottom - h * span(lines.size())) / 2;
    for (auto line : lines) {
        float x = (box.left + box.right - w * span(line.size())) / 2;
        for (char c : line) {
            draw(canvas, glyph(c), {x, y, x + w, y + h}, thickness, colour);
            x += w * spacing;
        }
        y += h * spacing;
    }
}

const char* arrow(std::string_view label) {
    if (label == "Up" || label == "up") return "26 20/02 20 42";
    if (label == "Down" || label == "down") return "20 26/04 26 44";
    if (label == "Left" || label == "left") return "43 03/21 03 25";
    if (label == "Right" || label == "right") return "03 43/21 43 25";
    return nullptr;
}

void key(Canvas& canvas, std::string_view label) {
    constexpr Colour ink{.13f, .11f, .10f}, side{.55f, .52f, .47f};
    canvas.rounded({.03f, .03f, .97f, .97f}, .17f, outline, outline);
    canvas.rounded({.07f, .07f, .93f, .93f}, .14f, side, side);
    canvas.rounded({.07f, .07f, .93f, .85f}, .14f, {.98f, .96f, .90f}, {.86f, .83f, .76f});
    if (const auto* path = arrow(label)) {
        draw(canvas, path, {.24f, .19f, .76f, .73f}, .095f, ink);
    } else if (label == "Return") {
        draw(canvas, "41 44 04/22 04 26", {.26f, .16f, .74f, .47f}, .07f, ink);
        write(canvas, label, {.12f, .51f, .88f, .77f}, ink);
    } else {
        const float pad = label.size() == 1 ? .06f : 0;
        write(canvas, label, {.12f, .14f + pad, .88f, .78f - pad}, ink);
    }
}

void roundButton(Canvas& canvas, Colour colour) {
    canvas.rounded({.03f, .03f, .97f, .97f}, .47f, outline, outline);
    canvas.rounded({.08f, .08f, .92f, .92f}, .42f, mix(colour, white, .35f), mix(colour, outline, .35f));
}

void shoulder(Canvas& canvas, std::string_view label, bool trigger) {
    const Box box = trigger ? Box{.05f, .08f, .95f, .92f} : Box{.02f, .21f, .98f, .79f};
    const float radius = trigger ? .26f : .20f;
    canvas.rounded(box, radius, outline, outline);
    canvas.rounded(box.inset(.045f), radius - .045f, mix(dark, white, .3f), dark);
    write(canvas, label, box.inset(label.size() > 3 ? .10f : .125f), white);
}

bool button(Canvas& canvas, Family family, std::string_view label) {
    static constexpr struct { std::string_view name, text; } aliases[] = {
        {"Left Bumper", "LB"}, {"Right Bumper", "RB"}, {"Left Trigger", "LT"}, {"Right Trigger", "RT"},
        {"Left Stick", "L3"}, {"Right Stick", "R3"}
    };
    for (auto [name, text] : aliases) if (label == name) label = text;

    if (label.starts_with("D-pad ") || label.starts_with("D-Pad ")) label.remove_prefix(6);
    if (const char* path = arrow(label)) {
        roundButton(canvas, dark);
        draw(canvas, path, {.25f, .23f, .75f, .77f}, .09f, white);
    } else if (label == "Cross" || label == "Triangle" || label == "Square" || label == "Circle") {
        roundButton(canvas, dark);
        constexpr float width = .085f;
        if (label == "Cross")
            draw(canvas, "00 46/40 06", {.28f, .28f, .72f, .72f}, width, {.55f, .70f, .98f});
        else if (label == "Square")
            draw(canvas, "00 40 46 06 00", {.29f, .29f, .71f, .71f}, width, {.98f, .58f, .80f});
        else if (label == "Triangle")
            draw(canvas, "20 46 06 20", {.24f, .22f, .76f, .68f}, width, {.36f, .88f, .70f});
        else {
            constexpr Colour red{1, .42f, .42f};
            canvas.fill({.25f, .25f, .75f, .75f}, red, red, [](float x, float y) {
                return std::abs(length(x - .5f, y - .5f) - .2f) - width / 2;
            });
        }
    } else if (label.size() == 1 && label != "L" && label != "R") {
        Colour colour = dark;
        if (family == Family::Xbox) {
            if (label == "A") colour = {.25f, .62f, .18f};
            if (label == "B") colour = {.80f, .16f, .14f};
            if (label == "X") colour = {.14f, .38f, .80f};
            if (label == "Y") colour = {.88f, .62f, .06f};
        }
        roundButton(canvas, colour);
        write(canvas, label, {.25f, .23f, .75f, .77f}, white);
    } else if (!label.empty() && label.size() <= 8) {
        const bool trigger = label == "LT" || label == "RT" || label == "L2" || label == "R2" ||
                             label == "ZL" || label == "ZR";
        shoulder(canvas, label, trigger);
    } else {
        return false;
    }
    return true;
}
} // namespace

const void* picture(Family family, std::string_view label) {
    if (label.empty() || label.front() == ' ' || label.back() == ' ') return nullptr;
    static std::map<std::pair<Family, std::string>, Texture> cache;
    const auto id = std::pair{family, std::string(label)};
    if (auto found = cache.find(id); found != cache.end()) return found->second.bytes;
    for (char c : label) if (c != ' ' && !glyph(c)) return nullptr;

    Canvas canvas;
    if (family == Family::Keyboard) key(canvas, label);
    else if (!button(canvas, family, label)) return nullptr;
    auto& image = cache[id];
    canvas.store(image);
    return image.bytes;
}

} // namespace awl::hints
