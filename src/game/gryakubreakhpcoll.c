#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "game/grglobal.h"
#include "game/lbvector.h"
#include "dolphin/mtx.h"
#include "game/gryaku.h"
#include "game/gryakueffect.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/grlib.h"
#include "game/grcoll.h"
#include "game/grwork.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/lbaudio.h"
#include "game/gryakubreakcommon.h"
#include "game/gryakulib.h"
#include "game/gryakubreakhpcoll.h"
#include "game/itdata.h"
#include "game/mpcoll.h"
#include "game/gryakubreakcoll.h"
#include "game/gryakulasergate.h"

static inline BOOL isValid(int h)
{
    return h != -1 ? TRUE : FALSE;
}

void grYakuBreakHpColl_Free(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    GroundYakuBreakHpCollKind36Param* desc = data->data->param.breakHpCollKind36;
    s32 i;
    HSD_Free(data->lc.breakHpColl.coll_joints);
    HSD_Free(data->lc.breakHpColl.hp);
    HSD_Free(data->lc.breakHpColl.crack_stage);
    HSD_Free(data->lc.breakHpColl.crack_cooldown);
    if (data->lc.breakHpColl.fgm_handles != NULL) {
        for (i = 0; i < desc->targetNum; i++) {
            if (isValid(data->lc.breakHpColl.fgm_handles[i])) {
                graudio_ReleaseEmitter(data->lc.breakHpColl.fgm_handles[i]);
                data->lc.breakHpColl.fgm_handles[i] = -1;
            }
        }
        HSD_Free(data->lc.breakHpColl.fgm_handles);
    }
}

typedef struct GrYakuBreakHpCollFuncs {
    void (*init)(HSD_GObj*, HSD_GObj*); /* run when the yaku is created */
    void (*on_break)(HSD_GObj*, s32); /* run with the target's index when a target breaks */
} GrYakuBreakHpCollFuncs;

static GroundYakuStateFuncs grYakuBreakHpColl_StateTable[3] = {
    { { grYakuBreakHpCollIdle_Anim, NULL, NULL, NULL } },
    { { grYakuBreakHpCollCrack_Anim, NULL, NULL, NULL } },
    { { grYakuBreakHpCollBroken_Anim, NULL, NULL, NULL } },
};
static GrYakuBreakHpCollFuncs var_grYakuBreakHpCollFuncs[3] = {
    { 0, 0 },
    { grYakuBreakHpColl_PickAltTargets, grYakuBreakHpColl_SpawnAltDebris },
    { 0, 0 },
};

static inline void initTargets(HSD_GObj* gobj, HSD_GObj* ground)
{
    GrGlobal* other = ground->user_data;
    GroundYaku* data = gobj->user_data;
    GroundYakuBreakHpCollKind36Param* desc = data->data->param.breakHpCollKind36;
    s32 i;

    data->lc.breakHpColl.coll_joints = HSD_Alloc(desc->targetNum * 4);
    data->lc.breakHpColl.hp = HSD_Alloc(desc->targetNum * 4);
    data->lc.breakHpColl.crack_stage = HSD_Alloc(desc->targetNum);
    data->lc.breakHpColl.crack_cooldown = HSD_Alloc(desc->targetNum);
    data->lc.breakHpColl.targets_left = desc->targetNum;
    for (i = 0; i < desc->targetNum; i++) {
        data->lc.breakHpColl.coll_joints[i] = grcoll_FindJoint(&grGlobalP->coll, other->partsAll.parts[desc->targets[i].coll_part].jobj);
        data->lc.breakHpColl.coll_joints[i]->param = data->gobj;
        data->lc.breakHpColl.hp[i] = desc->damage_falloff->hp;
        data->lc.breakHpColl.crack_stage[i] = 0;
        data->lc.breakHpColl.crack_cooldown[i] = 0;
    }
    data->lc.breakHpColl.remove_effect_id[0] = 0;
    data->lc.breakHpColl.remove_effect_id[1] = 0;
    data->lc.breakHpColl.remove_effect_id[2] = 0;
    if (data->data->fgm_param != NULL) {
        GroundYakuBreakHpCollKind36Param* d = data->data->param.breakHpCollKind36;
        s32 j;
        data->lc.breakHpColl.fgm_handles = HSD_Alloc(d->targetNum * 4);
        graudio_ReleaseFgmEmitter(&data->fgm);
        for (j = 0; j < d->targetNum; j++) {
            data->lc.breakHpColl.fgm_handles[j] = -1;
        }
    } else {
        data->lc.breakHpColl.fgm_handles = NULL;
    }
    data->lc.breakHpColl.alt_mask = 0;
}

