#include "types.h"
#include "dolphin/mtxtypes.h"
#include "msl/math.h"
#include "msl/math_inline.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlandialogue.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbvector.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

f32 mnlandialogue_GetMessageBoxWidth(void)
{
    Vec3 a;
    Vec3 b;
    mnlandialogue_ProjectMessageBoxOrigin(&a);
    mnlandialogue_ProjectMessageBoxRightEdge(&b);
    return fabs(b.x - a.x);
}

f32 mnlandialogue_GetMessageBoxHeight(void)
{
    Vec3 a;
    Vec3 b;
    mnlandialogue_ProjectMessageBoxOrigin(&a);
    mnlandialogue_ProjectMessageBoxBottomEdge(&b);
    return fabs(b.y - a.y);
}

static inline void project(Vec3* pos, Vec3* out)
{
    HSD_GObj* g = mnGetGlobal()->camera;
    if (g != NULL) {
        lbvector_ProjectWorldToScreen(g->hsd_obj, pos, out, 0);
    } else {
        __assert("mnlandialogue.c", 0x4F, "0");
    }
}

void mnlandialogue_ProjectMessageBoxOrigin(Vec3* out)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        Vec3 pos;
        HSD_JObjGetTranslation(((MnLanDialoguePanel*)g->user_data)->jobj[0], &pos);
        project(&pos, out);
    }
}

void mnlandialogue_ProjectMessageBoxRightEdge(Vec3* out)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        Vec3 pos;
        HSD_JObjGetTranslation(((MnLanDialoguePanel*)g->user_data)->jobj[1], &pos);
        project(&pos, out);
    }
}

void mnlandialogue_ProjectMessageBoxBottomEdge(Vec3* out)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        Vec3 pos;
        HSD_JObjGetTranslation(((MnLanDialoguePanel*)g->user_data)->jobj[2], &pos);
        project(&pos, out);
    }
}

f32 mnlandialogue_GetChoiceBoxWidth(void)
{
    Vec3 a;
    Vec3 b;
    mnlandialogue_ProjectFirstChoiceBoxOrigin(&a);
    mnlandialogue_ProjectFirstChoiceBoxRightEdge(&b);
    return fabs(b.x - a.x);
}

f32 mnlandialogue_GetChoiceBoxHeight(void)
{
    Vec3 a;
    Vec3 b;
    mnlandialogue_ProjectFirstChoiceBoxOrigin(&a);
    mnlandialogue_ProjectFirstChoiceBoxBottomEdge(&b);
    return fabs(b.y - a.y);
}

void mnlandialogue_ProjectFirstChoiceBoxOrigin(Vec3* out)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        Vec3 pos;
        HSD_JObjGetTranslation(((MnLanDialoguePanel*)g->user_data)->jobj[3], &pos);
        project(&pos, out);
    }
}

void mnlandialogue_ProjectFirstChoiceBoxRightEdge(Vec3* out)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        Vec3 pos;
        HSD_JObjGetTranslation(((MnLanDialoguePanel*)g->user_data)->jobj[4], &pos);
        project(&pos, out);
    }
}

void mnlandialogue_ProjectFirstChoiceBoxBottomEdge(Vec3* out)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        Vec3 pos;
        HSD_JObjGetTranslation(((MnLanDialoguePanel*)g->user_data)->jobj[7], &pos);
        project(&pos, out);
    }
}

void mnlandialogue_ProjectSecondChoiceBoxOrigin(Vec3* out)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        Vec3 pos;
        HSD_JObjGetTranslation(((MnLanDialoguePanel*)g->user_data)->jobj[5], &pos);
        project(&pos, out);
    }
}

void fn_mnlandialogue_SetChoiceWindow(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        MnLanDialoguePanel* u = g->user_data;
        HSD_JObjReqAnimAll(u->jobj[8], 0.0f);
        HSD_JObjAnimAll(u->jobj[8]);
    }
}

void fn_mnlandialogue_SetConnectWindow(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        MnLanDialoguePanel* u = g->user_data;
        HSD_JObjReqAnimAll(u->jobj[8], 1.0f);
        HSD_JObjAnimAll(u->jobj[8]);
    }
}

void fn_mnlandialogue_SetErrorWindow(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        MnLanDialoguePanel* u = g->user_data;
        HSD_JObjReqAnimAll(u->jobj[8], 2.0f);
        HSD_JObjAnimAll(u->jobj[8]);
    }
}

