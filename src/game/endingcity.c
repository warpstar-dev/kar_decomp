/* The City Trial ending scene's machine tables and loader: fn_EndingCity_GetUsblackJointMachine .. EndingCity_LoadArchive */
#include "types.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/endingcity.h"
#include "msl/string.h"
#include "game/lbarchive.h"
#include "sysdolphin/baselib/objalloc.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/mnlib.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/lbairride.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/fog.h"
#include "game/lbcamera.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "game/lblight.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/lbnet.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/dobj.h"
#include "game/lbshadow.h"
#include "game/lbfade.h"
#include "game/lbaudio.h"

EndingCity endingCity;

/* per machine (alphabetical): EndCity<Machine>_TopN joint / animjoint / matanim_joint, then the Ptc model's joint and
 * animjoint (EndingCity.machine_joints .. machine_ptc_animjoints) */
static char* var_machine_model_names[17][5] = {
    { "EndCityDevil_TopN_joint", "EndCityDevil_TopN_ACTION_Ending_animjoint", "EndCityDevil_TopN_ACTION_Ending_matanim_joint", NULL, NULL },
    { "EndCityDragoon_TopN_joint", "EndCityDragoon_TopN_ACTION_Ending_animjoint", "EndCityDragoon_TopN_ACTION_Ending_matanim_joint", NULL, NULL },
    { "EndCityFormula_TopN_joint", "EndCityFormula_TopN_ACTION_Ending_animjoint", "EndCityFormula_TopN_ACTION_Ending_matanim_joint", NULL, NULL },
    { "EndCityHeavy_TopN_joint", "EndCityHeavy_TopN_ACTION_Ending_animjoint", "EndCityHeavy_TopN_ACTION_Ending_matanim_joint", NULL, NULL },
    { "EndCityHydra_TopN_joint", "EndCityHydra_TopN_ACTION_Ending_animjoint", "EndCityHydra_TopN_ACTION_Ending_matanim_joint", NULL, NULL },
    { "EndCityJet_TopN_joint", "EndCityJet_TopN_ACTION_Ending_animjoint", "EndCityJet_TopN_ACTION_Ending_matanim_joint", NULL, NULL },
    { "EndCityLight_TopN_joint", "EndCityLight_TopN_ACTION_Ending_animjoint", "EndCityLight_TopN_ACTION_Ending_matanim_joint", NULL, NULL },
    { "EndCityNormal_TopN_joint", "EndCityNormal_TopN_ACTION_Ending_animjoint", "EndCityNormal_TopN_ACTION_Ending_matanim_joint", NULL, NULL },
    { "EndCityRex_TopN_joint", "EndCityRex_TopN_ACTION_Ending_animjoint", "EndCityRex_TopN_ACTION_Ending_matanim_joint", "EndCityRexPtc_TopN_joint", "EndCityRexPtc_TopN_ACTION_Ending_animjoint" },
    { "EndCityRocket_TopN_joint", "EndCityRocket_TopN_ACTION_Ending_animjoint", "EndCityRocket_TopN_ACTION_Ending_matanim_joint", "EndCityRocketPtc_TopN_joint", "EndCityRocketPtc_TopN_ACTION_Ending_animjoint" },
    { "EndCityRuins_TopN_joint", "EndCityRuins_TopN_ACTION_Ending_animjoint", "EndCityRuins_TopN_ACTION_Ending_matanim_joint", NULL, NULL },
    { "EndCityScooter_TopN_joint", "EndCityScooter_TopN_ACTION_Ending_animjoint", "EndCityScooter_TopN_ACTION_Ending_matanim_joint", "EndCityScooterPtc_TopN_joint", "EndCityScooterPtc_TopN_ACTION_Ending_animjoint" },
    { "EndCitySlick_TopN_joint", "EndCitySlick_TopN_ACTION_Ending_animjoint", "EndCitySlick_TopN_ACTION_Ending_matanim_joint", "EndCitySlickPtc_TopN_joint", "EndCitySlickPtc_TopN_ACTION_Ending_animjoint" },
    { "EndCityTurbo_TopN_joint", "EndCityTurbo_TopN_ACTION_Ending_animjoint", "EndCityTurbo_TopN_ACTION_Ending_matanim_joint", "EndCityTurboPtc_TopN_joint", "EndCityTurboPtc_TopN_ACTION_Ending_animjoint" },
    { "EndCityWagon_TopN_joint", "EndCityWagon_TopN_ACTION_Ending_animjoint", "EndCityWagon_TopN_ACTION_Ending_matanim_joint", "EndCityWagonPtc_TopN_joint", "EndCityWagonPtc_TopN_ACTION_Ending_animjoint" },
    { "EndCityWheelie_TopN_joint", "EndCityWheelie_TopN_ACTION_Ending_animjoint", "EndCityWheelie_TopN_ACTION_Ending_matanim_joint", "EndCityWheeliePtc_TopN_joint", "EndCityWheeliePtc_TopN_ACTION_Ending_animjoint" },
    { "EndCityWing_TopN_joint", "EndCityWing_TopN_ACTION_Ending_animjoint", "EndCityWing_TopN_ACTION_Ending_matanim_joint", NULL, NULL },
};

