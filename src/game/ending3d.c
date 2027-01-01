#include "types.h"
#include "game/ending3d.h"
#include "game/lbarchive.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/sislib.h"
#include "sysdolphin/baselib/archive.h"
#include "game/lbfade.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/wobj.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/object.h"
#include "sysdolphin/baselib/class.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/debug.h"
#include "game/lbaudio.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/initialize.h"
#include "game/lbhvqm.h"
#include "dolphin/gx.h"
#include "dolphin/os.h"
#include "sysdolphin/baselib/dobj.h"
#include "sysdolphin/baselib/tobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ending2d.h"
#include "msl/string.h"

extern HSD_CameraDescPerspective Ending3D_CameraDesc;
extern u8 Ending3D_MovieTObjDesc[];

Ending3D* ending3D;
EndingParam* edAirParamTbl;
s32 var_ending3DDone;

s32 Ending3D_IsDone(void)
{
    return var_ending3DDone;
}

/* The 3D ending: loader, camera, credits, back, names and screen.
 * Ending3D_CameraEyeDesc starts at 4 mod 8 right behind the last string of the loader's .data: one object. */

#define gp ending3D

void Ending3D_Init(void)
{
    s32 i;

    gp = HSD_Alloc(0xB0);
    lbArchive_LoadGameFile(&gp->archive, "Ending3DAll.dat");
    lbArchive_LoadGameFile(&gp->param_archive, "Ending3DParam.dat");
    HSD_SisLib_LoadSisFile(0, "SisEnding3d.dat", "SIS_Ending3dData");
    gp->camera = HSD_Alloc(4);
    gp->credits = HSD_Alloc(0x20);
    gp->back = HSD_Alloc(8);
    gp->names = HSD_Alloc(0x24);
    gp->screen = HSD_Alloc(0x24);
    Ending3D_CameraInit(gp->camera);
    Ending3D_CreditsInit(gp->credits);
    Ending3D_BackInit(gp->back);
    Ending3D_NamesInit(gp->names);
    Ending3D_ScreenInit(gp->screen);
    for (i = 0; i < 2; i++) {
        gp->anim[i * 6 + 0].animjoint = 0;
        gp->anim[i * 6 + 0].matanim_joint = 0;
        gp->anim[i * 6 + 0].shapeanim_joint = 0;
        gp->anim[i * 6 + 1].animjoint = 0;
        gp->anim[i * 6 + 1].matanim_joint = 0;
        gp->anim[i * 6 + 1].shapeanim_joint = 0;
        gp->anim[i * 6 + 2].animjoint = 0;
        gp->anim[i * 6 + 2].matanim_joint = 0;
        gp->anim[i * 6 + 2].shapeanim_joint = 0;
        gp->anim[i * 6 + 3].animjoint = 0;
        gp->anim[i * 6 + 3].matanim_joint = 0;
        gp->anim[i * 6 + 3].shapeanim_joint = 0;
        gp->anim[i * 6 + 4].animjoint = 0;
        gp->anim[i * 6 + 4].matanim_joint = 0;
        gp->anim[i * 6 + 4].shapeanim_joint = 0;
        gp->anim[i * 6 + 5].animjoint = 0;
        gp->anim[i * 6 + 5].matanim_joint = 0;
        gp->anim[i * 6 + 5].shapeanim_joint = 0;
    }
    lbArchive_LoadSections(gp->archive, &gp->back->joint, "EndAirBack_TopN_joint",
        &gp->names->joint[0], "EndAirUSNameA_TopN_joint",
        &gp->names->joint[1], "EndAirUSNameB_TopN_joint",
        &gp->names->joint[2], "EndAirNameCopy_TopN_joint",
        &gp->names->joint[3], "EndAirNameCopySlow_TopN_joint",
        &gp->names->joint[4], "EndAirNameDolphin_TopN_joint",
        &gp->names->joint[5], "EndAirLogo_TopN_joint",
        &gp->names->joint[6], "EndAirRot_TopN_joint",
        &gp->screen->screen_joint, "EndAirScreen_TopN_joint",
        &gp->screen->rot_joint, "EndAirRot_TopN_joint",
        &gp->anim[0].animjoint, "EndAirBack_TopN_ACTION_BackMovie_animjoint",
        &gp->anim[1].animjoint, "EndAirNameA_TopN_ACTION_NameAUp_animjoint",
        &gp->anim[1].matanim_joint, "EndAirNameA_TopN_ACTION_NameAUp_matanim_joint",
        &gp->anim[2].animjoint, "EndAirNameB_TopN_ACTION_NameBUp_animjoint",
        &gp->anim[2].matanim_joint, "EndAirNameB_TopN_ACTION_NameBUp_matanim_joint",
        &gp->anim[3].animjoint, "EndAirNameCopy_TopN_ACTION_NameCopyUp_animjoint",
        &gp->anim[3].matanim_joint, "EndAirNameCopy_TopN_ACTION_NameCopyUp_matanim_joint",
        &gp->anim[4].animjoint, "EndAirNameCopySlow_TopN_ACTION_NameCopySlowUp_animjoint",
        &gp->anim[4].matanim_joint, "EndAirNameCopySlow_TopN_ACTION_NameCopySlowUp_matanim_joint",
        &gp->anim[5].animjoint, "EndAirNameDolphin_TopN_ACTION_NameDolphinUp_animjoint",
        &gp->anim[5].matanim_joint, "EndAirNameDolphin_TopN_ACTION_NameDolphinUp_matanim_joint",
        &gp->anim[6].animjoint, "EndAirLogo_TopN_ACTION_Open_animjoint",
        &gp->anim[6].matanim_joint, "EndAirLogo_TopN_ACTION_Open_matanim_joint",
        &gp->anim[7].animjoint, "EndAirScreen_TopN_ACTION_Shake_animjoint",
        &gp->anim[7].matanim_joint, "EndAirScreen_TopN_ACTION_Shake_matanim_joint",
        &gp->anim[8].animjoint, "EndAirScreen_TopN_ACTION_OpenLR_animjoint",
        &gp->anim[8].matanim_joint, "EndAirScreen_TopN_ACTION_OpenLR_matanim_joint",
        &gp->anim[9].animjoint, "EndAirScreen_TopN_ACTION_OpenRL_animjoint",
        &gp->anim[9].matanim_joint, "EndAirScreen_TopN_ACTION_OpenRL_matanim_joint",
        &gp->anim[10].animjoint, "EndAirRot_TopN_ACTION_OpenLR_animjoint",
        &gp->anim[11].animjoint, "EndAirRot_TopN_ACTION_OpenRL_animjoint",
        0);
    lbArchive_LoadSections(gp->param_archive, &edAirParamTbl, "edAirParamTbl\0\0", 0);
}

