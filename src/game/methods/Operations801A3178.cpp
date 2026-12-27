#include "dolphin/gx/GXStruct.h"
#include "dolphin/mtx.h"

#ifndef AWL_HOST
struct ShaderDepthReceiver {
    const void* vtable;
    bool enabled;
    GXTexObj texture;
    Mtx matrix;
    u8 channel;
    u32 field5C;
    bool initialized;
};

extern "C" {
void ConstructShadowShader(ShaderDepthReceiver*);
extern s32 lbl_802DFBA0[];

ShaderDepthReceiver* ConstructDepthReceiver(ShaderDepthReceiver* receiver) {
    ConstructShadowShader(receiver);
    receiver->vtable = lbl_802DFBA0;
    receiver->initialized = false;
    return receiver;
}
}
#endif
