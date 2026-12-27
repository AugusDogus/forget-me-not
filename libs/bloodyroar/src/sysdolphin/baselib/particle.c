/* 0x80165028-0x80166074. File name from an assert. */
#include "common.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/generator.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/particle.h"
#include "sysdolphin/baselib/psappsrt.h"
#include "sysdolphin/baselib/psinterpret.h"
#include "sysdolphin/baselib/pslist.h"
#include "dolphin/os.h"

/* The particle banks: reference numbers, texture groups, form groups and command lists of each. */
s32 *psRefBanks[64];
s32 psTexGroupCounts[64];
HSD_psTexGroup **psTexBanks[64];
HSD_psFormGroup **psFormBanks[64];
s32 psCmdCounts[64];
HSD_psCmdList **psCmdBanks[64];
HSD_JObj *psPointJObjs[8];

u16 psParticleCount;
u16 psGeneratorCount;
u16 psAppSRTCount;
u16 psParticlePeak;
u16 psGeneratorPeak;
u16 psAppSRTPeak;
s32 (**psCallbackTable)(HSD_Particle *);

void psInitDataBankLoad(s32 arg0, PsCmdFile *file, s32 *arg2, s32 *arg3, s32 *arg4) {
    if (arg4 != NULL && *arg4 != *arg2) {
        OSPanic("particle.c", 0x5A, "illigal form data (strange number of group)\n");
    }
    psRefBanks[arg0] = arg3;
    psTexGroupCounts[arg0] = *arg2;
    psTexBanks[arg0] = (HSD_psTexGroup **)(arg2 + 1);
    if (arg4 != NULL) {
        psFormBanks[arg0] = (HSD_psFormGroup **)(arg4 + 1);
    } else {
        psFormBanks[arg0] = NULL;
    }
    switch (file->version) {
    case 0:
        psCmdCounts[arg0] = file->u.all.count;
        psCmdBanks[arg0] = file->u.all.lists;
        break;
    case 0x40: case 0x41: case 0x42: case 0x43: {
        s32 first = file->u.part.first;
        psCmdCounts[arg0] = file->u.part.count + first;
        psCmdBanks[arg0] = file->u.part.lists - first;
        break;
    }
    default:
        OSPanic("particle.c", 0x78, "psInitDataBanks: unknown version\n");
        break;
    }
}

/* Already relocated bank entries are in the GameCube's cached address range. */
static inline u32 psBankAddress(void *bank, u32 value) {
    return value < 0x80000000U ? (u32)bank + value : value;
}

static inline void *psBankPointer(void *bank, void *value) {
    return (u32)value < 0x80000000U ? (void *)((u32)value + (u32)bank) : value;
}