u32 fn_EndingCity_GetUsblackJointMachine(u32 x) {
    u32 r = 0;

    switch (x - 4) {
    case 0x0:
        r = 0x0;
        break;
    case 0x1:
        r = 0x1;
        break;
    case 0x2:
        r = 0x2;
        break;
    case 0x3:
        r = 0x3;
        break;
    case 0x4:
        r = 0x4;
        break;
    case 0x5:
        r = 0x5;
        break;
    case 0x6:
        r = 0x6;
        break;
    case 0x7:
        r = 0x7;
        break;
    case 0x8:
        r = 0x8;
        break;
    case 0x9:
        r = 0x9;
        break;
    case 0xa:
        r = 0xa;
        break;
    case 0xb:
        r = 0xb;
        break;
    case 0xc:
        r = 0xc;
        break;
    case 0xd:
        r = 0xd;
        break;
    case 0xe:
        r = 0xe;
        break;
    case 0xf:
        r = 0xf;
        break;
    case 0x10:
        r = 0x10;
        break;
    }
    return r;
}

u32 EndingCity_GetUsblackJointIndex(s32 x) {
    u32 r = 0x14;

    switch (x) {
    case 0x0:
        r = 0x4;
        break;
    case 0x1:
        r = 0x5;
        break;
    case 0x2:
        r = 0x6;
        break;
    case 0x3:
        r = 0x7;
        break;
    case 0x4:
        r = 0x8;
        break;
    case 0x5:
        r = 0x9;
        break;
    case 0x6:
        r = 0xa;
        break;
    case 0x7:
        r = 0xb;
        break;
    case 0x8:
        r = 0xc;
        break;
    case 0x9:
        r = 0xd;
        break;
    case 0xa:
        r = 0xe;
        break;
    case 0xb:
        r = 0xf;
        break;
    case 0xc:
        r = 0x10;
        break;
    case 0xd:
        r = 0x11;
        break;
    case 0xe:
        r = 0x12;
        break;
    case 0xf:
        r = 0x13;
        break;
    case 0x10:
        r = 0x14;
        break;
    }
    return r;
}

s32 EndingCity_IsCameraAnimDone(void)
{
    HSD_AObj* aobj = ((HSD_CObj*)endingCity.camera_gobj->hsd_obj)->aobj;

    if (aobj == NULL || (HSD_AObjGetFlags(aobj) & AOBJ_NO_ANIM)) {
        return 1;
    }
    return 0;
}

static inline void loadRow(EndingCity* g, s32 i)
{
    char** e = var_machine_model_names[i];
    if (e[0] != NULL) {
        lbArchive_LoadSections(g->archive, &g->machine_joints[i], e[0], 0);
    }
    if (e[1] != NULL) {
        lbArchive_LoadSections(g->archive, &g->machine_animjoints[i], e[1], 0);
    }
    if (e[2] != NULL) {
        lbArchive_LoadSections(g->archive, &g->machine_matanim_joints[i], e[2], 0);
    }
    if (e[3] != NULL) {
        lbArchive_LoadSections(g->archive, &g->machine_ptc_joints[i], e[3], 0);
    }
    if (e[4] != NULL) {
        lbArchive_LoadSections(g->archive, &g->machine_ptc_animjoints[i], e[4], 0);
    }
}

