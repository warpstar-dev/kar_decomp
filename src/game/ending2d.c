#include "types.h"
#include "game/ending2d.h"
#include "game/lbarchive.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/sislib.h"
#include "sysdolphin/baselib/archive.h"
#include "game/lbfade.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/lbaudio.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/tobj.h"

Ending2D* ending2D;
EndingParam* edAir2dParamTbl;
s32 var_ending2DDone;

s32 Ending2D_IsDone(void)
{
    return var_ending2DDone;
}

#define gp ending2D

void Ending2D_Init(void)
{
    s32 i;

    gp = HSD_Alloc(0x148);
    lbArchive_LoadGameFile(&gp->archive, "Ending2DAll.dat");
    lbArchive_LoadGameFile(&gp->param_archive, "Ending2DParam.dat");
    HSD_SisLib_LoadSisFile(0, "SisEnding2d.dat", "SIS_Ending2dData");
    gp->credits = HSD_Alloc(0x1C);
    gp->camera = HSD_Alloc(0x10);
    gp->ground = HSD_Alloc(8);
    gp->names = HSD_Alloc(0x64);
    Ending2D_CreditsInit(gp->credits);
    Ending2D_CameraInit(gp->camera);
    Ending2D_GroundInit(gp->ground);
    Ending2D_NamesInit(gp->names);
    for (i = 0; i < 5; i++) {
        gp->anim[i * 5 + 0].animjoint = 0;
        gp->anim[i * 5 + 0].matanim_joint = 0;
        gp->anim[i * 5 + 0].shapeanim_joint = 0;
        gp->anim[i * 5 + 1].animjoint = 0;
        gp->anim[i * 5 + 1].matanim_joint = 0;
        gp->anim[i * 5 + 1].shapeanim_joint = 0;
        gp->anim[i * 5 + 2].animjoint = 0;
        gp->anim[i * 5 + 2].matanim_joint = 0;
        gp->anim[i * 5 + 2].shapeanim_joint = 0;
        gp->anim[i * 5 + 3].animjoint = 0;
        gp->anim[i * 5 + 3].matanim_joint = 0;
        gp->anim[i * 5 + 3].shapeanim_joint = 0;
        gp->anim[i * 5 + 4].animjoint = 0;
        gp->anim[i * 5 + 4].matanim_joint = 0;
        gp->anim[i * 5 + 4].shapeanim_joint = 0;
    }
    lbArchive_LoadSections(gp->archive, &gp->ground->joint,
        "EndUeGround_TopN_joint",
        &gp->names->joint[0],
        "EndUeUSNameA_TopN_joint",
        &gp->names->joint[1],
        "EndUeUSNameB_TopN_joint",
        &gp->names->joint[2],
        "EndUeUSNameC_TopN_joint",
        &gp->names->joint[3],
        "EndUeUSNameD_TopN_joint",
        &gp->names->joint[4],
        "EndUeUSNameE_TopN_joint",
        &gp->names->joint[5],
        "EndUeUSNameF_TopN_joint",
        &gp->names->joint[6],
        "EndUeUSNameG_TopN_joint",
        &gp->names->joint[7],
        "EndUeNameCopy_TopN_joint",
        &gp->names->joint[8],
        "EndUeNameCopyStop_TopN_joint",
        &gp->names->joint[9],
        "EndUeNameDolphin_TopN_joint",
        &gp->names->joint[10],
        "EndUeUSNameAShadow_TopN_joint",
        &gp->names->joint[11],
        "EndUeUSNameBShadow_TopN_joint",
        &gp->names->joint[12],
        "EndUeUSNameCShadow_TopN_joint",
        &gp->names->joint[13],
        "EndUeUSNameDShadow_TopN_joint",
        &gp->names->joint[14],
        "EndUeUSNameEShadow_TopN_joint",
        &gp->names->joint[15],
        "EndUeUSNameFShadow_TopN_joint",
        &gp->names->joint[16],
        "EndUeUSNameGShadow_TopN_joint",
        &gp->names->joint[17],
        "EndUeNameCopyShadow_TopN_joint",
        &gp->names->joint[18],
        "EndUeNameCopyStopShadow_TopN_joint",
        &gp->names->joint[19],
        "EndUeNameDolphinShadow_TopN_joint",
        &gp->names->joint[20],
        "EndUeNameHal_TopN_joint",
        &gp->names->joint[21],
        "EndUeNameNinten_TopN_joint",
        &gp->names->joint[22],
        "EndUeNamePushShadow_TopN_joint",
        &gp->camera->shake_joint,
        "EndUeShake_TopN_joint",
        &gp->anim[0].animjoint,
        "EndUeNameA_TopN_ACTION_NameA_animjoint",
        &gp->anim[1].animjoint,
        "EndUeNameB_TopN_ACTION_NameB_animjoint",
        &gp->anim[2].animjoint,
        "EndUeNameC_TopN_ACTION_NameC_animjoint",
        &gp->anim[3].animjoint,
        "EndUeNameD_TopN_ACTION_NameD_animjoint",
        &gp->anim[4].animjoint,
        "EndUeNameE_TopN_ACTION_NameE_animjoint",
        &gp->anim[5].animjoint,
        "EndUeNameF_TopN_ACTION_NameF_animjoint",
        &gp->anim[6].animjoint,
        "EndUeNameG_TopN_ACTION_NameG_animjoint",
        &gp->anim[7].animjoint,
        "EndUeNameCopy_TopN_ACTION_NameCopy_animjoint",
        &gp->anim[8].animjoint,
        "EndUeNameCopyStop_TopN_ACTION_NameCopyStop_animjoint",
        &gp->anim[9].animjoint,
        "EndUeNameDolphin_TopN_ACTION_NameDolphin_animjoint",
        &gp->anim[10].animjoint,
        "EndUeNameAShadow_TopN_ACTION_NameAShadow_animjoint",
        &gp->anim[11].animjoint,
        "EndUeNameBShadow_TopN_ACTION_NameBShadow_animjoint",
        &gp->anim[12].animjoint,
        "EndUeNameCShadow_TopN_ACTION_NameCShadow_animjoint",
        &gp->anim[13].animjoint,
        "EndUeNameDShadow_TopN_ACTION_NameDShadow_animjoint",
        &gp->anim[14].animjoint,
        "EndUeNameEShadow_TopN_ACTION_NameEShadow_animjoint",
        &gp->anim[15].animjoint,
        "EndUeNameFShadow_TopN_ACTION_NameFShadow_animjoint",
        &gp->anim[16].animjoint,
        "EndUeNameGShadow_TopN_ACTION_NameGShadow_animjoint",
        &gp->anim[16].matanim_joint,
        "EndUeNameGShadow_TopN_ACTION_NameGShadow_matanim_joint",
        &gp->anim[17].animjoint,
        "EndUeNameCopyShadow_TopN_ACTION_NameCopyShadow_animjoint",
        &gp->anim[18].animjoint,
        "EndUeNameCopyStopShadow_TopN_ACTION_NameCopyStopShadow_animjoint",
        &gp->anim[19].animjoint,
        "EndUeNameDolphinShadow_TopN_ACTION_NameDolphinShadow_animjoint",
        &gp->anim[20].animjoint,
        "EndUeNameHal_TopN_ACTION_NameHal_animjoint",
        &gp->anim[21].animjoint,
        "EndUeNameNinten_TopN_ACTION_NameNinten_animjoint",
        &gp->anim[22].animjoint,
        "EndUeShake_TopN_ACTION_Shake_animjoint",
        &gp->anim[23].animjoint,
        "EndUeNamePushShadow_TopN_ACTION_Push_animjoint",
        &gp->anim[24].animjoint,
        "EndUeNamePushShadow_TopN_ACTION_UnPush_animjoint",
        0);
    lbArchive_LoadSections(gp->param_archive, &edAir2dParamTbl, "edAir2dParamTbl", 0);
}

