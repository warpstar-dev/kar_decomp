#include "types.h"
#include "game/cpdata.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/random.h"
#include "dolphin/mtx.h"
#include "game/gryaku.h"
#include "game/grwork.h"
#include "game/grglobal.h"
#include "game/itdata.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/lbairride.h"
#include "game/ifwork.h"
#include "game/grlib.h"
#include "game/lbarealight.h"
#include "game/greventgenerator.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/gryakuaudio.h"
#include "game/lbarealightzone.h"
#include "game/simpleshadow.h"
#include "game/gryakuanim.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mpcoll.h"

/* the kind's state rows and its GroundYakuFuncs (grYakuFuncTable[kind] points here) */
GroundYakuStateFuncs grYakuUFO_StateTable[] = {
    { { grYakuUFOArrive_Anim, grYakuUFOArrive_Phys, NULL, NULL } },
    { { grYakuUFOOpen_Anim, grYakuUFOOpen_Phys, NULL, NULL } },
    { { grYakuUFOHover_Anim, grYakuUFOHover_Phys, NULL, NULL } },
    { { grYakuUFOClose_Anim, grYakuUFOClose_Phys, NULL, NULL } },
    { { grYakuUFOLeave_Anim, grYakuUFOLeave_Phys, NULL, NULL } },
    { { NULL, NULL, NULL, NULL } },
};

/* kind 67 */
GroundYakuFuncs grYakuUFO_Funcs = { grYakuUFO_StateTable, NULL, NULL, NULL, NULL };

struct HSD_GObj* grYakuUFO_Create(s32 data_kind)
{
    HSD_GObj* gobj = gryaku_CreateYakuFromStaticData(0x43, data_kind);
    grYakuUFO_Init(gobj);
    return gobj;
}

void grYakuUFO_Init(struct HSD_GObj* gobj)
{
    grYakuUFO_Start(gobj);
}

/* the shadow group colour: t of the way from the erase colour to the end colour */
static inline void setGroupColor(f32 t) {
    GXColor from = HSD_JObjGetSPtclColor();
    GXColor to = { 0, 0, 0, 0 };
    GXColor color;
    GXColor_Lerp(&from, &to, &color, t);
    SimpleShadow_SetGroupColor(0, color);
}

static inline f32 (*JObjGetMtxPtrK(HSD_JObj* jobj))[4]
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x47C, "jobj");
    }
    HSD_JObjSetupMatrix(jobj);
    return jobj->mtx;
}

static inline f32 fracK2(HSD_AObj* aobj)
{
    f32 end = HSD_AObjGetEndFrame(aobj);
    return HSD_AObjGetCurrFrame(aobj) / end;
}

static inline f32 animFracK(GroundYaku* u)
{
    return fracK2(u->lc.breakHpCollKind67.jobj->aobj);
}

/* JObjCopyMtxK and updateEffect are plain statics: compiled here, their "jobj.h" / "jobj" and 2.0f, 0.0f, 1.0f
   open the .sdata / .sdata2 pools; auto-inlined into grYakuUFO_Start, the out-of-line copies are stripped. */
static void JObjCopyMtxK(HSD_JObj* jobj, f32 (*mtx)[4])
{
    if (jobj == NULL) {
        __assert("jobj.h", 0x495, "jobj");
    }
    PSMTXCopy(mtx, jobj->mtx);
    jobj->flags |= 0x03800000;
    if (jobj != NULL && !HSD_JObjMtxIsDirty(jobj)) {
        HSD_JObjSetMtxDirtySub(jobj);
    }
}

static inline GroundYakuBreakHpCollKind67Param* getBreakHpCollParam(GroundYaku* u) { return u->data->param.breakHpCollKind67; }

static inline void updateLines(GroundYaku* u) {
    HSD_JObj* j;
    GroundYakuBreakHpCollKind67Param* d;
    Vec3 a;
    Vec3 b;
    d = u->data->param.breakHpCollKind67;
    j = u->partsAll.parts[d->joint_idx].jobj;
    JObj_GetWorldPosition(j, &d->line1_a, &a);
    JObj_GetWorldPosition(j, &d->line1_b, &b);
    lbarealight_SetLinePos(u->lc.breakHpCollKind67.light1, &a, &b);
    JObj_GetWorldPosition(j, &d->line2_a, &a);
    JObj_GetWorldPosition(j, &d->line2_b, &b);
    lbarealight_SetLinePos(u->lc.breakHpCollKind67.light2, &a, &b);
}

