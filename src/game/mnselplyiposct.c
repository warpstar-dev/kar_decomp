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
#include "game/lbairride.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"

void mnGetSelplyIposCtScale(Vec3* out) {
    HSD_GObj* g = mnGetGlobal()->selplyct.ipos.gobj[0];

    if (g != NULL) {
        *out = ((MnSelplyCtIposPanel*) g->user_data)->scale;
    }
}

void CitySelect_GetIconPos(s8 idx, Vec3* out) {
    HSD_GObj* g = mnGetGlobal()->selplyct.ipos.gobj[0];

    if (g != NULL) {
        MnSelplyCtIposPanel* p = g->user_data;
        *out = p->icon_pos[idx];
    }
}

void mnSelplyIposCtThink(HSD_GObj* g) {
    HSD_JObjAnimAll(g->hsd_obj);
}

void mnLoadSelplyIposCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.ipos, "ScMenSelplyIposCt_scene_models", 0);
}

static inline void updatePositions(HSD_GObj* g) {
    MnSelplyCtIposPanel* mn;
    s32 i;

    mn = g->user_data;
    for (i = 0; i < 20; i++) {
        JObj_GetWorldPosition(mn->jobjs[i], NULL, &mn->icon_pos[i]);
    }
    mn = g->user_data;
    HSD_JObjGetScale(mn->scale_jobj, &mn->scale);
}
s8 mnSelplyIposCtJointTable[] = { 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 0, 0, 0, 0 };

void mnCreateSelplyIposCt(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g;
    HSD_JObj* jobj;
    MnSelplyCtIposPanel* mn;
    s32 i;

    g = mnCreateElementGObj((*d->selplyct.ipos.scene_models)->joint);
    jobj = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelplyIposCtThink, 1);
    mnAddAnim(jobj, *d->selplyct.ipos.scene_models, 0.0f, 0.0f);
    mn = mnAddElementData(g, 0x5A);
    mn->scale_jobj = GObj_GetJObjAtIndex(g, 1);
    for (i = 0; i < 20; i++) {
        mn->jobjs[i] = GObj_GetJObjAtIndex(g, mnSelplyIposCtJointTable[i]);
    }
    mn->anim_frame = 0;
    updatePositions(g);
    d->selplyct.ipos.gobj[0] = g;
}

void mnSetSelplyIposCtIconNum(s8 v) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->selplyct.ipos.gobj[0];

    if (g != NULL) {
        ((MnSelplyCtIposPanel*) g->user_data)->anim_frame = v;
        mnAddAnim(g->hsd_obj, *d->selplyct.ipos.scene_models, (f32)v, 0.0f);
        updatePositions(g);
    }
}

void mnDestroySelplyIposCt(void) {
    MnGlobal* d = mnGetGlobal();

    if (d->selplyct.ipos.gobj[0] != NULL) {
        HSD_GObjFree(d->selplyct.ipos.gobj[0]);
        d->selplyct.ipos.gobj[0] = NULL;
    }
}
