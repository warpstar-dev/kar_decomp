#include "types.h"
#include "game/gryakulib.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/grwork.h"
#include "game/grglobal.h"
#include "sysdolphin/baselib/random.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/memory.h"
#include "game/hitcoll.h"
#include "game/gryakuanim.h"
#include "game/gryakuaudio.h"
#include "game/clobject.h"
#include "game/gryaku.h"
#include "game/grcommon.h"
#include "game/gryakueffect.h"
#include "game/granim.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ground.h"
#include "game/gryakufuncs.h"

/* the common yaku creators, by GrYakuCommonData.kind (< Gr_YakuKind_CommonTerminate) */

/* creates common yaku i (grInitYakumono's loop body). Its assert is gryaku.c line 0x2A, ahead of
 * fn_gryaku_ApplyRandomGroupLimits' 0x4B / 0x59: the source had it before that function, so it is a plain static here
 * (its strings take their .data slots first), auto-inlined into grInitYakumono. */
static void createCommonYaku(GrGlobal* gp, s32 i)
{
    GrYakuCommonData* common_data = grGetYakuCommonData(gp, i);
    if (common_data->kind >= Gr_YakuKind_CommonTerminate) {
        __assert("gryaku.c", 0x2A, "common_data->kind < Gr_YakuKind_CommonTerminate");
    }
    gp->yaku_common[i] = var_grYakuCommonCreateFuncs[common_data->kind](gp->main, common_data->kind, common_data->data_kind)->user_data;
}

/* ==== fn_gryaku_ApplyRandomGroupLimits ==== */

static inline void clearArray(s32* arr, s32 n)
{
    s32 i;
    for (i = 0; i < n; i++) {
        arr[i] = 0;
    }
}
static inline void setActiveState(GroundYaku* gyp, s32 x)
{
    gyp = (GroundYaku*)(u32)gyp;
    gryaku_SetActiveState(gyp, x);
}
static void fn_gryaku_ApplyRandomGroupLimits(GrGlobal* gp)
{
    GrYakuRandomSet* rs;
    GrYakuCommonData* common_data;
    s32 i;
    s32 j;
    s32 k;

    s32 random_set_num;
    s32 idx;
    s32 ok;
    s32 picks[10];
    s32 counts[20];
    s32 pool[50];

    i = (s32)gp->data->stage_node;
    if ((GrData4*)i != NULL) {
        rs = ((GrData4*)i)->random_set; rs = (GrYakuRandomSet*)(u32)rs;
    } else {
        rs = NULL;
        return;
    }
    clearArray(counts, 20);
    for (i = 0; i < grGetYakuCommonDataNum(gp); i++) {
        common_data = grGetYakuCommonData(gp, i);
        if (common_data->group != -1) {
            if (common_data->group >= GrYakuCommon_Group_Max) {
                __assert("gryaku.c", 0x4B, "common_data->group < GrYakuCommon_Group_Max");
            }
            counts[common_data->group]++;
        }
    }
    for (i = 0; i < 20; i++) {
        if (counts[i] != 0) {
            idx = 0;
            random_set_num = rs->num[i];
            ok = 0;
            if (random_set_num > 0 && random_set_num < GrYakuCommon_Random_Set_Num) {
                ok = 1;
            }
            if (!ok) {
                __assert("gryaku.c", 0x59, "0 < random_set_num && random_set_num < GrYakuCommon_Random_Set_Num");
            }
            grClearPicks(pool, 50);
            for (j = 0; j < random_set_num; j++) {
                picks[j] = grPickUnused(pool, HSD_Randi(counts[i] - j), 50);
            }
            for (j = 0; j < grGetYakuCommonDataNum(gp); j++) {
                common_data = grGetYakuCommonData(gp, j);
                if (common_data->group == i) {
                    for (k = 0; k < random_set_num; k++) {
                        if (idx == picks[k]) {
                            break;
                        }
                    }
                    if (k == random_set_num) {
                        setActiveState((GroundYaku*)gp->yaku_common[j], 0);
                    }
                    idx++;
                }
            }
        }
    }
}

/* ==== gryaku ==== */