static inline void updateLinesW(GroundYaku* u) {
    HSD_JObj* j;
    GroundYakuBreakHpCollKind67Param* d;
    Vec3 a;
    Vec3 b;
    d = getBreakHpCollParam(u);
    j = u->partsAll.parts[d->joint_idx].jobj;
    JObj_GetWorldPosition(j, &d->line1_a, &a);
    JObj_GetWorldPosition(j, &d->line1_b, &b);
    lbarealight_SetLinePos(u->lc.breakHpCollKind67.light1, &a, &b);
    JObj_GetWorldPosition(j, &d->line2_a, &a);
    JObj_GetWorldPosition(j, &d->line2_b, &b);
    lbarealight_SetLinePos(u->lc.breakHpCollKind67.light2, &a, &b);
}

static void updateEffect(GroundYaku* u) {
    GroundYakuBreakHpCollKind67Param* d = u->data->param.breakHpCollKind67;
    HSD_JObj* j = u->partsAll.parts[d->joint_idx].jobj;
    Vec3 a;
    Vec3 b;
    Vec3 c;
    Vec3 s;
    f32 sc;
    JObj_GetWorldPosition(j, &d->volume, &a);
    JObj_GetWorldPosition(j, &d->volume_b, &b);
    sc = 2.0f * d->volume_size;
    c.x = 0.0f;
    s.x = s.y = s.z = sc;
    c.y = c.x;
    c.z = 1.0f;
    SimpleShadow_SetUp(u->lc.breakHpCollKind67.shadow_gobj, &c);
    SimpleShadow_SetEndpoints(u->lc.breakHpCollKind67.shadow_gobj, &a, &b);
    SimpleShadow_SetExtents(u->lc.breakHpCollKind67.shadow_gobj, &s);
}

static inline GroundYakuBreakHpCollKind67Entry* __ir4(GroundYakuBreakHpCollKind67Entry* v) { return v; }

static inline HSD_AObj* __ir1(HSD_AObj* v) { return v; }

void grYakuUFO_Start(HSD_GObj* gobj)
{
    GroundYakuBreakHpCollKind67Entry* e;
    GrGlobal* g = grGlobalP;
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakHpCollKind67Param* desc = u->data->param.breakHpCollKind67;
    HSD_AObj* aobj;
    HSD_JObj* jobj;
    HSD_JObj* gjobj;
    f32 mtx[3][4];
    Vec3 v;
    Vec3 up;
    Vec3 fwd;
    Vec3 pos;
    f32 (*m)[4];

    u->lc.breakHpCollKind67.entry_idx = HSD_Randi(desc->tbl->count);
    e = __ir4(&desc->tbl->entries[u->lc.breakHpCollKind67.entry_idx]);
    u->lc.breakHpCollKind67.jobj = HSD_JObjLoadJoint(lbGetDummyJoint());
    HSD_JObjAddAnim(u->lc.breakHpCollKind67.jobj, g->data->sub_anim_data->breakHpCollKind67[0][e->x[0]], NULL, NULL);
    HSD_JObjReqAnimByFlags(u->lc.breakHpCollKind67.jobj, 1, 0.0f);
    aobj = __ir1(u->lc.breakHpCollKind67.jobj->aobj);
    HSD_AObjSetRate(aobj, HSD_AObjGetEndFrame(aobj) / (f32)e->x[6]);
    HSD_JObjAnimAll(u->lc.breakHpCollKind67.jobj);
    gryakuanim_UpdateAllCollisionTransforms(u);
    {
        Vec3 zero = { 0.0f, 0.0f, 0.0f };
        v = zero;
    }
    ifCreateEventMessage(&v);
    jobj = u->lc.breakHpCollKind67.jobj;
    gjobj = u->gobj->hsd_obj;
    m = HSD_JObjGetMtxPtr(jobj);
    up.x = m[0][1];
    up.y = m[1][1];
    up.z = m[2][1];
    fwd.x = m[0][2];
    fwd.y = m[1][2];
    fwd.z = m[2][2];
    grGetScaledJObjTranslation(u->lc.breakHpCollKind67.jobj, &pos);
    mpBuildBasisMtx(&pos, &fwd, &up, mtx);
    JObjCopyMtxK(gjobj, mtx);
    ifSetEventMessagePos(&pos);
    u->lc.breakHpCollKind67.light1 = lbarealight_CreateLine(&desc->light1);
    u->lc.breakHpCollKind67.light2 = lbarealight_CreateLine(&desc->light2);
    updateLinesW(u);
    u->lc.breakHpCollKind67.shadow_gobj = SimpleShadow_CreateGObj(0);
    SimpleShadow_EnablePointTest(u->lc.breakHpCollKind67.shadow_gobj);
    SimpleShadow_SetGroup(u->lc.breakHpCollKind67.shadow_gobj, 0);
    SimpleShadow_SetGroupBlend(0, 7, 6);
    updateEffect(u);
    setGroupColor(0.0f);
    u->lc.breakHpCollKind67.items_spawned = 0;
    grYakuUFOArrive_Enter(gobj);
}

