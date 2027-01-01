#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/aobj.h"
#include "game/vcwork.h"
#include "game/lbanim.h"
#include "game/machine.h"
#include "game/flagbits.h"
#include "dolphin/mtxtypes.h"
#include "game/vcstate.h"
#include "game/efrequest.h"
#include "dolphin/mtx.h"
#include "game/gmglobal.h"
#include "game/lbvector.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/vcdata.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/tobj.h"
#include "game/efdata.h"
#include "game/vecinline.h"
#include "msl/math_inline.h"

typedef void (*CB)(VcWork*);

static inline void StartAnim(HSD_AObj* aobj, VcWork* obj) {
    HSD_AObjReqAnim(aobj, obj->star.anim_frame);
    HSD_AObjSetFlags(aobj, AOBJ_LOOP);
    HSD_AObjSetRate(aobj, obj->star.anim_rate);
}

void vcStarStartLoopAnim(VcWork* obj)
{
    s32 i;
    HSD_AObj* aobj;

    for (i = 0; i < obj->data->model->joint_num; i++) {
        VcJoint* p = &obj->joints[i];
        HSD_JObj* jobj = p->jobj;
        aobj = lbJObjGetAObj(jobj);
        if (obj->star.anim_set[VCSTARANIM_DASH].jobj_aobj[i] != NULL && obj->star.anim_set[VCSTARANIM_LOOP].jobj_aobj[i] != NULL) {
            p->anim_flags.star.dash = 0;
            if (obj->star.anim_set[VCSTARANIM_CHARGE].jobj_aobj[i] == NULL || obj->star.charge_anim_on == 0) {
                jobj->aobj = obj->star.anim_set[VCSTARANIM_LOOP].jobj_aobj[i];
                StartAnim(aobj, obj);
                obj->joints[i].anim_flags.loop = 1;
            }
        }
    }
    for (i = 0; i < obj->star.anim_set[VCSTARANIM_LOOP].n_mobj; i++) {
        HSD_MObj* mobj = obj->star.anim_set[VCSTARANIM_LOOP].mobj[i];
        if (mobj != NULL && obj->star.anim_set[VCSTARANIM_LOOP].mobj_aobj[i] != NULL) {
            mobj->aobj = obj->star.anim_set[VCSTARANIM_LOOP].mobj_aobj[i];
            StartAnim(mobj->aobj, obj);
        }
    }
    for (i = 0; i < obj->star.anim_set[VCSTARANIM_LOOP].n_tobj; i++) {
        HSD_TObj* tobj = obj->star.anim_set[VCSTARANIM_LOOP].tobj[i];
        if (tobj != NULL && obj->star.anim_set[VCSTARANIM_LOOP].tobj_aobj[i] != NULL) {
            tobj->aobj = obj->star.anim_set[VCSTARANIM_LOOP].tobj_aobj[i];
            StartAnim(tobj->aobj, obj);
        }
    }
}

static inline void startLoop(HSD_AObj* aobj, VcWork* fp)
{
    HSD_AObjReqAnim(aobj, fp->star.anim_frame);
    HSD_AObjSetFlags(aobj, AOBJ_LOOP);
    HSD_AObjSetRate(aobj, fp->star.anim_rate);
}

void vcStarStopChargeAnim(VcWork* fp) {
    s32 i;
    VcJoint* e;
    HSD_JObj* d;

    for (i = 0; i < fp->data->model->joint_num; i++) {
        e = &fp->joints[i];
        d = e->jobj;
        if (fp->star.anim_set[VCSTARANIM_CHARGE].jobj_aobj[i] != NULL && fp->star.anim_set[VCSTARANIM_LOOP].jobj_aobj[i] != NULL) {
            e->anim_flags.star.charge = 0;
            if (NULL == fp->star.anim_set[VCSTARANIM_DASH].jobj_aobj[i] || fp->star.anim_phase == 0) {
                d->aobj = fp->star.anim_set[VCSTARANIM_LOOP].jobj_aobj[i];
                startLoop(lbJObjGetAObj(d), fp);
                fp->joints[i].anim_flags.loop = 1;
            }
        }
    }
    for (i = 0; i < fp->star.anim_set[VCSTARANIM_LOOP].n_mobj; i++) {
        HSD_MObj* j = fp->star.anim_set[VCSTARANIM_LOOP].mobj[i];
        if (j != NULL && fp->star.anim_set[VCSTARANIM_LOOP].mobj_aobj[i] != NULL) {
            j->aobj = fp->star.anim_set[VCSTARANIM_LOOP].mobj_aobj[i];
            startLoop(j->aobj, fp);
        }
    }
    for (i = 0; i < fp->star.anim_set[VCSTARANIM_LOOP].n_tobj; i++) {
        HSD_TObj* m = fp->star.anim_set[VCSTARANIM_LOOP].tobj[i];
        if (m != NULL && fp->star.anim_set[VCSTARANIM_LOOP].tobj_aobj[i] != NULL) {
            m->aobj = fp->star.anim_set[VCSTARANIM_LOOP].tobj_aobj[i];
            startLoop(m->aobj, fp);
        }
    }
}

static inline void startAnimPaused(void* ao)
{
    HSD_AObjReqAnim(ao, 0.0f);
    HSD_AObjSetRate(ao, 0.0f);
}

void vcStarStartChargeAnim(VcWork* p)
{
    VcJoint* part;
    s32 i;
    HSD_AObj* ao;
    HSD_AObj* ao2;
    HSD_AObj* x;
    s32 j;
    s32 k;
    HSD_JObj* jobj;
    HSD_MObj* mobj;
    HSD_TObj* tobj;

    if (p->star.charge_anim_on == 0) {
        return;
    }
    for (i = 0; i < p->data->model->joint_num; i++) {
        part = &p->joints[i];
        jobj = part->jobj;
        x = p->star.anim_set[VCSTARANIM_CHARGE].jobj_aobj[i];
        if (x != NULL) {
            if (p->star.anim_phase == 0 || !part->anim_flags.star.dash) {
                jobj->aobj = x;
                startAnimPaused(jobj->aobj);
                p->joints[i].anim_flags.star.charge = 1;
                p->joints[i].anim_flags.loop = 0;
            }
        }
    }
    for (j = 0; j < p->star.anim_set[VCSTARANIM_CHARGE].n_mobj; j++) {
        mobj = p->star.anim_set[VCSTARANIM_CHARGE].mobj[j];
        if (mobj != NULL && p->star.anim_set[VCSTARANIM_CHARGE].mobj_aobj[j] != NULL) {
            mobj->aobj = p->star.anim_set[VCSTARANIM_CHARGE].mobj_aobj[j];
            ao = mobj->aobj;
            startAnimPaused(ao);
        }
    }
    for (k = 0; k < p->star.anim_set[VCSTARANIM_CHARGE].n_tobj; k++) {
        tobj = p->star.anim_set[VCSTARANIM_CHARGE].tobj[k];
        if (tobj != NULL && p->star.anim_set[VCSTARANIM_CHARGE].tobj_aobj[k] != NULL) {
            tobj->aobj = p->star.anim_set[VCSTARANIM_CHARGE].tobj_aobj[k];
            ao2 = tobj->aobj;
            startAnimPaused(ao2);
        }
    }
}

void vcStarInitDashAnims(VcWork* p)
{
    VcStarDesc* s;
    s = p->data->star;
    vcAnimSet_Clear(p, &p->star.anim_set[VCSTARANIM_START]);
    vcAnimSet_Clear(p, &p->star.anim_set[VCSTARANIM_DASH]);
    vcAnimSet_Clear(p, &p->star.anim_set[VCSTARANIM_END]);
    if (s->anim[VCSTARANIM_START].figatree != NULL || s->anim[VCSTARANIM_START].matanim != NULL) {
        s32 i;
        vcAddJointAnims(p, s->anim[VCSTARANIM_START].figatree, s->anim[VCSTARANIM_START].matanim);
        for (i = 0; i < p->data->model->joint_num; i++) {
            VcJoint* part = &p->joints[i];
            HSD_JObj* jobj = part->jobj;
            if (jobj != NULL && jobj->aobj != NULL) {
                part->anim_flags.in_anim_set = 1;
            }
        }
        vcAnimSet_Store(p, &p->star.anim_set[VCSTARANIM_START]);
        HSD_JObjRemoveAnimAll(p->joints[0].jobj);
        p->star.start_anim_frames = lbAnim_GetFrames(s->anim[VCSTARANIM_START].figatree);
    } else {
        p->star.start_anim_frames = 0.0f;
    }
    if (s->anim[VCSTARANIM_DASH].figatree != NULL || s->anim[VCSTARANIM_DASH].matanim != NULL) {
        s32 i;
        vcAddJointAnims(p, s->anim[VCSTARANIM_DASH].figatree, s->anim[VCSTARANIM_DASH].matanim);
        for (i = 0; i < p->data->model->joint_num; i++) {
            VcJoint* part = &p->joints[i];
            HSD_JObj* jobj = part->jobj;
            if (jobj != NULL && jobj->aobj != NULL) {
                part->anim_flags.in_anim_set = 1;
            }
        }
        vcAnimSet_Store(p, &p->star.anim_set[VCSTARANIM_DASH]);
        HSD_JObjRemoveAnimAll(p->joints[0].jobj);
    }
    if (s->anim[VCSTARANIM_END].figatree != NULL || s->anim[VCSTARANIM_END].matanim != NULL) {
        s32 i;
        vcAddJointAnims(p, s->anim[VCSTARANIM_END].figatree, s->anim[VCSTARANIM_END].matanim);
        for (i = 0; i < p->data->model->joint_num; i++) {
            VcJoint* part = &p->joints[i];
            HSD_JObj* jobj = part->jobj;
            if (jobj != NULL && jobj->aobj != NULL) {
                part->anim_flags.in_anim_set = 1;
            }
        }
        vcAnimSet_Store(p, &p->star.anim_set[VCSTARANIM_END]);
        HSD_JObjRemoveAnimAll(p->joints[0].jobj);
        p->star.end_anim_frames = lbAnim_GetFrames(s->anim[VCSTARANIM_END].figatree);
    } else {
        p->star.end_anim_frames = 0.0f;
    }
}

