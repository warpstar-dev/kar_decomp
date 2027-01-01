#include "types.h"
#include "dolphin/mtxtypes.h"
#include <sysdolphin/baselib/jobj.h>
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

void mnGetSelruleCposScale(s8 row, s8 col, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selrule.cpos.gobj[row][col];
    if (g != NULL) {
        MnSelruleCposPanel* u = g->user_data;
        *out = u->scale;
    }
}

void mnSelruleGetCursorPos(s8 row, s8 col, s8 alt, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selrule.cpos.gobj[row][col];
    if (g != NULL) {
        MnSelruleCposPanel* u = g->user_data;
        *out = u->pos[alt];
    }
}

static inline void getPositions(MnSelruleCposPanel* d)
{
    s32 i;
    for (i = 0; i < 5; i++) {
        JObj_GetWorldPosition(d->jobjs[i], NULL, &d->pos[i]);
    }
}

void mnSelruleCposThink(HSD_GObj* gobj)
{
    Vec3 pos;
    MnSelruleCposPanel* d;
    HSD_JObj* jobj;
    jobj = gobj->hsd_obj;
    d = gobj->user_data;

    HSD_JObjAnimAll(jobj);
    mnGetSelruleFposPos(d->row, d->col, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    getPositions(gobj->user_data);
    HSD_JObjGetScale(((MnSelruleCposPanel*) gobj->user_data)->scale_jobj, &((MnSelruleCposPanel*) gobj->user_data)->scale);
}

void mnLoadSelruleCposSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelruleArchive(), &d->selrule.cpos, "ScMenSelruleCpos_scene_models", 0);
}

static inline void getWorld(MnSelruleCposPanel* ud)
{
    int j;
    for (j = 0; j < 5; j++) {
        JObj_GetWorldPosition(ud->jobjs[j], NULL, &ud->pos[j]);
    }
}

void mnCreateSelruleCpos(s8 row, s8 col, s8 anim_frame)
{
    Vec3 pos;
    MnSceneSet2x5* slot;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnSelruleCposPanel* ud;

    slot = &mnGetGlobal()->selrule.cpos;
    gobj = mnCreateElementGObj((*slot->scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelruleCposThink, 1);
    mnAddAnim(jobj, *slot->scene_models, anim_frame, 0.0f);
    ud = mnAddElementData(gobj, 0xA7);
    ud->row = row;
    ud->col = col;
    ud->anim_frame = anim_frame;
    ud->scale_jobj = GObj_GetJObjAtIndex(gobj, 2);
    ud->jobjs[0] = GObj_GetJObjAtIndex(gobj, 1);
    ud->jobjs[1] = GObj_GetJObjAtIndex(gobj, 3);
    ud->jobjs[2] = GObj_GetJObjAtIndex(gobj, 4);
    ud->jobjs[3] = GObj_GetJObjAtIndex(gobj, 5);
    ud->jobjs[4] = GObj_GetJObjAtIndex(gobj, 6);
    mnGetSelruleFposPos(row, col, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    getWorld(gobj->user_data);
    HSD_JObjGetScale(((MnSelruleCposPanel*) gobj->user_data)->scale_jobj, &((MnSelruleCposPanel*) gobj->user_data)->scale);
    slot->gobj[row][col] = gobj;
}

static inline void destroy(s8 i, s8 j) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* (*g)[5] = d->selrule.cpos.gobj;
    if (g[i][j] != NULL) {
        HSD_GObjFree(g[i][j]);
        g[i][j] = NULL;
    }
}

void mnDestroySelruleCpos(void) {
    s32 i;
    for (i = 0; i < 5; i++) {
        destroy(0, i);
        destroy(1, i);
    }
}