static inline void anim(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    gryakuanim_UpdateCurrentAnimFrame(gobj);
    HSD_JObjAnimAll(data->lc.breakHpCollKind67.jobj);
}

void grYakuUFOArrive_Enter(HSD_GObj* gobj)
{
    GroundYaku* data = gobj->user_data;
    Gr_StateChange(data, 0, 0, -1, 0, 0.0f, 1.0f, 0.0f);
    HSD_JObjRemoveAnimAllByFlags(data->gobj->hsd_obj, 0x14);
    anim(gobj);
    gryaku_SetActiveState(data, 0);
}

static inline void spawnUFOItems(GroundYaku* u, GroundYakuBreakHpCollKind67Entry* e)
{
    if (u->lc.breakHpCollKind67.items_spawned == 0) {
        if ((f32)e->x[6] * animFracK(u) >= (f32)e->x[7]) {
            GroundYakuBreakHpCollKind67Param* desc = u->data->param.breakHpCollKind67;
            GroundYakuBreakHpCollKind67Entry* e2 = &desc->tbl->entries[u->lc.breakHpCollKind67.entry_idx];
            HSD_JObj* jobj = u->partsAll.parts[desc->joint_idx].jobj;
            f32 (*m)[4] = JObjGetMtxPtrK(jobj);
            Vec3 v;
            s32 i;
            s32 id;
            for (i = 0; i < desc->item_points->num; i++) {
                if (i == 0) {
                    id = 0x14;
                } else {
                    id = CityItem_GetEventItem(0xC);
                }
                PSMTXMultVec(m, &desc->item_points->pts[i], &v);
                if (id != -1) {
                    Item_SetLifetime(itlib_SpawnItemAtPos(id, 9, 0, &v), e2->x[4] - e2->x[3]);
                }
            }
            u->lc.breakHpCollKind67.items_spawned = 1;
        }
    }
}

void grYakuUFOArrive_Anim(HSD_GObj* gobj)
{
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakHpCollKind67Entry* e = &u->data->param.breakHpCollKind67->tbl->entries[u->lc.breakHpCollKind67.entry_idx];
    HSD_AObj* a = u->lc.breakHpCollKind67.jobj->aobj;
    f32 end = HSD_AObjGetEndFrame(a);
    if ((f32)e->x[6] * (HSD_AObjGetCurrFrame(a) / end) >= (f32)e->x[u->state + 2]) {
        grYakuUFOOpen_Enter(gobj);
        return;
    }
    HSD_JObjAnimAll(u->lc.breakHpCollKind67.jobj);
    e = &u->data->param.breakHpCollKind67->tbl->entries[u->lc.breakHpCollKind67.entry_idx];
    spawnUFOItems(u, e);
}

void grYakuUFOArrive_Phys(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    HSD_JObj* jobj = u->lc.breakHpCollKind67.jobj;
    HSD_JObj* gjobj = u->gobj->hsd_obj;
    f32 mtx[3][4];
    Vec3 up;
    Vec3 fwd;
    Vec3 pos;
    f32 (*m)[4] = HSD_JObjGetMtxPtr(jobj);

    up.x = m[0][1];
    up.y = m[1][1];
    up.z = m[2][1];
    fwd.x = m[0][2];
    fwd.y = m[1][2];
    fwd.z = m[2][2];
    grGetScaledJObjTranslation(u->lc.breakHpCollKind67.jobj, &pos);
    mpBuildBasisMtx(&pos, &fwd, &up, mtx);
    JObjCopyMtxK(gjobj, mtx);
    ifSetEventMessagePos(&pos);
    updateLines(u);
    updateEffect(u);
    setGroupColor(0.0f);
}

