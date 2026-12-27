#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/fog.h"
#include "dolphin/gx.h"
#include "dolphin/gx/GXGet.h"
#include "dolphin/gx/GXPixel.h"
#include "string.h"

extern GXColor FogZeroColor;
extern s32 HSD_FogAdjGetFlags(HSD_FogAdj *adj);

void HSD_FogSet(HSD_Fog *fog) {
    u32 flags;
    HSD_FogAdj *adj;
    HSD_CObj *cobj;
    GXColor color;

    if (fog == NULL) {
        GXSetFog(GX_FOG_NONE, 0.0f, 0.0f, 0.0f, 0.0f, FogZeroColor);
        return;
    }
    cobj = HSD_CObjGetCurrent();
    if (cobj == NULL) {
        HSD_Panic("fog.c", 0x58, "You must specify CObj first.\n");
    }
    color = fog->color;
    GXSetFog(fog->type, fog->start, fog->end, HSD_CObjGetNear(cobj), HSD_CObjGetFar(cobj), color);
    adj = fog != NULL ? fog->fog_adj : NULL;
    flags = HSD_FogAdjGetFlags(adj);
    if (adj != NULL && (flags & 7)) {
        GXFogAdjTable table;
        f32 vp[6];
        f32 proj[4][4];
        f32 p[7];
        s32 center;
        s32 width;
        f32 (*mtx)[4];

        GXGetViewportv(vp);
        if (flags & 1) {
            center = vp[0] + vp[2] * (f32)((adj != NULL ? adj->center : -1) + 320) / 640.0f;
        } else {
            center = vp[0] + vp[2] / 2.0f;
        }
        if (flags & 2) {
            width = adj != NULL ? adj->width : -1;
        } else {
            width = vp[2];
        }
        if (flags & 4) {
            mtx = adj != NULL ? adj->mtx : NULL;
        } else {
            mtx = proj;
            memset(mtx, 0, sizeof(proj));
            GXGetProjectionv(p);
            switch ((s32)p[0]) {
            case GX_PERSPECTIVE:
                proj[0][0] = p[1];
                proj[0][2] = p[2];
                proj[1][1] = p[3];
                proj[1][2] = p[4];
                proj[2][2] = p[5];
                proj[2][3] = p[6];
                proj[3][2] = -1.0f;
                break;
            default:
                proj[0][0] = p[1];
                proj[0][3] = p[2];
                proj[1][1] = p[3];
                proj[1][3] = p[4];
                proj[2][2] = p[5];
                proj[2][3] = p[6];
                proj[3][3] = 1.0f;
                break;
            }
        }
        GXInitFogAdjTable(&table, width, mtx);
        GXSetFogRangeAdj(GX_ENABLE, center, &table);
        return;
    }
    GXSetFogRangeAdj(GX_DISABLE, 0, NULL);
}