static inline void loadTbl(EndingCity* g)
{
    int i;

    for (i = 0; i < 17; i++) {
        loadRow(g, i);
    }
}

void EndingCity_LoadArchive(void) {
    EndingCity* st = &endingCity;
    EndingCity* g;

    memset(st, 0, 0x2dc);
    HSD_ObjAllocInit(&endingCity.pool, 8, 4);
    g = &endingCity;
    lbLoadArchive(&g->archive, "EndingCtAll.", &g->camera, "ScEndCity_cam_int1_camera", &g->camanim,
                     "ScEndCity_cam_int1_camanim", &g->lights, "ScEndCity_scene_lights", &g->joints[1], "EndCityLogo_TopN_joint",
                     &g->joints[0], "EndCityUSBlack_ZZBlackC_joint", &g->animjoints[0], "EndCityUSBlack_ZZBlackC_animjoint", &g->joints[2],
                     "GrdEndCity1_TopN_joint", &g->animjoints[1], "GrdEndCity1_TopN_ACTION_Default_animjoint", &g->matanim_joints[0], "GrdEndCity1_TopN_ACTION_Default_matanim_joint",
                     &g->joints[3], "GrdEndCity1_DragonNa_joint", &g->animjoints[2], "GrdEndCity1_DragonNa_ACTION_Prominence_animjoint", &g->matanim_joints[1],
                     "GrdEndCity1_DragonNa_ACTION_Prominence_matanim_joint", &g->joints[4], "GrdEndCity1_DragonNb_joint", &g->animjoints[3], "GrdEndCity1_DragonNb_ACTION_Prominence_animjoint",
                     &g->matanim_joints[2], "GrdEndCity1_DragonNb_ACTION_Prominence_matanim_joint", &g->joints[6], "EndCityKirby_TopN_joint", &g->animjoints[4],
                     "EndCityKirby_TopN_ACTION_EndCity_animjoint", &g->matanim_joints[3], "EndCityKirby_TopN_ACTION_EndCity_matanim_joint", &g->fog_desc, "ScGrdCity1_fog",
                     &g->joints[5], "GrdEndCity1_BgN_joint", 0);
    loadTbl(g);
    st->fade = 0;
}

void EndingCity_PauseAll(void)
{
    HSD_GObj* n;
    s32 i;
    for (i = 0; i <= 0x3F; i++) {
        if (i != 0x1D) {
            for (n = HSD_GObjPLinkHead[(u8)i]; n != NULL; n = n->next) {
                HSD_GObjProcSetSkipFlagAll(n);
            }
        }
    }
}

void EndingCity_ResumeAll(void)
{
    HSD_GObj* n;
    s32 i;
    for (i = 0; i <= 0x3F; i++) {
        for (n = HSD_GObjPLinkHead[(u8)i]; n != NULL; n = n->next) {
            HSD_GObjProcClearSkipFlagAll(n);
        }
    }
}

BOOL EndingCity_IsTimerRunning(void) {
    return endingCity.timer != 0;
}

u32 EndingCity_TickTimer(void) { if (endingCity.timer != 0) { endingCity.timer -= 1; } return endingCity.timer; }

f32 EndingCity_GetCameraFrame(void)
{
    return HSD_AObjGetCurrFrame(((HSD_CObj*)endingCity.camera_gobj->hsd_obj)->aobj);
}

void EndingCity_CameraThink(HSD_GObj* g) {
    HSD_CObjAnim(g->hsd_obj);
}

void EndingCity_CameraGX(HSD_GObj* gobj, u32 pass)
{
    if ((s32)HSD_CObjSetCurrent(gobj->hsd_obj)) {
        HSD_FogSet(NULL);
        GObj_RenderGXLinks(gobj, 7);
        HSD_CObjEndCurrent();
    }
}

/* A plain static helper, compiled here: its 0.0f opens the file's .sdata2 pool ahead of EndingCity_CreateCamera's scissor
 * initialiser (a function's initialiser objects come before its own literals). It is auto-inlined into the Kirby
 * shadow update below and its out-of-line copy is stripped at link; EndingCity_UpdateKirbyShadow keeps the expanded form, because
 * the inlined copy puts ofs at the bottom of its frame where EndingCity_UpdateKirbyShadow has it at the top. */
