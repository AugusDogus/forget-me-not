#ifndef SYSDOLPHIN_BASELIB_PSAPPSRT_H
#define SYSDOLPHIN_BASELIB_PSAPPSRT_H

#include "common.h"
#include "dolphin/mtx.h"

struct HSD_Generator;
struct HSD_Particle;

/* The place, rotation and size a generator and its particles share. */
typedef struct HSD_psAppSRT {
    /* 0x00 */ struct HSD_psAppSRT *next;
    /* 0x04 */ struct HSD_Generator *gp;
    /* 0x08 */ Vec translate;
    /* 0x14 */ Quaternion rot;
    /* 0x24 */ Vec scale;
    /* 0x30 */ u8 status;
    /* 0x31 */ u8 frame;
    /* 0x32 */ u16 usedCount;
    /* 0x34 */ Mtx mtx;
    /* 0x64 */ f32 size_x;
    /* 0x68 */ f32 size_y;
    /* 0x6C */ void (*freefunc)(struct HSD_psAppSRT *);
    /* 0x70 */ u16 idnum;
    /* 0x72 */ u8 billboard;
} HSD_psAppSRT; /* size 0x74; psInitAppSRT may be given a larger one */

s32 psInitAppSRT(s32 num, s32 size);
void psFreeAppSRT(void);
HSD_psAppSRT *psAddGeneratorAppSRT_begin(struct HSD_Generator *gp, s32 status);
s32 psAttachParticleAppSRT(struct HSD_Particle *pp, HSD_psAppSRT *srt);
s32 psAttachGeneratorAppSRT(struct HSD_Generator *gp, HSD_psAppSRT *srt);
s32 psRemoveParticleAppSRT(struct HSD_Particle *pp);
s32 psRemoveGeneratorSRT(struct HSD_Generator *gp);

#endif
