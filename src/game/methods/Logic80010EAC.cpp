#include "game/Directions.h"

struct TargetId {
    s32 kind;
    s32 index;

    TargetId() : kind(-1), index(-1) {}
};

struct NearbyTarget {
    s32 id;
    s32 type;
    TargetId target;
    Vec position;
    Vec direction;
    s32 mode;

    NearbyTarget();
};

NearbyTarget::NearbyTarget() : id(0), type(0), position(origin), direction(origin), mode(0) {
    target.kind = -1;
    target.index = -1;
}