static void getWorldPos(HSD_JObj* jobj, Vec3* out)
{
    Vec3 ofs;
    ofs.x = ofs.y = ofs.z = 0.0f;
    JObj_GetWorldPosition(jobj, &ofs, out);
}

void EndingCity_CreateCamera(void)
{
    HSD_CObj* cobj;
    HSD_GObj* g;
    cobj = lbcamera_LoadDescUpdateAspect(endingCity.camera);
    {
        HSD_Scissor sc = { 0, 640, 66, 413 };
        HSD_CObjSetScissor(cobj, &sc);
    }
    g = GObj_Create(3, 0x11, 0);
    GObj_AddObject(g, HSD_GObj_CameraKind, cobj);
    GObj_SetupGXLinkMax(g, EndingCity_CameraGX, 1);
    g->gxlink_prios = 0x202043;
    HSD_CObjAddAnim(cobj, endingCity.camanim);
    HSD_CObjReqAnim(cobj, 0.0f);
    HSD_GObj_SetupProc(g, EndingCity_CameraThink, 1);
    endingCity.camera_gobj = g;
}

void EndingCity_CreateLights(void)
{
    HSD_GObj* g;
    HSD_LObj* obj;
    obj = LObj_CreateAll(endingCity.lights);
    g = GObj_Create(1, 1, 0);
    GObj_AddObject(g, HSD_GObj_LightKind, obj);
    GObj_SetupGXLink((HSD_GObj*)g, HSD_GObj_LObjCallback, 0, 1);
    endingCity.lights_gobj = (HSD_GObj*)g;
}

static inline HSD_JObj* usblackJoint(EndingCity* base, u32 i)
{
    return base->usblack_joints[i];
}

static inline s32 findIdx(void)
{
    s32 i;
    EndingCity* base = &endingCity;
    for (i = 0; i < 0x11; i++) {
        if (!(HSD_JObjGetFlags(usblackJoint(base, i)) & 0x10)) {
            return i;
        }
    }
    return 0x11;
}

void EndingCity_UsblackThink(HSD_GObj* gobj)
{
    HSD_JObjAnimAll(gobj->hsd_obj);
    if (findIdx() != 0x11) {
        endingCity.timer = 100;
    }
}

void EndingCity_ModelGX(HSD_GObj* gobj, u32 b) { if (b == 2) HSD_GObj_JObjCallback(gobj, b); }

/* the user data of a model gobj */
static inline EndingCityModel* getModel(HSD_GObj* gobj)
{
    EndingCityModel* m = HSD_GObjGetUserData(gobj);
    return m;
}

void EndingCity_MachineThink(HSD_GObj* gobj)
{
    HSD_GObj* q;
    HSD_JObjAnimAll(gobj->hsd_obj);
    q = endingCity.machine_ptc_gobjs[getModel(gobj)->idx];
    if (q != NULL) {
        HSD_JObjAnimAll(q->hsd_obj);
    }
}

void EndingCity_UpdateMachineShadow(HSD_GObj* gobj)
{
    HSD_GObj* p;
    Vec3 v;
    if (getModel(gobj)->shadow != NULL) {
        HSD_JObj* j = gobj->hsd_obj;
        p = getModel(gobj)->shadow;
        HSD_JObjGetTranslation(j, &v);
        lbShadow_SetCenter(p, &v, 4.0f);
    }
}

void EndingCity_UpdateKirbyShadow(HSD_GObj* gobj)
{
    HSD_GObj* p = getModel(gobj)->shadow;
    Vec3 ofs;
    Vec3 out;
    Vec3 b;
    HSD_JObj* jobj;

    ofs.x = ofs.y = ofs.z = 0.0f;
    JObj_GetWorldPosition(endingCity.kirby_shadow_joint, &ofs, &out);
    jobj = endingCity.machine_gobjs[7]->hsd_obj;
    if (jobj == NULL) {
        __assert("jobj.h", 0x3E4, "jobj");
    }
    b = jobj->translate;
    out.x = 0.5 * (out.x + b.x);
    out.y = 0.5 * (out.y + b.y);
    out.z = 0.5 * (out.z + b.z);
    lbShadow_SetCenter(p, &out, 5.0f);
}