void grInitYakumono(GrGlobal* gp)
{
    void (*fn)(HSD_GObj*);
    s32 i;
    GrYakuCommonData* e;

    fn = grStageFuncsTable[gp->kind]->create_yaku;
    if (fn != NULL) {
        fn(gp->main);
    }
    gp->yaku_common = HSD_Alloc(grGetYakuCommonDataNum(gp) * 4);
    for (i = 0; i < grGetYakuCommonDataNum(gp); i++) {
        createCommonYaku(gp, i);
    }
    fn_gryaku_ApplyRandomGroupLimits(gp);
}

void gryaku_DestroyAllYaku(GrGlobal* gp) {
    HSD_GObj* n;
    for (n = HSD_GObjPLinkHead[8]; n != NULL; n = n->next) {
        HSD_GObjFree(n);
    }
    if (gp->yaku_common != NULL) {
        HSD_Free(gp->yaku_common);
    }
}

void gryaku_ResetGlobalTables(void) {
    ykDataCommon = NULL;
    ykDataAll = NULL;
}

void grLoadYakumono(void) {
    grLoadYakumonoCommon();
    grLoadYakumonoMain();
}

void gryaku_CheckClassicalScalingNode(HSD_JObj* jobj, s32** arg1) {
    s32* p = *arg1;
    if (!(HSD_JObjGetFlags(jobj) & 8)) {
        *p = 0;
    }
}

/* kind report of the yaku creators below (four callers) */
static void reportKind(s32 kind)
{
    OSReport("kind = %d\n", kind);
}

void HSD_JObjWalkTree(HSD_JObj* jobj, void (*cb)(HSD_JObj*, s32**), s32** cb_args);

/* creates a yaku of the given data; idx: the stage part that carries it, -1 = none */
static inline HSD_GObj* fn_gryaku_CreateFromData(s32 kind, void* data, s32 idx)
{
    HSD_GObj* gobj;
    GroundYaku* yaku;
    GrGlobal* gp = grGetGlobalP();

    if (data == NULL) {
        reportKind(kind);
        __assert("gryaku.c", 0xC0, "data");
    }
    gobj = GObj_Create(0xF, 8, 0);
    yaku = HSD_ObjAlloc(&gryaku_userdata_objalloc_data);
    GObj_InitUserData(gobj, 0xE, grYakuFreeUserData, yaku);
    gp->yaku_num++;
    grYakuInitData(gobj, kind, data);
    gryakuanim_AllocEfGroup(gobj);
    grYakuLoadModel(gobj, idx);
    fn_gryaku_NoopInitCallback(gobj);
    grYakuAllocParts(yaku);
    if (idx != -1) {
        yaku->stage_jobj = gp->partsAll.parts[idx].jobj;
    } else {
        yaku->stage_jobj = 0;
    }
    grSyncRootAnchorJobjMatrix(yaku);
    gryakuanim_InitCollisionRecords(yaku);
    grYakuInitFgm(yaku);
    gryakuanim_InitDisplayBboxRecords(yaku);
    grYakuInitHurtData(yaku);
    HSD_GObj_SetupProc(gobj, grYakuThink, 1);
    HSD_GObj_SetupProc(gobj, grYakuPhys, 4);
    HSD_GObj_SetupProc(gobj, grYakuEnvColl, 5);
    HSD_GObj_SetupProc(gobj, grYakuPostColl, 6);
    HSD_GObj_SetupProc(gobj, grYakuTriggerThink, 7);
    HSD_GObj_SetupProc(gobj, gryaku_ProcCheckHitCollision, 9);
    HSD_GObj_SetupProc(gobj, gryaku_ProcDamageCallbacks, 10);
    fn_gryaku_ResetAnimState(gobj);
    return gobj;
}

static inline s32 grYakuChkClassicalScaling(HSD_GObj* gobj)
{
    s32* okp;
    s32 ok;
    HSD_JObj* jobj = gobj->hsd_obj;
    ok = 1;
    okp = &ok;
    HSD_JObjWalkTree(jobj, gryaku_CheckClassicalScalingNode, &okp);
    return ok;
}

HSD_GObj* grYakuCreate(s32 kind, s32 data_kind)
{
    return fn_gryaku_CreateFromData(kind, grGetYakuData(grGetGlobalP(), data_kind), -1);
}