void Ending2D_Create(void) {
    var_ending2DDone = 0;
    ending2D->fade = 0;
    Ending2D_CreditsCreate(ending2D->credits);
    Ending2D_CameraCreate(ending2D->camera);
    Ending2D_GroundCreate(ending2D->ground);
    Ending2D_NamesCreate(ending2D->names);
}

void Ending2D_Free(void) {
    if (ending2D != NULL) {
        lbfade_Destroy(ending2D->fade);
        Ending2D_CreditsFree(ending2D->credits);
        Ending2D_CameraFree(ending2D->camera);
        Ending2D_GroundFree(ending2D->ground);
        Ending2D_NamesFree(ending2D->names);
        HSD_Free(ending2D->credits);
        HSD_Free(ending2D->camera);
        HSD_Free(ending2D->ground);
        HSD_Free(ending2D->names);
        HSD_ArchiveFree(ending2D->archive);
        HSD_ArchiveFree(ending2D->param_archive);
        HSD_Free(ending2D);
        ending2D = NULL;
    }
}

void Ending2D_CreditsInit(Ending2DCredits* p) {
    if (p == NULL) {
        return;
    }
    p->gobj = NULL;
    p->next_kind = 2;
    p->timer = 0.0f;
    p->done = 0;
    p->a_pressed = 0;
    p->a_released = 0;
    p->a_held = 0;
}