static inline void startAnimPausedLoop(void* ao, s32 loop)
{
    HSD_AObjReqAnim(ao, 0.0f);
    if (loop) {
        HSD_AObjSetFlags(ao, 0x20000000);
    }
    HSD_AObjSetRate(ao, 0.0f);
}

static void vcStarStartDashAnim(VcWork* p, VcAnimSet* a, s32 loop)
{
    HSD_AObj* ao;
    s32 i;
    s32 k;
    s32 j;
    HSD_AObj* x;
    HSD_JObj* jobj;
    HSD_MObj* mobj;
    HSD_TObj* tobj;

    for (i = 0; i < p->data->model->joint_num; i++) {
        jobj = p->joints[i].jobj;
        x = a->jobj_aobj[i];
        if (x != NULL) {
            jobj->aobj = x;
            startAnimPausedLoop(jobj->aobj, loop);
            p->joints[i].anim_flags.star.dash = 1;
            p->joints[i].anim_flags.star.charge = 0;
            p->joints[i].anim_flags.loop = 0;
        }
    }
    for (j = 0; j < a->n_mobj; j++) {
        mobj = a->mobj[j];
        if (mobj != NULL && a->mobj_aobj[j] != NULL) {
            mobj->aobj = a->mobj_aobj[j];
            ao = mobj->aobj;
            startAnimPausedLoop(ao, loop);
        }
    }
    for (k = 0; k < a->n_tobj; k++) {
        tobj = a->tobj[k];
        if (tobj != NULL && a->tobj_aobj[k] != NULL) {
            tobj->aobj = a->tobj_aobj[k];
            ao = tobj->aobj;
            startAnimPausedLoop(ao, loop);
        }
    }
}

static inline void markLoopJoints(VcWork* p)
{
    s32 i;
    for (i = 0; i < p->data->model->joint_num; i++) {
        VcJoint* part = &p->joints[i];
        if (part->jobj != NULL && part->jobj->aobj != NULL) {
            part->anim_flags.in_anim_set = 1;
            part = &p->joints[i];
            part->anim_flags.loop = 1;
        }
    }
}

static inline void playLoopAnim(HSD_AObj* ao, VcWork* p)
{
    HSD_AObjReqAnim(ao, p->star.anim_frame);
    HSD_AObjSetFlags(ao, 0x20000000);
    HSD_AObjSetRate(ao, p->star.anim_rate);
}

static inline void playLoopAnims(VcWork* p)
{
    HSD_TObj* tobj;
    s32 i;
    HSD_AObj* ao;
    HSD_JObj* jobj;
    HSD_MObj* mobj;
    VcJoint* part;
    for (i = 0; i < p->data->model->joint_num; i++) {
        part = &p->joints[i];
        jobj = part->jobj;
        if (part->anim_flags.loop) {
            jobj->aobj = p->star.anim_set[VCSTARANIM_LOOP].jobj_aobj[i];
            ao = jobj->aobj;
            playLoopAnim(ao, p);
            p->joints[i].anim_flags.star.charge = 0;
            p->joints[i].anim_flags.star.dash = 0;
            p->joints[i].anim_flags.star.nora = 0;
        }
    }
    for (i = 0; i < p->star.anim_set[VCSTARANIM_LOOP].n_mobj; i++) {
        mobj = p->star.anim_set[VCSTARANIM_LOOP].mobj[i];
        if (mobj != NULL) {
            mobj->aobj = p->star.anim_set[VCSTARANIM_LOOP].mobj_aobj[i];
            playLoopAnim(mobj->aobj, p);
        }
    }
    for (i = 0; i < p->star.anim_set[VCSTARANIM_LOOP].n_tobj; i++) {
        tobj = p->star.anim_set[VCSTARANIM_LOOP].tobj[i];
        if (tobj != NULL) {
            tobj->aobj = p->star.anim_set[VCSTARANIM_LOOP].tobj_aobj[i];
            playLoopAnim(tobj->aobj, p);
        }
    }
}

static inline void initLoopAnimSet(VcWork* p)
{
    VcStarDesc* s;
    s = p->data->star;
    vcAnimSet_Clear(p, &p->star.anim_set[VCSTARANIM_LOOP]);
    if (s->anim[VCSTARANIM_LOOP].figatree != NULL || s->anim[VCSTARANIM_LOOP].matanim != NULL) {
        vcAddJointAnims(p, s->anim[VCSTARANIM_LOOP].figatree, s->anim[VCSTARANIM_LOOP].matanim);
        markLoopJoints(p);
        vcAnimSet_Store(p, &p->star.anim_set[VCSTARANIM_LOOP]);
        HSD_JObjRemoveAnimAll(p->joints[0].jobj);
    }
}

static inline void initChargeAnimSet(VcWork* p)
{
    VcStarDesc* s;
    s32 i;
    VcJoint* part;
    HSD_AObj* x;
    s = p->data->star;
    vcAnimSet_Clear(p, &p->star.anim_set[VCSTARANIM_CHARGE]);
    if (s->anim[VCSTARANIM_CHARGE].figatree != NULL || s->anim[VCSTARANIM_CHARGE].matanim != NULL) {
        vcAddJointAnims(p, s->anim[VCSTARANIM_CHARGE].figatree, s->anim[VCSTARANIM_CHARGE].matanim);
        for (i = 0; i < p->data->model->joint_num; i++) {
            part = &p->joints[i];
            x = part->jobj->aobj;
            if (part->jobj != NULL && x != NULL) {
                p->joints[i].anim_flags.in_anim_set = 1;
            }
        }
        vcAnimSet_Store(p, &p->star.anim_set[VCSTARANIM_CHARGE]);
        HSD_JObjRemoveAnimAll(p->joints[0].jobj);
        p->star.charge_anim_frames = lbAnim_GetFrames(s->anim[VCSTARANIM_CHARGE].figatree);
    } else {
        p->star.charge_anim_frames = 0.0f;
    }
}

static inline void initNoraAnimSet(VcWork* p)
{
    VcStarDesc* s;
    s32 i;
    VcJoint* part;
    HSD_AObj* x;
    s = p->data->star;
    vcAnimSet_Clear(p, &p->star.anim_set[VCSTARANIM_NORA]);
    if (s->anim[VCSTARANIM_NORA].figatree != NULL || s->anim[VCSTARANIM_NORA].matanim != NULL) {
        vcAddJointAnims(p, s->anim[VCSTARANIM_NORA].figatree, s->anim[VCSTARANIM_NORA].matanim);
        for (i = 0; i < p->data->model->joint_num; i++) {
            part = &p->joints[i];
            x = part->jobj->aobj;
            if (part->jobj != NULL && x != NULL) {
                p->joints[i].anim_flags.in_anim_set = 1;
            }
        }
        vcAnimSet_Store(p, &p->star.anim_set[VCSTARANIM_NORA]);
        HSD_JObjRemoveAnimAll(p->joints[0].jobj);
    }
}

static void vcStarInitAnims(VcWork* p)
{
    if (p->machine_kind == 0x11 || p->machine_kind == 0x12) {
        p->no_airflow = 1;
        p->star.var_remap_motion = 1;
        p->star.no_charge_skid_effect = 1;
        p->rider_body = 1;
        if (p->machine_kind == 0x11) {
            p->kirby_body = 1;
        } else {
            p->meta_knight_body = 1;
        }
    } else {
        p->star.var_remap_motion = 0;
        p->star.no_charge_skid_effect = 0;
    }

    initLoopAnimSet(p);

    initChargeAnimSet(p);

    vcStarInitDashAnims(p);

    initNoraAnimSet(p);

    p->star.anim_frame = p->star.anim_rate = 0.0f;
    playLoopAnims(p);
    vcStarInitAirNoise(p);
}

/* [machine_kind]: the init of the star machines with parts of their own (vcStarInit) */
VcStateRow vcStar_StateTable[30] = {
    { VCMOTION_WAIT, 0, { vcStarWaitStop_Anim, vcStarWaitStop_Input, vcStarWaitStop_Phys, vcStarWaitStop_Coll } },
    { VCMOTION_WAIT, 0, { vcStarWaitRun_Anim, vcStarWaitRun_Input, vcStarWaitRun_Phys, vcStarWaitRun_Coll } },
    { VCMOTION_WAIT, 0, { vcStarWaitFly_Anim, vcStarWaitFly_Input, vcStarWaitFly_Phys, vcStarWaitFly_Coll } },
    { -1, 0, { vcStarAdhere_Anim, vcStarAdhere_Input, vcStarAdhere_Phys, vcStarAdhere_Coll } },
    { -1, 0, { vcStarReady_Anim, vcStarReady_Input, vcStarReady_Phys, vcStarReady_Coll } },
    { -1, 0x1000, { vcStarReadyPush_Anim, vcStarReadyPush_Input, vcStarReadyPush_Phys, vcStarReadyPush_Coll } },
    { -1, 0x24, { vcStarRun_Anim, vcStarRun_Input, vcStarRun_Phys, vcStarRun_Coll } },
    { -1, 0x1024, { vcStarRunPush_Anim, vcStarRunPush_Input, vcStarRunPush_Phys, vcStarRunPush_Coll } },
    { VCMOTION_RUNPUSHFORWARD, 0x1024, { vcStarRunPushForward_Anim, vcStarRunPushForward_Input, vcStarRunPushForward_Phys, vcStarRunPushForward_Coll } },
    { -1, 0x25, { vcStarFly_Anim, vcStarFly_Input, vcStarFly_Phys, vcStarFly_Coll } },
    { -1, 0x25, { vcStarFlyPush_Anim, vcStarFlyPush_Input, vcStarFlyPush_Phys, vcStarFlyPush_Coll } },
    { -1, 0x24, { vcStarLanding_Anim, vcStarLanding_Input, vcStarLanding_Phys, vcStarLanding_Coll } },
    { VCMOTION_DROP1, 0x24, { vcStarDrop_Anim, vcStarDrop_Input, vcStarDrop_Phys, vcStarDrop_Coll } },
    { -1, 0x25, { vcStarSuperJump_Anim, vcStarSuperJump_Input, vcStarSuperJump_Phys, vcStarSuperJump_Coll } },
    { -1, 0x2024, { vcStarRailRun_Anim, vcStarRailRun_Input, vcStarRailRun_Phys, vcStarRailRun_Coll } },
    { -1, 0x3024, { vcStarRailRunPush_Anim, vcStarRailRunPush_Input, vcStarRailRunPush_Phys, vcStarRailRunPush_Coll } },
    { VCMOTION_RAILCHANGE, 0x2024, { vcStarRailChange_Anim, vcStarRailChange_Input, vcStarRailChange_Phys, vcStarRailChange_Coll } },
    { -1, 0x26, { vcStarGondola_Anim, vcStarGondola_Input, vcStarGondola_Phys, vcStarGondola_Coll } },
    { -1, 0x27, { vcStarCannon_Anim, vcStarCannon_Input, vcStarCannon_Phys, vcStarCannon_Coll } },
    { VCMOTION_FALLDEATH, 0, { vcStarFallDeath_Anim, vcStarFallDeath_Input, vcStarFallDeath_Phys, vcStarFallDeath_Coll } },
    { VCMOTION_REBIRTH, 0, { vcStarRebirth_Anim, vcStarRebirth_Input, vcStarRebirth_Phys, vcStarRebirth_Coll } },
    { VCMOTION_BREAKDOWN, 0x24, { vcStarBreakDown_Anim, vcStarBreakDown_Input, vcStarBreakDown_Phys, vcStarBreakDown_Coll } },
    { 0, 0, { 0, 0, 0, 0 } },
    { 0, 0, { 0, 0, 0, 0 } },
    { 0, 0, { 0, 0, 0, 0 } },
    { 0, 0, { 0, 0, 0, 0 } },
    { 0, 0, { 0, 0, 0, 0 } },
    { 0, 0, { 0, 0, 0, 0 } },
    { 0, 0, { 0, 0, 0, 0 } },
    { 0, 0, { 0, 0, 0, 0 } },
};

