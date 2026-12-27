#include "game/Agc.h"

void AgcAnimation::Draw() {
    CurrentGroup().Draw();
}

AgcGroup AgcAnimation::CurrentGroup() {
#ifdef AWL_HOST
    return AgcGroup(*this, groupIndex);
#else
    return GetGroup(groupIndex);
#endif
}
