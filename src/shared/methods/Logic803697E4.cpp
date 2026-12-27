#include "game/Agc.h"

void AgcAnimation::Draw() {
    CurrentGroup().Draw();
}

AgcGroup AgcAnimation::CurrentGroup() {
    return GetGroup(groupIndex);
}
