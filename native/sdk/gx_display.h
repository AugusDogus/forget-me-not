#pragma once

extern "C" void GXGetViewportv(float* viewport);

// Shared with the C++98 game objects. The game keeps its original video mode
// for texture sizes, UI coordinates and buffer allocations.
namespace awl { namespace gx {
struct Display {
    unsigned width, height, margin;

    unsigned contentWidth() const { return width - 2 * margin; }
    float scale() const { return float(width) / contentWidth(); }
};

const Display& display();

// Fades and screen effects run during the centered UI pass. They must cover
// the whole scene, then leave the next UI draw in the original viewport.
class FullFrame {
public:
    FullFrame();
    ~FullFrame();
private:
    float previous[6];
};
}} // namespace awl::gx
