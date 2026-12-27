#include "game/Agc.h"
#include "game/Directions.h"

extern const Vec unitScaleVector;

inline AgcNode::AgcNode(Agc* data) : resource(data), position(origin), scale(unitScaleVector) {
    Vec zero = {0.0f, 0.0f, 0.0f};
    rotation.x = zero.x;
    rotation.y = zero.y;
    rotation.z = zero.z;
    ResetAlpha();
}

template <class T> inline AgcElement<T>::AgcElement(Agc* data) : AgcNode(data), entry(NULL) {}

inline AgcAnimation::AgcAnimation(Agc* data)
    : AgcElement<AgcRootData>(data), groupIndex(0), nextTime(0), repeats(0) {}

inline AgcGroup::AgcGroup(Agc* data)
    : AgcElement<AgcGroupData>(data), mode(Advance), target(0), repeatLimit(0) {}

inline AgcFrame::AgcFrame(Agc* data) : AgcElement<AgcFrameData>(data) {}