void Ending2D_CreditsThink(HSD_GObj* gobj) {
    Ending2DCredits* s;
    s32 i;
    s32 hit;

    if (ending2D == NULL) {
        return;
    }
    s = ending2D->credits;
    if (s == NULL) {
        return;
    }
    hit = 0;
    for (i = 0; i < 4; i++) {
        if (HSD_PadCopyStatus[(u8)i].button & 0x100) {
            if (s->a_held == 0) {
                s->a_pressed = 1;
            } else {
                s->a_pressed = 0;
            }
            hit = 1;
            s->a_held = 1;
            break;
        }
    }
    if (hit == 0) {
        if (s->a_held != 0) {
            s->a_released = 1;
        } else {
            s->a_released = 0;
        }
        s->a_held = 0;
    }
    for (i = 0; i < 4; i++) {
        if (HSD_PadCopyStatus[(u8)i].button & 0x1000) {
            s->done = 1;
            break;
        }
    }
    if (s->done != 0) {
        if (ending2D->fade == 0) {
            ending2D->fade = lbfade_Create(0x20);
            lbfade_SetGXLink(ending2D->fade, 0x15);
            lbfade_FadeOutToBlack(ending2D->fade, 0x3C);
            lbaudio_FadePrimaryBGMVolume(0, 0x3C);
            return;
        }
        if (lbfade_IsFinished(ending2D->fade) != 0) {
            var_ending2DDone = 1;
        }
    } else {
        if (s->next_kind > 0x34) {
            s->timer -= 1.0f;
        } else if (s->a_held != 0) {
            s->timer -= 0.5f;
        } else {
            s->timer -= 1.0f;
        }
        if (s->timer < 0.0f) {
            if (s->next_kind == 0x36) {
                s->done = 1;
                return;
            }
            Ending2D_AddName(ending2D->names, s->next_kind);
            {
                s32 idx = s->next_kind - 2;
                s->timer = edAir2dParamTbl[idx].time;
            }
            s->next_kind++;
        }
    }
}

void Ending2D_CreditsCreate(Ending2DCredits* p) {
    if (p->gobj == NULL) {
        p->gobj = GObj_Create(0x1B, 0x1A, 0);
        HSD_GObj_SetupProc(p->gobj, Ending2D_CreditsThink, 0);
    }
}

void Ending2D_CreditsFree(Ending2DCredits* p) {
    HSD_GObjFree(p->gobj);
    p->gobj = NULL;
}