#undef gp

void Ending3D_Create(void) {
    var_ending3DDone = 0;
    ending3D->fade = 0;
    Ending3D_CameraCreate(ending3D->camera);
    Ending3D_BackCreate(ending3D->back);
    Ending3D_ScreenCreate(ending3D->screen);
    Ending3D_NamesCreate(ending3D->names);
    Ending3D_CreditsCreate(ending3D->credits);
}

void Ending3D_Free(void) {
    if (ending3D != NULL) {
        lbfade_Destroy(ending3D->fade);
        Ending3D_CameraFree(ending3D->camera);
        Ending3D_CreditsFree(ending3D->credits);
        Ending3D_BackFree(ending3D->back);
        Ending3D_NamesFree(ending3D->names);
        Ending3D_ScreenFree(ending3D->screen);
        HSD_Free(ending3D->camera);
        HSD_Free(ending3D->credits);
        HSD_Free(ending3D->back);
        HSD_Free(ending3D->names);
        HSD_Free(ending3D->screen);
        HSD_ArchiveFree(ending3D->archive);
        HSD_ArchiveFree(ending3D->param_archive);
        HSD_Free(ending3D);
        ending3D = NULL;
    }
}

void Ending3D_CameraInit(Ending3DCamera* p) {
    p->gobj = NULL;
}

void Ending3D_CameraCreate(Ending3DCamera* camera) {
    HSD_CObj* cobj;
    camera->gobj = GObj_Create(3, 0x11, 0);
    cobj = HSD_CObjLoadDesc((HSD_CObjDesc*)&Ending3D_CameraDesc);
    GObj_AddObject(camera->gobj, HSD_GObj_CameraKind, cobj);
    GObj_SetupGXLinkMax(camera->gobj, GObj_RenderCamera, 5);
    camera->gobj->gxlink_prios = 0x200000;
}

void Ending3D_CameraFree(Ending3DCamera* camera) {
    HSD_GObjFree(camera->gobj);
    camera->gobj = NULL;
}

