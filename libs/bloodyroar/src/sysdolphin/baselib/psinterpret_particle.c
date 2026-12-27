/* Particle bytecode interpreter and per-frame update. */
#include "sysdolphin/baselib/psinterpret.h"
#include "sysdolphin/baselib/random.h"
#include "math.h"

extern u8 *getFloat(u8 *cmdList, f32 *val);
extern u8 *getTime(u8 *cmdList, u16 *val);
extern void modifyDirGenBase(HSD_Particle *pp, f32 angle, f32 x, f32 y, f32 z);
extern void modifyDir(HSD_Particle *pp, f32 angle);
extern void psTurnToJObj(HSD_Particle *pp, HSD_JObj *jobj);
extern s32 applyForceJObj(HSD_Particle *pp, HSD_JObj *jobj, f32 force, f32 radius);
extern void psSetGeneratorJObj(HSD_Generator *gp, HSD_JObj *jobj);
extern void psUpdateParticleJObj(HSD_Generator *gp);
extern s32 psChangeParticleAppSRT(HSD_Particle *pp, HSD_psAppSRT *srt);
extern s32 psChangeGeneratorAppSRT(HSD_Generator *gp, HSD_psAppSRT *srt);
extern HSD_Particle *psGenerateParticleID0(HSD_Particle **head, s32 linkNo, s32 bank, s32 id,
                                           s32 flgInterpret);
extern HSD_Particle *_psListGetFirst(s32 linkNo);
extern HSD_Particle *_psListGetNext(HSD_Particle *pp);
extern void _psListDelete(HSD_Particle *pp, HSD_Particle *prev);
extern void HSD_MTXSRT(Mtx m, Vec *scale, Vec *rotation, Vec *translate, Vec *scale2);
extern void HSD_JObjSetupMatrix(HSD_JObj *jobj);
extern void HSD_JObjAddTranslationX(HSD_JObj *jobj, f32 delta);
extern void HSD_JObjAddTranslationY(HSD_JObj *jobj, f32 delta);
extern void HSD_JObjAddTranslationZ(HSD_JObj *jobj, f32 delta);
extern f32 ps_sqrtf(f32 x);
extern u8 U8ClampAdd(u8 color, f32 delta);

/* Store the current interpolated color before a command changes its target. */
#define PS_FREEZE_COLOR(col, target, remain, count)                                                \
    do {                                                                                           \
        if ((count) != 0) {                                                                        \
            s32 t = ((remain) << 16) / (count);                                                    \
            (col).r = (((target).r << 16) + t * ((col).r - (target).r)) >> 16;                     \
            (col).g = (((target).g << 16) + t * ((col).g - (target).g)) >> 16;                     \
            (col).b = (((target).b << 16) + t * ((col).b - (target).b)) >> 16;                     \
            (col).a = (((target).a << 16) + t * ((col).a - (target).a)) >> 16;                     \
        }                                                                                          \
    } while (0)

static inline void psInheritGenerator(HSD_Generator *gp, HSD_Particle *pp) {
    gp->idnum = pp->idnum;
    if (pp->gen != NULL) {
        psSetGeneratorJObj(gp, pp->gen->jobj);
    }
    if (pp->appsrt != NULL) {
        if (pp->gen != NULL && (pp->gen->type & 0x2000)) {
            psChangeGeneratorAppSRT(gp, pp->appsrt);
        } else {
            psAttachGeneratorAppSRT(gp, pp->appsrt);
        }
    }
}

/* Express the parent particle's position in the new generator's coordinate system. */
static inline void psPositionGenerator(HSD_Generator *gp, HSD_Particle *pp) {
    if (pp->appsrt != NULL) {
        if (gp->appsrt != NULL) {
            gp->pos.x = pp->pos.x;
            gp->pos.y = pp->pos.y;
            gp->pos.z = pp->pos.z;
            if (gp->appsrt != pp->appsrt) {
                gp->appsrt->translate = pp->appsrt->translate;
            }
        }
    } else if (gp->appsrt != NULL) {
        gp->appsrt->translate.x = pp->pos.x;
        gp->appsrt->translate.y = pp->pos.y;
        gp->appsrt->translate.z = pp->pos.z;
        gp->pos.x = pp->pos.x;
        gp->pos.y = pp->pos.y;
        gp->pos.z = pp->pos.z;
    } else {
        gp->pos.x = pp->pos.x;
        gp->pos.y = pp->pos.y;
        gp->pos.z = pp->pos.z;
    }
    if (gp->appsrt != pp->appsrt) {
        if (pp->appsrt == NULL) {
            if (gp->appsrt != NULL) {
                psUpdateParticleJObj(gp);
                gp->pos.x -= gp->appsrt->translate.x;
                gp->pos.y -= gp->appsrt->translate.y;
                gp->pos.z -= gp->appsrt->translate.z;
            }
        } else {
            psUpdateParticleJObj(pp->appsrt->gp);
            if (gp->appsrt != NULL) {
                psUpdateParticleJObj(gp);
                gp->pos.x += pp->appsrt->translate.x - gp->appsrt->translate.x;
                gp->pos.y += pp->appsrt->translate.y - gp->appsrt->translate.y;
                gp->pos.z += pp->appsrt->translate.z - gp->appsrt->translate.z;
            } else {
                gp->pos.x += pp->appsrt->translate.x;
                gp->pos.y += pp->appsrt->translate.y;
                gp->pos.z += pp->appsrt->translate.z;
            }
        }
    }
}