/* the archives of the star family, by kind */
VcArchive var_vcStarFiles[19] = {
    { "VcStarNormal.dat", "vcDataStarNormal" },
    { "VcStarLight.dat", "vcDataStarLight" },
    { "VcStarWing.dat", "vcDataStarWing" },
    { "VcStarDevil.dat", "vcDataStarDevil" },
    { "VcStarHydra.dat", "vcDataStarHydra" },
    { "VcStarHeavy.dat", "vcDataStarHeavy" },
    { "VcStarSlick.dat", "vcDataStarSlick" },
    { "VcStarFormula.dat", "vcDataStarFormula" },
    { "VcStarDragoon.dat", "vcDataStarDragoon" },
    { "VcStarWagon.dat", "vcDataStarWagon" },
    { "VcStarRocket.dat", "vcDataStarRocket" },
    { "VcStarRuins.dat", "vcDataStarRuins" },
    { "VcStarTurbo.dat", "vcDataStarTurbo" },
    { "VcStarJet.dat", "vcDataStarJet" },
    { "VcStarFlight.dat", "vcDataStarFlight" },
    { "VcStarFree.dat", "vcDataStarFree" },
    { "VcStarHandle.dat", "vcDataStarHandle" },
    { "VcWingKirby.dat", "vcDataWingKirby" },
    { "VcWingMetaKnight.dat", "vcDataWingMetaKnight" },
};

void (*var_vcStarKindInitFuncs[19])(VcWork*) = {
    NULL,
    NULL,
    NULL,
    NULL,
    vcStarHydraInit,
    NULL,
    NULL,
    vcStarFormulaInit,
    NULL,
    vcStarWagonInit,
    NULL,
    NULL,
    vcStarTurboInit,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
};

static void vcStarInit(VcWork* p) {
    Vec3 d;
    f32 s = p->attr->star.lift_ceiling;
    vcRequestDisplayGroup(p, 0, 0);
    p->lift_accum = s;
    p->lift_max = s;
    p->ground_grip = p->param.ground_grip;
    p->air_grip = p->param.air_grip;
    p->star.rumble_on = 0;
    p->star.air_noise_level = 0.0f;
    p->star.engine_silent = 0;
    p->star.charge_anim_level = 0.0f;
    p->star.prev_charge = 0.0f;
    p->star.anim_rate = 0.0f;
    p->star.anim_frame = 0.0f;
    p->star.anim_phase_frame = 0.0f;
    p->star.emit_timer1 = 0.0f;
    p->star.emit_timer2 = 0.0f;
    p->star.body_effects[0] = 0;
    p->star.body_effects[1] = 0;
    p->star.body_effects[2] = 0;
    p->star.body_effects[3] = 0;
    p->star.body_effects[4] = 0;
    p->star.body_effects[5] = 0;
    p->star.boost_handle[0][0] = 0;
    p->star.boost_handle[0][1] = 0;
    p->star.boost_handle[0][2] = 0;
    p->star.boost_handle[1][0] = 0;
    p->star.boost_handle[1][1] = 0;
    p->star.boost_handle[1][2] = 0;
    p->star.boost_handle[2][0] = 0;
    p->star.boost_handle[2][1] = 0;
    p->star.boost_handle[2][2] = 0;
    p->star.charge_anim_on = 0;
    p->star.anim_phase = 0;
    p->star.anim_paused = 0;
    p->star.ceiling_hit = 0;
    if (p->snap_to_ground && gmGetMapDebug() == 0) {
        vcProbeGround(p, 5.0f);
        d.x = p->up.x * s;
        d.y = p->up.y * s;
        d.z = p->up.z * s;
        p->pos.x = p->probe_pos.x + d.x;
        p->pos.y = p->probe_pos.y + d.y;
        p->pos.z = p->probe_pos.z + d.z;
        vcForceGrounded(p);
    } else {
        p->probe_tri = -1;
        vcForceAirborne(p);
    }
    vcStarUpdateCamDir(p);
    if (var_vcStarKindInitFuncs[p->machine_kind] != NULL) {
        var_vcStarKindInitFuncs[p->machine_kind](p);
    }
}

static void vcStarClearThrustSum(VcWork* d) {
    d->star.var_thrust_sum = 0.0f;
}

static void fn_vcStarPostcreate(struct VcWork* p)
{
}

static void vcCopyCommonAttributes(VcWork* d) {
    *(VcKindStarAttr*)d->attr = *stc_vcDataKind[d->kind]->attr.star;
    *(VcDataStarAttr*)&d->attr->star.lift_ceiling = *d->data->attr.star;
    d->sound = stc_vcDataKind[d->kind]->sound;
    d->patch = stc_vcDataKind[d->kind]->patch;
    d->var_city_slip_scale = stc_vcDataKind[d->kind]->var_city_slip_scale;
}