void fn_mnlandialogue_SetWaitWindow(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        MnLanDialoguePanel* u = g->user_data;
        HSD_JObjReqAnimAll(u->jobj[8], 3.0f);
        HSD_JObjAnimAll(u->jobj[8]);
    }
}

void fn_mnlandialogue_SetAltErrorWindow(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        MnLanDialoguePanel* u = g->user_data;
        HSD_JObjReqAnimAll(u->jobj[8], 4.0f);
        HSD_JObjAnimAll(u->jobj[8]);
    }
}

void mnlandialogue_SelectYes(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        MnLanDialoguePanel* u = g->user_data;
        HSD_JObjReqAnimAll(u->jobj[9], 0.0f);
        HSD_JObjAnimAll(u->jobj[9]);
        mnLanSetDialogueFirstChoiceText(3);
        mnLanSetDialogueSecondChoiceText(4);
    }
}

void mnlandialogue_SelectNo(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        MnLanDialoguePanel* u = g->user_data;
        HSD_JObjReqAnimAll(u->jobj[9], 1.0f);
        HSD_JObjAnimAll(u->jobj[9]);
        mnLanSetDialogueFirstChoiceText(3);
        mnLanSetDialogueSecondChoiceText(4);
    }
}

void mnlandialogue_SelectRetry(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        MnLanDialoguePanel* u = g->user_data;
        HSD_JObjReqAnimAll(u->jobj[9], 0.0f);
        HSD_JObjAnimAll(u->jobj[9]);
        mnLanSetDialogueFirstChoiceText(5);
        mnLanSetDialogueSecondChoiceText(6);
    }
}

void mnlandialogue_SelectCancel(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        MnLanDialoguePanel* u = g->user_data;
        HSD_JObjReqAnimAll(u->jobj[9], 1.0f);
        HSD_JObjAnimAll(u->jobj[9]);
        mnLanSetDialogueFirstChoiceText(5);
        mnLanSetDialogueSecondChoiceText(6);
    }
}

void mnLanHideDialogueChoices(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        HSD_JObjSetFlagsAll(((MnLanDialoguePanel*)g->user_data)->jobj[9], 0x10);
    }
}

void mnlandialogue_ShowPanelAndChoiceChildJobj(void)
{
    HSD_GObj* g = mnGetGlobal()->lan.dialogue.gobj[0];
    if (g != NULL) {
        mnShowElement(g);
        g = mnGetGlobal()->lan.dialogue.gobj[0];
        if (g != NULL) {
            HSD_JObjClearFlagsAll(((MnLanDialoguePanel*)g->user_data)->jobj[9], 0x10);
        }
    }
}

void mnHideLanDialogue(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.dialogue.gobj[0] != NULL) {
        mnHideElement(d->lan.dialogue.gobj[0]);
    }
}

void mnLanDialogueThink(HSD_GObj* gobj)
{
}

void mnLoadLanDialogueSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetLanArchive(), &d->lan.dialogue, "ScMenLanDialogue_scene_models", 0);
}

void mnCreateLanDialogue(void) {
    MnGlobal* p;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnLanDialoguePanel* d;

    p = mnGetGlobal();
    gobj = mnCreateElementGObj((*p->lan.dialogue.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnLanDialogueThink, 1);
    mnAddAnim(jobj, *p->lan.dialogue.scene_models, 0.0f, 1.0f);
    d = mnAddElementData(gobj, 0xBA);
    d->jobj[0] = GObj_GetJObjAtIndex(gobj, 2);
    d->jobj[1] = GObj_GetJObjAtIndex(gobj, 3);
    d->jobj[2] = GObj_GetJObjAtIndex(gobj, 4);
    d->jobj[3] = GObj_GetJObjAtIndex(gobj, 5);
    d->jobj[4] = GObj_GetJObjAtIndex(gobj, 6);
    d->jobj[5] = GObj_GetJObjAtIndex(gobj, 7);
    d->jobj[6] = GObj_GetJObjAtIndex(gobj, 8);
    d->jobj[7] = GObj_GetJObjAtIndex(gobj, 9);
    d->jobj[8] = GObj_GetJObjAtIndex(gobj, 0xD);
    d->jobj[9] = GObj_GetJObjAtIndex(gobj, 0xA);
    p->lan.dialogue.gobj[0] = gobj;
}

void mnDestroyLanDialogue(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->lan.dialogue.gobj[0] != NULL) {
        HSD_GObjFree(d->lan.dialogue.gobj[0]);
        d->lan.dialogue.gobj[0] = NULL;
    }
}