/* a model of the ending scene on frame 0 of its animation; a plain static in front of Ending3D_CreditsInit, so that its 0.0f opens the pool */
static void initAnim(HSD_JObj* j, s32 anim)
{
    if (ending3D != NULL) {
        HSD_JObjAddAnimAll(j, ending3D->anim[anim].animjoint, ending3D->anim[anim].matanim_joint, ending3D->anim[anim].shapeanim_joint);
        HSD_JObjReqAnimAll(j, 0.0f);
        HSD_JObjAnimAll(j);
    }
}

void Ending3D_CreditsInit(Ending3DCredits* p) {
    p->gobj = NULL;
    p->screen_side = 0;
    p->name_side = 0;
    p->flip_timer = 0x3C0;
    p->name_timer = 0;
    p->entry = 2;
    p->fade_out = 0;
    p->anim_rate = 1.0f;
}

#define GG ending3D

void Ending3D_CreditsThink(HSD_GObj* gobj) {
    s32 r;
    s32 i;
    Ending3DCredits* p;

    r = 0;
    p = GG->credits;
    for (i = 0; i < 4; i++) {
        if (HSD_PadCopyStatus[(u8)i].button & 0x100) {
            r = 1;
        }
        if (HSD_PadCopyStatus[(u8)i].button & 0x200) {
            r = 2;
            break;
        }
    }
    switch (r) {
    case 1:
        p->anim_rate = 6.0f;
        break;
    case 2:
        p->anim_rate = 0.0f;
        break;
    case 0:
    default:
        p->anim_rate = 1.0f;
        break;
    }
    for (i = 0; i < 4; i++) {
        if (HSD_PadCopyStatus[(u8)i].button & 0x1000) {
            p->fade_out = 1;
            break;
        }
    }
    if (p->fade_out != 0) {
        if (GG->fade == 0) {
            Ending3D* g;
            s32 a = lbfade_Create(0x20);
            g = GG;
            g->fade = a;
            lbfade_SetGXLink(GG->fade, 0x15);
            lbfade_FadeOutToBlack(GG->fade, 0x3C);
            lbaudio_FadePrimaryBGMVolume(0, 0x3C);
            return;
        }
        if (lbfade_IsFinished(GG->fade) != 0) {
            Ending3DScreen* q = Ending3D_GetScreen();
            lbhvqm_ExitMovie(q->movie);
            if (lbhvqm_IsMovieRunning(q->movie) == 0) {
                lbhvqm_CloseMovie(q->movie);
                q->movie = 0;
                var_ending3DDone = 1;
            }
        }
    } else {
        p->name_timer -= (s32)p->anim_rate;
        p->flip_timer -= (s32)p->anim_rate;
        if (p->name_timer < 0) {
            switch (p->entry) {
            case 0x5B:
                p->fade_out = 1;
                return;
            case 2:
                Ending3D_AddName(GG->names, 2, p->entry);
                break;
            case 0x58:
                Ending3D_AddName(GG->names, 3, p->entry);
                break;
            case 0x4D:
                Ending3D_AddName(GG->names, 4, p->entry);
                break;
            case 0x59:
                Ending3D_AddName(GG->names, 5, p->entry);
                break;
            case 0x5A:
                break;
            default:
                {
                    Ending3DCredits* const credits = p; /* entry is loaded again for the call */
                    Ending3D_AddName(GG->names, p->name_side, credits->entry);
                }
                if (p->name_side == 0) {
                    p->name_side = 1;
                } else if (p->name_side == 1) {
                    p->name_side = 0;
                }
                break;
            }
            p->name_timer = ((EndingParam*)((u8*)edAirParamTbl + (p->entry - 2) * 6))->time;
            p->entry++;
            if (p->entry == 0x59) {
                Ending3D_CloseScreen(GG->screen);
                p->flip_timer = p->name_timer - 0x50;
            }
        }
        if (p->flip_timer < 0) {
            Ending3D_FlipScreen(GG->screen, p->screen_side);
            Ending3D_FlipNames(GG->names, p->screen_side);
            if (p->screen_side == 0) {
                p->screen_side = 1;
            } else {
                p->screen_side = 0;
            }
            p->flip_timer = 0x3C0;
        }
    }
}

void Ending3D_CreditsCreate(Ending3DCredits* p) {
    p->gobj = GObj_Create(0x1B, 0x1A, 0);
    HSD_GObj_SetupProc(p->gobj, Ending3D_CreditsThink, 0);
}

void Ending3D_CreditsFree(Ending3DCredits* p) {
    HSD_GObjFree(p->gobj);
    p->gobj = NULL;
}

void Ending3D_BackInit(Ending3DBack* p) {
    p->joint = NULL;
    p->gobj = NULL;
}