void vcApplyStarStatScaling(VcWork* p) {
    VcStarPatch* pt;
    VcStarPatchLv2* lv2;
    VcStarPatchLv3* lv3;
    VcStarPatchLv4* lv4;
    VcStarPatchLv0* lv0;
    VcStarPatchLv5* lv5;
    VcStarPatchLv6* lv6;
    VcStarPatchLv7* lv7;
    f32 s;
    f32 r;

    pt = p->patch.star;
    s = vcGetPatchStatLevel(p, 1);
    vcMulStatScale(&p->attr->star.ground_accel, pt->lv1.ground_accel, s);
    vcMulStatScale(&p->attr->star.slip_accel_scale, pt->lv1.slip_accel_scale, s);
    p->param.slope_speed_up *= vcStatScale(pt->lv1.slope_speed_up, s);
    p->param.top_speed_ground *= vcStatScale(pt->lv1.top_speed_ground, s);
    p->param.boost_gain_any *= vcStatScale(pt->lv1.boost_gain_any, s);
    p->param.boost_gain_sliding *= vcStatScale(pt->lv1.boost_gain_sliding, s);
    vcMulStatScale(&p->attr->star.pitch_max_up, pt->lv1.pitch_max_up, s);
    p->param.takeoff_speed *= vcStatScale(pt->lv1.takeoff_speed, s);
    vcMulStatScale(&p->attr->star.air_accel, pt->lv1.air_accel, s);
    p->param.rail_climb_scale *= vcStatScale(pt->lv1.rail_climb_scale, s);
    r = vcStatScale(pt->lv1.friction, s);
    p->attr->star.friction[0] *= r;
    p->attr->star.friction[1] *= r;
    p->attr->star.friction[2] *= r;
    p->attr->star.friction[3] *= r;
    p->attr->star.friction[4] *= r;
    vcMulStatScale(&p->attr->star.friction_slip_scale, pt->lv1.friction_slip_scale, s);
    lv2 = &p->patch.star->lv2;
    s = vcGetPatchStatLevel(p, 2);
    vcMulStatScale(&p->attr->star.ground_accel, lv2->ground_accel, s);
    p->param.top_speed_ground *= vcStatScale(lv2->top_speed_ground[p->machine_kind], s);
    p->param.top_speed_air *= vcStatScale(lv2->top_speed_air[p->machine_kind], s);
    vcMulStatScale(&p->attr->star.air_impulse, lv2->air_impulse, s);
    vcMulStatScale(&p->attr->star.air_accel, lv2->air_accel, s);
    p->param.rail_speed_scale *= vcStatScale(lv2->rail_speed_scale, s);
    r = vcStatScale(lv2->friction, s);
    p->attr->star.friction[0] *= r;
    p->attr->star.friction[1] *= r;
    p->attr->star.friction[2] *= r;
    p->attr->star.friction[3] *= r;
    p->attr->star.friction[4] *= r;
    vcMulStatScale(&p->attr->star.friction_slip_scale, lv2->friction_slip_scale, s);
    lv3 = &p->patch.star->lv3;
    s = vcGetPatchStatLevel(p, 3);
    vcMulStatScale(&p->attr->star.air_turn_lo, lv3->air_turn_lo, s);
    vcMulStatScale(&p->attr->star.air_turn_hi, lv3->air_turn_hi, s);
    vcMulStatScale(&p->attr->star.ground_turn_slow, lv3->ground_turn_slow, s);
    vcMulStatScale(&p->attr->star.ground_turn_lo, lv3->ground_turn_lo, s);
    vcMulStatScale(&p->attr->star.ground_turn_hi, lv3->ground_turn_hi, s);
    p->param.roll_speed *= vcStatScale(lv3->roll_speed, s);
    p->param.roll_amount *= vcStatScale(lv3->roll_amount, s);
    p->param.roll_turn *= vcStatScale(lv3->roll_turn, s);
    p->param.glide_up_speed *= vcStatScale(lv3->glide_up_speed, s);
    p->param.glide_down_speed *= vcStatScale(lv3->glide_down_speed, s);
    vcMulStatScale(&p->attr->star.contact_accel_slip, lv3->contact_accel_slip, s);
    vcMulStatScale(&p->attr->star.friction_slip_scale, lv3->friction_slip_scale, s);
    vcMulStatScale(&p->attr->star.x114, lv3->x60, s);
    lv4 = &p->patch.star->lv4;
    s = vcGetPatchStatLevel(p, 4);
    p->param.charge_full_duration *= vcStatScale(lv4->charge_full_duration, s);
    p->param.charge_cooldown_duration *= vcStatScale(lv4->charge_cooldown_duration, s);
    p->param.charge_rate *= vcStatScale(lv4->charge_rate, s);
    p->param.charge_rate_turning *= vcStatScale(lv4->charge_rate_turning, s);
    r = vcStatScale(lv4->friction, s);
    p->attr->star.friction[0] *= r;
    p->attr->star.friction[1] *= r;
    p->attr->star.friction[2] *= r;
    p->attr->star.friction[3] *= r;
    p->attr->star.friction[4] *= r;
    lv0 = &p->patch.star->lv0;
    s = vcGetPatchStatLevel(p, 0);
    p->param.knockback_decay *= vcStatScale(lv0->knockback_decay, s);
    p->param.damage_brake *= vcStatScale(lv0->damage_brake, s);
    p->param.headon_damage *= vcStatScale(lv0->headon_damage, s);
    p->param.defense *= vcStatScale(lv0->defense, s);
    vcMulStatScale(&p->attr->star.ground_accel, lv0->ground_accel, s);
    p->param.top_speed_ground *= vcStatScale(lv0->top_speed_ground, s);
    vcMulStatScale(&p->attr->star.air_turn_lo, lv0->air_turn_lo, s);
    vcMulStatScale(&p->attr->star.air_turn_hi, lv0->air_turn_hi, s);
    vcMulStatScale(&p->attr->star.ground_turn_slow, lv0->ground_turn_slow, s);
    p->param.slope_speed_up *= vcStatScale(lv0->slope_speed_up, s);
    p->param.slope_speed_down *= vcStatScale(lv0->slope_speed_down, s);
    vcMulStatScale(&p->attr->star.air_side_brake, lv0->air_side_brake, s);
    p->param.ground_grip *= vcStatScale(lv0->ground_grip, s);
    vcMulStatScale(&p->attr->star.push_sink, lv0->push_sink, s);
    vcMulStatScale(&p->attr->star.lift_rise, lv0->lift_rise, s);
    r = vcStatScale(lv0->friction, s);
    p->attr->star.friction[0] *= r;
    p->attr->star.friction[1] *= r;
    p->attr->star.friction[2] *= r;
    p->attr->star.friction[3] *= r;
    p->attr->star.friction[4] *= r;
    vcMulStatScale(&p->attr->star.friction_slip_scale, lv0->friction_slip_scale, s);
    p->param.roll_amount *= vcStatScale(lv0->roll_amount, s);
    p->param.roll_speed *= vcStatScale(lv0->roll_speed, s);
    p->param.roll_turn *= vcStatScale(lv0->roll_turn, s);
    p->param.roll_return_speed *= vcStatScale(lv0->roll_return_speed, s);
    p->param.glide_up_speed *= vcStatScale(lv0->glide_up_speed, s);
    p->param.glide_down_speed *= vcStatScale(lv0->glide_down_speed, s);
    vcMulStatScale(&p->attr->star.air_accel, lv0->air_accel, s);
    vcMulStatScale(&p->attr->star.air_accel_fwd, lv0->air_accel_fwd, s);
    vcMulStatScale(&p->attr->star.air_accel_back, lv0->air_accel_back, s);
    p->param.air_grip *= vcStatScale(lv0->air_grip, s);
    vcMulStatScale(&p->attr->star.fly_push_sink, lv0->fly_push_sink, s);
    vcMulStatScale(&p->attr->star.air_skid_angle, lv0->air_skid_angle, s);
    p->param.slope_turn_rate *= vcStatScale(lv0->slope_turn_rate, s);
    p->param.rail_climb_scale *= vcStatScale(lv0->rail_climb_scale, s);
    p->param.rail_descent_scale *= vcStatScale(lv0->rail_descent_scale, s);
    p->param.weight *= vcStatScale(lv0->weight, s);
    p->param.boost_gain_any *= vcStatScale(lv0->boost_gain_any, s);
    lv5 = &p->patch.star->lv5;
    s = vcGetPatchStatLevel(p, 5);
    p->param.weight *= vcStatScale(lv5->weight, s);
    p->param.knockback_decay *= vcStatScale(lv5->knockback_decay, s);
    p->param.damage_brake *= vcStatScale(lv5->damage_brake, s);
    p->param.headon_damage *= vcStatScale(lv5->headon_damage, s);
    p->param.defense *= vcStatScale(lv5->defense, s);
    p->param.slope_speed_up *= vcStatScale(lv5->slope_speed_up, s);
    p->param.slope_speed_down *= vcStatScale(lv5->slope_speed_down, s);
    p->param.ground_grip *= vcStatScale(lv5->ground_grip, s);
    vcMulStatScale(&p->attr->star.push_sink, lv5->push_sink, s);
    vcMulStatScale(&p->attr->star.lift_rise, lv5->lift_rise, s);
    r = vcStatScale(lv5->friction, s);
    p->attr->star.friction[0] *= r;
    p->attr->star.friction[1] *= r;
    p->attr->star.friction[2] *= r;
    p->attr->star.friction[3] *= r;
    p->attr->star.friction[4] *= r;
    vcMulStatScale(&p->attr->star.ground_turn_lo, lv5->ground_turn_lo, s);
    vcMulStatScale(&p->attr->star.ground_turn_hi, lv5->ground_turn_hi, s);
    p->param.takeoff_speed *= vcStatScale(lv5->takeoff_speed, s);
    p->param.roll_speed *= vcStatScale(lv5->roll_speed, s);
    p->param.glide_up_speed *= vcStatScale(lv5->glide_up_speed, s);
    p->param.glide_down_speed *= vcStatScale(lv5->glide_down_speed, s);
    vcMulStatScale(&p->attr->star.air_accel, lv5->air_accel, s);
    vcMulStatScale(&p->attr->star.air_accel_fwd, lv5->air_accel_fwd, s);
    vcMulStatScale(&p->attr->star.air_accel_back, lv5->air_accel_back, s);
    vcMulStatScale(&p->attr->star.fly_push_sink, lv5->fly_push_sink, s);
    p->param.land_slope_scale *= vcStatScale(lv5->land_slope_scale, s);
    p->param.drop_speed1 *= vcStatScale(lv5->drop_speed1, s);
    p->param.drop_speed2 *= vcStatScale(lv5->drop_speed2, s);
    p->param.drop_bounce *= vcStatScale(lv5->drop_bounce, s);
    p->param.slope_turn_rate *= vcStatScale(lv5->slope_turn_rate, s);
    p->param.rail_climb_scale *= vcStatScale(lv5->rail_climb_scale, s);
    p->param.rail_descent_scale *= vcStatScale(lv5->rail_descent_scale, s);
    vcMulStatScale(&p->attr->star.lift_ceiling, lv5->lift_ceiling, s);
    lv6 = &p->patch.star->lv6;
    s = vcGetPatchStatLevel(p, 6);
    p->param.offense *= vcStatScale(lv6->offense, s);
    p->param.headon_scale *= vcStatScale(lv6->headon_scale, s);
    lv7 = &p->patch.star->lv7;
    s = vcGetPatchStatLevel(p, 7);
    p->param.weight *= vcStatScale(lv7->weight, s);
    p->param.knockback_decay *= vcStatScale(lv7->knockback_decay, s);
    p->param.damage_brake *= vcStatScale(lv7->damage_brake, s);
    p->param.defense *= vcStatScale(lv7->defense, s);
    if (!p->kirby_body) {
        p->param.hp_max *= vcGetPatchStatScale(p, 8);
    }
    lv0 = &p->patch.star->lv0;
    s = vcGetPatchStatLevel(p, 0);
    vcAddStatOffset(&p->attr->star.air_impulse, lv0->air_impulse[p->machine_kind], s);
    vcAddStatOffset(&p->attr->star.air_recover_len, lv0->air_recover_len[p->machine_kind], s);
    lv5 = &p->patch.star->lv5;
    s = vcGetPatchStatLevel(p, 5);
    p->param.air_grip += vcStatOffset(lv5->air_grip, s);
    if (p->param.air_grip < 0.0f) {
        p->param.air_grip = 0.0f;
    }
    vcAddStatOffset(&p->attr->star.air_impulse, lv5->air_impulse[p->machine_kind], s);
    if (p->attr->star.air_impulse < 0.0f) {
        p->attr->star.air_impulse = 0.0f;
    }
    vcAddStatOffset(&p->attr->star.air_recover_len, lv5->air_recover_len[p->machine_kind], s);
    if (p->attr->star.air_recover_len < 0.0f) {
        p->attr->star.air_recover_len = 0.0f;
    }
}

static void vcAdjustAttributesStar(VcWork* d) {
    vcApplyStarStatScaling((void*)(d));
    if (gmIsInCity()) {
        d->attr->star.friction_slip_scale = d->attr->star.friction_slip_scale * *((f32*)d->var_city_slip_scale);
    }
    vcStarSetThrust(d);
}