void Ending2D_CameraInit(Ending2DCamera* p) {
    p->gobj = NULL;
    p->shake = NULL;
    p->shake_joint = NULL;
    p->shake_request = 0;
}

void Ending2D_CameraThink(HSD_GObj* gobj) {
    HSD_JObj* j;
    Ending2DCamera* e;
    HSD_CObj* cobj;
    cobj = gobj->hsd_obj;
    if (cobj == NULL) {
        return;
    }
    if (ending2D == NULL || (e = ending2D->camera) == NULL) {
        return;
    }
    if (e->shake_request != 0) {
        j = e->shake;
        if (ending2D != NULL) {
            HSD_JObjAddAnimAll(j, ending2D->anim[22].animjoint, ending2D->anim[22].matanim_joint, ending2D->anim[22].shapeanim_joint);
            HSD_JObjReqAnimAll(j, 0.0f);
            HSD_JObjAnimAll(j);
        }
        e->shake_request = 0;
    }
    HSD_JObjAnimAll(e->shake);
    HSD_CObjSetInterest(cobj, &e->shake->translate);
    if (e->shake->aobj != NULL && (HSD_AObjGetFlags(e->shake->aobj) & AOBJ_NO_ANIM)) {
        HSD_JObjRemoveAnim(e->shake);
    }
}

#include "sysdolphin/baselib/wobj.h"