static inline void playOpenAnim(HSD_JObj* jobj, GrAnimSet* anim, f32 rate)
{
    HSD_JObjRemoveAnimAllByFlags(jobj, 0x14);
    HSD_JObjAddAnimAll(jobj, NULL, anim[1].anim_joints[1], NULL);
    HSD_JObjReqAnimAllByFlags(jobj, 0x14, 0.0f);
    JObj_SetAllAOBJRateByFlags(jobj, 0x480, rate);
}

void grYakuUFOOpen_Enter(HSD_GObj* gobj)
{
    HSD_GObj* g = gobj;
    GroundYaku* u = g->user_data;
    GroundYakuBreakHpCollKind67Param* desc = u->data->param.breakHpCollKind67;
    GroundYakuBreakHpCollKind67Entry* e = &desc->tbl->entries[u->lc.breakHpCollKind67.entry_idx];
    f32 rate;
    Gr_StateChange(u, 1, 0, -1, 4, 0.0f, 1.0f, 0.0f);
    rate = desc->var_open_anim_len / (f32)(e->x[u->state + 2] - e->x[u->state + 1]);
    playOpenAnim(u->gobj->hsd_obj, u->data->anims, rate);
    anim(g);
    gryaku_SetActiveState(u, 1);
    graudio_PlayFgmEntryId(&u->fgm, 0);
    gryakuaudio_ConfigureFgmEmitterFromJoint(u->gobj, u->data->param.breakHpCollKind67->joint_idx, 1);
}

void grYakuUFOOpen_Anim(HSD_GObj* gobj)
{
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakHpCollKind67Entry* e = &u->data->param.breakHpCollKind67->tbl->entries[u->lc.breakHpCollKind67.entry_idx];
    HSD_AObj* a = u->lc.breakHpCollKind67.jobj->aobj;
    f32 end = HSD_AObjGetEndFrame(a);
    if ((f32)e->x[6] * (HSD_AObjGetCurrFrame(a) / end) >= (f32)e->x[u->state + 2]) {
        grYakuUFOHover_Enter(gobj);
        return;
    }
    HSD_JObjAnimAll(u->lc.breakHpCollKind67.jobj);
    e = &u->data->param.breakHpCollKind67->tbl->entries[u->lc.breakHpCollKind67.entry_idx];
    spawnUFOItems(u, e);
}

void grYakuUFOOpen_Phys(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    HSD_JObj* jobj = u->lc.breakHpCollKind67.jobj;
    HSD_JObj* gjobj = u->gobj->hsd_obj;
    f32 mtx[3][4];
    Vec3 up;
    Vec3 fwd;
    Vec3 pos;
    f32 lo;
    f32 hi;
    f32 frame;
    GroundYakuBreakHpCollKind67Entry* e;
    f32 (*m)[4] = HSD_JObjGetMtxPtr(jobj);

    up.x = m[0][1];
    up.y = m[1][1];
    up.z = m[2][1];
    fwd.x = m[0][2];
    fwd.y = m[1][2];
    fwd.z = m[2][2];
    grGetScaledJObjTranslation(u->lc.breakHpCollKind67.jobj, &pos);
    mpBuildBasisMtx(&pos, &fwd, &up, mtx);
    JObjCopyMtxK(gjobj, mtx);
    ifSetEventMessagePos(&pos);
    updateLines(u);
    e = &u->data->param.breakHpCollKind67->tbl->entries[u->lc.breakHpCollKind67.entry_idx];
    lo = (f32)e->x[u->state + 1];
    hi = (f32)e->x[u->state + 2];
    frame = (f32)e->x[6] * animFracK(u);
    updateEffect(u);
    setGroupColor((frame - lo) / (hi - lo));
    gryakuaudio_ConfigureFgmEmitterFromJoint(u->gobj, u->data->param.breakHpCollKind67->joint_idx, 1);
}

static inline void setAnim(GroundYaku* u) {
    HSD_JObj* jobj = u->gobj->hsd_obj;
    GrAnimSet* anim = u->data->anims;
    HSD_JObjRemoveAnimAllByFlags(jobj, 0x14);
    HSD_JObjAddAnimAll(jobj, NULL, anim->anim_joints[1], NULL);
    HSD_JObjReqAnimAllByFlags(jobj, 0x14, 0.0f);
    JObj_SetAllAOBJRateByFlags(jobj, 0x480, 1.0f);
    JObj_SetAllAOBJLoopByFlags(jobj, 0x480);
}