static void vcStarFree(VcWork* d) {
    vcStarStopRumble(d);
    vcAnimSet_Remove(d, &d->star.anim_set[VCSTARANIM_LOOP]);
    vcAnimSet_Remove(d, &d->star.anim_set[VCSTARANIM_CHARGE]);
    vcAnimSet_Remove(d, &d->star.anim_set[VCSTARANIM_START]);
    vcAnimSet_Remove(d, &d->star.anim_set[VCSTARANIM_DASH]);
    vcAnimSet_Remove(d, &d->star.anim_set[VCSTARANIM_END]);
    vcAnimSet_Remove(d, &d->star.anim_set[VCSTARANIM_NORA]);
}

static void vcStarOnStateChange(VcWork* d) {
    d->star.engine_silent = 0;
}

static void vcStarUpdateSpeed(VcWork* d) {
    d->speed = PSVECMag(&d->vel);
    d->star.air_noise_level = 0.0f;
}

static inline void lerpVec(Vec3* out, Vec3* a, Vec3* b, f32 t) {
    vecScale(out, b, 1.0f - t);
    out->x = a->x * t + out->x;
    out->y = a->y * t + out->y;
    out->z = a->z * t + out->z;
}

void vcStarUpdateCamDir(VcWork* p)
{
    if (p->ground_or_air == 0) {
        p->cam_front = p->forward;
        p->cam_up = p->up;
    } else {
        Vec3 v;
        f32 len;
        f32 t = lbvector_AngleBetweenUnit(&p->up, &p->base_forward) / 1.5707963267948966 - 1.0;
        t = fabs(t);
        if (t > 1.0f) {
            t = 1.0f;
        }
        lerpVec(&v, &p->forward, &p->base_forward, t);
        len = PSVECMag(&v);
        if (len < 0.00001f) {
            p->cam_front = p->forward;
        } else {
            vecScale(&p->cam_front, &v, 1.0f / len);
        }
        p->cam_up = p->base_up;
    }
}

/* E68 (1.0f) is anonymous: mwcc's own literal pool entry, first used by
   vcStarUpdateCamDir above, lands at .sdata2+0x20 between E60 and E6C. */

void vcStarReqLoopAnim(VcWork* p, f32 f) {
    s32 i;
    VcJoint* part;
    HSD_JObj* j;

    for (i = 0; i < p->data->model->joint_num; i++) {
        part = &p->joints[i];
        if (part->anim_flags.loop) {
            j = part->jobj;
            HSD_AObjReqAnim(j->aobj, f);
            JObj_Anim(j);
        }
    }
    for (i = 0; i < p->star.anim_set[VCSTARANIM_LOOP].n_mobj; i++) {
        if (p->star.anim_set[VCSTARANIM_LOOP].mobj[i] != NULL && p->star.anim_set[VCSTARANIM_LOOP].mobj_aobj[i] != NULL) {
            if (p->star.charge_anim_on && p->star.anim_set[VCSTARANIM_CHARGE].mobj_aobj[i] != NULL) {
                continue;
            }
            if (p->star.anim_phase && p->star.anim_set[VCSTARANIM_DASH].mobj_aobj[i] != NULL) {
                continue;
            }
            HSD_AObjReqAnim(p->star.anim_set[VCSTARANIM_LOOP].mobj[i]->aobj, f);
            MObj_Anim(p->star.anim_set[VCSTARANIM_LOOP].mobj[i]);
        }
    }
    for (i = 0; i < p->star.anim_set[VCSTARANIM_LOOP].n_tobj; i++) {
        if (p->star.anim_set[VCSTARANIM_LOOP].tobj[i] != NULL && p->star.anim_set[VCSTARANIM_LOOP].tobj_aobj[i] != NULL) {
            if (p->star.charge_anim_on && p->star.anim_set[VCSTARANIM_CHARGE].tobj_aobj[i] != NULL) {
                continue;
            }
            if (p->star.anim_phase && p->star.anim_set[VCSTARANIM_DASH].tobj_aobj[i] != NULL) {
                continue;
            }
            HSD_AObjReqAnim(p->star.anim_set[VCSTARANIM_LOOP].tobj[i]->aobj, f);
            HSD_TObjAnim(p->star.anim_set[VCSTARANIM_LOOP].tobj[i]);
        }
    }
}

void vcStarUpdateLoopAnim(VcWork* p) {
    s32 i;
    VcJoint* part;
    HSD_JObj* j;

    for (i = 0; i < p->data->model->joint_num; i++) {
        part = &p->joints[i];
        if (part->anim_flags.loop) {
            j = part->jobj;
            HSD_AObjSetRate(j->aobj, p->star.anim_rate);
            JObj_Anim(j);
        }
    }
    for (i = 0; i < p->star.anim_set[VCSTARANIM_LOOP].n_mobj; i++) {
        if (p->star.anim_set[VCSTARANIM_LOOP].mobj[i] != NULL && p->star.anim_set[VCSTARANIM_LOOP].mobj_aobj[i] != NULL) {
            if (p->star.charge_anim_on && p->star.anim_set[VCSTARANIM_CHARGE].mobj_aobj[i] != NULL) {
                continue;
            }
            if (p->star.anim_phase && p->star.anim_set[VCSTARANIM_DASH].mobj_aobj[i] != NULL) {
                continue;
            }
            HSD_AObjSetRate(p->star.anim_set[VCSTARANIM_LOOP].mobj[i]->aobj, p->star.anim_rate);
            MObj_Anim(p->star.anim_set[VCSTARANIM_LOOP].mobj[i]);
        }
    }
    for (i = 0; i < p->star.anim_set[VCSTARANIM_LOOP].n_tobj; i++) {
        if (p->star.anim_set[VCSTARANIM_LOOP].tobj[i] != NULL && p->star.anim_set[VCSTARANIM_LOOP].tobj_aobj[i] != NULL) {
            if (p->star.charge_anim_on && p->star.anim_set[VCSTARANIM_CHARGE].tobj_aobj[i] != NULL) {
                continue;
            }
            if (p->star.anim_phase && p->star.anim_set[VCSTARANIM_DASH].tobj_aobj[i] != NULL) {
                continue;
            }
            HSD_AObjSetRate(p->star.anim_set[VCSTARANIM_LOOP].tobj[i]->aobj, p->star.anim_rate);
            HSD_TObjAnim(p->star.anim_set[VCSTARANIM_LOOP].tobj[i]);
        }
    }
}

void vcStarReqChargeAnim(VcWork* p, f32 f) {
    s32 i;
    for (i = 0; i < p->data->model->joint_num; i++) {
        VcJoint* joint = &p->joints[i];
        if (joint->anim_flags.star.charge) {
            HSD_JObj* j = joint->jobj;
            HSD_AObjReqAnim(j->aobj, f);
            JObj_Anim(j);
        }
    }
    for (i = 0; i < p->star.anim_set[VCSTARANIM_CHARGE].n_mobj; i++) {
        if (p->star.anim_set[VCSTARANIM_CHARGE].mobj[i] != NULL && p->star.anim_set[VCSTARANIM_CHARGE].mobj_aobj[i] != NULL &&
            (!p->star.anim_phase || p->star.anim_set[VCSTARANIM_DASH].mobj_aobj[i] == NULL) &&
            (p->star.charge_anim_on || p->star.anim_set[VCSTARANIM_LOOP].mobj_aobj[i] == NULL)) {
            HSD_AObjReqAnim(p->star.anim_set[VCSTARANIM_CHARGE].mobj[i]->aobj, f);
            MObj_Anim(p->star.anim_set[VCSTARANIM_CHARGE].mobj[i]);
        }
    }
    for (i = 0; i < p->star.anim_set[VCSTARANIM_CHARGE].n_tobj; i++) {
        if (p->star.anim_set[VCSTARANIM_CHARGE].tobj[i] != NULL && p->star.anim_set[VCSTARANIM_CHARGE].tobj_aobj[i] != NULL &&
            (!p->star.anim_phase || p->star.anim_set[VCSTARANIM_DASH].tobj_aobj[i] == NULL) &&
            (p->star.charge_anim_on || p->star.anim_set[VCSTARANIM_LOOP].tobj_aobj[i] == NULL)) {
            HSD_AObjReqAnim(p->star.anim_set[VCSTARANIM_CHARGE].tobj[i]->aobj, f);
            HSD_TObjAnim(p->star.anim_set[VCSTARANIM_CHARGE].tobj[i]);
        }
    }
}

void vcStarUpdateChargeAnim(VcWork* o) {
    f32 v;
    f32 sp;
    f32 s;
    f32 c;
    f32 m;
    f32 d;
    if (o->engine_off) {
        return;
    }
    v = o->charge_value;
    if (!o->star.charge_anim_on && v) {
        o->star.charge_anim_on = 1;
        vcStarStartChargeAnim(o);
    }
    if (1.0f == v && o->star.charge_anim_level >= 1.0f) {
        o->star.charge_anim_level += 0.01f;
        if (100.0f * o->star.charge_anim_level > o->star.charge_anim_frames) {
            o->star.charge_anim_level = 1.0f;
        }
    } else {
        if (o->charge_cooldown_timer != 0) {
            sp = 0.0f;
        } else {
            sp = o->attr->star.star_rate_decay;
        }
        if (sp && v < o->star.prev_charge) {
            o->star.charge_anim_level = o->star.charge_anim_level - sp;
            if (o->star.charge_anim_level < 0.0f) {
                o->star.charge_anim_level = 0.0f;
            }
        } else {
            c = o->star.charge_anim_level;
            d = v - c;
            m = o->attr->star.star_rate_step;
            if (d > m) {
                o->star.charge_anim_level = c + m;
            } else if (d < -m) {
                o->star.charge_anim_level = c - m;
            } else {
                o->star.charge_anim_level = v;
            }
        }
    }
    s = 100.0f * o->star.charge_anim_level;
    o->star.prev_charge = v;
    vcStarReqChargeAnim(o, s);
    if (o->star.charge_anim_on && !s) {
        o->star.charge_anim_on = 0;
        vcStarStopChargeAnim(o);
    }
}

