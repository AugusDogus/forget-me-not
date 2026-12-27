#ifndef GAME_AGC_ELEMENT_H
#define GAME_AGC_ELEMENT_H

// These menu types have namespace-specific vtables. Include Agc.h and Directions.h
// at file scope before including this header in the menu namespace.
#include "game/Agc.h"
#include "game/Directions.h"

extern "C" const Vec unitScaleVector;

struct Node {
    virtual ~Node() {}

    virtual void Draw() = 0;

    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alphaOffset[4];

    void ResetAlpha();

    explicit Node(Agc* agc) : resource(agc), position(origin), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation.x = angles.x;
        rotation.y = angles.y;
        rotation.z = angles.z;
        ResetAlpha();
    }
};

struct Element : Node {
    explicit Element(Agc* agc) : Node(agc), entry(NULL) {}

    virtual ~Element() {}

    AgcFrameData* entry;
};

struct Frame : Element {
    explicit Frame(Agc* agc) : Element(agc) {}

    virtual ~Frame() {}

    void Draw();
};

struct Sprite;
extern "C" void ConfigureConsoleItem(Sprite*, Agc*, u16 root, u16 group, u16 frame, Frame* parent);

#endif