void Ending3D_BackThink(HSD_GObj* gobj) {
    HSD_JObj* j = gobj->hsd_obj;
    f32 f;
    Ending3DCredits* q;
    if (ending3D != NULL && (q = ending3D->credits) != NULL) {
        f = q->anim_rate;
    } else {
        f = 0.0f;
    }
    Ending3D_SetAnimRate(j, f);
    HSD_JObjAnimAll(j);
}

void Ending3D_BackCreate(Ending3DBack* s) {
    HSD_JObj* j = HSD_JObjLoadJoint(s->joint);
    initAnim(j, 0);
    s->gobj = GObj_Create(0x1B, 0x1A, 0);
    GObj_AddObject(s->gobj, HSD_GObj_JObjKind, j);
    HSD_GObj_SetupProc(s->gobj, Ending3D_BackThink, 1);
    GObj_SetupGXLink(s->gobj, HSD_GObj_JObjCallback, 0x15, 1);
}

void Ending3D_BackFree(Ending3DBack* p) {
    HSD_GObjFree(p->gobj);
    p->gobj = NULL;
}

void Ending3D_NamesDraw(HSD_GObj* gobj, u32 pass) {
    Ending3DNode* n = ending3D->names->list;
    while (n != NULL) {
        HSD_JObjDispAll(n->jobj, 0, HSD_GObj_GetRenderMask(pass), 0);
        n = n->next;
    }
}

void Ending3D_NamesInit(Ending3DNames* p) {
    p->gobj = NULL;
    p->joint[0] = NULL;
    p->joint[1] = NULL;
    p->joint[2] = NULL;
    p->joint[3] = NULL;
    p->joint[4] = NULL;
    p->joint[5] = NULL;
    p->joint[6] = NULL;
    p->list = NULL;
}