void vcStarReqDashAnim(VcWork* p, f32 f) {
    s32 i;
    for (i = 0; i < p->data->model->joint_num; i++) {
        VcJoint* joint = &p->joints[i];
        if (joint->anim_flags.star.dash) {
            HSD_JObj* j = joint->jobj;
            HSD_AObjReqAnim(j->aobj, f);
            JObj_Anim(j);
        }
    }
    for (i = 0; i < p->star.anim_set[VCSTARANIM_DASH].n_mobj; i++) {
        if (p->star.anim_set[VCSTARANIM_DASH].mobj[i] != NULL && p->star.anim_set[VCSTARANIM_DASH].mobj_aobj[i] != NULL &&
            (p->star.anim_phase || (p->star.anim_set[VCSTARANIM_LOOP].mobj_aobj[i] == NULL && p->star.anim_set[VCSTARANIM_CHARGE].mobj_aobj[i] == NULL))) {
            HSD_AObjReqAnim(p->star.anim_set[VCSTARANIM_DASH].mobj[i]->aobj, f);
            MObj_Anim(p->star.anim_set[VCSTARANIM_DASH].mobj[i]);
        }
    }
    for (i = 0; i < p->star.anim_set[VCSTARANIM_DASH].n_tobj; i++) {
        if (p->star.anim_set[VCSTARANIM_DASH].tobj[i] != NULL && p->star.anim_set[VCSTARANIM_DASH].tobj_aobj[i] != NULL &&
            (p->star.anim_phase || (p->star.anim_set[VCSTARANIM_LOOP].tobj_aobj[i] == NULL && p->star.anim_set[VCSTARANIM_CHARGE].tobj_aobj[i] == NULL))) {
            HSD_AObjReqAnim(p->star.anim_set[VCSTARANIM_DASH].tobj[i]->aobj, f);
            HSD_TObjAnim(p->star.anim_set[VCSTARANIM_DASH].tobj[i]);
        }
    }
}

static inline void resetNoraAnims(VcWork* o) {
    s32 i;

            for (i = 0; i < o->data->model->joint_num; i++) {
                VcJoint* p = &o->joints[i];
                if (p->anim_flags.star.nora) {
                    HSD_JObj* j = p->jobj;
                    HSD_AObjReqAnim(j->aobj, 0.0f);
                    JObj_Anim(j);
                }
            }
            for (i = 0; i < o->star.anim_set[VCSTARANIM_NORA].n_mobj; i++) {
                if (o->star.anim_set[VCSTARANIM_NORA].mobj[i] != NULL && o->star.anim_set[VCSTARANIM_NORA].mobj_aobj[i] != NULL) {
                    HSD_AObjReqAnim(o->star.anim_set[VCSTARANIM_NORA].mobj[i]->aobj, 0.0f);
                    MObj_Anim(o->star.anim_set[VCSTARANIM_NORA].mobj[i]);
                }
            }
            for (i = 0; i < o->star.anim_set[VCSTARANIM_NORA].n_tobj; i++) {
                if (o->star.anim_set[VCSTARANIM_NORA].tobj[i] != NULL && o->star.anim_set[VCSTARANIM_NORA].tobj_aobj[i] != NULL) {
                    HSD_AObjReqAnim(o->star.anim_set[VCSTARANIM_NORA].tobj[i]->aobj, 0.0f);
                    HSD_TObjAnim(o->star.anim_set[VCSTARANIM_NORA].tobj[i]);
                }
            }
}

static inline void restartLoopAnims(VcWork* o) {
    s32 i;

        for (i = 0; i < o->data->model->joint_num; i++) {
            VcJoint* p = &o->joints[i];
            HSD_JObj* j = p->jobj;
            if (p->anim_flags.loop) {
                j->aobj = o->star.anim_set[VCSTARANIM_LOOP].jobj_aobj[i];
                playLoopAnim(j->aobj, o);
                o->joints[i].anim_flags.star.charge = 0;
                o->joints[i].anim_flags.star.dash = 0;
                o->joints[i].anim_flags.star.nora = 0;
            }
        }
        for (i = 0; i < o->star.anim_set[VCSTARANIM_LOOP].n_mobj; i++) {
            HSD_MObj* m = o->star.anim_set[VCSTARANIM_LOOP].mobj[i];
            if (m != NULL) {
                m->aobj = o->star.anim_set[VCSTARANIM_LOOP].mobj_aobj[i];
                playLoopAnim(m->aobj, o);
            }
        }
        for (i = 0; i < o->star.anim_set[VCSTARANIM_LOOP].n_tobj; i++) {
            HSD_TObj* t = o->star.anim_set[VCSTARANIM_LOOP].tobj[i];
            if (t != NULL) {
                t->aobj = o->star.anim_set[VCSTARANIM_LOOP].tobj_aobj[i];
                playLoopAnim(t->aobj, o);
            }
        }
}

void vcStarUpdateAnimPause(VcWork* p) {
    if (p->engine_off) {
        if (!p->star.anim_paused) {
            resetNoraAnims(p);
            p->star.anim_paused = 1;
        }
    } else if (p->star.anim_paused) {
        p->star.anim_paused = 0;
        p->star.anim_frame = p->star.anim_rate = 0.0f;
        restartLoopAnims(p);
    }
}

static void vcStarAnimThink(VcWork* o) {
    VcAttr* d;
    f32 len;
    f32 lo;
    f32 b;
    f32 a;
    f32 max;
    f32 t;
    f32 v;
    f32 n;
    VcCommonParam* p;
    if (!o->engine_off) {
        len = PSVECMag(&o->vel);
        d = o->attr;
        max = o->top_speed_current;
        lo = d->star.anim_rate_speed;
        a = len - lo;
        b = max - lo;
        if (a > 0.00001f && b > 0.00001f) {
            t = a / max * (d->star.star_rate_map - d->star.anim_rate_min) + d->star.anim_rate_min;
            if (t > d->star.anim_rate_max) {
                t = d->star.anim_rate_max;
            }
        } else {
            t = d->star.anim_rate_min;
        }
        v = t - o->star.anim_rate;
        p = stc_vcCommonParam;
        if (v > p->anim_rate_up_max) {
            v = p->anim_rate_up_max;
        } else {
            n = -p->anim_rate_down_max;
            if (v < n) {
                v = n;
            }
        }
        o->star.anim_rate += v;
        o->star.anim_frame += o->star.anim_rate;
        vcStarUpdateLoopAnim(o);
    }
    vcStarUpdateAnimPause(o);
}

static void vcStarEnvCollThink(struct VcWork* p)
{
}

static inline void destroyBodyEffect(VcWork* o, s32 i) {
    if (o->star.body_effects[i] != 0) {
        efDestroyByKey(o->star.body_effects[i]);
        o->star.body_effects[i] = 0;
    }
}

static inline void createBodyEffect(VcWork* o, VcStarDesc* info, s32 i, s32* idp, s32 k) {
    if (o->star.body_effects[i] == 0) {
        s32 idx = info->effect_joint[k];
        s32 id = *idp;
        u64 r = 0;
        if (idx != -1) {
            r = efRequest(o->gobj, id, o->ef_group[0], 0xCD, o->joints[idx].jobj);
        }
        o->star.body_effects[i] = r;
    }
}

void vcStarUpdateBodyEffects(VcWork* o) {
    s32 off = 0;
    VcStarDesc* info = o->data->star;
    if (o->engine_off || o->stopped) {
        off = 1;
    } else if (o->boost_effect_on) {
        if (info->effect_off & 4) {
            off = 1;
        }
    } else if (o->charge_applied && o->charging) {
        if (info->effect_off & 2) {
            off = 1;
        }
    } else if (info->effect_off & 1) {
        off = 1;
    }
    if (off) {
        destroyBodyEffect(o, 0);
        destroyBodyEffect(o, 1);
        destroyBodyEffect(o, 2);
        destroyBodyEffect(o, 3);
        destroyBodyEffect(o, 4);
        destroyBodyEffect(o, 5);
    } else {
        if (info->effect1 != -1) {
            createBodyEffect(o, info, 0, &info->effect1, 0);
            createBodyEffect(o, info, 1, &info->effect1, 1);
            createBodyEffect(o, info, 2, &info->effect1, 2);
        }
        if (info->effect2 != -1) {
            createBodyEffect(o, info, 3, &info->effect2, 0);
            createBodyEffect(o, info, 4, &info->effect2, 1);
            createBodyEffect(o, info, 5, &info->effect2, 2);
        }
    }
}

static inline void emitJointEffect(VcWork* o, VcStarDesc* info, s32* idp, s32 k) {
    s32 idx = info->effect_joint[k];
    s32 id = *idp;
    if (idx != -1) {
        efRequest(o->gobj, id, o->ef_group[0], 0xCD, o->joints[idx].jobj);
    }
}

void vcStarEmitEffects(VcWork* o) {
    VcStarDesc* info;
    u8 hit;
    f32 a;
    f32 b;
    hit = 0;
    info = o->data->star;
    if (o->engine_off || o->stopped) {
        return;
    }
    o->star.emit_timer1 += 1.0f;
    o->star.emit_timer2 += 1.0f;
    if (o->boost_effect_on) {
        a = info->emit_interval1[2];
        b = info->emit_interval2[2];
    } else if (o->charge_applied && o->charging) {
        a = info->emit_interval1[1];
        b = info->emit_interval2[1];
    } else {
        a = info->emit_interval1[0];
        b = info->emit_interval2[0];
    }
    if (a) {
        if (o->ground_or_air == 1) {
            a = a + 0.75f * (a * o->nml_stickX);
            if (a < 1.0f) {
                a = 1.0f;
            }
        }
        if (o->star.emit_timer1 >= a) {
            hit |= 1;
            o->star.emit_timer1 = o->star.emit_timer1 - a;
        }
    }
    if (b) {
        if (o->ground_or_air == 1) {
            b = b + 0.75f * (b * o->nml_stickX);
            if (b < 1.0f) {
                b = 1.0f;
            }
        }
        if (o->star.emit_timer2 >= b) {
            hit |= 2;
            o->star.emit_timer2 = o->star.emit_timer2 - b;
        }
    }
    if (info->emit_effect1 != -1 && (hit & 1)) {
        emitJointEffect(o, info, &info->emit_effect1, 0);
        emitJointEffect(o, info, &info->emit_effect1, 1);
        emitJointEffect(o, info, &info->emit_effect1, 2);
    }
    if (info->emit_effect2 != -1 && (hit & 2)) {
        emitJointEffect(o, info, &info->emit_effect2, 0);
        emitJointEffect(o, info, &info->emit_effect2, 1);
        emitJointEffect(o, info, &info->emit_effect2, 2);
    }
}