static void callInitFunc(HSD_GObj* gobj, HSD_GObj* ground)
{
    s32 yakuKind = grYakuGetKind(gobj);
    GrYakuBreakHpCollFuncs* e;
    {
        s32 ok = 0;
        if (yakuKind >= Gr_YakuKind_BreakHpCollDoor && yakuKind <= Gr_YakuKind_BreakHpCollHouse) {
            ok = 1;
        }
        if (!ok) {
            __assert("gryakubreakhpcoll.c", 0x3B, "Gr_YakuKind_BreakHpCollDoor <= yakuKind && yakuKind <= Gr_YakuKind_BreakHpCollHouse");
        }
    }
    e = &var_grYakuBreakHpCollFuncs[yakuKind - Gr_YakuKind_BreakHpCollDoor];
    if (e->init != NULL) {
        e->init(gobj, ground);
    }
}

static inline void enterIdle(HSD_GObj* gobj)
{
    Gr_StateChange(gobj->user_data, 0, -1, -1, 0, 0.0f, 0.0f, 0.0f);
}

static void enterCrack(HSD_GObj* gobj, s32 idx)
{
    GroundYaku* data = gobj->user_data;
    GroundYakuBreakHpCollKind36Param* desc = data->data->param.breakHpCollKind36;
    Gr_StateChange(data, 1, desc->targets[idx].crack_motion, desc->targets[idx].part, 0, (f32)(s32)data->lc.breakHpColl.crack_stage[idx], 0.0f, 0.0f);
}

static void* getGrColl(void) { return &grGlobalP->coll; }
static HSD_JObj* getPartJObj(GrGlobal* o, s32 k) { return o->partsAll.parts[k].jobj; }

static void checkFgmId(s32 fgmId, s32 num)
{
    if (!(0 <= fgmId && fgmId < num)) {
        __assert("gryakubreakhpcoll.c", 0x9C, "0 <= fgmId && fgmId < gyp->fgm.idDataNum");
    }
}

static inline GrYakuBreakHpCollFuncs* getKindFuncs(HSD_GObj* gobj)
{
    s32 kind = grYakuGetKind(gobj);
    GrYakuBreakHpCollFuncs* e;
    {
        s32 ok = 0;
        if (kind >= Gr_YakuKind_BreakHpCollDoor && kind <= Gr_YakuKind_BreakHpCollHouse) {
            ok = 1;
        }
        if (!ok) {
            __assert("gryakubreakhpcoll.c", 0x3B, "Gr_YakuKind_BreakHpCollDoor <= yakuKind && yakuKind <= Gr_YakuKind_BreakHpCollHouse");
        }
    }
    e = var_grYakuBreakHpCollFuncs;
    e += kind - Gr_YakuKind_BreakHpCollDoor;
    return e;
}

static inline void enterBreak(GroundYaku* data, s32 a, s32 b, f32 x, f32 y)
{
    Gr_StateChange(data, 2, a, b, 0, x, y, x);
}

static inline GrGlobal* getGrGlobal(void)
{
    return (GrGlobal*)grGlobalP;
}