static inline Ending3DNode* freeNameNode(Ending3DNode* n) {
    Ending3DNode* cur;
    Ending3DNames* list = ending3D->names;
    Ending3DNode* prev = NULL;
    Ending3DNode* next;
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

void Ending3D_NamesThink(HSD_GObj* gobj) {
    HSD_JObj* j = gobj->hsd_obj;
    Ending3DNames* list = ending3D->names;
    HSD_JObj* saved;
    Ending3DNode* n;
    f32 f;
    if (ending3D != NULL && ending3D->credits != NULL) {
        f = ending3D->credits->anim_rate;
    } else {
        f = 0.0f;
    }
    Ending3D_SetAnimRate(j, f);
    HSD_JObjAnimAll(j);
    if (j != NULL && j->child != NULL) {
        saved = j->child->child;
        j->child->child = NULL;
        if (j != NULL && (HSD_AObjGetFlags(j->aobj) & AOBJ_NO_ANIM)) {
            HSD_JObjRemoveAnimAll(j);
        }
        j->child->child = saved;
    }
    n = list->list;
    while (n != NULL) {
        if (j != n->jobj && (HSD_AObjGetFlags(n->jobj->aobj) & AOBJ_NO_ANIM)) {
            HSD_JObjRemove(n->jobj);
            n = freeNameNode(n);
        } else {
            n = n->next;
        }
    }
}

void Ending3D_NamesCreate(Ending3DNames* s) {
    HSD_JObj* j = HSD_JObjLoadJoint(s->joint[6]);
    if (ending3D != NULL) {
        HSD_JObjAddAnimAll(j, ending3D->anim[11].animjoint, ending3D->anim[11].matanim_joint, ending3D->anim[11].shapeanim_joint);
        HSD_JObjReqAnimAll(j, 20.0f);
        HSD_JObjAnimAll(j);
    }
    HSD_AObjClearFlags(j->aobj, AOBJ_LOOP);
    s->gobj = GObj_Create(0x1B, 0x1A, 0);
    HSD_GObj_SetupProc(s->gobj, Ending3D_NamesThink, 1);
    GObj_AddObject(s->gobj, HSD_GObj_JObjKind, j);
    GObj_SetupGXLink(s->gobj, Ending3D_NamesDraw, 0x15, 2);
}

void Ending3D_NamesFree(Ending3DNames* s) {
    Ending3DNode* n;
    HSD_JObj* root;
    if (s->gobj == NULL) {
        return;
    }
    root = s->gobj->hsd_obj;
    n = s->list;
    while (n != NULL) {
        if (root != n->jobj) {
            HSD_JObjRemove(n->jobj);
        }
        n = freeNameNode(n);
    }
    HSD_GObjFree(s->gobj);
    s->gobj = NULL;
}

/* the ending camera (Ending3D_CameraCreate): a 640 x 480 perspective CObj desc, eye at (0, 0, 40) looking at the origin */
HSD_WObjDesc Ending3D_CameraEyeDesc = { NULL, { 0.0F, 0.0F, 40.0F }, NULL };
HSD_WObjDesc Ending3D_CameraInterestDesc = { NULL, { 0.0F, 0.0F, 0.0F }, NULL };

HSD_CameraDescPerspective Ending3D_CameraDesc = {
    NULL, 0, PROJ_PERSPECTIVE, { 0, 640, 0, 480 }, { 0, 640, 0, 480 },
    &Ending3D_CameraEyeDesc, &Ending3D_CameraInterestDesc, 0.0F, NULL,
    0.1F, 32768.0F, 71.99999237060547F, 1.18F,
};

#define CTX ending3D

static inline void pushNameNode(HSD_JObj* jobj) {
    Ending3DNames* list = CTX->names;
    Ending3DNode* n = HSD_Alloc(8);
    n->jobj = jobj;
    n->next = list->list;
    list->list = n;
}

void Ending3D_AddName(Ending3DNames* s, u8 kind, s32 id) {
    HSD_JObj* root;
    HSD_JObj* j;
    HSD_Text* r;
    s32 k;
    Ending3DNode* n;
    if (s->gobj == NULL) {
        return;
    }
    root = s->gobj->hsd_obj;
    switch (kind) {
    case 0:
        j = HSD_JObjLoadJoint(s->joint[0]);
        initAnim(j, 1);
        k = id - 2;
        HSD_JObjSetScaleX(j, (f32)edAirParamTbl[k].width / 400.0f);
        HSD_JObjSetScaleY(j, (f32)edAirParamTbl[k].height / 160.0f);
        r = Ending3D_CreateText(id, edAirParamTbl[k].width, edAirParamTbl[k].height);
        { HSD_ImageDesc* t = Ending3D_CreateTextImage(r, 1); Ending3D_SetJObjImage(j, t); }
        HSD_JObjAddChild(root->child, j);
        pushNameNode(j);
        HSD_SisLib_Destroy(r);
        break;
    case 1:
        j = HSD_JObjLoadJoint(s->joint[1]);
        initAnim(j, 2);
        k = id - 2;
        HSD_JObjSetScaleX(j, (f32)edAirParamTbl[k].width / 400.0f);
        HSD_JObjSetScaleY(j, (f32)edAirParamTbl[k].height / 160.0f);
        r = Ending3D_CreateText(id, edAirParamTbl[k].width, edAirParamTbl[k].height);
        Ending3D_SetJObjImage(j, Ending3D_CreateTextImage(r, 1));
        HSD_JObjAddChild(root->child, j);
        pushNameNode(j);
        HSD_SisLib_Destroy(r);
        break;
    case 2:
        j = HSD_JObjLoadJoint(s->joint[2]);
        initAnim(j, 3);
        HSD_JObjSetScaleX(j, 1.0f);
        HSD_JObjSetScaleY(j, 0.8f);
        k = id - 2;
        r = Ending3D_CreateText(id, edAirParamTbl[k].width, edAirParamTbl[k].height);
        Ending3D_SetJObjImage(j, Ending3D_CreateTextImage(r, 0));
        HSD_JObjAddChild(root->child, j);
        pushNameNode(j);
        HSD_SisLib_Destroy(r);
        break;
    case 3:
        j = HSD_JObjLoadJoint(s->joint[3]);
        initAnim(j, 4);
        HSD_JObjSetScaleX(j, 1.5f);
        HSD_JObjSetScaleY(j, 1.8f);
        k = id - 2;
        r = Ending3D_CreateText(id, edAirParamTbl[k].width, edAirParamTbl[k].height);
        Ending3D_SetJObjImage(j, Ending3D_CreateTextImage(r, 0));
        HSD_JObjAddChild(root->child, j);
        pushNameNode(j);
        HSD_SisLib_Destroy(r);
        break;
    case 4:
        j = HSD_JObjLoadJoint(s->joint[4]);
        initAnim(j, 5);
        HSD_JObjAddChild(root->child, j);
        pushNameNode(j);
        break;
    case 5:
        j = HSD_JObjLoadJoint(s->joint[5]);
        initAnim(j, 6);
        n = s->list;
        while (n != NULL) {
            if (n->jobj != NULL) {
                HSD_JObjRemove(n->jobj);
            }
            n = freeNameNode(n);
        }
        HSD_GObjObjectRemove(s->gobj);
        GObj_AddObject(s->gobj, HSD_GObj_JObjKind, j);
        pushNameNode(j);
        break;
    case 6:
        break;
    }
}

u8 Ending3D_MovieTObjDesc[0x5C] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00, 0x04,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x3F, 0x80, 0x00, 0x00,
    0x3F, 0x80, 0x00, 0x00, 0x3F, 0x80, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x00, 0x00,
    0x00, 0x55, 0x00, 0x10, 0x3F, 0x80, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00
};

