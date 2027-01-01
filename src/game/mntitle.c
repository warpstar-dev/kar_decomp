#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/gmglobal.h"
#include "game/mnpanel.h"

void mnLoadTitleSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    DynamicModelDesc*** out = &d->title.bg_scene_models;
    lbArchive_LoadSections(*mnGetTitleArchive(), out, "ScMenTitleBg_scene_models", out + 1, "ScMenTitleFg_scene_models", 0);
}

void mnTitleThink(HSD_GObj* gobj)
{
    u8* state = gmGetTitleState();
    HSD_JObj* jobj = gobj->hsd_obj;
    MnTitleBgPanel* user = gobj->user_data;

    HSD_JObjAnimAll(jobj);
    if (user->anim == 0) {
        if (JObj_IsAnimPlaying(jobj) == 0 || *state >= 3) {
            user->anim = 1;
            JObj_AddAnimSetFrameAndRate(jobj, 1, *user->scene_models,
                        0.0f,
                        1.0f);
        }
    }
}

void mnCreateTitle(void)
{
    u8* state = gmGetTitleState();
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* obj;
    HSD_JObj* jobj;
    MnTitleBgPanel* ud;
    u32 b = *state >= 3;

    obj = mnCreateElementGObj((*d->title.bg_scene_models)->joint);
    jobj = obj->hsd_obj;
    HSD_GObj_SetupProc(obj, mnTitleThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, b, *d->title.bg_scene_models,
                0.0f, 1.0f);
    ud = mnAddElementData(obj, 0xAC);
    ud->scene_models = d->title.bg_scene_models;
    ud->anim = b;
    ud->x12 = 0;
    d->title.bg = obj;

    obj = mnCreateElementGObj((*d->title.fg_scene_models)->joint);
    jobj = obj->hsd_obj;
    HSD_GObj_SetupProc(obj, mnTitleThink, 1);
    JObj_AddAnimSetFrameAndRate(jobj, b, *d->title.fg_scene_models,
                0.0f, 1.0f);
    ud = mnAddElementData(obj, 0xAC);
    ud->scene_models = d->title.fg_scene_models;
    ud->anim = b;
    ud->x12 = 0;
    d->title.fg = obj;
}

void mnDestroyTitle(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->title.bg != 0) {
        HSD_GObjFree(d->title.bg);
        d->title.bg = 0;
    }
    if (d->title.fg != 0) {
        HSD_GObjFree(d->title.fg);
        d->title.fg = 0;
    }
}