void gryakubreakhpcoll_BreakTargetByIndexWithCredit(HSD_GObj* gobj, s32 idx, Vec3* pos, Vec3* alt, Vec3* axis, s32 ply)
{
    GroundYaku* data = gobj->user_data;
    GrGlobal* g = getGrGlobal();
    GroundYakuBreakHpCollKind36Param* param = data->data->param.breakHpCollKind36;
    s32 i;

    if (grcoll_IsJointCollAll(data->lc.breakHpColl.coll_joints[idx], 1) != 0) {
        grcoll_SetJointColl(data->lc.breakHpColl.coll_joints[idx], 0);
        data->lc.breakHpColl.targets_left--;
        if (param->hide_on_break != 0) {
            HSD_JObjSetFlagsAll(g->partsAll.parts[param->targets[idx].part].jobj, 0x10);
        }
        if (param->efBreakNum > GrYakuBreakHpColl_RemoveEffectIdNumMax) {
            __assert("gryakubreakhpcoll.c", 0x113, "param->efBreakNum <= GrYakuBreakHpColl_RemoveEffectIdNumMax");
        }
        for (i = 0; i < param->efBreakNum; i++) {
            data->lc.breakHpColl.remove_effect_id[i] = gryakueffect_RequestByEntryMode(gobj, &param->efBreak[i], param->targets[idx].ef_part, pos, alt, axis, 0);
        }
        if (data->fgm.idDataNum > 0) {
            checkFgmId(1, data->fgm.idDataNum);
            if (data->lc.breakHpColl.fgm_handles[idx] == -1) {
                GrFgmParam* fx;
                GroundYakuBreakHpCollKind36Param* d;
                Vec3 pos;
                d = data->data->param.breakHpCollKind36;
                fx = data->data->fgm_param;
                data->lc.breakHpColl.fgm_handles[idx] = graudio_AllocMapEmitter(1);
                grGetPartsTranslate(d->targets[idx].part, &pos);
                graudio_ConfigureEmitterMode(fx->mode, data->lc.breakHpColl.fgm_handles[idx], fx->scale, &pos);
                lbaudio_UpdateEmitter(data->lc.breakHpColl.fgm_handles[idx]);
            }
            graudio_PlayFgm(data->fgm.idData[1].id, data->fgm.track, data->lc.breakHpColl.fgm_handles[idx], data->fgm.idData[1].queued, &data->fgm.handle);
        }
        {
            GrYakuBreakHpCollFuncs* e = getKindFuncs(gobj);
            if (e->on_break != NULL) {
                e->on_break(gobj, idx);
            }
        }
        if (ply != 5) {
            grYakuIncrementBreakNum(gobj, ply);
        }
        enterBreak(data, param->targets[idx].break_motion, param->targets[idx].part, 0.0f, 1.0f);
    }
}

static inline void tickTargets(GroundYaku* data, GroundYakuBreakHpCollKind36Param* desc)
{
    s32 i;
    for (i = 0; i < desc->targetNum; i++) {
        if (data->lc.breakHpColl.crack_cooldown[i] != 0) {
            data->lc.breakHpColl.crack_cooldown[i]--;
        }
    }
    if (data->lc.breakHpColl.fgm_handles != NULL) {
        for (i = 0; i < desc->targetNum; i++) {
            if (isValid(data->lc.breakHpColl.fgm_handles[i]) && lbaudio_CountGroupVoices(data->lc.breakHpColl.fgm_handles[i]) == 0) {
                graudio_ReleaseEmitter(data->lc.breakHpColl.fgm_handles[i]);
                data->lc.breakHpColl.fgm_handles[i] = -1;
            }
        }
    }
}

void grYakuBreakHpCollIdle_Anim(HSD_GObj* gobj)
{
    GroundYaku* data = getYaku(gobj);
    tickTargets(data, data->data->param.breakHpCollKind36);
}

void grYakuBreakHpCollCrack_Anim(HSD_GObj* gobj)
{
    GroundYaku* data = getYaku(gobj);
    tickTargets(data, data->data->param.breakHpCollKind36);
}

