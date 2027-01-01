#include "types.h"
#include "game/gryaku.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/mpcoll.h"
#include "game/graudio.h"
#include "game/gryakuaudio.h"
#include "game/gryakurecoveryzone.h"
#include "game/gryakucatchzone.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs var_grYakuContactZone_StateTable[] = {
    { { NULL, NULL, grYakuContactZoneIdle_Coll, NULL } },
};

/* kind 19 */
GroundYakuFuncs var_grYakuContactZone_Funcs = { var_grYakuContactZone_StateTable, NULL, grYakuContactZone_Free, NULL, NULL };

void grYakuContactZone_Create(struct HSD_GObj* ground, s32 data_kind) {
    grYakuContactZone_Init(grYakuCreate(0x13, data_kind), ground);
}

void grYakuContactZone_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* o = ground->user_data;
    GroundYakuKind19Param* d = u->data->param.kind19;
    u->lc.kind19.zone = grcoll_FindZone(&grGlobalP->coll, o->partsAll.parts[d->joint_index].jobj, 0);
    u->lc.kind19.zone->voidPtr = u->gobj;
    u->lc.kind19.var_touched = 0;
    if (u->data->fgm_param != NULL) {
        grYakuContactZone_InitFgm(u);
    }
    grYakuContactZoneIdle_Enter(gobj);
}

void grYakuContactZone_InitFgm(GroundYaku* u) {
    GrFgmParam* src = u->data->fgm_param;
    s32 i;
    grYakuStopFgm(u);
    for (i = 0; i < 4; i++) {
        graudio_ClearFgmEntry(&u->lc.kind19.contact_fgm[i]);
        u->lc.kind19.contact_fgm[i].idData = src->idData;
        u->lc.kind19.contact_fgm[i].idDataNum = src->idDataNum;
        u->lc.kind19.contact_fgm[i].track = graudio_AllocFgmTrackByKind(src->type);
        u->lc.kind19.contact_fgm[i].emitter = graudio_AllocMapEmitter(1);
    }
}

void grYakuContactZone_Free(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    s32 i;
    if (u->data->fgm_param != NULL) {
        for (i = 0; i < 4; i++) {
            graudio_StopFgmEntry(&u->lc.kind19.contact_fgm[i]);
        }
    }
}

void grYakuContactZoneIdle_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    Gr_StateChange(u, 0, -1, u->data->param.kind19->joint_index, 0, 0.0f, 0.0f, 0.0f);
}

void grYakuContactZoneIdle_Coll(HSD_GObj* gobj) {
    ((GroundYaku*) gobj->user_data)->lc.kind19.var_touched = 0;
}

void grYakuContactZone_Touch(struct MpColl* arg, s32 idx) {
    HSD_GObj* gobj = grGlobalP->coll.zone[idx].voidPtr;
    if (gobj != NULL) {
        GroundYaku* u = gobj->user_data;
        u->lc.kind19.var_touched = 1;
        if (u->data->fgm_param != NULL) {
            grYakuContactZone_PlayContactFgm(u, arg);
        }
    }
}

void grYakuContactZone_PlayContactFgm(GroundYaku* u, MpColl* arg) {
    void* found;
    s32 i;
    MpCollContacts* in = &arg->contacts;
    found = NULL;
    for (i = 0; i < arg->contacts.zoneFaceResultNum; i++) {
        MpCollFaceContact* h = &in->faces[i];
        if (grGetKindCZK(grGlobalP->coll.zone[h->zoneId].face[h->face].kind) == 0x18) {
            found = &h->pos;
        }
    }
    if (found != NULL) {
        for (i = 0; i < 4; i++) {
            if (graudio_IsFgmPlaying(&u->lc.kind19.contact_fgm[i]) == 0) {
                GrFgmParam* src = u->data->fgm_param;
                graudio_ConfigureEmitterMode(src->mode, u->lc.kind19.contact_fgm[i].emitter, src->scale, found);
                graudio_PlayFgmEntryId(&u->lc.kind19.contact_fgm[i], 0);
                return;
            }
        }
    }
}

s32 grYakuContactZone_IsTouched(HSD_GObj* gobj) {
    return ((GroundYaku*) gobj->user_data)->lc.kind19.var_touched;
}