void psInitDataBankLocate(PsCmdFile *file, s32 *tex, s32 *forms) {
    s32 start;
    s32 end;
    s32 count;
    s32 i;
    u32 j;
    HSD_psCmdList **commands;
    HSD_psTexGroup **groups;

    /* As in psInitDataBankLoad, the bank must use version 0 or 0x40 through 0x43. */
    switch (file->version) {
    case 0:
        commands = file->u.all.lists;
        end = file->u.all.count;
        start = 0;
        for (i = 0; i < end; i++) {
            s32 offset = (s32)file->u.all.lists[i];
            file->u.all.lists[i] = (HSD_psCmdList *)psBankAddress(file, offset);
        }
        break;
    case 0x40:
    case 0x41:
    case 0x42:
    case 0x43:
        start = file->u.part.first;
        end = file->u.part.count + start;
        commands = file->u.part.lists - start;
        for (i = 0; i < file->u.part.count; i++) {
            s32 offset = (s32)file->u.part.lists[i];
            if (offset != 0) {
                file->u.part.lists[i] = (HSD_psCmdList *)psBankAddress(file, offset);
            }
        }
        break;
    }
    for (i = start; i < end; i++) {
        if (commands[i] != NULL) {
            commands[i]->kind &= 0xF1FFFFFF;
            commands[i]->kind |= 0x08000000;
        }
    }

    count = tex[0];
    groups = (HSD_psTexGroup **)(tex + 1);
    for (i = 1; i <= count; i++) {
        if (tex[i]) {
            tex[i] = psBankAddress(tex, tex[i]);
        }
    }
    for (i = 0; i < count; i++) {
        if (groups[i] != NULL) {
            for (j = 0; j < groups[i]->num; j++) {
                if (groups[i]->texTable[j] != NULL) {
                    groups[i]->texTable[j] = psBankPointer(tex, groups[i]->texTable[j]);
                }
            }
            if ((u32)groups[i]->fmt == GX_TF_C4 || (u32)groups[i]->fmt == GX_TF_C8 ||
                (u32)groups[i]->fmt == GX_TF_C14X2) {
                if (groups[i]->palnum & 1) {
                    j = groups[i]->num;
                    if (groups[i]->texTable[j] != NULL) {
                        groups[i]->texTable[j] = psBankPointer(tex, groups[i]->texTable[j]);
                    }
                } else if (groups[i]->unk14 != 0) {
                    for (j = groups[i]->num; j < groups[i]->num + groups[i]->unk14; j++) {
                        if (groups[i]->texTable[j] != NULL) {
                            groups[i]->texTable[j] = psBankPointer(tex, groups[i]->texTable[j]);
                        }
                    }
                } else {
                    for (j = groups[i]->num; j < groups[i]->num * 2; j++) {
                        if (groups[i]->texTable[j] != NULL) {
                            groups[i]->texTable[j] = psBankPointer(tex, groups[i]->texTable[j]);
                        }
                    }
                }
            }
        }
    }

    if (forms != NULL) {
        for (i = 1; i <= count; i++) {
            if (forms[i] != 0) {
                HSD_psFormGroup *group;
                forms[i] = psBankAddress(forms, forms[i]);
                group = (HSD_psFormGroup *)forms[i];
                for (j = 0; j < group->num; j++) {
                    if (group->formTable[j] != NULL) {
                        group->formTable[j] = psBankPointer(forms, group->formTable[j]);
                    }
                }
            }
        }
    }
}

void psInitDataBank(s32 arg0, PsCmdFile *file, s32 *tex, s32 *refs, s32 *forms) {
    if (arg0 < 0x40) {
        psInitDataBankLocate(file, tex, forms);
        psInitDataBankLoad(arg0, file, tex, refs, forms);
    }
}

void psInit(s32 n) {
    int i;
    int j;

    psInitParticleList(n);
    psParticlePeak = psParticleCount = 0;
    for (i = 0; i < 64; i++) {
        psCmdCounts[i] = 0;
        psTexGroupCounts[i] = 0;
        psCmdBanks[i] = NULL;
        psTexBanks[i] = NULL;
        psFormBanks[i] = NULL;
        psRefBanks[i] = NULL;
    }
    psCallbackTable = NULL;
    for (j = 0; j < 8; j++) {
        psPointJObjs[j] = NULL;
    }
}

void psExit(void) {
    s32 pad[2];
    s32 i;
    s32 *e, *b, *f, *c, *d, *a;
    a = (s32 *)psRefBanks;
    psKillAllParticles();
    psKillAllGenerators();
    psFreeParticleList();
    e = (s32 *)psRefBanks + 0x100; b = (s32 *)psRefBanks + 0x40; f = (s32 *)psRefBanks + 0x140; c = (s32 *)psRefBanks + 0x80; d = (s32 *)psRefBanks + 0xC0;
    for (i = 0; i < 8; i++) {
        e[0] = 0; b[0] = 0; f[0] = 0; c[0] = 0; d[0] = 0; a[0] = 0;
        e[1] = 0; b[1] = 0; f[1] = 0; c[1] = 0; d[1] = 0; a[1] = 0;
        e[2] = 0; b[2] = 0; f[2] = 0; c[2] = 0; d[2] = 0; a[2] = 0;
        e[3] = 0; b[3] = 0; f[3] = 0; c[3] = 0; d[3] = 0; a[3] = 0;
        e[4] = 0; b[4] = 0; f[4] = 0; c[4] = 0; d[4] = 0; a[4] = 0;
        e[5] = 0; b[5] = 0; f[5] = 0; c[5] = 0; d[5] = 0; a[5] = 0;
        e[6] = 0; b[6] = 0; f[6] = 0; c[6] = 0; d[6] = 0; a[6] = 0;
        e[7] = 0; b[7] = 0; f[7] = 0; c[7] = 0; d[7] = 0; a[7] = 0;
        e += 8; b += 8; f += 8; c += 8; d += 8; a += 8;
    }
    psClearTargetJObjs();
}