HSD_WObjDesc var_ending2DEyeDesc = { NULL, { 0.0f, 160.0f, 20.0f }, NULL };
HSD_WObjDesc var_ending2DInterestDesc = { NULL, { 0.0f, 0.0f, 3.0f }, NULL };
HSD_CameraDescPerspective Ending2D_CameraDesc = {
    NULL, 0, PROJ_PERSPECTIVE, { 0, 640, 0, 480 }, { 0, 640, 0, 480 },
    &var_ending2DEyeDesc, &var_ending2DInterestDesc, 0.0f, NULL,
    0.1f, 32768.0f, 20.0f, 1.18f,
};
/* the same descriptor as the 3D ending's var_ending3DImageTObjDesc; nothing reads it */
HSD_TObjDesc var_ending2DImageTObjDesc = {
    NULL, NULL, 0xFF, 4, { 0.0f, 0.0f, 0.0f }, { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, 0, 0, 1, 1, 0x360010, 1.0f, 1, NULL, NULL, NULL, NULL,
};

void Ending2D_CameraCreate(Ending2DCamera* s) {
    HSD_CObj* cobj;
    if (s->gobj == NULL) {
        s->gobj = GObj_Create(3, 0x11, 0);
        cobj = HSD_CObjLoadDesc((HSD_CObjDesc*)&Ending2D_CameraDesc);
        GObj_AddObject(s->gobj, HSD_GObj_CameraKind, cobj);
        s->shake = HSD_JObjLoadJoint(s->shake_joint);
        GObj_SetupGXLinkMax(s->gobj, GObj_RenderCamera, 5);
        s->gobj->gxlink_prios = 0x202000;
        HSD_GObj_SetupProc(s->gobj, Ending2D_CameraThink, 1);
    }
}

void Ending2D_CameraFree(Ending2DCamera* p) {
    HSD_GObjFree(p->gobj);
    p->gobj = NULL;
    HSD_JObjUnref(p->shake);
}

void Ending2D_GroundInit(Ending2DGround* p) {
    p->gobj = NULL;
    p->joint = NULL;
}

void Ending2D_GroundCreate(Ending2DGround* s) {
    HSD_JObj* jobj;
    if (s->gobj == NULL) {
        jobj = HSD_JObjLoadJoint(s->joint);
        s->gobj = GObj_Create(0x1B, 0x1A, 0);
        GObj_AddObject(s->gobj, HSD_GObj_JObjKind, jobj);
        GObj_SetupGXLink(s->gobj, HSD_GObj_JObjCallback, 0x15, 1);
    }
}

void Ending2D_GroundFree(Ending2DGround* p) {
    HSD_GObjFree(p->gobj);
    p->gobj = NULL;
}

void Ending2D_NamesInit(Ending2DNames* s) {
    int i;
    for (i = 0; i < 0x17; i++) {
        s->joint[i] = NULL;
    }
    s->list = NULL;
    s->gobj = NULL;
}

void Ending2D_NamesDraw(void* unused, u32 x) {
    Ending2DNode* n;
    if (ending2D != NULL && ending2D->names != NULL) {
        for (n = ending2D->names->list; n != NULL; n = n->next) {
            HSD_JObjDispAll(n->j1, 0, HSD_GObj_GetRenderMask(x), 0);
            HSD_JObjDispAll(n->j0, 0, HSD_GObj_GetRenderMask(x), 0);
        }
    }
}

#define G ending2D

static inline s32 getX18(void)
{
    if (G == NULL || G->credits == NULL) {
        return 0;
    }
    return G->credits->a_held;
}

static inline s32 getX10(void)
{
    if (G == NULL || G->credits == NULL) {
        return 0;
    }
    return G->credits->a_pressed;
}

static inline s32 getX14(void)
{
    if (G == NULL || G->credits == NULL) {
        return 0;
    }
    return G->credits->a_released;
}

static inline void addAnim(HSD_JObj* jobj, s32 i)
{
    if (G != NULL) {
        HSD_JObjAddAnimAll(jobj, G->anim[23 + i].animjoint, G->anim[23 + i].matanim_joint, G->anim[23 + i].shapeanim_joint);
        HSD_JObjReqAnimAll(jobj, 0.0f);
        HSD_JObjAnimAll(jobj);
    }
}

static inline void updateCommon(Ending2DNode* n)
{
    if (getX18()) {
        n->rate = 0.5f;
    } else {
        n->rate = 1.0f;
    }
    if (getX10()) {
        addAnim(n->j2, 0);
    }
    if (getX14()) {
        addAnim(n->j2, 1);
    }
}

static inline void signal(void)
{
    if (G != NULL && G->camera != NULL) {
        G->camera->shake_request = 1;
    }
}

static inline void checkFrame(Ending2DNode* n, HSD_JObj* j0, f32 lim, s32 a, s32 c)
{
    HSD_AObj* aobj;
    if (n->hit_played == 0) {
        aobj = j0->aobj;
        if (aobj != NULL) {
            if (HSD_AObjGetCurrFrame(aobj) > lim) {
                lbaudio_PlaySFXVolumePan(a, 0xFF, c);
                signal();
                n->hit_played = 1;
            }
        }
    }
}

static inline Ending2DNode* removeNode(Ending2DNode* n)
{
    Ending2DNode* cur;
    Ending2DNode* prev = NULL;
    Ending2DNames* list = G->names;
    Ending2DNode* next;

    for (cur = list->list; cur != NULL; cur = cur->next) {
        if (cur == n) {
            if (prev != NULL) {
                prev->next = cur->next;
            } else {
                list->list = cur->next;
            }
            next = cur->next;
            HSD_Free(n);
            return next;
        }
        prev = cur;
    }
    return NULL;
}

static inline f32 __ir2(f32 v) { return v; }
static inline f32 __ir3(f32 v) { return v; }
void Ending2D_NamesThink(void)
{
    Ending2DNode* n;
    HSD_JObj* j0;
    f32 s;

    if (G->names == NULL) {
        return;
    }
    n = G->names->list;
    while (n != NULL) {
        j0 = n->j0;
        if (j0 == NULL) {
            continue;
        }
        switch (n->kind) {
        case 0:
        case 1:
        case 2:
            updateCommon(n);
            break;
        case 3:
            checkFrame(n, j0, 99.0f, SFX_a2d_ending_hit, 0x3F);
            updateCommon(n);
            break;
        case 4:
            checkFrame(n, j0, 101.0f, SFX_a2d_ending_hit, 0x88);
            updateCommon(n);
            break;
        case 5:
            updateCommon(n);
            break;
        case 6:
            checkFrame(n, j0, 100.0f, SFX_a2d_ending_crash, 0x3F);
            updateCommon(n);
            break;
        case 7:
            break;
        }
        HSD_ForeachAnim(n->j0, 6, 0xFFFF, HSD_AObjSetRate, 1, n->rate);
        HSD_ForeachAnim(n->j1, 6, 0xFFFF, HSD_AObjSetRate, 1, n->rate);
        HSD_JObjAnimAll(n->j0);
        HSD_JObjAnimAll(n->j1);
        HSD_JObjAnimAll(n->j2);
        if (n->j1 != NULL) {
            s = HSD_JObjGetScaleX(n->j1);
            HSD_JObjAddTranslationX(n->j1, (1.0f + HSD_JObjGetTranslationX(n->j2->child)) * __ir2(s));
            s = HSD_JObjGetScaleY(n->j1);
            HSD_JObjAddTranslationY(n->j1, (1.0f + HSD_JObjGetTranslationY(n->j2->child)) * __ir3(s));
        }
        if (n->free_at_end != 0 && (HSD_AObjGetFlags(n->j0->aobj) & AOBJ_NO_ANIM)) {
            if (n->j0 != NULL) {
                HSD_JObjUnref(n->j0);
            }
            if (n->j1 != NULL) {
                HSD_JObjUnref(n->j1);
            }
            n = removeNode(n);
        } else {
            n = n->next;
        }
    }
}

#undef G

void Ending2D_NamesCreate(Ending2DNames* p)
{
    p->gobj = GObj_Create(0x1B, 0x1A, 0);
    HSD_GObj_SetupProc(p->gobj, (HSD_GObjEvent)Ending2D_NamesThink, 1);
    GObj_SetupGXLink(p->gobj, (GObj_RenderFunc)Ending2D_NamesDraw, 0x15, 2);
}

s32 var_endingNameAnimWeights[] = { 28, 28, 28, 8, 8, 27, 1 };

#define G ending2D

static inline void play(HSD_JObj* j, u32 idx) {
    if (G != NULL) {
        HSD_JObjAddAnimAll(j, G->anim[idx].animjoint, G->anim[idx].matanim_joint, G->anim[idx].shapeanim_joint);
        HSD_JObjReqAnimAll(j, 0.0f);
        HSD_JObjAnimAll(j);
    }
}

static inline void addNode(HSD_JObj* j0, HSD_JObj* j1, HSD_JObj* j2, s32 kind, s32 free_at_end) {
    Ending2DNames* o = G->names;
    Ending2DNode* n = HSD_Alloc(0x20);
    n->j0 = j0;
    n->j1 = j1;
    n->j2 = j2;
    n->kind = kind;
    n->rate = 1.0f;
    n->free_at_end = free_at_end;
    n->hit_played = 0;
    n->next = o->list;
    o->list = n;
}

static inline void getTo(s32 kind, HSD_Text** pt) {
    EndingParam* e = &edAir2dParamTbl[kind - 2];
    *pt = Ending3D_CreateText(kind, e->width, e->height);
}

static inline s32 pickRandom2(void) {
    s32 r = HSD_Randi(0x80) + 1;
    s32* tbl = var_endingNameAnimWeights;
    s32 sum = 0;
    s32 i = 0;
    while (1) {
        if (i > 6) {
            i = 0;
            break;
        }
        sum += *tbl;
        if (sum >= r) {
            break;
        }
        tbl++;
        i++;
    }
    return i;
}

void Ending2D_AddName(Ending2DNames* d, s32 kind) {
    HSD_JObj* j0;
    HSD_JObj* j1;
    HSD_JObj* j2;
    HSD_Text* t;
    HSD_ImageDesc* m;
    s32 i;
    s32 sum;
    s32 r;
    s32* p;

    i = pickRandom2();
    switch (kind) {
    case 0x2a:
    case 0x36:
        j0 = HSD_JObjLoadJoint(d->joint[9]);
        j1 = HSD_JObjLoadJoint(d->joint[19]);
        j2 = HSD_JObjLoadJoint(d->joint[22]);
        play(j0, 9);
        play(j1, 19);
        if (getX18()) {
            play(j2, 23);
        }
        addNode(j0, j1, j2, 2, 1);
        break;
    case 2:
        j0 = HSD_JObjLoadJoint(d->joint[7]);
        j1 = HSD_JObjLoadJoint(d->joint[17]);
        j2 = HSD_JObjLoadJoint(d->joint[22]);
        HSD_JObjSetScaleX(j0, 0.5f);
        HSD_JObjSetScaleX(j1, 0.5f);
        HSD_JObjSetScaleX(j2, 0.5f);
        play(j0, 7);
        play(j1, 17);
        if (getX18()) {
            play(j2, 23);
        }
        getTo(kind, &t);
        m = Ending3D_CreateTextImage(t, 0);
        Ending3D_SetJObjImage(j0, m);
        Ending3D_SetJObjImage(j1, m);
        addNode(j0, j1, j2, 1, 1);
        HSD_SisLib_Destroy(t);
        break;
    case 0x33:
        j0 = HSD_JObjLoadJoint(d->joint[8]);
        j1 = HSD_JObjLoadJoint(d->joint[18]);
        j2 = HSD_JObjLoadJoint(d->joint[22]);
        HSD_JObjSetScaleZ(j0, 1.3f);
        HSD_JObjSetScaleX(j0, 1.3f);
        HSD_JObjSetScaleZ(j1, 1.3f);
        HSD_JObjSetScaleX(j1, 1.3f);
        HSD_JObjSetScaleZ(j2, 1.3f);
        HSD_JObjSetScaleX(j2, 1.3f);
        play(j0, 8);
        play(j1, 18);
        if (getX18()) {
            play(j2, 23);
        }
        getTo(kind, &t);
        m = Ending3D_CreateTextImage(t, 0);
        Ending3D_SetJObjImage(j0, m);
        Ending3D_SetJObjImage(j1, m);
        addNode(j0, j1, j2, 1, 1);
        HSD_SisLib_Destroy(t);
        break;
    case 0x35:
        j0 = HSD_JObjLoadJoint(d->joint[20]);
        play(j0, 20);
        addNode(j0, NULL, NULL, 7, 0);
        break;
    case 0x34:
        j0 = HSD_JObjLoadJoint(d->joint[21]);
        play(j0, 21);
        addNode(j0, NULL, NULL, 7, 0);
        break;
    default:
        j0 = HSD_JObjLoadJoint(d->joint[i]);
        j1 = HSD_JObjLoadJoint(d->joint[10 + i]);
        j2 = HSD_JObjLoadJoint(d->joint[22]);
        play(j0, i);
        play(j1, i + 10);
        if (getX18()) {
            play(j2, 23);
        }
        getTo(kind, &t);
        m = Ending3D_CreateTextImage(t, 1);
        Ending3D_SetJObjImage(j0, m);
        Ending3D_SetJObjImage(j1, m);
        addNode(j0, j1, j2, i, 1);
        HSD_SisLib_Destroy(t);
        break;
    }
}

void Ending2D_NamesFree(Ending2DNames* self)
{
    Ending2DNode* n;
    if (self != NULL) {
        for (n = self->list; n != NULL;) {
            if (n->j0 != NULL) {
                HSD_JObjUnref(n->j0);
            }
            if (n->j1 != NULL) {
                HSD_JObjUnref(n->j1);
            }
            if (n->j2 != NULL) {
                HSD_JObjUnref(n->j2);
            }
            n = removeNode(n);
        }
        HSD_GObjFree(self->gobj);
    }
}