static inline void createBoostEffect(VcWork* o, VcStarDesc* info, u64* e, s32* idp, s32 k) {
    s32 idx = info->effect_joint[k];
    s32 id = *idp;
    u64 r = 0;
    if (idx != -1) {
        r = efRequest(o->gobj, id, o->ef_group[0], 0xCD, o->joints[idx].jobj);
    }
    *e = r;
}

void vcStarStartBoostEffect(VcWork* o) {
    VcStarDesc* info = o->data->star;
    if (!o->engine_off && !o->boost_effect_on) {
        if (info->boost_effect[0] != -1) {
            createBoostEffect(o, info, &o->star.boost_handle[0][0], &info->boost_effect[0], 0);
            createBoostEffect(o, info, &o->star.boost_handle[0][1], &info->boost_effect[0], 1);
            createBoostEffect(o, info, &o->star.boost_handle[0][2], &info->boost_effect[0], 2);
        }
        if (info->boost_effect[1] != -1) {
            createBoostEffect(o, info, &o->star.boost_handle[1][0], &info->boost_effect[1], 0);
            createBoostEffect(o, info, &o->star.boost_handle[1][1], &info->boost_effect[1], 1);
            createBoostEffect(o, info, &o->star.boost_handle[1][2], &info->boost_effect[1], 2);
        }
        if (info->boost_effect[2] != -1) {
            createBoostEffect(o, info, &o->star.boost_handle[2][0], &info->boost_effect[2], 0);
            createBoostEffect(o, info, &o->star.boost_handle[2][1], &info->boost_effect[2], 1);
            createBoostEffect(o, info, &o->star.boost_handle[2][2], &info->boost_effect[2], 2);
        }
        o->boost_effect_on = 1;
    }
}

static inline void destroyEffect(u64* e) {
    if (*e != 0) {
        efDestroyByKey(*e);
        *e = 0;
    }
}

void vcStarUpdateBoostEffect(VcWork* o) {
    VcStarDesc* info = o->data->star;
    if (!o->engine_off && !o->stopped && (o->dash_applied || o->boost_applied)) {
        if (!o->boost_effect_on) {
            if (info->boost_effect[0] != -1) {
                createBoostEffect(o, info, &o->star.boost_handle[0][0], &info->boost_effect[0], 0);
                createBoostEffect(o, info, &o->star.boost_handle[0][1], &info->boost_effect[0], 1);
                createBoostEffect(o, info, &o->star.boost_handle[0][2], &info->boost_effect[0], 2);
            }
            if (info->boost_effect[1] != -1) {
                createBoostEffect(o, info, &o->star.boost_handle[1][0], &info->boost_effect[1], 0);
                createBoostEffect(o, info, &o->star.boost_handle[1][1], &info->boost_effect[1], 1);
                createBoostEffect(o, info, &o->star.boost_handle[1][2], &info->boost_effect[1], 2);
            }
            if (info->boost_effect[2] != -1) {
                createBoostEffect(o, info, &o->star.boost_handle[2][0], &info->boost_effect[2], 0);
                createBoostEffect(o, info, &o->star.boost_handle[2][1], &info->boost_effect[2], 1);
                createBoostEffect(o, info, &o->star.boost_handle[2][2], &info->boost_effect[2], 2);
            }
            o->boost_effect_on = 1;
        }
    } else if (o->boost_effect_on) {
        destroyEffect(&o->star.boost_handle[0][0]);
        destroyEffect(&o->star.boost_handle[0][1]);
        destroyEffect(&o->star.boost_handle[0][2]);
        destroyEffect(&o->star.boost_handle[1][0]);
        destroyEffect(&o->star.boost_handle[1][1]);
        destroyEffect(&o->star.boost_handle[1][2]);
        destroyEffect(&o->star.boost_handle[2][0]);
        destroyEffect(&o->star.boost_handle[2][1]);
        destroyEffect(&o->star.boost_handle[2][2]);
        o->boost_effect_on = 0;
    }
}

/* [machine_kind]: their step in each frame */
void (*var_vcStarKindThinkFuncs[19])(VcWork*) = {
    NULL,
    NULL,
    NULL,
    NULL,
    vcStarHydraThink,
    NULL,
    NULL,
    vcStarFormulaThink,
    NULL,
    vcStarWagonThink,
    NULL,
    NULL,
    vcStarTurboThink,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
};

static inline void playPhaseSfx(VcWork* p) {
    s32 id = -1;
    u8 s = p->star.anim_phase;
    VcStarDesc* t = p->data->star;
    if (s == 1) {
        id = t->start_sfx;
    } else if (s == 3) {
        id = t->end_sfx;
    }
    if (id != -1) {
        vcPlaySFX(p, id, 1.0f);
    }
}

/* how much the rough ground under the machine leaves of the engine level */
static inline f32 calcRoughScale(const VcWork* p)
{
    return p->rough_scale * (1.0f - p->sound.star->rough_scale_min) + p->sound.star->rough_scale_min;
}

static void vcStarThink(VcWork* p) {
    f32 f;
    f32 len;
    f32 lo;
    Vec3 v;
    s32 i;
    s32 kind;
    s32 n;
    VcKindStarXC* c;
    CB cb;

    if (p->ground_or_air == 0) {
        p->cam_front = p->forward;
        p->cam_up = p->up;
    } else {
        f = fabs((f32)(lbvector_AngleBetweenUnit(&p->up, &p->base_forward) / 1.5707963267948966 - 1.0));
        if (f > 1.0f) {
            f = 1.0f;
        }
        len = 1.0f - f;
        v.x = p->base_forward.x * len;
        v.y = p->base_forward.y * len;
        v.z = p->base_forward.z * len;
        v.x = p->forward.x * f + v.x;
        v.y = p->forward.y * f + v.y;
        v.z = p->forward.z * f + v.z;
        len = PSVECMag(&v);
        if (len < 0.00001f) {
            p->cam_front = p->forward;
        } else {
            len = 1.0f / len;
            p->cam_front.x = v.x * len;
            p->cam_front.y = v.y * len;
            p->cam_front.z = v.z * len;
        }
        p->cam_up = p->base_up;
    }
    vcStarUpdateChargeAnim(p);
    if (!p->engine_off && !p->stopped) {
        if (p->star.anim_phase == 0 && (p->boost_flash_frames != 0 || p->boost_frames != 0)) {
            vcStarStartDashAnim(p, &p->star.anim_set[VCSTARANIM_START], 0);
            p->star.anim_phase = 1;
            p->star.anim_phase_frame = 0.0f;
            playPhaseSfx(p);
        }
        if (p->star.anim_phase == 1) {
            if (p->star.anim_phase_frame < p->star.start_anim_frames) {
                vcStarReqDashAnim(p, p->star.anim_phase_frame);
                p->star.anim_phase_frame += 1.0f;
            } else {
                p->star.anim_phase_frame = 0.0f;
                p->star.anim_phase = 2;
                vcStarStartDashAnim(p, &p->star.anim_set[VCSTARANIM_DASH], 1);
            }
        }
        if (p->star.anim_phase == 2) {
            if (p->boost_flash_frames != 0 || p->boost_frames != 0) {
                vcStarReqDashAnim(p, p->star.anim_phase_frame);
                p->star.anim_phase_frame += 1.0f;
            } else {
                p->star.anim_phase = 3;
                p->star.anim_phase_frame = 0.0f;
                vcStarStartDashAnim(p, &p->star.anim_set[VCSTARANIM_END], 0);
                playPhaseSfx(p);
            }
        }
        if (p->star.anim_phase == 3) {
            if (p->star.anim_phase_frame < p->star.end_anim_frames) {
                vcStarReqDashAnim(p, p->star.anim_phase_frame);
                p->star.anim_phase_frame += 1.0f;
            } else {
                p->star.anim_phase = 0;
                p->star.anim_phase_frame = 0.0f;
                vcStarStartLoopAnim(p);
                vcStarStartChargeAnim(p);
            }
        }
    }
    if (!p->no_airflow) {
        i = 0;
        while (p->star.var_thrust_sum >= (lo = p->attr->star.var_thrust_step)) {
            i++;
            p->star.var_thrust_sum -= lo;
            if ((f32)i >= p->attr->star.var_thrust_step_max) {
                break;
            }
        }
    } else {
        p->star.var_thrust_sum = 0.0f;
    }
    vcStarUpdateBodyEffects(p);
    vcUpdateRumbleLoop(p);
    vcStarUpdateDriftEffect(p);
    vcSetSkidColAnim(p, p->skid_level);
    vcStarEmitEffects(p);
    kind = vcMakeKind(p->kind, p->machine_kind);
    if (kind == 4 || kind == 5) {
        vcStarUpdateBoostEffect(p);
    } else if (p->boost_effect_on) {
        n = efCheckKey(&p->star.boost_handle[0][0]);
        n += efCheckKey(&p->star.boost_handle[0][0]);
        n += efCheckKey(&p->star.boost_handle[0][1]);
        n += efCheckKey(&p->star.boost_handle[0][2]);
        n += efCheckKey(&p->star.boost_handle[1][0]);
        n += efCheckKey(&p->star.boost_handle[1][1]);
        n += efCheckKey(&p->star.boost_handle[1][2]);
        n += efCheckKey(&p->star.boost_handle[2][0]);
        n += efCheckKey(&p->star.boost_handle[2][1]);
        n += efCheckKey(&p->star.boost_handle[2][2]);
        if (n == 0) {
            p->boost_effect_on = 0;
        }
    }
    vcUpdateSurfaceEffect(p);
    if (!p->star.engine_silent) {
        f = PSVECMag(&p->vel);
        f = f * p->sound.star->engine_speed_scale;
        if (p->ground_or_air == 0) {
            len = p->gravity_dir.z * p->forward.z + (p->gravity_dir.x * p->forward.x + p->gravity_dir.y * p->forward.y);
            if (len > 0.0f) {
                len = len * (p->sound.star->ground_downhill_scale - 1.0f) + 1.0f;
            } else {
                len = -len * (p->sound.star->ground_scale - 1.0f) + 1.0f;
            }
            f = f * len;
            if (p->rough_ratio) {
                f *= calcRoughScale(p);
            }
        } else {
            len = p->gravity_dir.z * p->base_forward.z + (p->gravity_dir.x * p->base_forward.x + p->gravity_dir.y * p->base_forward.y);
            if (len > 0.0f) {
                len = len * (p->sound.star->air_downhill_scale - 1.0f) + 1.0f;
            } else {
                len = -len * (p->sound.star->air_scale - 1.0f) + 1.0f;
            }
            f = f * len;
        }
    } else {
        f = 0.0f;
    }
    len = p->charge_value;
    lo = 0.0f;
    if (len != lo) {
        c = p->sound.star;
        lo = len * c->charge_floor_scale + c->charge_floor_base;
    }
    if (p->engine_boost_frames != 0) {
        (p->engine_boost_frames)--;
        f += (f32)p->engine_boost_charge * p->sound.star->engine_boost_scale;
    }
    p->engine_level = (f > lo) ? f : lo;
    vcStarUpdateAirNoise(p);
    vcStarUpdateRumble(p);
    cb = var_vcStarKindThinkFuncs[p->machine_kind];
    if (cb != NULL) {
        cb(p);
    }
    p->slip = 57.29578f * vcGetSlipAngle(p);
}

