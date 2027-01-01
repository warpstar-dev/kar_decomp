#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/graudio.h"
#include "game/lbaudio.h"
#include "game/grlib.h"
#include "game/effect.h"

__declspec(section ".data") char String__graudio_c[0xC] = "graudio.c";
__declspec(section ".data") char String__fgmDataAll_mapDataNum_LessEqual_Gr_MapFgm_NumMax[0x2C] = "fgmDataAll->mapDataNum <= Gr_MapFgm_NumMax";
__declspec(section ".data") char String__fgmDataAll_zoneDataNum_LessEqual_Gr_ZoneFgm_NumMax[0x30] = "fgmDataAll->zoneDataNum <= Gr_ZoneFgm_NumMax";
__declspec(section ".data") char String__GrFgmTrackKind_Single_kind_kind_GrFgmTrackKind_Terminate[68] = { 0x47, 0x72, 0x46, 0x67, 0x6D, 0x54, 0x72, 0x61, 0x63, 0x6B, 0x4B, 0x69, 0x6E, 0x64, 0x5F, 0x53, 0x69, 0x6E, 0x67, 0x6C, 0x65, 0x20, 0x3C, 0x3D, 0x20, 0x6B, 0x69, 0x6E, 0x64, 0x20, 0x26, 0x26, 0x20, 0x6B, 0x69, 0x6E, 0x64, 0x20, 0x3C, 0x20, 0x47, 0x72, 0x46, 0x67, 0x6D, 0x54, 0x72, 0x61, 0x63, 0x6B, 0x4B, 0x69, 0x6E, 0x64, 0x5F, 0x54, 0x65, 0x72, 0x6D, 0x69, 0x6E, 0x61, 0x74, 0x65, 0x00, 0x00, 0x00, 0x00 };
__declspec(section ".sdata") char graudio_assert_zero[4] = { 0x30, 0x00, 0x00, 0x00 };
__declspec(section ".sdata") char String__voidPtr[12] = { 0x76, 0x6F, 0x69, 0x64, 0x50, 0x74, 0x72, 0x00, 0x00, 0x00, 0x00, 0x00 };

static inline GrFgmAll* getFgmAll(GrGlobal* gp)
{
    return &gp->fgmAll;
}
static inline void init(GrFgmAll* s) {
    u32 j;
    for (j = 0; j < Gr_MapFgm_NumMax; j++) {
        s->mapFgm[j].idData = NULL;
        s->mapFgm[j].idDataNum = 0;
        s->mapFgm[j].track = 0;
        s->mapFgm[j].emitter = 0;
        s->mapFgm[j].handle = 0;
    }
    for (j = 0; j < Gr_ZoneFgm_NumMax; j++) {
        s->zoneFgm[j].idData = NULL;
        s->zoneFgm[j].idDataNum = 0;
        s->zoneFgm[j].track = 0;
        s->zoneFgm[j].emitter = 0;
        s->zoneFgm[j].handle = 0;
    }
    s->mapFgmNum = 0;
    s->zoneFgmNum = 0;
}

void graudio_ClearFgmEntry(GroundYakuFgm* fgm)
{
    fgm->idData = NULL;
    fgm->idDataNum = 0;
    fgm->track = 0;
    fgm->emitter = 0;
    fgm->handle = 0;
}

void graudio_StopFgmEntry(GroundYakuFgm* fgm)
{
    if (fgm->idDataNum > 0) {
        if (graudio_StopActiveFgmSlot(fgm) == 0) {
            __assert(String__graudio_c, 0x9F, graudio_assert_zero);
        }
        graudio_ReleaseFgmTrack(fgm);
        graudio_ReleaseFgmEmitter(fgm);
    }
}