void grYakuUFOHover_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    Gr_StateChange(u, 2, 0, -1, 4, 0.0f, 1.0f, 0.0f);
    setAnim(u);
    anim(gobj);
}

void grYakuUFOHover_Anim(HSD_GObj* gobj)
{
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakHpCollKind67Entry* e = &u->data->param.breakHpCollKind67->tbl->entries[u->lc.breakHpCollKind67.entry_idx];
    HSD_AObj* a = u->lc.breakHpCollKind67.jobj->aobj;
    f32 end = HSD_AObjGetEndFrame(a);
    if ((f32)e->x[6] * (HSD_AObjGetCurrFrame(a) / end) >= (f32)e->x[u->state + 2]) {
        grYakuUFOClose_Enter(gobj);
        return;
    }
    HSD_JObjAnimAll(u->lc.breakHpCollKind67.jobj);
    e = &u->data->param.breakHpCollKind67->tbl->entries[u->lc.breakHpCollKind67.entry_idx];
    spawnUFOItems(u, e);
}

void grYakuUFOHover_Phys(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    HSD_JObj* jobj = u->lc.breakHpCollKind67.jobj;
    HSD_JObj* gjobj = u->gobj->hsd_obj;
    f32 mtx[3][4];
    Vec3 up;
    Vec3 fwd;
    Vec3 pos;
    f32 (*m)[4] = HSD_JObjGetMtxPtr(jobj);

    up.x = m[0][1];
    up.y = m[1][1];
    up.z = m[2][1];
    fwd.x = m[0][2];
    fwd.y = m[1][2];
    fwd.z = m[2][2];
    grGetScaledJObjTranslation(u->lc.breakHpCollKind67.jobj, &pos);
    mpBuildBasisMtx(&pos, &fwd, &up, mtx);
    JObjCopyMtxK(gjobj, mtx);
    ifSetEventMessagePos(&pos);
    updateLines(u);
    updateEffect(u);
    setGroupColor(1.0f);
    gryakuaudio_ConfigureFgmEmitterFromJoint(u->gobj, u->data->param.breakHpCollKind67->joint_idx, 1);
}

static inline void playCloseAnim(HSD_JObj* jobj, GrAnimSet* anim, f32 rate)
{
    HSD_JObjRemoveAnimAllByFlags(jobj, 0x14);
    HSD_JObjAddAnimAll(jobj, NULL, anim[2].anim_joints[1], NULL);
    HSD_JObjReqAnimAllByFlags(jobj, 0x14, 0.0f);
    JObj_SetAllAOBJRateByFlags(jobj, 0x480, rate);
}

void grYakuUFOClose_Enter(HSD_GObj* gobj)
{
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakHpCollKind67Param* desc = u->data->param.breakHpCollKind67;
    GroundYakuBreakHpCollKind67Entry* e = &desc->tbl->entries[u->lc.breakHpCollKind67.entry_idx];
    f32 rate;
    Gr_StateChange(u, 3, 0, -1, 4, 0.0f, 1.0f, 0.0f);
    rate = desc->var_close_anim_len / (f32)(e->x[u->state + 2] - e->x[u->state + 1]);
    playCloseAnim(u->gobj->hsd_obj, u->data->anims, rate);
    anim(gobj);
}

void grYakuUFOClose_Anim(HSD_GObj* gobj)
{
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakHpCollKind67Entry* e = &u->data->param.breakHpCollKind67->tbl->entries[u->lc.breakHpCollKind67.entry_idx];
    HSD_AObj* a = u->lc.breakHpCollKind67.jobj->aobj;
    f32 end = HSD_AObjGetEndFrame(a);
    if ((f32)e->x[6] * (HSD_AObjGetCurrFrame(a) / end) >= (f32)e->x[u->state + 2]) {
        grYakuUFOLeave_Enter(gobj);
        return;
    }
    HSD_JObjAnimAll(u->lc.breakHpCollKind67.jobj);
    e = &u->data->param.breakHpCollKind67->tbl->entries[u->lc.breakHpCollKind67.entry_idx];
    spawnUFOItems(u, e);
}