void grYakuBreakHpCollBroken_Anim(HSD_GObj* gobj)
{
    s32 i;
    GroundYaku* data = gobj->user_data;
    GroundYakuBreakHpCollKind36Param* desc = data->data->param.breakHpCollKind36;
    tickTargets(getYaku(gobj), getYaku(gobj)->data->param.breakHpCollKind36);
    if (data->lc.breakHpColl.targets_left <= 0) {
        for (i = 0; i < desc->efBreakNum; i++) {
            if (data->lc.breakHpColl.remove_effect_id[i] != 0 && gryakueffect_IsEffectKeyActive(data->lc.breakHpColl.remove_effect_id[i]) == 0) {
                data->lc.breakHpColl.remove_effect_id[i] = 0;
            }
        }
        for (i = 0; i < desc->efBreakNum; i++) {
            if (data->lc.breakHpColl.remove_effect_id[i] != 0) {
                break;
            }
        }
        if (i == desc->efBreakNum) {
            if (data->fgm.idData != NULL && data->fgm.idData[1].queued) {
                graudio_StopActiveFgmSlot(&data->fgm);
            }
            HSD_GObjFree(gobj);
        }
    }
}

static inline void playTargetFgm(GroundYaku* data, s32 idx, s32 fgmId)
{
    if (data->fgm.idDataNum > 0) {
        checkFgmId(fgmId, data->fgm.idDataNum);
        if (data->lc.breakHpColl.fgm_handles[idx] == -1) {
            GroundYakuBreakHpCollKind36Param* d = data->data->param.breakHpCollKind36;
            GrFgmParam* fx = data->data->fgm_param;
            Vec3 pos;
            data->lc.breakHpColl.fgm_handles[idx] = graudio_AllocMapEmitter(1);
            grGetPartsTranslate(d->targets[idx].part, &pos);
            graudio_ConfigureEmitterMode(fx->mode, data->lc.breakHpColl.fgm_handles[idx], fx->scale, &pos);
            lbaudio_UpdateEmitter(data->lc.breakHpColl.fgm_handles[idx]);
        }
        graudio_PlayFgm(data->fgm.idData[fgmId].id, data->fgm.track, data->lc.breakHpColl.fgm_handles[idx], data->fgm.idData[fgmId].queued, &data->fgm.handle);
    }
}

static inline void callBreakFunc(HSD_GObj* gobj, s32 idx)
{
    GrYakuBreakHpCollFuncs* e = getKindFuncs(gobj);
    if (e->on_break != NULL) {
        e->on_break(gobj, idx);
    }
}

static void requestCrackEffects(HSD_GObj* gobj, s32 idx, Vec3* pos, Vec3* v, Vec3* vel)
{
    GroundYaku* data = gobj->user_data;
    GroundYakuBreakHpCollKind36Param* param = data->data->param.breakHpCollKind36;
    Vec3 t;
    f32 d;
    s32 i;

    d = v->x * vel->x + v->y * vel->y + v->z * vel->z;
    t.x = v->x * d;
    t.y = v->y * d;
    t.z = v->z * d;
    t.x = vel->x - t.x;
    t.y = vel->y - t.y;
    t.z = vel->z - t.z;
    if (param->efCrackNum > GrYakuBreakHpColl_RemoveEffectIdNumMax) {
        __assert("gryakubreakhpcoll.c", 0x1AC, "param->efCrackNum <= GrYakuBreakHpColl_RemoveEffectIdNumMax");
    }
    if (data->lc.breakHpColl.crack_cooldown[idx] == 0) {
        for (i = 0; i < param->efCrackNum; i++) {
            gryakueffect_RequestByEntryMode(data->gobj, &param->efCrack[i], param->targets[idx].ef_part, pos, v, &t, 0);
        }
        playTargetFgm(data, idx, 0);
        data->lc.breakHpColl.crack_cooldown[idx] = param->crack_cooldown;
    }
}

