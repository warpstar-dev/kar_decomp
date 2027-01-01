#include "types.h"
#include "game/gryaku.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/mpcoll.h"
#include "game/gryakudownforcezone.h"
#include "game/graudio.h"
#include "game/gryakuaudio.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/vecinline.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuDownForceZone_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
};

/* kind 16 */
GroundYakuFuncs grYakuDownForceZone_Funcs = { grYakuDownForceZone_StateTable, NULL, grYakuDownForceZone_Free, NULL, NULL };

void grYakuDownForceZone_Create(struct HSD_GObj* ground, s32 data_kind) {
    grYakuDownForceZone_Init(grYakuCreate(Gr_YakuKind_DownForceZone, data_kind), ground);
}

void grYakuDownForceZone_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* o = ground->user_data;
    u->lc.downForceZone.zone = grcoll_FindZone(&grGlobalP->coll, o->partsAll.parts[u->data->param.downForceZone->joint_index].jobj, 0);
    u->lc.downForceZone.zone->voidPtr = u->gobj;
    if (u->data->fgm_param != NULL) {
        grYakuDownForceZone_InitContactFgm(u);
    }
    grYakuDownForceZone_Enter(gobj);
}

void grYakuDownForceZone_InitContactFgm(GroundYaku* u) {
    GrFgmParam* src = u->data->fgm_param;
    s32 i;
    grYakuStopFgm(u);
    for (i = 0; i < 4; i++) {
        graudio_ClearFgmEntry(&u->lc.downForceZone.contact_fgm[i]);
        u->lc.downForceZone.contact_fgm[i].idData = src->idData;
        u->lc.downForceZone.contact_fgm[i].idDataNum = src->idDataNum;
        u->lc.downForceZone.contact_fgm[i].track = graudio_AllocFgmTrackByKind(src->type);
        u->lc.downForceZone.contact_fgm[i].emitter = graudio_AllocMapEmitter(1);
    }
}

void grYakuDownForceZone_Free(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    s32 i;
    if (u->data->fgm_param != NULL) {
        for (i = 0; i < 4; i++) {
            graudio_StopFgmEntry(&u->lc.downForceZone.contact_fgm[i]);
        }
    }
}

void grYakuDownForceZone_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    Gr_StateChange(u, 0, -1, u->data->param.downForceZone->joint_index, 0, 0.0f, 0.0f, 0.0f);
}

f32 fn_gryakudownforcezone_QueryForceVector(s32 idx, Vec3* pos, s32* out) {
    GrColl* p = &grGlobalP->coll;
    HSD_GObj* gobj = p->zone[idx].voidPtr;
    if (gobj != NULL) {
        GroundYaku* gyp = gobj->user_data;
        GroundYakuDownForceZoneParam* d;
        if (gyp->kind != Gr_YakuKind_DownForceZone) {
            __assert("gryakudownforcezone.c", 0xAB, "gyp->kind == Gr_YakuKind_DownForceZone");
        }
        d = gyp->data->param.downForceZone;
        grcoll_GetZoneAxisZ(p, idx, pos);
        lbvector_NormalizeWithAxisFallback(pos, pos);
        *out = d->audio_id;
        return d->force;
    }
    pos->x = 0.0f;
    pos->y = 0.0f;
    pos->z = 0.0f;
    *out = -1;
    return 0.0f;
}

void gryakudownforcezone_CheckContactFgm(MpColl* report, s32 idx) {
    HSD_GObj* gobj;
    GroundYaku* yaku;
    GroundYakuDownForceZoneParam* param;
    HSD_GObj* owner;
    Vec3 pos;
    Vec3 chk;
    s32 in_dz;

    gobj = grGlobalP->coll.zone[idx].voidPtr;
    if (gobj == NULL) {
        return;
    }
    yaku = gobj->user_data;
    param = yaku->data->param.downForceZone;
    if (yaku->data->fgm_param == NULL) {
        return;
    }
    owner = report->owner;
    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    if (owner != NULL) {
        switch (HSD_GObjGetId(owner)) {
        case 0x11:
            RiderGObj_GetMachinePosDelta(owner, &pos);
            break;
        case 0x10:
            MachineGObj_GetPosDelta(owner, &pos);
            break;
        }
    }
    in_dz = lbEqZeroVec(pos);
    if (in_dz == 0) {
        if (PSVECMag(&pos) > param->min_contact_speed) {
            gryakudownforcezone_PlayContactFgmAtReport(yaku, report);

        }
    }
}

void gryakudownforcezone_PlayContactFgmAtReport(GroundYaku* u, MpColl* arg) {
    void* found;
    s32 i;
    MpCollContacts* in = &arg->contacts;
    found = NULL;
    for (i = 0; i < arg->contacts.zoneFaceResultNum; i++) {
        MpCollFaceContact* h = &in->faces[i];
        if (grGetKindCZK(grGlobalP->coll.zone[h->zoneId].face[h->face].kind) == 0x11) {
            found = &h->pos;
        }
    }
    if (found != NULL) {
        for (i = 0; i < 4; i++) {
            if (graudio_IsFgmPlaying(&u->lc.downForceZone.contact_fgm[i]) == 0) {
                GrFgmParam* src = u->data->fgm_param;
                graudio_ConfigureEmitterMode(src->mode, u->lc.downForceZone.contact_fgm[i].emitter, src->scale, found);
                graudio_PlayFgmEntryId(&u->lc.downForceZone.contact_fgm[i], 0);
                return;
            }
        }
    }
}