static inline void psLinkChild(HSD_Particle *child, HSD_Particle *pp) {
    child->idnum = pp->idnum;
    child->gen = pp->gen;
    if (pp->gen != NULL) {
        pp->gen->numChild++;
    }
}

static inline void psAttachChildSRT(HSD_Particle *child, HSD_Particle *pp) {
    if (pp->gen != NULL && (pp->gen->type & 0x2000)) {
        psChangeParticleAppSRT(child, pp->appsrt);
    } else {
        psAttachParticleAppSRT(child, pp->appsrt);
    }
}

static inline void psUpdateParticlePose(HSD_Particle *pp) {
    HSD_psTexGroup *tg = psTexBanks[pp->bank][pp->texGroup];
    if (tg != NULL && tg->texTable != NULL && tg->texTable[pp->poseNum] != NULL) {
        pp->kind |= 0x400;
    }
}

/* The spawn and pose commands share these helpers, inlined at each opcode. */
#pragma push
#pragma always_inline on
HSD_Particle *psInterpretParticle0(HSD_Particle *pp, HSD_Particle *prev) {
    u8 *cmdList;
    u8 cmd;
    u16 time;
    f32 val;
    f32 val2;
    HSD_Generator *gp;
    s32 id;
    u8 op;

    if (pp->kind & 0x800) {
        return _psListGetNext(pp);
    }

    if (pp->sizeCount != 0) {
        pp->size += (pp->sizeTarget - pp->size) / pp->sizeCount;
        pp->sizeCount--;
    }
    if (pp->primColCount != 0) {
        pp->primColRemain--;
        if (pp->primColRemain == 0) {
            pp->primColCount = 0;
            pp->primCol.r = pp->primColTarget.r;
            pp->primCol.g = pp->primColTarget.g;
            pp->primCol.b = pp->primColTarget.b;
            pp->primCol.a = pp->primColTarget.a;
        }
    }
    if (pp->envColCount != 0) {
        pp->envColRemain--;
        if (pp->envColRemain == 0) {
            pp->envColCount = 0;
            pp->envCol.r = pp->envColTarget.r;
            pp->envCol.g = pp->envColTarget.g;
            pp->envCol.b = pp->envColTarget.b;
            pp->envCol.a = pp->envColTarget.a;
        }
    }
    if (pp->matColCount != 0) {
        pp->matColRemain--;
        if (pp->matColRemain == 0) {
            pp->matColCount = 0;
            pp->matRGB = pp->matRGBTarget;
            pp->matA = pp->matATarget;
        }
    }
    if (pp->ambColCount != 0) {
        pp->ambColRemain--;
        if (pp->ambColRemain == 0) {
            pp->ambColCount = 0;
            pp->ambRGB = pp->ambRGBTarget;
            pp->ambA = pp->ambATarget;
        }
    }
    if (pp->aCmpCount != 0) {
        pp->aCmpRemain--;
        if (pp->aCmpRemain == 0) {
            pp->aCmpCount = 0;
            pp->aCmpParam1 = pp->aCmpParam1Target;
            pp->aCmpParam2 = pp->aCmpParam2Target;
        }
    }
    if (pp->rotateCount != 0) {
        if (pp->spreadRate) {
            pp->rotate += pp->rotateTarget;
            if (pp->rotateTarget >= 0.0f) {
                pp->rotateTarget += pp->spreadRate;
            } else {
                pp->rotateTarget -= pp->spreadRate;
            }
            if (--pp->rotateCount == 0) {
                pp->spreadRate = 0.0f;
                pp->rotateTarget = 0.0f;
            }
        } else {
            pp->rotate += (pp->rotateTarget - pp->rotate) / pp->rotateCount;
            pp->rotateCount--;
        }
    }

    if (pp->cmdWait != 0 && --pp->cmdWait == 0) {
        cmdList = pp->cmdList + pp->cmdPtr;
        do {
            cmd = *cmdList++;
            if (cmd < 0x80) {
                time = cmd & 0x1F;
                if (cmd & 0x20) {
                    time = (time << 8) + *cmdList++;
                }
                switch (cmd & 0xC0) {
                case 0x00:
                    break;
                case 0x40:
                    pp->poseNum = *cmdList++;
                    psUpdateParticlePose(pp);
                    break;
                }
            } else {
                time = 0;
                /* Vector commands carry XYZ flags. Color commands carry RGBA flags. */
                op = cmd & 0xF8;
                if (op > 0x98) {
                    op = cmd & 0xF0;
                    if (op != 0xC0 && op != 0xD0) {
                        op = cmd;
                    }
                }
                switch (op) {
                case 0x80:
                    if (cmd & 1) {
                        cmdList = getFloat(cmdList, &pp->pos.x);
                    }
                    if (cmd & 2) {
                        cmdList = getFloat(cmdList, &pp->pos.y);
                    }
                    if (cmd & 4) {
                        cmdList = getFloat(cmdList, &pp->pos.z);
                    }
                    break;
                case 0x88:
                    if (cmd & 1) {
                        cmdList = getFloat(cmdList, &val);
                        pp->pos.x += val;
                    }
                    if (cmd & 2) {
                        cmdList = getFloat(cmdList, &val);
                        pp->pos.y += val;
                    }
                    if (cmd & 4) {
                        cmdList = getFloat(cmdList, &val);
                        pp->pos.z += val;
                    }
                    break;
                case 0x90:
                    if (cmd & 1) {
                        cmdList = getFloat(cmdList, &pp->vel.x);
                    }
                    if (cmd & 2) {
                        cmdList = getFloat(cmdList, &pp->vel.y);
                    }
                    if (cmd & 4) {
                        cmdList = getFloat(cmdList, &pp->vel.z);
                    }
                    break;
                case 0x98:
                    if (cmd & 1) {
                        cmdList = getFloat(cmdList, &val);
                        pp->vel.x += val;
                    }
                    if (cmd & 2) {
                        cmdList = getFloat(cmdList, &val);
                        pp->vel.y += val;
                    }
                    if (cmd & 4) {
                        cmdList = getFloat(cmdList, &val);
                        pp->vel.z += val;
                    }
                    break;
                case 0xA0:
                    cmdList = getTime(cmdList, &pp->sizeCount);
                    cmdList = getFloat(cmdList, &pp->sizeTarget);
                    if (pp->sizeCount == 0) {
                        pp->size = pp->sizeTarget;
                    }
                    break;
                case 0xA1:
                    pp->kind &= ~0x400;
                    break;
                case 0xA2:
                    cmdList = getFloat(cmdList, &pp->grav);
                    if (pp->grav == 0.0f) {
                        pp->kind &= ~1;
                    } else {
                        pp->kind |= 1;
                    }
                    break;
                case 0xA3:
                    cmdList = getFloat(cmdList, &pp->fric);
                    if (pp->fric == 1.0f) {
                        pp->kind &= ~2;
                    } else {
                        pp->kind |= 2;
                    }
                    break;
                case 0xA4: {
                    HSD_Particle *child;

                    id = *cmdList++ << 8;
                    id += *cmdList++;
                    child = psGenerateParticleID0(&pp->next, pp->linkNo, pp->bank, id, 0);
                    if (child != NULL) {
                        psLinkChild(child, pp);
                        psAttachChildSRT(child, pp);
                        child->pos.x = pp->pos.x;
                        child->pos.y = pp->pos.y;
                        child->pos.z = pp->pos.z;
                        psInterpretParticle0(child, pp);
                    }
                    break;
                }
                case 0xF1: {
                    HSD_Particle *child;

                    id = *cmdList++ << 8;
                    id += *cmdList++;
                    if (psRefBanks[pp->bank] != NULL) {
                        id = psRefBanks[pp->bank][id];
                    }
                    child = psGenerateParticleID0(&pp->next, pp->linkNo, pp->bank, id, 0);
                    if (child != NULL) {
                        psLinkChild(child, pp);
                        psAttachChildSRT(child, pp);
                        child->pos.x = pp->pos.x;
                        child->pos.y = pp->pos.y;
                        child->pos.z = pp->pos.z;
                        psInterpretParticle0(child, pp);
                    }
                    break;
                }
                case 0xA5:
                    id = *cmdList++ << 8;
                    id += *cmdList++;
                    gp = psStartGenerator(pp->linkNo, pp->bank, id);
                    if (gp != NULL) {
                        psInheritGenerator(gp, pp);
                        psPositionGenerator(gp, pp);
                    }
                    break;
                case 0xEF: {
                    id = *cmdList++ << 8;
                    id += *cmdList++;
                    op = *cmdList++;
                    gp = psStartGenerator(pp->linkNo, pp->bank, id);
                    if (gp != NULL) {
                        psInheritGenerator(gp, pp);
                        gp->kind &= ~0x0E000000;
                        gp->kind |= (op & 7) << 25;
                        psPositionGenerator(gp, pp);
                    }
                    break;
                }
                case 0xF0: {
                    id = *cmdList++ << 8;
                    id += *cmdList++;
                    op = *cmdList++;
                    if (psRefBanks[pp->bank] != NULL) {
                        id = psRefBanks[pp->bank][id];
                    }
                    gp = psStartGenerator(pp->linkNo, pp->bank, id);
                    if (gp != NULL) {
                        psInheritGenerator(gp, pp);
                        gp->kind &= ~0x0E000000;
                        gp->kind |= (op & 7) << 25;
                        psPositionGenerator(gp, pp);
                    }
                    break;
                }
                case 0xA6: {
                    s32 base;
                    s32 range;

                    base = *cmdList++ << 8;
                    base += *cmdList++;
                    range = *cmdList++ << 8;
                    range += *cmdList++;
                    pp->life = base + (s32)(range * HSD_Randf());
                    break;
                }
                case 0xA7: {
                    s32 rate = *cmdList++;

                    if (rate >= (s32)(100.0f * HSD_Randf())) {
                        pp->life = 1;
                        goto exit;
                    }
                    break;
                }
                case 0xA8:
                    cmdList = getFloat(cmdList, &val);
                    pp->pos.x += 2.0f * val * HSD_Randf() - val;
                    cmdList = getFloat(cmdList, &val);
                    pp->pos.y += 2.0f * val * HSD_Randf() - val;
                    cmdList = getFloat(cmdList, &val);
                    pp->pos.z += 2.0f * val * HSD_Randf() - val;
                    break;
                case 0xA9:
                    cmdList = getFloat(cmdList, &val);
                    modifyDir(pp, val);
                    break;
                case 0xF4: {
                    f32 y;
                    f32 z;

                    cmdList = getFloat(cmdList, &val2);
                    cmdList = getFloat(cmdList, &y);
                    cmdList = getFloat(cmdList, &z);
                    cmdList = getFloat(cmdList, &val);
                    if (pp->gen != NULL) {
                        modifyDirGenBase(pp, val, val2, y, z);
                    }
                    break;
                }
                case 0xF5:
                    if (pp->gen != NULL && pp->gen->appsrt != NULL) {
                        s32 done = pp->gen->type & 0x2000;

                        pp->gen->type |= 0x2000;
                        pp->gen->appsrt->billboard = 0;
                        if (!done) {
                            psUpdateParticleJObj(pp->gen);
                        }
                    }
                    break;
                case 0xF6:
                    if (pp->gen != NULL && pp->gen->appsrt != NULL) {
                        s32 done = pp->gen->type & 0x1000;

                        pp->gen->type |= 0x1000;
                        if (!done) {
                            psUpdateParticleJObj(pp->gen);
                        }
                    }
                    break;
                case 0xF7:
                    pp->kind |= 0x800000;
                    break;
                case 0xAA: {
                    s32 range;
                    HSD_Particle *child;

                    id = *cmdList++ << 8;
                    id += *cmdList++;
                    range = *cmdList++ << 8;
                    range += *cmdList++;
                    id += (s32)(range * HSD_Randf());
                    if (psRefBanks[pp->bank] != NULL) {
                        id = psRefBanks[pp->bank][id];
                    }
                    child = psGenerateParticleID0(&pp->next, pp->linkNo, pp->bank, id, 0);
                    if (child != NULL) {
                        child->pos.x = pp->pos.x;
                        child->pos.y = pp->pos.y;
                        child->pos.z = pp->pos.z;
                        psLinkChild(child, pp);
                        if (pp->appsrt != NULL) {
                            psAttachChildSRT(child, pp);
                        }
                        psInterpretParticle0(child, pp);
                    }
                    break;
                }
                case 0xAB:
                    cmdList = getFloat(cmdList, &val);
                    pp->vel.x *= val;
                    pp->vel.y *= val;
                    pp->vel.z *= val;
                    break;
                case 0xAC:
                    cmdList = getTime(cmdList, &pp->sizeCount);
                    cmdList = getFloat(cmdList, &pp->sizeTarget);
                    cmdList = getFloat(cmdList, &val);
                    pp->sizeTarget += val * HSD_Randf();
                    if (pp->sizeCount == 0) {
                        pp->size = pp->sizeTarget;
                    }
                    break;
                case 0xAD:
                    pp->kind |= 0x80;
                    break;
                case 0xAE:
                    pp->kind &= ~0x60;
                    break;
                case 0xAF:
                    pp->kind &= ~0x40;
                    pp->kind |= 0x20;
                    break;
                case 0xB0:
                    pp->kind &= ~0x20;
                    pp->kind |= 0x40;
                    break;
                case 0xB1:
                    pp->kind |= 0x60;
                    break;
                case 0xB2:
                    if (pp->appsrt != NULL && pp->appsrt->billboard == 0) {
                        f32 x;
                        f32 y;
                        f32 z;

                        psUpdateParticleJObj(pp->appsrt->gp);
                        HSD_MTXSRT(pp->appsrt->mtx, &pp->appsrt->scale, (Vec *)&pp->appsrt->rot,
                                   &pp->appsrt->translate, NULL);
                        x = pp->appsrt->mtx[0][0] * pp->pos.x + pp->appsrt->mtx[0][1] * pp->pos.y +
                            pp->appsrt->mtx[0][2] * pp->pos.z + pp->appsrt->mtx[0][3];
                        y = pp->appsrt->mtx[1][0] * pp->pos.x + pp->appsrt->mtx[1][1] * pp->pos.y +
                            pp->appsrt->mtx[1][2] * pp->pos.z + pp->appsrt->mtx[1][3];
                        z = pp->appsrt->mtx[2][0] * pp->pos.x + pp->appsrt->mtx[2][1] * pp->pos.y +
                            pp->appsrt->mtx[2][2] * pp->pos.z + pp->appsrt->mtx[2][3];
                        pp->pos.x = x;
                        pp->pos.y = y;
                        pp->pos.z = z;
                        psRemoveParticleAppSRT(pp);
                    }
                    break;
                case 0xB3:
                    if (pp->aCmpCount != 0) {
                        s32 t = (pp->aCmpRemain << 16) / pp->aCmpCount;

                        pp->aCmpParam1 = ((pp->aCmpParam1Target << 16) +
                                          t * (pp->aCmpParam1 - pp->aCmpParam1Target)) >>
                                         16;
                        pp->aCmpParam2 = ((pp->aCmpParam2Target << 16) +
                                          t * (pp->aCmpParam2 - pp->aCmpParam2Target)) >>
                                         16;
                    }
                    cmdList = getTime(cmdList, &pp->aCmpCount);
                    pp->aCmpMode = cmdList[0];
                    pp->aCmpParam1Target = cmdList[1];
                    pp->aCmpParam2Target = cmdList[2];
                    cmdList += 3;
                    if (pp->aCmpCount == 0) {
                        pp->aCmpParam1 = pp->aCmpParam1Target;
                        pp->aCmpParam2 = pp->aCmpParam2Target;
                        pp->aCmpRemain = 0;
                        pp->aCmpCount = 0;
                    } else {
                        pp->aCmpRemain = pp->aCmpCount;
                    }
                    break;
                case 0xB4:
                    pp->kind |= 0x200;
                    break;
                case 0xB5:
                    pp->kind &= ~0x200;
                    break;
                case 0xB6:
                    cmdList = getTime(cmdList, &pp->rotateCount);
                    cmdList = getFloat(cmdList, &val);
                    pp->rotateTarget += val;
                    if (pp->rotateCount == 0) {
                        pp->rotate = pp->rotateTarget;
                    }
                    break;
                case 0xB7:
                    psTurnToJObj(pp, psPointJObjs[*cmdList++ + pp->pJObjOfs]);
                    break;
                case 0xB8: {
                    s32 no = *cmdList++ + pp->pJObjOfs;

                    cmdList = getFloat(cmdList, &val);
                    cmdList = getFloat(cmdList, &val2);
                    if (applyForceJObj(pp, psPointJObjs[no], val, val2)) {
                        pp->life = 1;
                        goto exit;
                    }
                    break;
                }
                case 0xB9: {
                    HSD_Particle *child;

                    id = *cmdList++ << 8;
                    id += *cmdList++;
                    child = psGenerateParticleID0(&pp->next, pp->linkNo, pp->bank, id, 0);
                    if (child != NULL) {
                        child->pos.x = pp->pos.x;
                        child->pos.y = pp->pos.y;
                        child->pos.z = pp->pos.z;
                        child->vel.x = pp->vel.x;
                        child->vel.y = pp->vel.y;
                        child->vel.z = pp->vel.z;
                        psLinkChild(child, pp);
                        if (pp->appsrt != NULL) {
                            psAttachChildSRT(child, pp);
                        }
                        psInterpretParticle0(child, pp);
                    }
                    break;
                }
                case 0xF2: {
                    HSD_Particle *child;

                    id = *cmdList++ << 8;
                    id += *cmdList++;
                    if (psRefBanks[pp->bank] != NULL) {
                        id = psRefBanks[pp->bank][id];
                    }
                    child = psGenerateParticleID0(&pp->next, pp->linkNo, pp->bank, id, 0);
                    if (child != NULL) {
                        child->pos.x = pp->pos.x;
                        child->pos.y = pp->pos.y;
                        child->pos.z = pp->pos.z;
                        child->vel.x = pp->vel.x;
                        child->vel.y = pp->vel.y;
                        child->vel.z = pp->vel.z;
                        psLinkChild(child, pp);
                        if (pp->appsrt != NULL) {
                            psAttachChildSRT(child, pp);
                        }
                        psInterpretParticle0(child, pp);
                    }
                    break;
                }
                case 0xBA:
                    PS_FREEZE_COLOR(pp->primCol, pp->primColTarget, pp->primColRemain,
                                    pp->primColCount);
                    val = (s8)*cmdList++ * 2 * HSD_Randf();
                    pp->primColTarget.r = U8ClampAdd(pp->primColTarget.r, val);
                    val = (s8)*cmdList++ * 2 * HSD_Randf();
                    pp->primColTarget.g = U8ClampAdd(pp->primColTarget.g, val);
                    val = (s8)*cmdList++ * 2 * HSD_Randf();
                    pp->primColTarget.b = U8ClampAdd(pp->primColTarget.b, val);
                    val = (s8)*cmdList++ * 2 * HSD_Randf();
                    pp->primColTarget.a = U8ClampAdd(pp->primColTarget.a, val);
                    if (pp->primColCount == 0) {
                        pp->primCol = pp->primColTarget;
                    } else {
                        pp->primColRemain = pp->primColCount;
                    }
                    break;
                case 0xBB:
                    PS_FREEZE_COLOR(pp->envCol, pp->envColTarget, pp->envColRemain,
                                    pp->envColCount);
                    val = (s8)*cmdList++ * 2 * HSD_Randf();
                    pp->envColTarget.r = U8ClampAdd(pp->envColTarget.r, val);
                    val = (s8)*cmdList++ * 2 * HSD_Randf();
                    pp->envColTarget.g = U8ClampAdd(pp->envColTarget.g, val);
                    val = (s8)*cmdList++ * 2 * HSD_Randf();
                    pp->envColTarget.b = U8ClampAdd(pp->envColTarget.b, val);
                    val = (s8)*cmdList++ * 2 * HSD_Randf();
                    pp->envColTarget.a = U8ClampAdd(pp->envColTarget.a, val);
                    if (pp->envColCount == 0) {
                        pp->envCol = pp->envColTarget;
                    } else {
                        pp->envColRemain = pp->envColCount;
                    }
                    break;
                case 0xBC:
                    pp->poseNum = cmdList[0];
                    val = cmdList[1];
                    cmdList += 2;
                    pp->poseNum += val * HSD_Randf();
                    psUpdateParticlePose(pp);
                    break;
                case 0xBD:
                    cmdList = getFloat(cmdList, &val);
                    cmdList = getFloat(cmdList, &val2);
                    val = val + val2 * HSD_Randf();
                    val2 = ps_sqrtf(pp->vel.x * pp->vel.x + pp->vel.y * pp->vel.y +
                                    pp->vel.z * pp->vel.z);
                    if (val2 > 1e-10f) {
                        val /= val2;
                        pp->vel.x *= val;
                        pp->vel.y *= val;
                        pp->vel.z *= val;
                    }
                    break;
                case 0xBE:
                    cmdList = getFloat(cmdList, &val);
                    pp->vel.x *= val;
                    cmdList = getFloat(cmdList, &val);
                    pp->vel.y *= val;
                    cmdList = getFloat(cmdList, &val);
                    pp->vel.z *= val;
                    break;
                case 0xBF: {
                    s32 no = *cmdList++;

                    pp->kind |= (((no + pp->pJObjOfs) & 7) << 12) | 0x8000;
                    break;
                }
                case 0xC0:
                    PS_FREEZE_COLOR(pp->primCol, pp->primColTarget, pp->primColRemain,
                                    pp->primColCount);
                    cmdList = getTime(cmdList, &pp->primColCount);
                    pp->primColTarget = pp->primCol;
                    if (cmd & 1) {
                        pp->primColTarget.r = *cmdList++;
                    }
                    if (cmd & 2) {
                        pp->primColTarget.g = *cmdList++;
                    }
                    if (cmd & 4) {
                        pp->primColTarget.b = *cmdList++;
                    }
                    if (cmd & 8) {
                        pp->primColTarget.a = *cmdList++;
                    }
                    if (pp->primColCount == 0) {
                        pp->primCol = pp->primColTarget;
                        pp->primColRemain = 0;
                    } else {
                        pp->primColRemain = pp->primColCount;
                    }
                    break;
                case 0xD0:
                    PS_FREEZE_COLOR(pp->envCol, pp->envColTarget, pp->envColRemain,
                                    pp->envColCount);
                    cmdList = getTime(cmdList, &pp->envColCount);
                    pp->envColTarget = pp->envCol;
                    if (cmd & 1) {
                        pp->envColTarget.r = *cmdList++;
                    }
                    if (cmd & 2) {
                        pp->envColTarget.g = *cmdList++;
                    }
                    if (cmd & 4) {
                        pp->envColTarget.b = *cmdList++;
                    }
                    if (cmd & 8) {
                        pp->envColTarget.a = *cmdList++;
                    }
                    if (pp->envColCount == 0) {
                        pp->envCol = pp->envColTarget;
                        pp->envColRemain = 0;
                    } else {
                        pp->envColRemain = pp->envColCount;
                    }
                    break;
                case 0xE0:
                    PS_FREEZE_COLOR(pp->primCol, pp->primColTarget, pp->primColRemain,
                                    pp->primColCount);
                    PS_FREEZE_COLOR(pp->envCol, pp->envColTarget, pp->envColRemain,
                                    pp->envColCount);
                    val = (s8)*cmdList++ * 2 * HSD_Randf();
                    pp->primColTarget.r = U8ClampAdd(pp->primColTarget.r, val);
                    pp->envColTarget.r = U8ClampAdd(pp->envColTarget.r, val);
                    val = (s8)*cmdList++ * 2 * HSD_Randf();
                    pp->primColTarget.g = U8ClampAdd(pp->primColTarget.g, val);
                    pp->envColTarget.g = U8ClampAdd(pp->envColTarget.g, val);
                    val = (s8)*cmdList++ * 2 * HSD_Randf();
                    pp->primColTarget.b = U8ClampAdd(pp->primColTarget.b, val);
                    pp->envColTarget.b = U8ClampAdd(pp->envColTarget.b, val);
                    val = (s8)*cmdList++ * 2 * HSD_Randf();
                    pp->primColTarget.a = U8ClampAdd(pp->primColTarget.a, val);
                    pp->envColTarget.a = U8ClampAdd(pp->envColTarget.a, val);
                    if (pp->primColCount == 0) {
                        pp->primCol = pp->primColTarget;
                    }
                    pp->primColRemain = pp->primColCount;
                    if (pp->envColCount == 0) {
                        pp->envCol = pp->envColTarget;
                    }
                    pp->envColRemain = pp->envColCount;
                    break;
                case 0xE9: {
                    u8 flags;
                    s32 steps;

                    PS_FREEZE_COLOR(pp->primCol, pp->primColTarget, pp->primColRemain,
                                    pp->primColCount);
                    PS_FREEZE_COLOR(pp->envCol, pp->envColTarget, pp->envColRemain,
                                    pp->envColCount);
                    steps = cmdList[1];
                    flags = cmdList[0];
                    cmdList += 2;
                    if (steps != 0) {
                        val = (s32)((steps + 1) * HSD_Randf()) / (f32)steps;
                    } else {
                        val = HSD_Randf();
                    }
                    if (flags & 1) {
                        val2 = val * ((s8)*cmdList++ * 2);
                        if (flags & 0x10) {
                            pp->primColTarget.r = U8ClampAdd(pp->primColTarget.r, val2);
                        }
                        if (flags & 0x20) {
                            pp->envColTarget.r = U8ClampAdd(pp->envColTarget.r, val2);
                        }
                    }
                    if (flags & 2) {
                        val2 = val * ((s8)*cmdList++ * 2);
                        if (flags & 0x10) {
                            pp->primColTarget.g = U8ClampAdd(pp->primColTarget.g, val2);
                        }
                        if (flags & 0x20) {
                            pp->envColTarget.g = U8ClampAdd(pp->envColTarget.g, val2);
                        }
                    }
                    if (flags & 4) {
                        val2 = val * ((s8)*cmdList++ * 2);
                        if (flags & 0x10) {
                            pp->primColTarget.b = U8ClampAdd(pp->primColTarget.b, val2);
                        }
                        if (flags & 0x20) {
                            pp->envColTarget.b = U8ClampAdd(pp->envColTarget.b, val2);
                        }
                    }
                    if (flags & 8) {
                        /* Alpha always uses a fresh random value and divides by steps. */
                        val = (s8)*cmdList++ * 2 * (f32)(s32)((steps + 1) * HSD_Randf()) / steps;
                        if (flags & 0x10) {
                            pp->primColTarget.a = U8ClampAdd(pp->primColTarget.a, val);
                        }
                        if (flags & 0x20) {
                            pp->envColTarget.a = U8ClampAdd(pp->envColTarget.a, val);
                        }
                    }
                    if (pp->primColCount == 0) {
                        pp->primCol = pp->primColTarget;
                    }
                    pp->primColRemain = pp->primColCount;
                    if (pp->envColCount == 0) {
                        pp->envCol = pp->envColTarget;
                    }
                    pp->envColRemain = pp->envColCount;
                    break;
                }
                case 0xE1: { /* user callback */
                    s32 no = *cmdList++;
                    if (no == 0) {
                        pp->callback = NULL;
                    } else {
                        pp->callback = psCallbackTable[no - 1];
                    }
                    break;
                }
                case 0xEC: { /* user parameter */
                    s32 no = *cmdList++;
                    cmdList = getFloat(cmdList, &val);
                    if (pp->gen->userfunc != NULL && pp->gen->userfunc->setParam != NULL) {
                        pp->gen->userfunc->setParam(pp, no, val);
                    } else if (pp->userdata != NULL) {
                        f32 *params = pp->userdata;
                        params[no] = val;
                    }
                    break;
                }
                case 0xE2:
                    pp->kind |= 8;
                    break;
                case 0xE3:
                    pp->palNum = *cmdList++;
                    break;
                case 0xE4:
                    switch (*cmdList++ & 3) {
                    case 0:
                        pp->kind &= ~0x40000;
                        break;
                    case 1:
                        pp->kind |= 0x40000;
                        break;
                    case 2:
                        pp->kind ^= 0x40000;
                        break;
                    case 3:
                        if (HSD_Randf() < 0.5f) {
                            pp->kind &= ~0x40000;
                        } else {
                            pp->kind |= 0x40000;
                        }
                        break;
                    }
                    break;
                case 0xE5:
                    switch (*cmdList++ & 3) {
                    case 0:
                        pp->kind &= ~0x80000;
                        break;
                    case 1:
                        pp->kind |= 0x80000;
                        break;
                    case 2:
                        pp->kind ^= 0x80000;
                        break;
                    case 3:
                        if (HSD_Randf() < 0.5f) {
                            pp->kind &= ~0x80000;
                        } else {
                            pp->kind |= 0x80000;
                        }
                        break;
                    }
                    break;
                case 0xE6:
                    pp->kind |= 0x200000;
                    break;
                case 0xE7:
                    pp->kind &= ~0x200000;
                    break;
                case 0xE8:
                    cmdList = getFloat(cmdList, &val);
                    if (val < 0.0f) {
                        pp->kind &= ~0x100000;
                    } else {
                        pp->kind |= 0x100000;
                        pp->trail = val;
                    }
                    break;
                case 0xEA: {
                    u8 flags;

                    if (pp->matColCount != 0) {
                        s32 t = (pp->matColRemain << 16) / pp->matColCount;

                        pp->matRGB =
                            ((pp->matRGBTarget << 16) + t * (pp->matRGB - pp->matRGBTarget)) >> 16;
                        pp->matA = ((pp->matATarget << 16) + t * (pp->matA - pp->matATarget)) >> 16;
                    }
                    cmdList = getTime(cmdList, &pp->matColCount);
                    flags = *cmdList++;
                    pp->matRGBTarget = pp->matRGB;
                    if (flags & 1) {
                        pp->matRGBTarget = *cmdList++;
                    }
                    if (flags & 8) {
                        pp->matATarget = *cmdList++;
                    }
                    if (pp->matColCount == 0) {
                        pp->matRGB = pp->matRGBTarget;
                        pp->matColRemain = 0;
                    } else {
                        pp->matColRemain = pp->matColCount;
                    }
                    break;
                }
                case 0xEB: {
                    u8 flags;

                    if (pp->ambColCount != 0) {
                        s32 t = (pp->ambColRemain << 16) / pp->ambColCount;

                        pp->ambRGB =
                            ((pp->ambRGBTarget << 16) + t * (pp->ambRGB - pp->ambRGBTarget)) >> 16;
                        pp->ambA = ((pp->ambATarget << 16) + t * (pp->ambA - pp->ambATarget)) >> 16;
                    }
                    cmdList = getTime(cmdList, &pp->ambColCount);
                    flags = *cmdList++;
                    pp->ambRGBTarget = pp->ambRGB;
                    if (flags & 1) {
                        pp->ambRGBTarget = *cmdList++;
                    }
                    if (flags & 8) {
                        pp->ambATarget = *cmdList++;
                    }
                    if (pp->ambColCount == 0) {
                        pp->ambRGB = pp->ambRGBTarget;
                        pp->ambColRemain = 0;
                    } else {
                        pp->ambColRemain = pp->ambColCount;
                    }
                    break;
                }
                case 0xED: {
                    s32 steps;

                    cmdList = getFloat(cmdList, &val);
                    cmdList = getFloat(cmdList, &val2);
                    steps = *cmdList++;
                    if (steps != 0) {
                        val = val + val2 * (s32)((steps + 1) * HSD_Randf()) / (f32)steps;
                    } else {
                        val = val + val2 * HSD_Randf();
                    }
                    pp->rotateTarget += val;
                    pp->rotate += val;
                    break;
                }
                case 0xF3: {
                    s32 dir = *cmdList++;

                    cmdList = getFloat(cmdList, &pp->rotateTarget);
                    cmdList = getFloat(cmdList, &pp->spreadRate);
                    cmdList = getTime(cmdList, &pp->rotateCount);
                    if (pp->rotateCount != 0) {
                        if (dir == 0) {
                            pp->rotateTarget += pp->spreadRate / 2.0;
                        } else {
                            pp->rotateTarget *= -1.0f;
                            pp->rotateTarget -= pp->spreadRate / 2.0;
                        }
                    } else {
                        pp->rotateTarget = 0.0f;
                        pp->spreadRate = 0.0f;
                    }
                    break;
                }
                case 0xFA:
                    pp->loopCount = *cmdList++;
                    pp->cmdLoopPtr = cmdList - pp->cmdList;
                    break;
                case 0xFB:
                    if (--pp->loopCount != 0) {
                        cmdList = pp->cmdList + pp->cmdLoopPtr;
                    }
                    break;
                case 0xFC:
                    pp->cmdMarkPtr = cmdList - pp->cmdList;
                    break;
                case 0xFD:
                    cmdList = pp->cmdList + pp->cmdMarkPtr;
                    break;
                case 0xFE:
                case 0xFF:
                    pp->life = 1;
                    goto exit;
                }
            }
        } while (time == 0);
    exit:
        pp->cmdPtr = cmdList - pp->cmdList;
        pp->cmdWait = time;
    }

    if (--pp->life == 0) {
        HSD_Particle *next;
    remove:
        if (pp->gen != NULL && pp->gen->userfunc != NULL && pp->gen->userfunc->destroy != NULL) {
            pp->gen->userfunc->destroy(pp);
        }
        if (pp->gen != NULL) {
            pp->gen->numChild--;
        }
        next = _psListGetNext(pp);
        if (pp->appsrt != NULL && psRemoveParticleAppSRT(pp) == 0 && prev == NULL &&
            _psListGetFirst(pp->linkNo) != next) {
            next = _psListGetFirst(pp->linkNo);
        }
        psClearPointJObj(pp);
        _psListDelete(pp, prev);
        return next;
    }

    if (pp->kind & 4) { /* tornado */
        HSD_Generator *gen = pp->gen;
        f32 sa = sinf(pp->grav);
        f32 sb = sinf(pp->fric);
        f32 ca = cosf(pp->grav);
        f32 cb = cosf(pp->fric);
        f32 r;
        f32 x;
        f32 y;
        f32 z;

        pp->vel.z += gen->aux.tornado.velZ;
        r = ABS(gen->radius);
        r += pp->vel.z * tanf(ABS(gen->angle));
        r *= pp->vel.y;
        pp->vel.x += gen->grav;
        x = r * cosf(pp->vel.x);
        y = r * sinf(pp->vel.x);
        z = pp->vel.z;
        pp->pos.x = gen->pos.x + (x * cb + z * sb);
        pp->pos.y = gen->pos.y + (sb * (-x * sa) + y * ca + cb * (z * sa));
        pp->pos.z = gen->pos.z + (sb * (-x * ca) - y * sa + cb * (z * ca));
    } else {
        if (pp->kind & 1) {
            pp->vel.y -= pp->grav;
        }
        if (pp->kind & 2) {
            pp->vel.x *= pp->fric;
            pp->vel.y *= pp->fric;
            pp->vel.z *= pp->fric;
        }
        pp->pos.x += pp->vel.x;
        pp->pos.y += pp->vel.y;
        pp->pos.z += pp->vel.z;
    }

    if (pp->kind & 0x8000) {
        u32 no = (pp->kind >> 12) & 7;

        if (psPointJObjs[no] == NULL) {
            HSD_JObj *jobj = HSD_JObjAlloc();

            if (jobj != NULL) {
                psSetPointJObj(no + 1, jobj);
                HSD_JObjUnref(jobj);
            }
        }
        if (psPointJObjs[no] != NULL) {
            HSD_JObjSetupMatrix(psPointJObjs[no]);
            HSD_JObjAddTranslationX(psPointJObjs[no], pp->pos.x - psPointJObjs[no]->mtx[0][3]);
            HSD_JObjAddTranslationY(psPointJObjs[no], pp->pos.y - psPointJObjs[no]->mtx[1][3]);
            HSD_JObjAddTranslationZ(psPointJObjs[no], pp->pos.z - psPointJObjs[no]->mtx[2][3]);
        }
    }

    if (pp->callback != NULL && pp->callback(pp) == -1) {
        goto remove;
    }
    return _psListGetNext(pp);
}
#pragma pop