void EndingCity_ActivateMachineShadow(s32 i)
{
    HSD_GObj* p = getModel(endingCity.machine_gobjs[i])->shadow;
    if (p != NULL) {
        lbShadow_Activate(p);
    }
}

void EndingCity_DeactivateKirbyShadow(void) {
    HSD_GObj* p = getModel(endingCity.kirby_gobj)->shadow;
    if (p != NULL) {
        lbShadow_Deactivate(p);
    }
}

void EndingCity_ShowMachine(s32 i)
{
    HSD_GObj* q;
    HSD_JObjClearFlagsAll(endingCity.machine_gobjs[i]->hsd_obj, 0x10);
    q = getModel(endingCity.machine_gobjs[i])->shadow;
    if (q != NULL) {
        lbShadow_Activate(q);
    }
}

void EndingCity_HideMachine(u32 i)
{
    HSD_GObj* q;
    HSD_JObjSetFlagsAll(endingCity.machine_gobjs[i]->hsd_obj, 0x10);
    q = getModel(endingCity.machine_gobjs[i])->shadow;
    if (q != NULL) {
        lbShadow_Deactivate(q);
    }
}

void EndingCity_HideKirby(void)
{
    EndingCity* base = &endingCity;
    HSD_GObj* q;
    HSD_JObjSetFlagsAll(base->kirby_gobj->hsd_obj, 0x10);
    q = getModel(base->kirby_gobj)->shadow;
    if (q != NULL) {
        lbShadow_Deactivate(q);
    }
}

void EndingCity_PauseMachine(s32 i) {
    HSD_GObjProcSetPauseFlagAll(endingCity.machine_gobjs[i]);
}

void EndingCity_ResumeMachine(s32 i) {
    HSD_GObjProcClearPauseFlagAll(endingCity.machine_gobjs[i]);
}

void EndingCity_FreeModel(void* user_data)
{
    HSD_ObjFree(&endingCity.pool, user_data);
}

void EndingCity_GroundThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

void EndingCity_GroundGX(HSD_GObj* gobj, u32 pass)
{
    HSD_FogSet(endingCity.fog);
    HSD_GObj_JObjCallback(gobj, pass);
    HSD_FogSet(NULL);
}

HSD_DObj* EndingCity_GetDObjAtIndex(HSD_JObj* jobj, s32 n) {
    s32 i;
    HSD_DObj* d;

    i = 0;
    while (jobj != NULL) {
        d = HSD_JObjGetDObj(jobj);
        while (1) {
            if (d == NULL) {
                break;
            }
            if (i == n) {
                return d;
            }
            d = HSD_DObjGetNext(d);
            i++;
        }
        if (!(HSD_JObjGetFlags(jobj) & 0x1000) && HSD_JObjGetChild(jobj) != NULL) {
            jobj = HSD_JObjGetChild(jobj);
        } else if (HSD_JObjGetNext(jobj) != NULL) {
            jobj = HSD_JObjGetNext(jobj);
        } else {
            while (1) {
                if (HSD_JObjGetParent(jobj) == NULL) {
                    jobj = NULL;
                    break;
                } else if (HSD_JObjGetNext(HSD_JObjGetParent(jobj)) != NULL) {
                    jobj = HSD_JObjGetNext(HSD_JObjGetParent(jobj));
                    break;
                } else {
                    jobj = HSD_JObjGetParent(jobj);
                }
            }
        }
    }
    return NULL;
}

void EndingCity_DisableGroundShadow(void)
{
    EndingCity* g = &endingCity;
    HSD_MObjClearFlags(g->shadow_dobjs[0] != NULL ? g->shadow_dobjs[0]->mobj : NULL, 0x4000000);
    HSD_MObjClearFlags(g->shadow_dobjs[1] != NULL ? g->shadow_dobjs[1]->mobj : NULL, 0x4000000);
}

void EndingCity_EnableGroundShadow(void)
{
    EndingCity* g = &endingCity;
    HSD_MObjSetFlags(g->shadow_dobjs[0] != NULL ? g->shadow_dobjs[0]->mobj : NULL, 0x4000000);
    HSD_MObjSetFlags(g->shadow_dobjs[1] != NULL ? g->shadow_dobjs[1]->mobj : NULL, 0x4000000);
}

void EndingCity_KirbyThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

