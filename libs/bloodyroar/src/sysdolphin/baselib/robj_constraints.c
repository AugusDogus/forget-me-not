#include "math.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/robj.h"

#pragma inline_max_size(768)

#define ROBJ_TYPE 0x70000000
#define ROBJ_TYPE_EXP 0x00000000
#define ROBJ_TYPE_JOBJ 0x10000000
#define ROBJ_ACTIVE 0x80000000
#define ROBJ_SUBTYPE 0x0FFFFFFF

static inline f32 robj_rsqrtf(f32 x) {
    return sqrtf(1.0f / (1e-10f + x));
}

static inline BOOL robjIsType(HSD_RObj *robj, u32 type) {
    if ((robj->flags & ROBJ_TYPE) == type) {
        return 1;
    }
    return 0;
}

static inline BOOL robjIsActive(HSD_RObj *robj) {
    if (robj->flags & ROBJ_ACTIVE) {
        return 1;
    }
    return 0;
}

static inline u32 robjGetSubtype(HSD_RObj *robj) {
    return !robj ? 0 : robj->flags & ROBJ_SUBTYPE;
}

/* Inlines from jobj.h */
static inline BOOL HSD_JObjMtxIsDirty(HSD_JObj *jobj) {
    BOOL ret;
    if (jobj == NULL) {
        __assert("jobj.h", 0x25D, "jobj");
    }
    ret = 0;
    if (!(jobj->flags & 0x800000) && (jobj->flags & 0x40)) {
        ret = 1;
    }
    return ret;
}

static inline void HSD_JObjSetupMatrix(HSD_JObj *jobj) {
    if (jobj != NULL && HSD_JObjMtxIsDirty(jobj)) {
        HSD_JObjSetupMatrixSub(jobj);
    }
}

s32 HSD_RObjGetGlobalPosition(HSD_RObj *robj, s32 id, Vec *pos) {
    Vec sum = { 0.0f, 0.0f, 0.0f };
    HSD_RObj *p;
    s32 n = 0;
    if (robj == NULL) {
        return 0;
    }
    for (p = robj; p != NULL; p = p->next) {
        if (robjIsType(p, ROBJ_TYPE_JOBJ) && robjIsActive(p) && id == robjGetSubtype(p)) {
            if (p->u.jobj == NULL) {
                __assert("robj.c", 0x1F2, "rp->u.jobj");
            }
            HSD_JObjSetupMatrix(p->u.jobj);
            n++;
            sum.x += p->u.jobj->mtx[0][3];
            sum.y += p->u.jobj->mtx[1][3];
            sum.z += p->u.jobj->mtx[2][3];
        }
    }
    if (n != 0) {
        f32 s = 1.0f / (f32) n;
        pos->x = s * sum.x;
        pos->y = s * sum.y;
        pos->z = s * sum.z;
    }
    return n;
}

static inline void set_dirup_matrix(Vec *dir, Vec *up, Vec *scale, void *obj, HSD_ObjUpdateFunc update_func) {
    Vec right;
    Vec v;
    f32 dirLen;
    f32 rightLen;

    PSVECCrossProduct(dir, up, &right);
    dirLen = robj_rsqrtf(PSVECDotProduct(dir, dir));
    PSVECScale(dir, dir, dirLen);
    rightLen = robj_rsqrtf(PSVECDotProduct(&right, &right));
    PSVECScale(&right, &right, rightLen);
    PSVECCrossProduct(&right, dir, up);
    v.x = dir->x * scale->x;
    v.y = dir->y * scale->x;
    v.z = dir->z * scale->x;
    update_func(obj, 0x32, &v.x);
    v.x = up->x * scale->y;
    v.y = up->y * scale->y;
    v.z = up->z * scale->y;
    update_func(obj, 0x33, &v.x);
    v.x = right.x * scale->z;
    v.y = right.y * scale->z;
    v.z = right.z * scale->z;
    update_func(obj, 0x34, &v.x);
    update_func(obj, 0x37, NULL);
}