extern HSD_Particle *_psListNew(HSD_Particle **head, s32 linkNo);
extern HSD_Particle *psInterpretParticle0(HSD_Particle *pp, HSD_Particle *prev);

HSD_Particle *psGenerateParticle0(HSD_Particle **head, s32 linkNo, s32 bank,
                                  void *unusedGroup, s32 unused, u32 kind,
                                  u16 texGroup, u8 *cmdList, s32 life,
                                  f32 x, f32 y, f32 z, f32 vx, f32 vy, f32 vz,
                                  f32 size, f32 grav, f32 fric, s32 palflag,
                                  HSD_Generator *gp, s32 interpret) {
    HSD_Particle *pp = _psListNew(head, linkNo);
    if (pp == NULL) {
        return NULL;
    }
    if (gp != NULL) {
        pp->idnum = gp->idnum;
    } else {
        pp->idnum = psGetNewIDNum();
    }
    pp->appsrt = NULL;
    if (gp != NULL && gp->appsrt != NULL) {
        psAttachParticleAppSRT(pp, gp->appsrt);
    }
    pp->bank = bank;
    pp->linkNo = linkNo;
    pp->kind = kind;
    pp->texGroup = texGroup;
    pp->pos.x = x;
    pp->pos.y = y;
    pp->pos.z = z;
    pp->vel.x = vx;
    pp->vel.y = vy;
    pp->vel.z = vz;
    pp->size = size;
    pp->grav = grav;
    pp->fric = fric;
    pp->life = life + 1;
    pp->cmdList = cmdList;
    pp->cmdMarkPtr = 0;
    pp->cmdPtr = 0;
    if (palflag != 0) {
        pp->kind |= 0x10;
    }
    pp->cmdWait = (cmdList != NULL) ? 1 : 0;
    pp->poseNum = 0;
    pp->palNum = 0xFF;
    pp->primCol.a = 0xFF;
    pp->primCol.b = 0xFF;
    pp->primCol.g = 0xFF;
    pp->primCol.r = 0xFF;
    pp->envCol.a = 0;
    pp->envCol.b = 0;
    pp->envCol.g = 0;
    pp->envCol.r = 0;
    pp->envColCount = 0;
    pp->primColCount = 0;
    pp->sizeCount = 0;
    pp->envColRemain = 0;
    pp->primColRemain = 0;
    pp->aCmpMode = 0x33;
    pp->aCmpParam1 = 1;
    pp->aCmpParam2 = 0xFF;
    pp->aCmpRemain = 0;
    pp->aCmpCount = 0;
    pp->rotateCount = 0;
    pp->rotate = pp->rotateTarget = 0.0f;
    pp->gen = gp;
    if (gp != NULL) {
        gp->numChild = gp->numChild + 1;
    }
    pp->pJObjOfs = 0;
    pp->matColRemain = 0;
    pp->matColCount = 0;
    pp->matRGB = 0xFF;
    pp->matA = 0xFF;
    pp->ambColRemain = 0;
    pp->ambColCount = 0;
    pp->ambRGB = 0xFF;
    pp->ambA = 0xFF;
    pp->trail = 1.0f;
    pp->userdata = NULL;
    if (gp != NULL && gp->userfunc != NULL && gp->userfunc->create != NULL) {
        gp->userfunc->create(pp);
    }
    pp->callback = NULL;
    if (interpret != 0) {
        psInterpretParticle0(pp, NULL);
    }
    return pp;
}

HSD_Particle *psStartParticleSub(HSD_Particle *prev, s32 linkNo, s32 bank, s32 id, s32 flag) {
    HSD_psCmdList *cmd;
    HSD_psTexGroup *group;
    s32 palnum;

    if (linkNo >= 8) {
        return NULL;
    }
    if (bank >= 64) {
        return NULL;
    }
    if (id >= psCmdCounts[bank]) {
        return NULL;
    }
    cmd = psCmdBanks[bank][id];
    if (cmd == NULL) {
        return NULL;
    }
    group = psTexBanks[bank][cmd->texGroup];
    if (group != NULL) {
        palnum = group->palnum;
    } else {
        palnum = 0;
    }
    return psGenerateParticle0(prev != NULL ? &prev->next : NULL, linkNo, bank, group, 0,
                               cmd->kind, cmd->texGroup, cmd->cmdList, cmd->life,
                               0.0f, 0.0f, 0.0f, cmd->vx, cmd->vy, cmd->vz, cmd->size,
                               cmd->grav, cmd->fric, palnum, NULL, flag);
}