void vcStarSetThrust(VcWork* p) {
    f32 a;
    f32 b;
    if (p->on_rail) {
        vcSetRailThrust(p);
    } else if (p->ground_or_air == 0) {
        a = p->param.top_speed_ground;
        b = p->attr->star.ground_accel;
        if (b > a) {
            b = a;
        }
        p->thrust = vcCalcDragCoef(p, a, b);
    } else {
        a = p->param.top_speed_air;
        b = p->attr->star.air_accel;
        if (b > a) {
            b = a;
        }
        p->thrust = vcCalcDragCoef(p, a, b);
    }
}

static void vcStarOnGrounded(VcWork* p, s32 flag) {
    f32 a;
    f32 b;
    a = p->param.top_speed_ground;
    b = p->attr->star.ground_accel;
    if (b > a) {
        b = a;
    }
    p->thrust = vcCalcDragCoef(p, a, b);
    if (flag != 0) {
        vcSetArrowParent(p, 0, 1);
        p->star.frame = 0;
        p->star.ceiling_hit = 0;
        p->lift_accum = p->lift_max;
    }
}

static void vcStarOnAirborne(VcWork* p, s32 flag) {
    f32 a;
    f32 b;
    a = p->param.top_speed_air;
    b = p->attr->star.air_accel;
    if (b > a) {
        b = a;
    }
    p->thrust = vcCalcDragCoef(p, a, b);
    if (flag != 0) {
        vcSetArrowParent(p, stc_vcDataKind[p->kind]->param->arrow_parent, 0);
        p->var_top_speed_add = 0.0f;
        p->star.ceiling_hit = 0;
    }
}

/* the star kind table's +0x58 hook (the wheel one is vcWheelEnterFromSave): vcRestoreWork hands it the VcWorkSave of a
 * machine re-create */
static void vcStarEnterFromSave(VcWork* p, VcWorkSave* d) {
    switch (d->kind) {
    case 1:
        vcStarGondola_EnterFromSave(p, d);
        break;
    case 2:
        vcStarSuperJump_EnterFromSave(p, d);
        break;
    case 3:
        vcStarCannon_Enter(p);
        break;
    case 4:
        vcStartRailFromSave(p, d);
        break;
    default:
        vcEnterDefaultState(p);
        vcForceAirborne(p);
        break;
    }
}

void vcStarUpdateRumble(VcWork* p) {
    if (p->ground_contact) {
        if (PSVECMag(&p->vel) >= p->attr->star.rumble_speed) {
            if (!p->star.rumble_on) {
                vcStartRumble(p, 1, 0);
                p->star.rumble_on = 1;
            }
        } else {
            vcStarStopRumble(p);
        }
    } else {
        vcStarStopRumble(p);
    }
}

void vcStarStopRumble(VcWork* p) {
    if (p->star.rumble_on) {
        vcStopRumble(p, 1);
        p->star.rumble_on = 0;
    }
}

void vcStarAddAccel(VcWork* p, f32 v) {
    p->star.var_thrust_sum += v;
    p->fwd_accel_sum += v;
}

static inline f32 getMax(VcWork* p) {
    f32 a;
    f32 b;
    a = p->param.top_speed_ground;
    b = p->attr->star.ground_accel;
    if (b > a) {
        b = a;
    }
    return vcCalcDragCoef(p, a, b);
}

static f32 vcStarCalcGroundAccel(VcWork* p, f32 v) {
    f32 r;
    f32 m;
    r = getMax(p);
    m = vcCalcDrag(v, r);
    return vcStarCalcGroundThrust(p, v, r, 0.0f) - m;
}

void vcStarPushAddCharge(VcWork* p, f32 a) {
    vcAddCharge(p, a);
}

static inline void setAnim(void** slot, void* anim) {
    HSD_AObj* a;
    *slot = anim;
    a = *slot;
    HSD_AObjReqAnim(a, 0.0f);
    HSD_AObjSetRate(a, 0.0f);
}

static inline void loop1(VcWork* p) {
    s32 i;
    HSD_JObj* o;
    for (i = 0; i < p->data->model->joint_num; i++) {
        o = p->joints[i].jobj;
        if (p->star.anim_set[VCSTARANIM_NORA].jobj_aobj[i] != NULL) {
            setAnim((void**)&o->aobj, p->star.anim_set[VCSTARANIM_NORA].jobj_aobj[i]);
            p->joints[i].anim_flags.star.nora = 1;
        }
    }
}

void vcStarEngineOff(VcWork* p) {
    s32 j;
    s32 i;
    HSD_MObj* m;
    HSD_TObj* t;
    if (!p->engine_off) {
        p->engine_off = 1;
        vcStarReqLoopAnim(p, 0.0f);
        vcStarReqChargeAnim(p, 0.0f);
        vcStarReqDashAnim(p, 0.0f);
        loop1(p);
        for (j = 0; j < p->star.anim_set[VCSTARANIM_NORA].n_mobj; j++) {
            m = p->star.anim_set[VCSTARANIM_NORA].mobj[j];
            if (m != NULL && p->star.anim_set[VCSTARANIM_NORA].mobj_aobj[j] != NULL) {
                setAnim((void**)&m->aobj, p->star.anim_set[VCSTARANIM_NORA].mobj_aobj[j]);
            }
        }
        for (j = 0; j < p->star.anim_set[VCSTARANIM_NORA].n_tobj; j++) {
            t = p->star.anim_set[VCSTARANIM_NORA].tobj[j];
            if (t != NULL && p->star.anim_set[VCSTARANIM_NORA].tobj_aobj[j] != NULL) {
                setAnim((void**)&t->aobj, p->star.anim_set[VCSTARANIM_NORA].tobj_aobj[j]);
            }
        }
        vcStarUpdateAnimPause(p);
        p->star.charge_anim_level = 0.0f;
        p->star.charge_anim_on = 0;
        p->star.prev_charge = 0.0f;
    }
}

static void vcStarOnStop(VcWork* p) {
    p->stopped = 1;
    vcStarReqDashAnim(p, 0.0f);
    if (p->star.anim_phase != 0) {
        p->star.anim_phase = 0;
        p->star.anim_phase_frame = 0.0f;
        vcStarStartLoopAnim(p);
        vcStarStartChargeAnim(p);
    }
}

static void vcStarRestoreColAnim(VcWork* p) {
    if (p->skid_level) {
        vcApplyColAnim(p, 0x18, 0);
    }
}

static s32 vcStarGetMotionId(VcWork* p, s32 id) {
    s32 r;
    if (p->star.var_remap_motion && id < 0x5A && id != -1) {
        if (id >= 0x55) {
            r = id + 0xB;
        } else {
            r = id + 0x5A;
        }
        if (r < 0xA1) {
            return r;
        }
    }
    return id;
}

static void vcStarEnterByState(VcWork* p) {
    if (p->ground_or_air == 0) {
        if (p->rider_gobj == NULL) {
            vcStarWaitRun_Enter(p);
        } else if (p->charging) {
            vcStarRunPush_Enter(p);
        } else {
            vcStarRun_Enter(p);
        }
    } else {
        if (p->rider_gobj == NULL) {
            vcStarWaitFly_Enter(p);
        } else if (p->charging) {
            vcStarFlyPush_Enter(p);
        } else {
            vcStarFly_Enter(p);
        }
    }
}

VcKindFuncs vcStar_KindDesc = {
    vcStar_StateTable,
    NULL,
    NULL,
    vcStarInitAnims,
    vcStarInit,
    vcStarClearThrustSum,
    fn_vcStarPostcreate,
    vcCopyCommonAttributes,
    vcAdjustAttributesStar,
    vcStarFree,
    vcStarOnStateChange,
    vcStarUpdateSpeed,
    vcStarAnimThink,
    vcStarEnvCollThink,
    vcStarThink,
    vcStarOnGrounded,
    vcStarOnAirborne,
    vcStarWait_Enter,
    vcStarReady_Enter,
    vcStarRaceStart,
    vcStarRun_Enter,
    vcStarEnterByState,
    vcStarEnterFromSave,
    vcStarSuperJump_Enter,
    vcStarEnterRail,
    vcStarGondola_Enter,
    vcStarCannon_Enter,
    vcStarFallDeath_Enter,
    vcStarRebirth_Enter,
    vcStarBreakDown_Enter,
    vcStarAdhere_Enter,
    vcStarDrop_Enter,
    vcStarOnStop,
    vcStarRestoreColAnim,
    vcStarStartBoostEffect,
    vcStarCalcGroundAccel,
    vcStarGetMotionId,
    NULL,
};
