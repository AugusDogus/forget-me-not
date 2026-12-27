#include "game/Motion.h"

extern "C" {

const MotionStep* SelectHiActorMotion(void*, s32 action, s32 state) {
    const MotionStep* result = NULL;
    switch (action) {
    case 1:
        switch (state) {
        case 0:
            result = hiActorMotionSequences[1];
            break;
        case 1:
            result = hiActorMotionSequences[2];
            break;
        case 2:
            result = hiActorMotionSequences[3];
            break;
        }
        break;
    case 3:
        switch (state) {
        default:
            result = hiActorMotionSequences[0];
            break;
        case 1:
            result = hiActorMotionSequences[5];
            break;
        case 2:
            result = hiActorMotionSequences[6];
            break;
        }
        break;
    case 4:
        switch (state) {
        default:
            result = hiActorMotionSequences[0];
            break;
        case 1:
            result = hiActorMotionSequences[7];
            break;
        case 2:
            result = hiActorMotionSequences[8];
            break;
        }
        break;
    case 5:
        switch (state) {
        case 0:
            result = hiActorMotionSequences[14];
            break;
        case 1:
            result = hiActorMotionSequences[9];
            break;
        case 2:
            result = hiActorMotionSequences[10];
            break;
        }
        break;
    case 9:
        switch (state) {
        case 0:
            result = hiActorMotionSequences[15];
            break;
        case 1:
            result = hiActorMotionSequences[16];
            break;
        case 2:
            result = hiActorMotionSequences[17];
            break;
        }
        break;
    case 0:
        result = hiActorMotionSequences[0];
        break;
    case 2:
        result = hiActorMotionSequences[4];
        break;
    case 6:
        result = hiActorMotionSequences[11];
        break;
    case 7:
        result = hiActorMotionSequences[12];
        break;
    case 8:
        result = hiActorMotionSequences[13];
        break;
    case 10:
        result = hiActorMotionSequences[18];
        break;
    case 11:
        result = hiActorMotionSequences[19];
        break;
    case 12:
        result = hiActorMotionSequences[20];
        break;
    }
    return result;
}

const MotionStep* SelectCatMotion(void*, s32 action, s32 state) {
    const MotionStep* result = NULL;
    switch (action) {
    case 0:
        result = catMotionSequences[0];
        break;
    case 1:
        if (state == 0) {
            result = catMotionSequences[1];
        } else if (state == 1) {
            result = catMotionSequences[2];
        } else {
            result = catMotionSequences[3];
        }
        break;
    case 2:
        result = catMotionSequences[4];
        break;
    case 3:
        result = catMotionSequences[5];
        break;
    case 4:
        result = catMotionSequences[6];
        break;
    case 5:
        result = catMotionSequences[7];
        break;
    case 6:
        result = catMotionSequences[8];
        break;
    case 7:
        result = catMotionSequences[9];
        break;
    case 8:
        result = catMotionSequences[10];
        break;
    case 10:
        if (state == 0) {
            result = catMotionSequences[11];
        } else if (state == 1) {
            result = catMotionSequences[12];
        } else {
            result = catMotionSequences[13];
        }
        break;
    case 9:
        result = catMotionSequences[14];
        break;
    case 11:
        if (state == 0) {
            result = catMotionSequences[15];
        } else if (state == 1) {
            result = catMotionSequences[16];
        } else {
            result = catMotionSequences[17];
        }
        break;
    case 12:
        result = catMotionSequences[18];
        break;
    case 13:
        result = catMotionSequences[19];
        break;
    case 14:
        result = catMotionSequences[20];
        break;
    case 15:
        result = catMotionSequences[21];
        break;
    case 16:
        result = catMotionSequences[22];
        break;
    case 17:
        if (state == 0) {
            result = catMotionSequences[26];
        } else if (state == 1) {
            result = catMotionSequences[27];
        } else {
            result = catMotionSequences[28];
        }
        break;
    }
    return result;
}

const MotionStep* SelectLizardMotion(void*, s32 action, s32 state) {
    const MotionStep* result = NULL;
    switch (action) {
    case 0:
        result = lizardMotionSequences[0];
        break;
    case 1:
        result = lizardMotionSequences[1];
        break;
    case 2:
        if (state == 0) {
            result = lizardMotionSequences[2];
        } else if (state == 1) {
            result = lizardMotionSequences[3];
        }
        break;
    case 3:
        result = lizardMotionSequences[4];
        break;
    case 4:
        result = lizardMotionSequences[5];
        break;
    case 5:
        result = lizardMotionSequences[6];
        break;
    case 6:
        if (state == 0) {
            result = lizardMotionSequences[7];
        } else if (state == 1) {
            result = lizardMotionSequences[8];
        }
        break;
    case 7:
        result = lizardMotionSequences[9];
        break;
    case 8:
        result = lizardMotionSequences[10];
        break;
    }
    return result;
}

const MotionStep* SelectMouseMotion(void*, s32 action) {
    const MotionStep* result = NULL;
    switch (action) {
    case 0:
        result = mouseMotionSequences[0];
        break;
    case 1:
        result = mouseMotionSequences[1];
        break;
    case 2:
        result = mouseMotionSequences[2];
        break;
    case 3:
        result = mouseMotionSequences[3];
        break;
    case 4:
        result = mouseMotionSequences[4];
        break;
    case 5:
        result = mouseMotionSequences[5];
        break;
    }
    return result;
}

const MotionStep* SelectTanukiMotion(void*, s32 action, s32 state, u8 variant) {
    const MotionStep* result = NULL;
    switch (action) {
    case 0:
        result = tanukiMotionSequences[0];
        break;
    case 1:
        result = tanukiMotionSequences[1];
        break;
    case 2:
        result = tanukiMotionSequences[2];
        break;
    case 3:
        result = tanukiMotionSequences[3];
        break;
    case 4:
    case 5:
        if (variant == 1) {
            if (state == 0) {
                result = tanukiMotionSequences[6];
            } else if (state == 1) {
                result = tanukiMotionSequences[7];
            }
        } else {
            if (state == 0) {
                result = tanukiMotionSequences[4];
            } else if (state == 1) {
                result = tanukiMotionSequences[5];
            }
        }
        break;
    case 6:
        result = tanukiMotionSequences[8];
        break;
    case 7:
        result = tanukiMotionSequences[9];
        break;
    case 8:
        result = tanukiMotionSequences[10];
        break;
    }
    return result;
}

const MotionStep* SelectTurtleMotion(void*, s32 action, s32 state) {
    const MotionStep* result = NULL;
    switch (action) {
    case 0:
        result = turtleMotionSequences[0];
        break;
    case 1:
        result = turtleMotionSequences[1];
        break;
    case 2:
        if (state == 0) {
            result = turtleMotionSequences[3];
        } else if (state == 1) {
            result = turtleMotionSequences[4];
        }
        break;
    case 3:
        result = turtleMotionSequences[2];
        break;
    case 4:
        result = turtleMotionSequences[5];
        break;
    case 5:
        result = turtleMotionSequences[6];
        break;
    case 6:
        result = turtleMotionSequences[7];
        break;
    case 7:
        result = turtleMotionSequences[8];
        break;
    case 8:
        if (state == 0) {
            result = turtleMotionSequences[9];
        } else if (state == 1) {
            result = turtleMotionSequences[10];
        }
        break;
    case 9:
        result = turtleMotionSequences[11];
        break;
    case 10:
        result = turtleMotionSequences[12];
        break;
    case 11:
        result = turtleMotionSequences[13];
        break;
    }
    return result;
}

const MotionStep* SelectOwlMotion(void*, s32 action) {
    const MotionStep* result = NULL;
    switch (action) {
    case 0:
        result = owlMotionSequences[0];
        break;
    case 1:
        result = owlMotionSequences[1];
        break;
    case 2:
        result = owlMotionSequences[2];
        break;
    case 3:
        result = owlMotionSequences[3];
        break;
    case 4:
        result = owlMotionSequences[4];
        break;
    }
    return result;
}
}