void resolveCnsDirUp(HSD_RObj *robj, HSD_JObj *jobj, HSD_ObjUpdateFunc update_func) {
    Vec scale = { 1.0f, 1.0f, 1.0f };
    Vec up = { 0.0f, 1.0f, 0.0f };
    Vec dir;
    Vec pos;
    f32 d;
    if (HSD_RObjGetGlobalPosition(robj, 2, &dir) != 0) {
        pos.x = jobj->mtx[0][3];
        pos.y = jobj->mtx[1][3];
        pos.z = jobj->mtx[2][3];
        PSVECSubtract(&dir, &pos, &dir);
        if (HSD_RObjGetGlobalPosition(robj, 3, &up) != 0) {
            PSVECSubtract(&up, &pos, &up);
        } else {
            d = 1.0f - PSVECDotProduct(&dir, &up);
            if (__fabs(d) < (f64) 1e-10f) {
                up.x = 0.0f;
                up.y = 0.0f;
                up.z = 1.0f;
            }
        }
        if (jobj->scl != NULL) {
            scale = *jobj->scl;
        }
        set_dirup_matrix(&dir, &up, &scale, jobj, update_func);
    }
}

/* Bring the joint world matrix up to date before reading it. */
static inline MtxPtr robj_getJObjMtx(HSD_JObj *jobj) {
    if (jobj == NULL) {
        __assert("jobj.h", 0x47C, "jobj");
    }
    HSD_JObjSetupMatrix(jobj);
    return jobj->mtx;
}

static inline u32 robjGetFlags(HSD_RObj *robj) {
    return robj->flags;
}

/* inlined copy of HSD_RObjGetByType */
static inline HSD_RObj *robj_getByType(HSD_RObj *list, u32 type, u32 id) {
    HSD_RObj *robj;
    if (list == NULL) {
        return NULL;
    }
    for (robj = list; robj != NULL; robj = robj->next) {
        s32 active;
        if (robjGetFlags(robj) & ROBJ_ACTIVE) {
            active = 1;
        } else {
            active = 0;
        }
        if (active != 0 && (robj->flags & ROBJ_TYPE) == type) {
            if (id == 0 || id == (robj->flags & ROBJ_SUBTYPE)) {
                return robj;
            }
        }
    }
    return NULL;
}

static s32 robjRotTypes[3] = { 50, 51, 52 };

static inline f32 HSD_MtxColMag(Mtx mtx, s32 col)
{
    return sqrtf(mtx[1][col] * mtx[1][col] + mtx[0][col] * mtx[0][col] +
                    mtx[2][col] * mtx[2][col]);
}

static inline void robjUpdateRot(HSD_RObj *robj, void *obj, HSD_ObjUpdateFunc update_func, Vec *v) {
    Mtx mtx;
    HSD_RObj *ref;
    f32 len;
    s32 i;

    HSD_JObj *jobj = obj;
    if (obj == NULL) {
        __assert("robj.c", 0x276, "obj");
    }
    ref = robj_getByType(robj, ROBJ_TYPE_JOBJ, 4);
    if (ref != NULL) {
        HSD_JObj *source = ref->u.jobj;
        PSMTXCopy(robj_getJObjMtx(source), mtx);
        for (i = 0; i < 3; i++) {
            v->x = mtx[0][i];
            v->y = mtx[1][i];
            v->z = mtx[2][i];
            len = PSVECMag(v);
            if (len > 1e-10f) {
                len = 1.0f / len;
            }
            len *= HSD_MtxColMag(jobj->mtx, i);
            v->x *= len;
            v->y *= len;
            v->z *= len;
            update_func(obj, robjRotTypes[i], &v->x);
        }
        update_func(obj, 0x37, NULL);
    }
}

void resolveLimits(HSD_RObj *robj, void *obj, HSD_ObjUpdateFunc update_func);
void expEvaluate(HSD_Exp *exp, u32 type, void *obj, HSD_ObjUpdateFunc update_func);

void HSD_RObjUpdateAll(HSD_RObj *robj, void *obj, HSD_ObjUpdateFunc update_func) {
    Vec pos;
    Vec rot;
    HSD_RObj *p;
    if (robj != NULL) {
        if (HSD_RObjGetGlobalPosition(robj, 1, &pos) != 0) {
            update_func(obj, 0x35, &pos.x);
            update_func(obj, 0x38, NULL);
        }
        resolveCnsDirUp(robj, obj, update_func);
        robjUpdateRot(robj, obj, update_func, &rot);
        resolveLimits(robj, obj, update_func);
        for (p = robj; p != NULL; p = p->next) {
            if (robjIsType(p, ROBJ_TYPE_EXP) && robjIsActive(p)) {
                expEvaluate(&p->u.exp, p->flags & ROBJ_SUBTYPE, obj, update_func);
            }
        }
    }
}