static inline void loopA(GrFgmTable* d, GrFgmAll* s) {
    GroundYakuFgm* t; s32 i; GrFgmParam* da;
        for (i = 0; i < d->mapDataNum; i++) {
            t = &s->mapFgm[i];
            da = d->mapData[i];
            t->idData = da->idData;
            t->idDataNum = da->idDataNum;
            t->track = graudio_AllocFgmTrackByKind(da->type);
            t->emitter = graudio_AllocMapEmitter(0);
            if (da->mode == 0 || da->position != NULL) {
                graudio_ConfigureEmitterMode(da->mode, t->emitter, da->scale, da->position);
                if (da->idData->var_autoplay) {
                    graudio_PlayFgmEntryId(t, 0);
                }
            }
        }
}
static inline void loopB(GrFgmTable* d, GrFgmAll* s) {
    GroundYakuFgm* t; s32 i; GrFgmParam* da;
        for (i = 0; i < d->zoneDataNum; i++) {
            t = &s->zoneFgm[i]; da = d->zoneData[i];
            t->idData = da->idData;
            t->idDataNum = da->idDataNum;
            t->track = graudio_AllocFgmTrackByKind(da->type);
            t->emitter = graudio_AllocMapEmitter(0);
        }
}
void graudio_InitMapZoneFgm(GrGlobal* gp) {
    GrFgmAll* s;
    GrFgmTable* fgmDataAll;

    lbaudio_LoadStageFGMSync(gp->kind);
    s = getFgmAll(gp);
    init(s);
    s = &gp->fgmAll;
    fgmDataAll = gp->data->fgm;
    if (fgmDataAll != NULL) {
        if (fgmDataAll->mapDataNum > Gr_MapFgm_NumMax) {
            __assert(String__graudio_c, 0x35, String__fgmDataAll_mapDataNum_LessEqual_Gr_MapFgm_NumMax);
        }
        loopA(fgmDataAll, s);
        s->mapFgmNum = fgmDataAll->mapDataNum;
        if (fgmDataAll->zoneDataNum > Gr_ZoneFgm_NumMax) {
            __assert(String__graudio_c, 0x5D, String__fgmDataAll_zoneDataNum_LessEqual_Gr_ZoneFgm_NumMax);
        }
        loopB(fgmDataAll, s);
        s->zoneFgmNum = fgmDataAll->zoneDataNum;
    }
}

void graudio_StopMapZoneFgm(GrGlobal* gp)
{
    GrFgmAll* s;
    s32 j;
    s32 i;
    GroundYakuFgm* p;

    s = getFgmAll(gp);
    for (i = 0, p = s->mapFgm; i < s->mapFgmNum; p++, i++) {
        graudio_StopFgmEntry(p);
    }
    for (j = 0; j < s->zoneFgmNum; j++) {
        graudio_StopFgmEntry(&s->zoneFgm[j]);
    }
}

s32 graudio_AllocFgmTrackByKind(s32 kind)
{
    s32 ok = 0;
    if (kind >= GrFgmTrackKind_Single && kind < GrFgmTrackKind_Terminate) {
        ok = 1;
    }
    if (!ok) {
        __assert(String__graudio_c, 0xD7, String__GrFgmTrackKind_Single_kind_kind_GrFgmTrackKind_Terminate);
    }
    switch (kind) {
    case GrFgmTrackKind_Single:
        return lbaudio_AllocMapSingleTrack();
    case 1:
        return lbaudio_AllocMapMultiTrack();
    }
    return 0;
}

s32 graudio_AllocMapEmitter(s32 x)
{
    return lbaudio_AllocMapEmitter(x);
}

void graudio_ConfigureEmitterMode(s32 mode, s32 track, f32 scale, void* position)
{
    switch (mode) {
    case 0:
        lbaudio_SetEmitterNoPosition(track);
        break;
    case 1:
        if (position == 0) {
            __assert(String__graudio_c, 0xFC, String__voidPtr);
        }
        lbaudio_SetEmitterPosition(track, position, scale);
        break;
    case 2:
        if (position == 0) {
            __assert(String__graudio_c, 0x101, String__voidPtr);
        }
        lbaudio_SetEmitterSpline(track, position, scale);
        break;
    }
}

void graudio_ReleaseFgmTrack(GroundYakuFgm* fgm)
{
    lbaudio_ReleaseTrack(fgm->track);
}

void graudio_ReleaseFgmEmitter(GroundYakuFgm* fgm)
{
    lbaudio_ReleaseEmitter(fgm->emitter);
}

void graudio_ReleaseEmitter(s32 track)
{
    lbaudio_ReleaseEmitter(track);
}