void grYakuUFOClose_Phys(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    HSD_JObj* jobj = u->lc.breakHpCollKind67.jobj;
    HSD_JObj* gjobj = u->gobj->hsd_obj;
    f32 mtx[3][4];
    Vec3 up;
    Vec3 fwd;
    Vec3 pos;
    f32 lo;
    f32 hi;
    f32 frame;
    GroundYakuBreakHpCollKind67Entry* e;
    f32 (*m)[4] = HSD_JObjGetMtxPtr(jobj);

    up.x = m[0][1];
    up.y = m[1][1];
    up.z = m[2][1];
    fwd.x = m[0][2];
    fwd.y = m[1][2];
    fwd.z = m[2][2];
    grGetScaledJObjTranslation(u->lc.breakHpCollKind67.jobj, &pos);
    mpBuildBasisMtx(&pos, &fwd, &up, mtx);
    JObjCopyMtxK(gjobj, mtx);
    ifSetEventMessagePos(&pos);
    updateLines(u);
    e = &u->data->param.breakHpCollKind67->tbl->entries[u->lc.breakHpCollKind67.entry_idx];
    lo = (f32)e->x[u->state + 1];
    hi = (f32)e->x[u->state + 2];
    frame = (f32)e->x[6] * animFracK(u);
    updateEffect(u);
    setGroupColor(1.0f - (frame - lo) / (hi - lo));
    gryakuaudio_ConfigureFgmEmitterFromJoint(u->gobj, u->data->param.breakHpCollKind67->joint_idx, 1);
}

void grYakuUFOLeave_Enter(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    Gr_StateChange(u, 4, 0, -1, 4, 0.0f, 1.0f, 0.0f);
    HSD_JObjRemoveAnimAllByFlags(u->gobj->hsd_obj, 0x14);
    anim(gobj);
    gryaku_SetActiveState(u, 0);
    graudio_StopActiveFgmSlot(&u->fgm);
}

void grYakuUFOLeave_Anim(HSD_GObj* gobj)
{
    GroundYaku* u = gobj->user_data;
    GroundYakuBreakHpCollKind67Entry* e;
    if (JObj_IsAnimPlaying(u->lc.breakHpCollKind67.jobj) == 0) {
        grYakuUFO_Finish(gobj);
        return;
    }
    HSD_JObjAnimAll(u->lc.breakHpCollKind67.jobj);
    e = &u->data->param.breakHpCollKind67->tbl->entries[u->lc.breakHpCollKind67.entry_idx];
    spawnUFOItems(u, e);
}

void grYakuUFOLeave_Phys(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    HSD_JObj* jobj = u->lc.breakHpCollKind67.jobj;
    HSD_JObj* gjobj = u->gobj->hsd_obj;
    f32 mtx[3][4];
    Vec3 up;
    Vec3 fwd;
    Vec3 pos;
    f32 (*m)[4] = HSD_JObjGetMtxPtr(jobj);

    up.x = m[0][1];
    up.y = m[1][1];
    up.z = m[2][1];
    fwd.x = m[0][2];
    fwd.y = m[1][2];
    fwd.z = m[2][2];
    grGetScaledJObjTranslation(u->lc.breakHpCollKind67.jobj, &pos);
    mpBuildBasisMtx(&pos, &fwd, &up, mtx);
    JObjCopyMtxK(gjobj, mtx);
    ifSetEventMessagePos(&pos);
    updateLines(u);
    updateEffect(u);
    setGroupColor(0.0f);
}

void grYakuUFO_Finish(HSD_GObj* gobj) {
    GroundYaku* u = gobj->user_data;
    Gr_StateChange(u, 5, -1, -1, 0, 0.0f, 1.0f, 0.0f);
    HSD_JObjRemove(u->lc.breakHpCollKind67.jobj);
    ifDestroyEventMessage();
    lbarealight_FreeLine(u->lc.breakHpCollKind67.light1);
    lbarealight_FreeLine(u->lc.breakHpCollKind67.light2);
    HSD_GObjFree(u->lc.breakHpCollKind67.shadow_gobj);
    grEventUFO_EnterFinishState();
}

s32 grYakuUFO_IsPointInside(HSD_GObj* gobj, Vec3* p) {
    return SimpleShadow_ContainsPoint(((GroundYaku*) gobj->user_data)->lc.breakHpCollKind67.shadow_gobj, p);
}