static inline f32 FogGetStart(HSD_Fog* f) { return f != NULL ? f->start : -1.0f; }

static inline f32 FogGetEnd(HSD_Fog* f) { return f != NULL ? f->end : -1.0f; }

static inline void FogSetStart(HSD_Fog* f, f32 start) { if (f != NULL) f->start = start; }

static inline void FogSetEnd(HSD_Fog* f, f32 end) { if (f != NULL) f->end = end; }

/* the file's own small functions, inlined here (EndingCity_UpdateMachineShadow, EndingCity_UpdateKirbyShadow, EndingCity_HideMachine, EndingCity_HideKirby, ...); hide = JOBJ_HIDDEN (0x10)
 * on the model and its lbshadow deactivated, show = the reverse */
static inline void updateKirbyShadowPos(HSD_GObj* gobj)
{
    HSD_GObj* p = getModel(gobj)->shadow;
    Vec3 out;
    Vec3 b;
    HSD_JObj* jobj;
    getWorldPos(endingCity.kirby_shadow_joint, &out);
    jobj = endingCity.machine_gobjs[7]->hsd_obj;
    HSD_JObjGetTranslation(jobj, &b);
    out.x = 0.5 * (out.x + b.x);
    out.y = 0.5 * (out.y + b.y);
    out.z = 0.5 * (out.z + b.z);
    lbShadow_SetCenter(p, &out, 5.0f);
}

static inline void hideMachineShadow(s32 i)
{
    HSD_GObj* q = getModel(endingCity.machine_gobjs[i])->shadow;
    if (q != NULL) {
        lbShadow_Deactivate(q);
    }
}

static inline void showKirby(void)
{
    EndingCity* base = &endingCity;
    HSD_GObj* q;
    HSD_JObjClearFlagsAll(base->kirby_gobj->hsd_obj, 0x10);
    q = getModel(base->kirby_gobj)->shadow;
    if (q != NULL) {
        lbShadow_Activate(q);
    }
}

static inline void makeStage(EndingCity* g)
{
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    jobj = HSD_JObjLoadJoint(g->joints[0]);
    HSD_JObjAddAnimAll(jobj, endingCity.animjoints[0], NULL, NULL);
    HSD_JObjReqAnimAll(jobj, 0.0f);
    gobj = GObj_Create(0x1B, 0x1A, 0);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, EndingCity_ModelGX, 0x15, 2);
    HSD_GObj_SetupProc(gobj, EndingCity_UsblackThink, 1);
    endingCity.usblack_gobj = gobj;
    HSD_JObjSetFlags(GObj_GetJObjAtIndex(gobj, 3), 0x10);
}

static inline void makeLogo(void)
{
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    EndingCity* g;
    g = &endingCity;
    jobj = HSD_JObjLoadJoint(g->joints[1]);
    {
        Vec3 v = { 0.0f, 0.0f, 0.0f };
        HSD_JObjSetTranslate(jobj, &v);
    }
    gobj = GObj_Create(0x1B, 0x1A, 0);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, EndingCity_ModelGX, 0x15, 2);
    g->logo_gobj = gobj;
}