/* the screen-capture camera: a 640 x 480 orthographic CObj desc, eye at (0, 0, 1) */
HSD_WObjDesc Ending3D_CaptureEyeDesc = { NULL, { 0.0F, 0.0F, 1.0F }, NULL };
HSD_WObjDesc Ending3D_CaptureInterestDesc = { NULL, { 0.0F, 0.0F, 0.0F }, NULL };

HSD_CameraDescFrustum Ending3D_CaptureCObjDesc = {
    NULL, 0, PROJ_ORTHO, { 0, 640, 0, 480 }, { 0, 640, 0, 480 },
    &Ending3D_CaptureEyeDesc, &Ending3D_CaptureInterestDesc, 0.0F, NULL,
    0.0F, 32768.0F, 0.0F, 480.0F, 0.0F, 640.0F,
};

void Ending3D_FlipNames(Ending3DNames* s, s32 flag) {
    HSD_JObj* j;
    HSD_JObj* c;
    HSD_JObj* saved;
    if (s->gobj == NULL) {
        return;
    }
    j = s->gobj->hsd_obj;
    if (j == NULL || (c = j->child) == NULL) {
        return;
    }
    saved = c->child;
    c->child = NULL;
    if (flag == 0) {
        if (ending3D != NULL) {
            HSD_JObjAddAnimAll(j, ending3D->anim[10].animjoint, ending3D->anim[10].matanim_joint, ending3D->anim[10].shapeanim_joint);
            HSD_JObjReqAnimAll(j, 0.0f);
            HSD_JObjAnimAll(j);
        }
    } else {
        if (ending3D != NULL) {
            HSD_JObjAddAnimAll(j, ending3D->anim[11].animjoint, ending3D->anim[11].matanim_joint, ending3D->anim[11].shapeanim_joint);
            HSD_JObjReqAnimAll(j, 0.0f);
            HSD_JObjAnimAll(j);
        }
    }
    HSD_AObjClearFlags(j->aobj, AOBJ_LOOP);
    j->child->child = saved;
}

static HSD_TObj* Ending3D_CreateMovieTObj(HSD_ImageDesc* imagedesc) {
    HSD_TObj* t = HSD_TObjLoadDesc((struct HSD_TObjDesc*)Ending3D_MovieTObjDesc);
    t->imagedesc = imagedesc;
    return t;
}

static void Ending3D_SetMovieTexture(HSD_JObj* jobj, HSD_ImageDesc* desc) {
    HSD_JObj* j;
    HSD_DObj* dobj;

    for (j = jobj; j != NULL; j = j->child) {
        HSD_JObjClearFlags(j, 0x701C0000);
        HSD_JObjSetFlags(j, 0x20080000);
        Ending3D_SetMovieTexture(j->next, desc);
        for (dobj = HSD_JObjGetDObj(j); dobj != NULL; dobj = dobj->next) {
            HSD_DObjClearFlags(dobj, 0xE);
            HSD_DObjSetFlags(dobj, 4);
            if (dobj->mobj != NULL && dobj->mobj->tobj != NULL) {
                dobj->mobj->rendermode &= ~0x6000;
                dobj->mobj->rendermode |= 0x60000000 | 0x6000;
                HSD_TObjInsertNext(dobj->mobj->tobj, Ending3D_CreateMovieTObj(desc));
                HSD_MObjCompileTev(dobj->mobj);
            }
        }
    }
}

Ending3DScreen* Ending3D_GetScreen(void) {
    if (ending3D != NULL && ending3D->screen != NULL) {
        return ending3D->screen;
    }
    return NULL;
}

void Ending3D_ScreenInit(Ending3DScreen* p) {
    p->movie = NULL;
    p->screen_joint = NULL;
    p->rot_joint = NULL;
    p->gobj = NULL;
    p->disp_jobj = NULL;
    p->shake_jobj = NULL;
    p->open_jobj = NULL;
    p->image = NULL;
    p->close_req = 0;
}