void* gryaku_CreateYakuAtPart(s32 kind, s32 data_kind, s32 idx)
{
    GrGlobal* gp = grGetGlobalP();
    HSD_GObj* gobj = fn_gryaku_CreateFromData(kind, grGetYakuData(gp, data_kind), idx);
    if (!grYakuChkClassicalScaling(gobj)) {
        __assert("gryaku.c", 0x136, "grYakuChkClassicalScaling(gobj)");
    }
    return gobj;
}

struct HSD_GObj* gryaku_CreateYakuFromStaticData(s32 kind, s32 data_kind)
{
    return fn_gryaku_CreateFromData(kind, grGetYakuStaticData(grGetGlobalP(), data_kind), -1);
}

struct GroundYakuData* gryaku_GetCommonKindData(s32 kind) {
    if (kind >= Gr_YakuKind_CommonTerminate) {
        __assert("gryaku.c", 0x14E, "kind < Gr_YakuKind_CommonTerminate");
    }
    return ykDataAll[kind];
}

struct HSD_GObj* gryaku_CreateCommonYakuByKind(s32 kind, s32 idx)
{
    HSD_GObj* gobj = fn_gryaku_CreateFromData(kind, gryaku_GetCommonKindData(kind), idx);
    if (!grYakuChkClassicalScaling(gobj)) {
        __assert("gryaku.c", 0x15C, "grYakuChkClassicalScaling(gobj)");
    }
    return gobj;
}

void grYakuInitData(HSD_GObj* gobj, s32 kind, void* data) {
    GroundYaku* gyp = gobj->user_data;
    Vec3 a;
    Vec3 b;
    GroundYakuFuncs* p;

    gyp->kind = kind;
    gyp->data = data;
    gyp->gobj = gobj;
    gyp->sync_anchor = 0;
    gyp->var_undo_stage_scale = 0;
    gyp->var_force_visible = 0;
    gyp->var_inactive = 0;
    gyp->scale = 1.0f;
    if (Gr_DefaultScale != gyp->scale) {
        __assert("gryaku.c", 0x17B, "gyp->scale == Gr_DefaultScale");
    }
    a.x = 0.0f;
    a.y = 0.0f;
    a.z = 1.0f;
    b.x = 0.0f;
    b.y = 1.0f;
    b.z = 0.0f;
    gryakulib_SetOrientationBasis(gyp, &a, &b, 0.0f);
    gyp->xA0 = 0;
    gyp->damage = 0.0f;
    gyp->attacker_ply = 5;
    gyp->anim_cb = 0;
    gyp->phys_cb = 0;
    gyp->coll_cb = 0;
    gyp->postcoll_cb = 0;
    gyp->trigger_cb = 0;
    gyp->damage_cb = 0;
    gyp->hurtbox_detect_cb = 0;
    gyp->state = -1;
    gyp->common_num = 0;
    gyp->anim_index = -1;
    gyp->state_cbs = 0;
    p = grYakuFuncTable[gyp->kind];
    if (p != NULL && gyp->kind < 70) {
        gyp->states_kind = p->states;
    } else {
        gyp->states_kind = 0;
    }
    gyp->anim_entry = 0;
    gyp->anim_jobj = 0;
}

void fn_gryaku_ResetAnimState(HSD_GObj* gobj) {
    GroundYaku* gyp = gobj->user_data;
    gyp->var_coll_desc_dirty = 0;
    gyp->anim_frame = 0.0f;
    gyp->anim_frame_ofs = 0.0f;
    gyp->anim_rate = 1.0f;
    clobject_ResetHandle(gyp->hit_coll, 0, gyp->scale, 2, 0);
    grYakuClearScript(gyp);
}

void grYakuFreeUserData(void* data) {
    GrGlobal* gp = grGlobalP;
    GroundYaku* gyp = data;
    GroundYakuFuncs* ft;

    if (gyp->data->localCollData != NULL) {
        __assert("gryaku.c", 0x1D5, "!yaku_data->localCollData");
    }
    ft = grYakuFuncTable[gyp->kind];
    if (ft != NULL && ft->free != NULL) {
        ft->free(gyp->gobj);
    }
    gryakulib_FreeCollisionHandle(gyp);
    grYakuStopFgm(gyp);
    gryakuanim_FreeDisplayBboxRecords(gyp);
    gryakuanim_FreeEfGroup(gyp->gobj);
    grYakuFreeParts(gyp);
    HSD_ObjFree(&gryaku_userdata_objalloc_data, gyp);
    if (gp->yaku_num <= 0) {
        __assert("gryaku.c", 0x1F0, "gp->yaku_num > 0");
    }
    gp->yaku_num--;
}