static inline void makeMachine(u32 idx)
{
    EndingCity* g = &endingCity;
    if (g->machine_joints[idx] != NULL) {
        HSD_JObj* jobj = HSD_JObjLoadJoint(g->machine_joints[idx]);
        HSD_GObj* gobj;
        EndingCityModel* model;
        EndingCityModel* m;
        HSD_JObjAddAnimAll(jobj, g->machine_animjoints[idx], g->machine_matanim_joints[idx], NULL);
        HSD_JObjReqAnimAll(jobj, 0.0f);
        gobj = GObj_Create(0x1B, 0x1A, 0);
        GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
        if (g->machine_ptc_joints[idx] != NULL) {
            HSD_GObj* gobj2;
            HSD_JObj* jobj2;
            jobj2 = HSD_JObjLoadJoint(g->machine_ptc_joints[idx]);
            gobj2 = GObj_Create(0x1B, 0x1A, 0);
            GObj_AddObject(gobj2, HSD_GObj_JObjKind, jobj2);
            GObj_SetupGXLink(gobj2, HSD_GObj_JObjCallback, 6, 1);
            HSD_JObjAddAnimAll(jobj2, g->machine_ptc_animjoints[idx], NULL, NULL);
            HSD_JObjReqAnimAll(jobj2, 0.0f);
            g->machine_ptc_gobjs[idx] = gobj2;
        } else {
            g->machine_ptc_gobjs[idx] = NULL;
        }
        model = HSD_ObjAlloc(&g->pool);
        GObj_InitUserData(gobj, 0x1B, EndingCity_FreeModel, model);
        model->idx = idx;
        m = gobj->user_data;
        m->shadow = lbShadow_Create(gobj);
        lbShadow_Deactivate(m->shadow);
        lbShadow_SetLightFromAbove(m->shadow);
        EndingCity_UpdateMachineShadow(gobj);
        HSD_GObj_SetupProc(gobj, EndingCity_UpdateMachineShadow, 0x15);
        GObj_SetupGXLink(gobj, HSD_GObj_JObjCallback, 6, 1);
        HSD_GObj_SetupProc(gobj, EndingCity_MachineThink, 1);
        HSD_GObjProcSetPauseFlagAll(gobj);
        g->machine_gobjs[idx] = gobj;
        EndingCity_HideMachine(idx);
    }
}

static inline HSD_JObj* kirbyJObj(void) { return endingCity.machine_gobjs[7]->hsd_obj; }

static inline void makeKirby(void)
{
    HSD_JObj* root;
    EndingCityModel* m;
    HSD_JObj* nj;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    EndingCity* g;
    g = &endingCity;
    jobj = HSD_JObjLoadJoint(g->joints[6]);
    HSD_JObjAddAnimAll(jobj, endingCity.animjoints[4], endingCity.matanim_joints[3], NULL);
    HSD_JObjReqAnimAll(jobj, 0.0f);
    gobj = GObj_Create(0x1B, 0x1A, 0);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    endingCity.kirby_shadow_joint = GObj_GetJObjAtIndex(gobj, 5);
    GObj_InitUserData(gobj, 0x1B, EndingCity_FreeModel, HSD_ObjAlloc(&endingCity.pool));
    m = gobj->user_data;
    root = gobj->hsd_obj;
    jobj = kirbyJObj();
    nj = HSD_JObjAlloc();
    HSD_JObjAddChild(nj, root);
    HSD_JObjAddChild(nj, jobj);
    HSD_GObjObjectUnlink(gobj);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, nj);
    m->shadow = lbShadow_Create(gobj);
    lbShadow_Deactivate(m->shadow);
    lbShadow_SetLightFromAbove(m->shadow);
    updateKirbyShadowPos(gobj);
    HSD_GObj_SetupProc(gobj, EndingCity_UpdateKirbyShadow, 0x15);
    HSD_GObjObjectUnlink(gobj);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, root);
    GObj_SetupGXLink(gobj, HSD_GObj_JObjCallback, 6, 1);
    HSD_GObj_SetupProc(gobj, EndingCity_KirbyThink, 1);
    g->kirby_gobj = gobj;
    EndingCity_HideKirby();
}

static inline void startKirbyOnMachine(EndingCity* g)
{
    EndingCity_ResumeMachine(7);
    HSD_GObjProcClearPauseFlagAll(g->kirby_gobj);
    EndingCity_ShowMachine(7);
    hideMachineShadow(7);
    showKirby();
}