void Ending3D_ScreenDraw(HSD_GObj* gobj, u32 pass) {
    Ending3DScreen* p = ending3D->screen;
    HSD_JObjDispAll(p->disp_jobj, 0, HSD_GObj_GetRenderMask(pass), 0);
}

static inline void HSD_CObjRemove(HSD_CObj* cobj) {
    if (cobj != NULL) {
        if (ref_DEC(cobj)) {
            hsdDelete(cobj);
        }
    }
}

static inline void capture(void) {
    Ending3D* gp = ending3D;
    Ending3DScreen* w = gp->screen;
    HSD_ImageDesc* img = w->image;
    HSD_CObj* cobj;
    u8* buf;
    s32 a;
    s32 b;

    if (gp != NULL && w != NULL) {
        lbhvqm_GetPicture(w->movie, &buf, &a, &b);
        if (buf != 0) {
            cobj = HSD_CObjLoadDesc((HSD_CObjDesc*)&Ending3D_CaptureCObjDesc);
            HSD_CObjSetOrtho(cobj, 0.0f, img->height, 0.0f, img->width);
            HSD_CObjSetViewportfx4(cobj, 0.0f, img->width, 0.0f, img->height);
            HSD_CObjSetScissorx4(cobj, 0, img->width, 0, img->height);
            HSD_StartRender(3);
            if (HSD_CObjSetCurrent(cobj)) {
                lbhvqm_DrawPicture(buf, a, b, 0, 0, 0.0f, 0.0f, img->width, img->height);
                HSD_CObjEndCurrent();
            }
            HSD_EndRender();
            HSD_ImageDescCopyFromEFB(img, 0, 0, 1, 1);
            DCFlushRange(img->image_ptr, GXGetTexBufferSize(img->width, img->height, img->format, 0, 0));
            HSD_CObjRemove(cobj);
        }
    }
}

void Ending3D_ScreenThink(HSD_GObj* gobj) {
    Ending3DScreen* w;
    HSD_JObj* j;
    f32 f;
    HSD_Material* al;

    w = ending3D->screen;
    capture();
    j = gobj->hsd_obj;
    if (ending3D != NULL && ending3D->credits != NULL) {
        f = ending3D->credits->anim_rate;
    } else {
        f = 0.0f;
    }
    Ending3D_SetAnimRate(j, f);
    Ending3D_SetAnimRate(w->shake_jobj, f);
    Ending3D_SetAnimRate(w->open_jobj, f);
    if (j != NULL) {
        HSD_JObjAnimAll(j);
        HSD_JObjAnimAll(w->shake_jobj);
        HSD_JObjAnimAll(w->open_jobj);
        if (w->close_req != 0 && j->aobj != NULL && HSD_AObjGetCurrFrame(j->aobj) > 20.0f) {
            Ending3D_ScreenFree(w);
            return;
        }
        if (HSD_AObjGetFlags(j->aobj) & AOBJ_NO_ANIM) {
            HSD_JObjRemoveAnimAll(j);
        }
        if (HSD_AObjGetFlags(w->open_jobj->aobj) & AOBJ_NO_ANIM) {
            HSD_JObjRemoveAnimAll(w->open_jobj);
        }
        HSD_JObjSetRotationZ(w->disp_jobj, HSD_JObjGetRotationZ(w->shake_jobj));
        HSD_JObjSetTranslateY(w->disp_jobj, HSD_JObjGetTranslationY(w->shake_jobj));
        HSD_JObjSetRotationY(w->disp_jobj, HSD_JObjGetRotationY(w->open_jobj));
        al = HSD_JObjGetDObj(w->open_jobj)->mobj->mat;
        HSD_MObjSetAlpha(HSD_JObjGetDObj(w->disp_jobj)->mobj, al->alpha);
    }
}