s32 grYakuCallCollFunc(HSD_GObj* gobj, struct MpColl* mcp, GrColl* coll, s32 face, Vec3* pos) {
    GroundYaku* gyp;
    s32 ok;

    if (gobj == NULL) {
        return 0;
    }
    gyp = gobj->user_data;
    ok = 0;
    if (grYakuFuncTable[gyp->kind] && grYakuFuncTable[gyp->kind]->coll_func) {
        ok = 1;
    }
    if (!ok) {
        __assert("gryaku.c", 0x206, "grYakuFuncTable[gyp->kind] && grYakuFuncTable[gyp->kind]->coll_func");
    }
    return grYakuFuncTable[gyp->kind]->coll_func(gobj, mcp, coll, face, pos);
}

void gryaku_CallAdhereUpdateFunc(HSD_GObj* gobj, s32 a, s32 b) {
    GroundYaku* gyp;
    s32 ok;

    if (gobj != NULL) {
        gyp = gobj->user_data;
        ok = 0;
        if (grYakuFuncTable[gyp->kind] && grYakuFuncTable[gyp->kind]->adhere_update_func) {
            ok = 1;
        }
        if (!ok) {
            __assert("gryaku.c", 0x215, "grYakuFuncTable[gyp->kind] && grYakuFuncTable[gyp->kind]->adhere_update_func");
        }
        grYakuFuncTable[gyp->kind]->adhere_update_func(gobj, a, b);
    }
}

void gryaku_DispatchGetPointFunc(HSD_GObj* gobj, s32 face, Vec3* pos) {
    GroundYaku* gyp;
    s32 ok;

    if (gobj == NULL) {
        __assert("gryaku.c", 0x221, "gobj");
    }
    gyp = gobj->user_data;
    ok = 0;
    if (grYakuFuncTable[gyp->kind] && grYakuFuncTable[gyp->kind]->get_point_func) {
        ok = 1;
    }
    if (!ok) {
        __assert("gryaku.c", 0x226, "grYakuFuncTable[gyp->kind] && grYakuFuncTable[gyp->kind]->get_point_func");
    }
    grYakuFuncTable[gyp->kind]->get_point_func(gobj, face, pos);
}

void grYakuThink(HSD_GObj* gobj) {
    GroundYaku* gyp = gobj->user_data;
    clobject_ClearDamage(gyp->hit_coll);
    HurtData_TickTimers(gyp->hit_coll);
    gryakuanim_UpdateCurrentAnimFrame(gobj);
    if (gyp->anim_cb != NULL) {
        gyp->anim_cb(gobj);
    }
}

void grYakuPhys(HSD_GObj* gobj) {
    GroundYaku* gyp = gobj->user_data;
    if (gyp->phys_cb != NULL) {
        gyp->phys_cb(gobj);
    }
    if (gyp->sync_anchor) {
        grSyncRootAnchorJobjMatrix(gyp);
    }
    gryakuanim_UpdateCollisionTransforms(gyp);
}

void grYakuEnvColl(HSD_GObj* gobj) {
    GroundYaku* gyp = gobj->user_data;
    if (gyp->coll_cb != NULL) {
        gyp->coll_cb(gobj);
    }
}

void grYakuPostColl(HSD_GObj* gobj) {
    GroundYaku* gyp = gobj->user_data;
    if (gyp->postcoll_cb != NULL) {
        gyp->postcoll_cb(gobj);
    }
}

void grYakuTriggerThink(HSD_GObj* gobj) {
    GroundYaku* gyp = gobj->user_data;
    if (gyp->trigger_cb != NULL) {
        gyp->trigger_cb(gobj);
    }
    clobject_Update(gyp->hit_coll, NULL, gyp->scale, 2, NULL);
}

void gryaku_ProcCheckHitCollision(HSD_GObj* gobj) {
    GroundYaku* gyp = gobj->user_data;
    HitColl_Init(gyp->hit_coll);
    gryakulib_CheckRiderCollision(gyp);
    gryakulib_CheckMachineCollision(gyp);
    gryakulib_CheckProjectileCollision(gyp);
    HitColl_ActOnCollision(gyp->hit_coll);
    gryakulib_UpdateAttackerPly(gyp);
}