void graudio_PlayFgmEntryId(GroundYakuFgm* fgm, s32 i)
{
    GroundYakuFgmId* e;
    s32 ok = 0;
    if (i >= 0 && i < fgm->idDataNum) {
        ok = 1;
    }
    if (!ok) {
        __assert(String__graudio_c, 0x12C, "fgmId >= 0 && fgmId < fgm->idDataNum");
    }
    e = &fgm->idData[i];
    if (e->queued) {
        fgm->handle = lbaudio_QueueSFX(e->id, fgm->track, fgm->emitter);
        return;
    }
    fgm->handle = lbaudio_CheckVolumeAndPlay(e->id, fgm->track, fgm->emitter);
}

void graudio_PlayFgm(s32 id, s32 track, s32 emitter, s32 queued, s32* handle)
{
    if (queued != 0) {
        *handle = lbaudio_QueueSFX(id, track, emitter);
        return;
    }
    *handle = lbaudio_CheckVolumeAndPlay(id, track, emitter);
}

s32 graudio_StopActiveFgmSlot(GroundYakuFgm* fgm)
{
    s32 r;
    if (lbaudio_IsTrackHandlePlaying(fgm->handle) != 0) {
        r = lbaudio_StopTrackHandleChain(fgm->handle);
        fgm->handle = 0;
        return r;
    }
    return 1;
}

s32 graudio_IsFgmPlaying(GroundYakuFgm* fgm)
{
    return lbaudio_IsTrackHandlePlaying(fgm->handle);
}

void graudio_PlayZoneFgm(GrGlobal* gp, s32 player, s32 idx, s32 sel, void* pos) {
    GroundYakuFgm* ob = &getFgmAll(gp)->zoneFgm[idx];
    GrFgmParam** arr = gp->data->fgm->zoneData;
    GrCollZone** new_var;
    GrFgmParam* d = arr[idx];
    void* p;
    if (d->position != 0) {
        graudio_ConfigureEmitterMode(d->mode, ob->emitter, d->scale, d->position);
    } else {
        GrGlobal* g = grGlobalP;
        new_var = &g->zone;
        if (pos != 0) {
            p = pos;
        } else {
            p = &(*new_var)[player].aabb.center;
        }
        graudio_ConfigureEmitterMode(1, ob->emitter, d->scale, p);
    }
    graudio_PlayFgmEntryId(ob, sel);
}

void graudio_ConfigureIndividualFgmEmitters(GrGlobal* gp, GrIndiviFgmAll* indiviFgmAll)
{
    s32 i;
    if (indiviFgmAll != NULL) {
        for (i = 0; i < indiviFgmAll->indiviFgmNum; i++) {
            GrIndiviFgm* it = &indiviFgmAll->params[i];
            GroundYakuFgm* oa = &getFgmAll(gp)->mapFgm[it->idx];
            GrFgmParam* d = gp->data->fgm->mapData[it->idx];
            if (it->joint != -1) {
                Vec3 v;
                grGetPartsTranslate(it->joint, &v);
                graudio_ConfigureEmitterMode(1, oa->emitter, d->scale, &v);
            } else if (d->position != NULL) {
                graudio_ConfigureEmitterMode(d->mode, oa->emitter, d->scale, d->position);
            }
        }
    }
}

void graudio_UpdateIndividualFgmTimers(GrGlobal* gp, GrIndiviFgmAll* indiviFgmAll, s32* frameArray, s32 frameArrayNum) {
    s32 i;
    if (indiviFgmAll != NULL) {
        if (indiviFgmAll->indiviFgmNum > frameArrayNum) {
            __assert(String__graudio_c, 0x1AF, "indiviFgmAll->indiviFgmNum <= frameArrayNum");
        }
        for (i = 0; i < indiviFgmAll->indiviFgmNum; i++) {
            frameArray[i]--;
            if (gp->indivi_fgm_frame[i] <= 0) {
                GroundYakuFgm* oa = &getFgmAll(gp)->mapFgm[indiviFgmAll->params[i].idx];
                graudio_PlayFgmEntryId(oa, HSD_Randi(oa->idDataNum));
                frameArray[i] = indiviFgmAll->params[i].wait;
            }
        }
    }
}

void grInitStageEffects(HSD_GObj* gobj)
{
    efInitStage(((GrGlobal*)gobj->user_data)->kind);
}
