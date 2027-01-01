/*
 * sysdolphin baselib psappsrt.c: the particle / generator AppSRT pool, psInitAppSRT .. psRemoveGeneratorSRT
 * (Melee psappsrt.c's first and last functions, same order).
 */
#include "types.h"
#include "msl/string.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/particle.h"
#include "sysdolphin/baselib/psstructs.h"
#include "sysdolphin/baselib/memory.h"


HSD_psAppSRT* freeAppSRT;
u16 sizeAppSRT;

s32 psInitAppSRT(s32 num, u32 size)
{
    void** p;
    s32 i = 0;

    numAppSRT = 0;
    numPeakAppSRT = 0;
    sizeAppSRT = size;
    freeAppSRT = NULL;
    for (; i < num; i++) {
        p = HSD_Alloc(size);
        if (p == NULL) {
            return i;
        }
        memset(p, 0, size);
        *p = freeAppSRT;
        freeAppSRT = (HSD_psAppSRT*) p;
    }
    return i;
}

void psRemoveAppSRT(void)
{
    void** p;
    void** next;

    for (p = (void**) freeAppSRT; p != NULL; p = next) {
        next = *p;
        HSD_Free(p);
    }
    freeAppSRT = NULL;
}

static inline HSD_psAppSRT* srt_alloc(void)
{
    HSD_psAppSRT* srt;

    if (freeAppSRT == NULL) {
        freeAppSRT = HSD_Alloc(sizeAppSRT);
        if (freeAppSRT != NULL) {
            memset(freeAppSRT, 0, sizeAppSRT);
        }
    }
    return freeAppSRT;
}

static inline HSD_psAppSRT* psAddGeneratorAppSRT(s32 status, u16 idnum)
{
    HSD_psAppSRT* srt;

    srt = srt_alloc();
    if (srt != NULL) {
        freeAppSRT = srt->next;
        srt->next = NULL;
        srt->usedCount = 1;
        srt->frameNum = 0;
        srt->status = status;
        srt->translate.z = 0.0f;
        srt->translate.y = 0.0f;
        srt->translate.x = 0.0f;
        srt->rot.z = 0.0f;
        srt->rot.y = 0.0f;
        srt->rot.x = 0.0f;
        srt->scale.z = 1.0f;
        srt->scale.y = 1.0f;
        srt->scale.x = 1.0f;
        srt->translate_ofs.z = 0.0f;
        srt->translate_ofs.y = 0.0f;
        srt->translate_ofs.x = 0.0f;
        srt->freefunc = NULL;
        srt->var_billboard = 0;
        srt->gp = NULL;
        srt->idnum = idnum;
        numAppSRT += 1;
        if (numAppSRT > numPeakAppSRT) {
            numPeakAppSRT = numAppSRT;
        }
    }
    return srt;
}

HSD_psAppSRT* psAddGeneratorAppSRT_begin(HSD_Generator* gp, s32 status)
{
    return gp->appsrt = psAddGeneratorAppSRT(status, gp->idnum);
}

s32 psAttachParticleAppSRT(HSD_Particle* pp, HSD_psAppSRT* srt)
{
    if (srt == NULL || pp == NULL || pp->appsrt != NULL) {
        return -1;
    }
    pp->appsrt = srt;
    return (u16) (++srt->usedCount);
}

int psAttachGeneratorAppSRT(HSD_Generator* gp, HSD_psAppSRT* srt)
{
    if (srt == NULL || gp == NULL || gp->appsrt != NULL) {
        return -1;
    }
    gp->appsrt = srt;
    return (u16) (++srt->usedCount);
}

int psSetParticleAppSRT(HSD_Particle* pp, HSD_psAppSRT* srt)
{
    if (srt == NULL || pp == NULL) {
        return -1;
    }
    if (pp->appsrt != NULL) {
        psRemoveParticleAppSRT(pp);
    }
    pp->appsrt = srt;
    return (u16) (++srt->usedCount);
}

int psSetGeneratorAppSRT(HSD_Generator* gp, HSD_psAppSRT* srt)
{
    if (srt == NULL || gp == NULL) {
        return -1;
    }
    if (gp->appsrt != NULL) {
        psRemoveGeneratorSRT(gp);
    }
    gp->appsrt = srt;
    return (u16) (++srt->usedCount);
}

static inline void srt_free(HSD_psAppSRT* srt)
{
    srt->next = freeAppSRT;
    freeAppSRT = srt;
    numAppSRT--;
}

int psRemoveParticleAppSRT(HSD_Particle* pp)
{
    HSD_psAppSRT* srt;
    int count;

    srt = pp->appsrt;
    if (srt == NULL) {
        return -1;
    }
    count = --srt->usedCount;
    if (count == 0) {
        srt = pp->appsrt;
        if (srt->freefunc != NULL) {
            srt->freefunc(srt);
        }
        srt_free(srt);
    }
    pp->appsrt = NULL;
    return count;
}

int psRemoveGeneratorSRT(HSD_Generator* gp)
{
    HSD_psAppSRT* srt;
    int count;

    srt = gp->appsrt;
    if (srt == NULL) {
        return -1;
    }
    if (srt->gp == gp) {
        srt->gp = NULL;
    }
    srt = gp->appsrt;
    count = --srt->usedCount;
    if (count == 0) {
        srt = gp->appsrt;
        if (srt->freefunc != NULL) {
            srt->freefunc(srt);
        }
        srt_free(srt);
    }
    gp->appsrt = NULL;
    return count;
}