void gryaku_ProcDamageCallbacks(HSD_GObj* gobj) {
    HitDamage* s;
    GroundYaku* gyp;
    HitObject* c;
    HSD_GObj** q;
    f32 a;
    f32 b;

    gyp = gobj->user_data;
    c = gyp->hit_coll;
    s = &c->damage;
    q = &c->detect_owner;
    a = s->amount;
    b = s->taken;

    if (a) {
        grYakuAddDamage(gyp, b);
        if (gyp->damage_cb != NULL) {
            gyp->damage_cb(gobj, s);
        }
        fn_gryakulib_NoopCallback(gobj, s);
    } else if (*q != NULL) {
        if (gyp->hurtbox_detect_cb != NULL) {
            gyp->hurtbox_detect_cb(gobj, q);
        }
    }
    if (!a && b) {
        grYakuAddDamage(gyp, b);
    }
}

/* ==== Gr_StateChange ==== */
void Gr_StateChange(GroundYaku* gyp, s32 state, s32 anim, s32 idx, s32 flags, f32 frame, f32 rate, f32 blend) {
    GroundYakuStateFuncs* cb;

    gyp->state = state;
    clobject_DisableAllHitSlots(gyp->hit_coll);
    if (gyp->var_coll_desc_dirty) {
        gryakulib_RefreshCollisionSegments(gyp);
    }
    if (!(flags & 2)) {
        HitObject* c = gyp->hit_coll;
        if (c->base_state != 0) {
            c->base_state = 0;
        }
        clobject_ResetSegmentsState(gyp->hit_coll);
    }
    if (state >= gyp->common_num) {
        cb = &gyp->states_kind[state - gyp->common_num];
    } else {
        cb = &gyp->state_cbs[state];
    }
    if (!(flags & 4)) {
        gyp->anim_index = anim;
        if (idx == -1) {
            if (gyp->anim_index != -1) {
                gyp->anim_entry = &gyp->data->anims[gyp->anim_index];
                gryakuanim_StartLocalAnim(gyp->gobj, frame, rate);
                gryakuanim_StepLocalAnimFrame(gyp->gobj);
                grYakuSetFrameCommandStream(gyp, gyp->anim_entry->script);
                grYakuRunFrameCommands(gyp);
            } else {
                gyp->anim_entry = NULL;
                gryakuanim_RemoveLocalAnim(gyp->gobj);
                grYakuClearScript(gyp);
            }
        } else {
            GrGlobal* gp = grGlobalP;
            if (gyp->anim_index != -1) {
                gyp->anim_entry = &gp->data->anims[gyp->anim_index];
                gryakuanim_StartGlobalAnim(gyp->gobj, idx, frame, rate);
                gryakuanim_StepGlobalAnimFrame(gyp->gobj, idx);
                grYakuSetFrameCommandStream(gyp, gyp->anim_entry->script);
                grYakuRunFrameCommands(gyp);
            } else {
                gyp->anim_entry = NULL;
                gryakuanim_RemoveGlobalAnim(gyp->gobj, idx);
                grYakuClearScript(gyp);
            }
        }
    }
    gyp->anim_cb = cb->f[0];
    gyp->phys_cb = cb->f[1];
    gyp->coll_cb = cb->f[2];
    gyp->postcoll_cb = cb->f[3];
    gyp->trigger_cb = NULL;
    gyp->damage_cb = NULL;
    gyp->hurtbox_detect_cb = NULL;
}

/* ==== gryaku_SetActiveState ==== */

void gryaku_SetActiveState(GroundYaku* gyp, s32 x) {
    gyp->var_inactive = !x;
    gryakuanim_SetCollEnabled(gyp, x);
    gryakuanim_ApplyZoneEnabledState(gyp, x);
}

/* ==== fn_gryaku_NoopInitCallback ==== */
void fn_gryaku_NoopInitCallback(void* gobj) {
}

/* ==== gryaku_PlayAnimEntry ==== */

void gryaku_PlayAnimEntry(HSD_GObj* gobj, s32 idx, s32 a, s32 b, s32 c, f32 rate, f32 frame) {
    GroundYaku* gyp = gobj->user_data;
    granim_StartParts(&gyp->partsAll, &gyp->data->anims[idx], idx, a, b, c, rate, frame);
}
