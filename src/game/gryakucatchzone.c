#include "types.h"
#include "game/gryakucannon.h"
#include "game/gryaku.h"
#include "game/gryakucatchzone.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grglobal.h"
#include "game/grwork.h"
#include "game/grcoll.h"
#include "game/gryakuaudio.h"
#include "game/gryakudownforcezone.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/graudio.h"
#include "game/gryakulib.h"
#include "game/gryakugondola.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuCatchZone_StateTable[] = {
    { { NULL, NULL, NULL, NULL } },
};

/* kind 17 */
GroundYakuFuncs grYakuCatchZone_Funcs = { grYakuCatchZone_StateTable, NULL, NULL, NULL, NULL };

void grYakuCatchZone_Create(struct HSD_GObj* ground, s32 data_kind) {
    grYakuCatchZone_Init(grYakuCreate(Gr_YakuKind_CatchZone, data_kind), ground);
}

void grYakuCatchZone_Init(HSD_GObj* gobj, HSD_GObj* ground) {
    GroundYaku* u = gobj->user_data;
    GrGlobal* o = ground->user_data;
    GroundYakuCatchZoneParam* d = u->data->param.catchZone;
    u->lc.common.zone = grcoll_FindZone(&grGlobalP->coll, o->partsAll.parts[d->joint_index].jobj, 0);
    u->lc.common.zone->voidPtr = u->gobj;
    if (u->data->fgm_param != NULL) {
        gryakuaudio_ConfigureFgmEmitterFromJoint(gobj, d->joint_index, 0);
    }
    grYakuCatchZone_Enter(gobj);
}

void grYakuCatchZone_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    Gr_StateChange(u, 0, -1, u->data->param.catchZone->joint_index, 0, 0.0f, 0.0f, 0.0f);
}

static inline HSD_GObj* checkA(HSD_GObj* it, s32 idx, HSD_GObj* arg) {
    HSD_GObj* other = grGlobalP->coll.zone[idx].voidPtr;
    GroundYaku* u = other->user_data;
    if (gryakugondola_IsInZone(it, idx)) {
        gryakugondola_RecordNearestCatchCandidate(it, arg);
        if (u->fgm.idDataNum > 0) {
            graudio_PlayFgmEntryId(&u->fgm, 0);
        }
        return it;
    }
    return NULL;
}

static inline s32 contains(GroundYakuCatchZoneParam* list, s32 id) {
    s32 i;
    for (i = 0; i < list->cannon_num; i++) {
        if (id == list->cannon_ids[i]) {
            return 1;
        }
    }
    return 0;
}

static inline HSD_GObj* checkB(HSD_GObj* it, s32 idx, HSD_GObj* arg) {
    HSD_GObj* other = grGlobalP->coll.zone[idx].voidPtr;
    if (contains(((GroundYaku*) other->user_data)->data->param.catchZone, ((GroundYaku*) it->user_data)->data->param.cannon->cannon_id) && gryakucannon_EnqueueUser(it, arg)) {
        return it;
    }
    return NULL;
}

HSD_GObj* fn_gryakucatchzone_FindCatchTargetForPlayer(s32 idx, HSD_GObj* arg) {
    HSD_GObj* gobj = grGlobalP->coll.zone[idx].voidPtr;
    if (gobj != NULL) {
        GroundYaku* gyp = gobj->user_data;
        GroundYakuCatchZoneParam* d;
        HSD_GObj* it;
        if (gyp->kind != Gr_YakuKind_CatchZone) {
            __assert("gryakucatchzone.c", 0xC4, "gyp->kind == Gr_YakuKind_CatchZone");
        }
        d = gyp->data->param.catchZone;
        for (it = HSD_GObjPLinkHead[8]; it != NULL; it = it->next) {
            HSD_GObj* res;
            if (d->target_kind == grYakuGetKind(it)) {
                switch (d->target_kind) {
                case 0x2E:
                    res = checkA(it, idx, arg);
                    break;
                case 0x30:
                    res = checkB(it, idx, arg);
                    break;
                case 0x2F:
                    break;
                }
                if (res != NULL) {
                    return res;
                }
            }
        }
    }
    return NULL;
}

s32 fn_gryakucatchzone_GetTargetYakuKind(s32 idx) {
    HSD_GObj* gobj = grGlobalP->coll.zone[idx].voidPtr;
    if (gobj != NULL) {
        GroundYaku* gyp = gobj->user_data;
        if (gyp->kind != Gr_YakuKind_CatchZone) {
            __assert("gryakucatchzone.c", 0x107, "gyp->kind == Gr_YakuKind_CatchZone");
        }
        return gyp->data->param.catchZone->target_kind;
    }
    return -1;
}
