#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"

void mnGetSelplyIposScale(Vec3* out)
{
    HSD_GObj* g = mnGetGlobal()->selply.ipos.gobj[0];
    if (g != NULL) {
        *out = ((MnSelplyIposPanel*) g->user_data)->scale;
    }
}

void AirRideSelect_GetIconPos(s8 idx, Vec3* out)
{
    HSD_GObj* g = mnGetGlobal()->selply.ipos.gobj[0];
    if (g != NULL) {
        MnSelplyIposPanel* p = g->user_data;
        *out = p->icon_pos[idx];
    }
}

void mnSelplyIposThink(HSD_GObj* g)
{
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadSelplyIposSceneModels(void)
{
    MnGlobal* m = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &m->selply.ipos, "ScMenSelplyIpos_scene_models", 0);
}

static inline void updatePos(HSD_GObj* g)
{
    MnSelplyIposPanel* d;
    s32 i;
    d = g->user_data;
    for (i = 0; i < 20; i++) {
        JObj_GetWorldPosition(d->jobjs[i], NULL, &d->icon_pos[i]);
    }
    d = g->user_data;
    HSD_JObjGetScale(d->scale_jobj, &d->scale);
}
s8 mnSelplyIposJointTable[] = { 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 0, 0, 0, 0 };

void mnCreateSelplyIpos(void)
{
    MnGlobal* m;
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnSelplyIposPanel* d;
    s32 i;
    m = mnGetGlobal();
    g = mnCreateElementGObj((*m->selply.ipos.scene_models)->joint);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelplyIposThink, 1);
    mnAddAnim(jobj, *m->selply.ipos.scene_models, 0.0f, 0.0f);
    d = mnAddElementData(g, 0x46);
    d->scale_jobj = GObj_GetJObjAtIndex(g, 1);
    for (i = 0; i < 20; i++) {
        d->jobjs[i] = GObj_GetJObjAtIndex(g, mnSelplyIposJointTable[i]);
    }
    d->anim_frame = 0;
    updatePos(g);
    m->selply.ipos.gobj[0] = g;
}

void mnSetSelplyIposIconNum(s8 val)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.ipos.gobj[0];
    MnSelplyIposPanel* d;
    if (g != NULL) {
        d = g->user_data;
        d->anim_frame = val;
        mnAddAnim(g->hsd_obj, *m->selply.ipos.scene_models, val, 0.0f);
        updatePos(g);
    }
}

void mnDestroySelplyIpos(void)
{
    MnGlobal* m = mnGetGlobal();
    if (m->selply.ipos.gobj[0] != NULL) {
        HSD_GObjFree(m->selply.ipos.gobj[0]);
        m->selply.ipos.gobj[0] = NULL;
    }
}