void psEmitParticle(s32 a0, s32 a1, s32 a2, s32 a3, u8 *cmdList, s32 a5, s32 a6, HSD_Generator *gp, f32 f1, f32 f2, f32 f3, f32 f4, f32 f5, f32 f6, f32 f7, f32 f8, f32 f) {
    psGenerateParticle0(NULL, a0, a1, NULL, 0, a2, a3, cmdList, a5,
                        f1, f2, f3, f4, f5, f6, f7, f8, f, a6, gp, 1);
}

HSD_Particle *psStartParticle(s32 linkNo, s32 bank, s32 id) {
    return psStartParticleSub(NULL, linkNo, bank, id, 1);
}

void psKillParticle(HSD_Particle *pp) {
    HSD_Particle *prev = NULL;
    HSD_Particle *cur;
    for (cur = psGetParticleList(pp->linkNo); cur != NULL; prev = cur, cur = cur->next) {
        if (cur == pp) {
            if (pp->gen != NULL) {
                pp->gen->numChild--;
            }
            if (pp->appsrt != NULL) {
                psRemoveParticleAppSRT(pp);
            }
            psClearPointJObj(cur);
            psRemoveParticle(cur, prev);
            if (pp->gen != NULL && pp->gen->userfunc != NULL && pp->gen->userfunc->destroy != NULL) {
                pp->gen->userfunc->destroy(pp);
            }
            return;
        }
    }
}

void psKillAllParticles(void) {
    HSD_Particle *next;
    HSD_Particle *pp;
    int i;
    int tmp[2];
    for (i = 0; i < 16; i++) {
        pp = psGetParticleList(i);
        while (pp != NULL) {
            next = pp->next;
            psKillParticle(pp);
            pp = next;
        }
    }
}

void psSetPointJObj(s32 idx, HSD_JObj *jobj) {
    s32 i;
    if (idx < 0 || idx > 8) {
        return;
    }
    if (idx != 0) {
        if (psPointJObjs[idx - 1] != jobj) {
            if (psPointJObjs[idx - 1] != NULL) {
                HSD_JObjUnref(jobj);
            }
            psPointJObjs[idx - 1] = jobj;
            if (jobj != NULL) {
                jobj->object.ref_count++;
                if (jobj->object.ref_count == 0xFFFF) {
                    __assert("object.h", 0x5D, "HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF");
                }
            }
        }
    } else {
        for (i = 0; i < 8; i++) {
            if (psPointJObjs[i] == jobj) {
                HSD_JObjUnref(psPointJObjs[i]);
                psPointJObjs[i] = NULL;
            }
        }
    }
}

void psSetTargetJObj(HSD_JObj *jobj, s32 idx) {
    s32 i;
    if (idx < 0 || idx > 8) {
        return;
    }
    for (i = 0; i < 8; i++) {
        if (psPointJObjs[i] == jobj) {
            HSD_JObjUnref(psPointJObjs[i]);
            psPointJObjs[i] = NULL;
        }
    }
    if (idx != 0) {
        psPointJObjs[idx - 1] = jobj;
        if (jobj != NULL) {
            jobj->object.ref_count++;
            if (jobj->object.ref_count == 0xFFFF) {
                __assert("object.h", 0x5D, "HSD_OBJ(o)->ref_count != HSD_OBJ_NOREF");
            }
        }
    }
}

void psClearTargetJObjs(void) {
    s32 i;
    for (i = 0; i < 8; i++) {
        if (psPointJObjs[i] != NULL) {
            HSD_JObjUnref(psPointJObjs[i]);
            psPointJObjs[i] = NULL;
        }
    }
}

void psClearPointJObj(HSD_Particle *pp) {
    u32 flags = pp->kind;
    if (flags & 0x8000) {
        HSD_JObj **slot = &psPointJObjs[(flags >> 12) & 7];
        if (*slot != NULL) {
            HSD_JObjUnref(*slot);
            *slot = NULL;
        }
    }
}