void Ending3D_ScreenCreate(Ending3DScreen* s)
{
    HSD_JObj* j;
    HSD_JObj* k;
    HSD_ImageDesc* desc;
    u32 size;

    j = HSD_JObjLoadJoint(s->rot_joint);
    s->disp_jobj = HSD_JObjLoadJoint(s->screen_joint);
    desc = HSD_ImageDescAlloc();
    desc->width = lbhvqm_GetMovieWidth(s->movie);
    desc->height = lbhvqm_GetMovieHeight(s->movie);
    desc->format = 6;
    size = GXGetTexBufferSize(desc->width, desc->height, desc->format, 0, 0);
    desc->image_ptr = HSD_Alloc((size + 0x1F) & ~0x1F);
    memset(desc->image_ptr, 0, size);
    DCFlushRange(desc->image_ptr, size);
    s->image = desc;
    Ending3D_SetMovieTexture(s->disp_jobj, desc);
    s->shake_jobj = HSD_JObjLoadJoint(s->screen_joint);
    s->open_jobj = HSD_JObjLoadJoint(s->screen_joint);
    HSD_JObjAddChild(j->child, s->disp_jobj);
    k = s->shake_jobj;
    if (ending3D != NULL) {
        HSD_JObjAddAnimAll(k, ending3D->anim[7].animjoint, ending3D->anim[7].matanim_joint, ending3D->anim[7].shapeanim_joint);
        HSD_JObjReqAnimAll(k, 0.0f);
        HSD_JObjAnimAll(k);
    }
    k = s->open_jobj;
    if (ending3D != NULL) {
        HSD_JObjAddAnimAll(k, ending3D->anim[8].animjoint, ending3D->anim[8].matanim_joint, ending3D->anim[8].shapeanim_joint);
        HSD_JObjReqAnimAll(k, 20.0f);
        HSD_JObjAnimAll(k);
    }
    if (ending3D != NULL) {
        HSD_JObjAddAnimAll(j, ending3D->anim[10].animjoint, ending3D->anim[10].matanim_joint, ending3D->anim[10].shapeanim_joint);
        HSD_JObjReqAnimAll(j, 20.0f);
        HSD_JObjAnimAll(j);
    }
    HSD_AObjClearFlags(s->open_jobj->aobj, AOBJ_LOOP);
    HSD_AObjClearFlags(j->aobj, AOBJ_LOOP);
    HSD_AObjSetFlags(s->shake_jobj->aobj, AOBJ_LOOP);
    s->gobj = GObj_Create(0x1B, 0x1A, 0);
    HSD_GObj_SetupProc(s->gobj, Ending3D_ScreenThink, 1);
    GObj_AddObject(s->gobj, HSD_GObj_JObjKind, j);
    GObj_SetupGXLink(s->gobj, Ending3D_ScreenDraw, 0x15, 2);
}

void Ending3D_ScreenFree(Ending3DScreen* s) {
    if (s->gobj != NULL) {
        HSD_GObjFree(s->gobj);
        s->gobj = NULL;
    }
    if (s->shake_jobj != NULL) {
        HSD_JObjUnref(s->shake_jobj);
        s->shake_jobj = NULL;
    }
    if (s->open_jobj != NULL) {
        HSD_JObjUnref(s->open_jobj);
        s->open_jobj = NULL;
    }
}

void Ending3D_FlipScreen(Ending3DScreen* s, s32 flag) {
    HSD_JObj* j;
    HSD_JObj* k;
    if (s->gobj == NULL) {
        return;
    }
    j = s->gobj->hsd_obj;
    if (j == NULL || j->child == NULL) {
        return;
    }
    if (flag == 0) {
        k = s->open_jobj;
        if (ending3D != NULL) {
            HSD_JObjAddAnimAll(k, ending3D->anim[9].animjoint, ending3D->anim[9].matanim_joint, ending3D->anim[9].shapeanim_joint);
            HSD_JObjReqAnimAll(k, 0.0f);
            HSD_JObjAnimAll(k);
        }
        if (ending3D != NULL) {
            HSD_JObjAddAnimAll(j, ending3D->anim[11].animjoint, ending3D->anim[11].matanim_joint, ending3D->anim[11].shapeanim_joint);
            HSD_JObjReqAnimAll(j, 0.0f);
            HSD_JObjAnimAll(j);
        }
    } else {
        k = s->open_jobj;
        if (ending3D != NULL) {
            HSD_JObjAddAnimAll(k, ending3D->anim[8].animjoint, ending3D->anim[8].matanim_joint, ending3D->anim[8].shapeanim_joint);
            HSD_JObjReqAnimAll(k, 0.0f);
            HSD_JObjAnimAll(k);
        }
        if (ending3D != NULL) {
            HSD_JObjAddAnimAll(j, ending3D->anim[10].animjoint, ending3D->anim[10].matanim_joint, ending3D->anim[10].shapeanim_joint);
            HSD_JObjReqAnimAll(j, 0.0f);
            HSD_JObjAnimAll(j);
        }
    }
    HSD_AObjClearFlags(s->open_jobj->aobj, AOBJ_LOOP);
    HSD_AObjClearFlags(j->aobj, AOBJ_LOOP);
}

void Ending3D_CloseScreen(Ending3DScreen* s) {
    s->close_req = 1;
}