static inline void breakTarget(HSD_GObj* gobj, s32 idx, Vec3* pos, Vec3* alt, Vec3* axis, s32 ply)
{
    GroundYaku* data = gobj->user_data;
    GrGlobal* g = getGrGlobal();
    GroundYakuBreakHpCollKind36Param* param = data->data->param.breakHpCollKind36;
    s32 i;

    if (grcoll_IsJointCollAll(data->lc.breakHpColl.coll_joints[idx], 1) != 0) {
        grcoll_SetJointColl(data->lc.breakHpColl.coll_joints[idx], 0);
        data->lc.breakHpColl.targets_left--;
        if (param->hide_on_break != 0) {
            HSD_JObjSetFlagsAll(g->partsAll.parts[param->targets[idx].part].jobj, 0x10);
        }
        if (param->efBreakNum > GrYakuBreakHpColl_RemoveEffectIdNumMax) {
            __assert("gryakubreakhpcoll.c", 0x113, "param->efBreakNum <= GrYakuBreakHpColl_RemoveEffectIdNumMax");
        }
        for (i = 0; i < param->efBreakNum; i++) {
            data->lc.breakHpColl.remove_effect_id[i] = gryakueffect_RequestByEntryMode(gobj, &param->efBreak[i], param->targets[idx].ef_part, pos, alt, axis, 0);
        }
        playTargetFgm(data, idx, 1);
        callBreakFunc(gobj, idx);
        if (ply != 5) {
            grYakuIncrementBreakNum(gobj, ply);
        }
        enterBreak(data, param->targets[idx].break_motion, param->targets[idx].part, 0.0f, 1.0f);
    }
}

s32 grYakuBreakHpColl_CollFunc(HSD_GObj* gobj, MpColl* mcp, GrColl* coll, s32 face, Vec3* pos)
{
    GroundYaku* data;
    GroundYakuBreakHpCollKind36Param* param;
    GrCollJoint* joint;
    Vec3 v;
    s32 tid;
    s32 kind;
    s32 i;
    f32 f;
    data = gobj->user_data;
    param = ((GroundYaku*)gobj->user_data)->data->param.breakHpCollKind36;
    joint = coll->face[face].joint;

    if (mpIsTouchingJoint(mcp, coll, coll->face[face].joint) != 0) {
        return 0;
    }
    grCollGetFaceInvNormal(coll, face, &v);
    lbvector_NormalizeWithAxisFallback(&v, &v);
    for (i = 0; i < param->targetNum; i++) {
        if (data->lc.breakHpColl.coll_joints[i] == joint) {
            tid = i;
            break;
        }
    }
    if (tid >= param->targetNum) {
        __assert("gryakubreakhpcoll.c", 0x1DF, "tid < param->targetNum");
    }
    if (gryakubreakcommon_ApplyDamageFalloffToBreakGauge(param->damage_falloff, mcp, coll, face, pos, &data->lc.breakHpColl.hp[tid]) != 0) {
        kind = gryakubreakcommon_ResolveBreakCreditPlayer(mcp);
        breakTarget(gobj, tid, pos, &v, &mcp->vel, kind);
        return 1;
    }
    f = data->lc.breakHpColl.hp[tid] / param->damage_falloff->hp;
    if (f <= param->crack_thresholds[data->lc.breakHpColl.crack_stage[tid] + 1]) {
        data->lc.breakHpColl.crack_stage[tid]++;
        while (f <= param->crack_thresholds[data->lc.breakHpColl.crack_stage[tid] + 1]) {
            data->lc.breakHpColl.crack_stage[tid]++;
        }
        enterCrack(gobj, tid);
    }
    requestCrackEffects(gobj, tid, pos, &v, &mcp->vel);
    return 0;
}

void grYakuBreakHpCollDoor_Create(HSD_GObj* ground, s32 link)
{
    HSD_GObj* gobj = grYakuCreate(Gr_YakuKind_BreakHpCollDoor, link);
    initTargets(gobj, ground);
    callInitFunc(gobj, ground);
    enterIdle(gobj);
}