static inline void makeGround(void)
{
    HSD_JObj* jobj2;
    HSD_DObj* d2;
    HSD_DObj* d1;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    EndingCity* g;
    g = &endingCity;
    jobj = HSD_JObjLoadJoint(g->joints[2]);
    {
        Vec3 v = { 0.7f, 0.7f, 0.7f };
        HSD_JObjSetScale(jobj, &v);
    }
    HSD_JObjAddAnimAll(jobj, g->animjoints[1], g->matanim_joints[0], NULL);
    HSD_JObjReqAnimAll(jobj, 0.0f);
    gobj = GObj_Create(0x1B, 0x1A, 0);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    JObj_EnableShadow(jobj);
    d1 = EndingCity_GetDObjAtIndex(jobj, 0x17);
    d2 = EndingCity_GetDObjAtIndex(jobj, 0x1F);
    g->shadow_dobjs[0] = EndingCity_GetDObjAtIndex(jobj, 0x42);
    g->shadow_dobjs[1] = EndingCity_GetDObjAtIndex(jobj, 0x43);
    g->x2D0 = 0;
    if (d1 != NULL) {
        HSD_MObjClearFlags(d1 != NULL ? d1->mobj : NULL, 0x04000000);
        HSD_MObjClearFlags(d2 != NULL ? d2->mobj : NULL, 0x04000000);
    }
    GObj_SetupGXLink(gobj, EndingCity_GroundGX, 1, 1);
    HSD_GObj_SetupProc(gobj, EndingCity_GroundThink, 1);
    jobj = GObj_GetJObjAtIndex(gobj, 0x95);
    jobj2 = GObj_GetJObjAtIndex(gobj, 0x9D);
    HSD_JObjRemoveAnimAll(jobj);
    HSD_JObjRemoveAnimAll(jobj2);
    lbCopyJointSRTAll(jobj, endingCity.joints[3]);
    lbCopyJointSRTAll(jobj2, endingCity.joints[4]);
    HSD_JObjAddAnimAll(jobj, endingCity.animjoints[2], endingCity.matanim_joints[1], NULL);
    HSD_JObjAddAnimAll(jobj2, endingCity.animjoints[3], endingCity.matanim_joints[2], NULL);
    HSD_JObjReqAnimAll(jobj, 0.0f);
    HSD_JObjReqAnimAll(jobj2, 0.0f);
    JObj_SetAllAOBJLoopByFlags(jobj, 0xFFFF);
    JObj_SetAllAOBJLoopByFlags(jobj2, 0xFFFF);
    JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, 1.0f);
    JObj_SetAllAOBJRateByFlags(jobj2, 0xFFFF, 1.0f);
    HSD_JObjAnimAll(jobj);
    HSD_JObjAnimAll(jobj2);
    g->ground_gobj = gobj;
}

static inline void makeBg(void)
{
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    EndingCity* g;
    g = &endingCity;
    jobj = HSD_JObjLoadJoint(g->joints[5]);
    {
        Vec3 v = { 0.7f, 0.7f, 0.7f };
        HSD_JObjSetScale(jobj, &v);
    }
    gobj = GObj_Create(0x1B, 0x1A, 0);
    GObj_AddObject(gobj, HSD_GObj_JObjKind, jobj);
    GObj_SetupGXLink(gobj, HSD_GObj_JObjCallback, 1, 1);
    g->bg_gobj = gobj;
}

static inline void makeFog(void)
{
    EndingCity* g;
    g = &endingCity;
    endingCity.fog = HSD_FogLoadDesc(g->fog_desc);
    FogSetStart(g->fog, 0.7f * FogGetStart(g->fog));
    FogSetEnd(g->fog, 0.7f * FogGetEnd(g->fog));
}

static inline void findUsblackJoint(EndingCity* g, u32 i)
{
    g->usblack_joints[i] = GObj_GetJObjAtIndex(g->usblack_gobj, EndingCity_GetUsblackJointIndex(i));
}

static inline void findUsblackJoints(void)
{
    s32 i;
    EndingCity* base;
    base = &endingCity;
    for (i = 0; i < 17; i++) {
        findUsblackJoint(base, i);
    }
}

void EndingCity_CreateModels(s32 arg0)
{
    EndingCity* g = &endingCity;
    s32 i;

    makeStage(g);
    makeLogo();
    for (i = 0; i < 17; i++) {
        makeMachine(i);
    }
    makeKirby();
    startKirbyOnMachine(g);
    findUsblackJoints();
    if (arg0 != 0) {
        makeGround();
        makeBg();
        makeFog();
    }
}

void EndingCity_StartFadeOut(s32 arg)
{
    EndingCity* g = &endingCity;
    if (g->fade == 0) {
        g->fade = lbfade_Create(0x20);
        lbfade_SetGXLink(g->fade, 0x15);
        lbfade_FadeOutToBlack(g->fade, arg);
        lbaudio_FadePrimaryBGMVolume(0, arg);
    }
}

s32 EndingCity_IsFadeFinished(void) {
    return lbfade_IsFinished(endingCity.fade) != 0;
}

BOOL EndingCity_IsFading(void) {
    return endingCity.fade != 0;
}
