#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

void mnSelectSelruleStadium(void)
{
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selrule.stadium.gobj[0];
    if (gobj != NULL) {
        MnSelruleStadiumPanel* user = gobj->user_data;
        Vec3 pos;
        user->alt_position = 1;
        mnSelruleGetCursorPos(user->row, user->col, user->alt_position, &pos);
        HSD_JObjSetTranslate(gobj->hsd_obj, &pos);
    }
}

void mnDeselectSelruleStadium(void)
{
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selrule.stadium.gobj[0];
    if (gobj != NULL) {
        MnSelruleStadiumPanel* user = gobj->user_data;
        Vec3 pos;
        user->alt_position = 0;
        mnSelruleGetCursorPos(user->row, user->col, user->alt_position, &pos);
        HSD_JObjSetTranslate(gobj->hsd_obj, &pos);
    }
}

void mnSetSelruleStadiumGroup(s8 arg) {
    MnGlobal* d = mnGetGlobal();
    if (d->selrule.stadium.gobj[0] != 0) {
        JObj_SetFrameAndRate(d->selrule.stadium.gobj[0]->hsd_obj, arg, 0.0f);
    }
}

void mnSelruleStadiumThink(HSD_GObj* gobj)
{
    MnSelruleStadiumPanel* user = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnSelruleGetCursorPos(user->row, user->col, 0, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadSelruleStadiumSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelruleArchive(), &d->selrule.stadium, "ScMenSelruleStadium_scene_models", 0);
}

void mnCreateSelruleStadium(s8 row, s8 col, s8 index) {
    MnGlobal* ctx = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelruleStadiumPanel* panel;
    Vec3 pos;

    gobj = mnCreateElementGObj((*ctx->selrule.stadium.scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelruleStadiumThink, 2);
    mnAddAnim(jobj, *ctx->selrule.stadium.scene_models, (f32)index,
                0.0f);
    panel = mnAddElementData(gobj, 0xAA);
    panel->row = row;
    panel->col = col;
    panel->index = index;
    mnSelruleGetCursorPos(row, col, 0, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    ctx->selrule.stadium.gobj[0] = gobj;
}

void mnDestroySelruleStadium(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selrule.stadium.gobj[0] != NULL) {
        HSD_GObjFree(d->selrule.stadium.gobj[0]);
        d->selrule.stadium.gobj[0] = NULL;
    }
}