void fn_grYakuBreakHpCollDoorAlt_Create(HSD_GObj* ground, s32 link)
{
    HSD_GObj* gobj = grYakuCreate(0x25, link);
    initTargets(gobj, ground);
    callInitFunc(gobj, ground);
    enterIdle(gobj);
}

void grYakuBreakHpCollHouse_Create(HSD_GObj* ground, s32 link)
{
    HSD_GObj* gobj = grYakuCreate(Gr_YakuKind_BreakHpCollHouse, link);
    initTargets(gobj, ground);
    callInitFunc(gobj, ground);
    enterIdle(gobj);
}

void grYakuBreakHpColl_PickAltTargets(HSD_GObj* gobj, HSD_GObj* ground)
{
    GroundYaku* data;
    void* base;
    GroundYakuBreakHpCollAlt* sub;
    GrGlobal* other;
    u32 mask;
    struct GrCollJoint* obj;
    s32 i;
    HSD_JObj* model;
    data = gobj->user_data;
    other = ground->user_data;
    sub = data->data->param.breakHpCollKind36->alt;
    if (sub != NULL) {
        base = getGrColl();
        mask = gryakulib_RandomChooseKOfNMask(sub->entry_num, sub->pick_num);
        data->lc.breakHpColl.alt_mask = mask;
        for (i = 0; i < sub->entry_num; i++) {
            if (mask & 1) {
                model = getPartJObj(other, sub->entries[i].part);
                obj = grcoll_FindJoint(base, model);
            } else {
                model = getPartJObj(other, sub->entries[i].alt_part);
                obj = grcoll_FindJoint(base, model);
            }
            HSD_JObjSetFlagsAll(model, 0x10);
            grcoll_SetJointColl(obj, 0);
            mask >>= 1;
        }
    }
}

static inline f32 (*mtxOf(HSD_JObj* j))[4] { return HSD_JObjGetMtxPtr(j); }
void grYakuBreakHpColl_SpawnAltDebris(HSD_GObj* gobj, s32 idx)
{
    GrGlobal* g;
    GroundYakuBreakHpCollAlt* sub;
    GroundYaku* data;
    u32 mask;
    GroundYakuBreakHpCollAltEntry* part;
    GroundYakuBreakHpCollDebrisList* grp;
    HSD_JObj* jobj;
    f32 (*mtx)[4];
    s32 i;
    s32 h;
    data = gobj->user_data;
    g = grGlobalP;
    sub = data->data->param.breakHpCollKind36->alt;
    if (sub != NULL) {
        mask = data->lc.breakHpColl.alt_mask;
        if (idx >= 0 && idx < sub->entry_num) {
            for (i = 0; i < idx; i++) {
                mask >>= 1;
            }
            if (!(mask & 1)) {
                part = sub->entries;
                grp = part[idx].debris;
                mtx = mtxOf(g->partsAll.parts[part[idx].base_part].jobj);
                for (i = 0; i < grp->num; i++) {
                    Vec3 v = { 0.0f, 0.0f, 0.0f };
                    h = CityItemSpawn_GetRandomBreakItem(grp->entries[i].gene_group, grp->entries[i].item_group);
                    PSMTXMultVec(mtx, &grp->entries[i].pos, &v);
                    if (h != -1) {
                        itlib_SpawnItemAtPos(h, 0xB, grp->entries[i].debris_mode, &v);
                    }
                }
            }
        }
    }
}

GroundYakuFuncs grYakuBreakHpCollDoor_Funcs = { grYakuBreakHpColl_StateTable, grYakuBreakHpColl_CollFunc, grYakuBreakHpColl_Free, NULL, NULL };
GroundYakuFuncs grYakuKind37_Funcs = { grYakuBreakHpColl_StateTable, grYakuBreakHpColl_CollFunc, grYakuBreakHpColl_Free, NULL, NULL };
GroundYakuFuncs grYakuBreakHpCollHouse_Funcs = { grYakuBreakHpColl_StateTable, grYakuBreakHpColl_CollFunc, grYakuBreakHpColl_Free, NULL, NULL };
