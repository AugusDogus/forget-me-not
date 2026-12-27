#include <sysdolphin/baselib/cobj.h>
#include <sysdolphin/baselib/object.h>

#pragma pool_strings off

static HSD_CObj* psCamera;

static inline void cobjUnref(HSD_CObj* cobj)
{
    if (cobj != NULL && ref_DEC(cobj)) {
        if (cobj != NULL) {
            HSD_OBJECT_METHOD(cobj)->release((HSD_Class*) cobj);
            HSD_OBJECT_METHOD(cobj)->destroy((HSD_Class*) cobj);
        }
    }
}

void psSetBillboardCamera(HSD_CObj* cobj)
{
    if (psCamera != NULL) {
        cobjUnref(psCamera);
    }
    if (cobj != NULL) {
        ref_INC(cobj);
    }
    psCamera = cobj;
}
