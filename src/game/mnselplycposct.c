#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"

void CitySelect_GetCursorPos(s8 mode, s8 idx, Vec3* out) {
    HSD_GObj* g = mnGetGlobal()->selplyct.cpos.gobj[0];
    if (g != NULL) {
        MnSelplyCtCposPanel* d = g->user_data;
        Vec3 base;
        Vec3 off;
        f32 h;
        base = d->base;
        off = d->offset[idx];
        h = d->base.y - d->bottom.y;
        switch (mode) {
        case 0:
            break;
        case 1:
            base.y -= h;
            break;
        case 2:
            off.x *= (-1.0f);
            break;
        case 3:
            base.y -= h;
            off.x *= (-1.0f);
            break;
        }
        out->x = base.x + off.x;
        out->y = base.y + off.y;
        out->z = base.z + off.z;
    }
}

static inline void calc(HSD_GObj* g)
{
    MnSelplyCtCposPanel* d = g->user_data;
    Vec3* v;
    HSD_JObj* j;
    s32 i;

    JObj_GetWorldPosition(d->base_jobj, NULL, &d->base);
    JObj_GetWorldPosition(d->bottom_jobj, NULL, &d->bottom);
    for (i = 0; i <= 13; i++) {
        v = &d->offset[i];
        j = d->jobjs[i];
        HSD_JObjGetTranslation(j, v);
    }
}

void mnSelplyCposCtThink(HSD_GObj* gobj) {
    MnSelplyCtCposPanel* d = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;

    calc(gobj);
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelplyCposCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.cpos, "ScMenSelplyCposCt_scene_models", 0);
}

void mnLoadSelplyCpos2CtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.cpos, "ScMenSelplyCpos2Ct_scene_models", 0);
}

void mnCreateSelplyCposCt(void) {
    MnGlobal* data = mnGetGlobal();
    HSD_GObj* g = mnCreateElementGObj((*data->selplyct.cpos.scene_models)->joint);
    HSD_JObj* jobj = g->hsd_obj;
    MnSelplyCtCposPanel* d;

    HSD_GObj_SetupProc(g, mnSelplyCposCtThink, 1);
    mnAddAnim(jobj, *data->selplyct.cpos.scene_models, 0.0f, 0.0f);
    d = mnAddElementData(g, 0x59);
    d->base_jobj = GObj_GetJObjAtIndex(g, 1);
    d->bottom_jobj = GObj_GetJObjAtIndex(g, 16);
    d->jobjs[0] = GObj_GetJObjAtIndex(g, 2);
    d->jobjs[1] = GObj_GetJObjAtIndex(g, 3);
    d->jobjs[2] = GObj_GetJObjAtIndex(g, 4);
    d->jobjs[3] = GObj_GetJObjAtIndex(g, 5);
    d->jobjs[4] = GObj_GetJObjAtIndex(g, 6);
    d->jobjs[5] = GObj_GetJObjAtIndex(g, 7);
    d->jobjs[6] = GObj_GetJObjAtIndex(g, 8);
    d->jobjs[7] = GObj_GetJObjAtIndex(g, 9);
    d->jobjs[8] = GObj_GetJObjAtIndex(g, 10);
    d->jobjs[9] = GObj_GetJObjAtIndex(g, 11);
    d->jobjs[10] = GObj_GetJObjAtIndex(g, 12);
    d->jobjs[11] = GObj_GetJObjAtIndex(g, 13);
    d->jobjs[12] = GObj_GetJObjAtIndex(g, 14);
    d->jobjs[13] = GObj_GetJObjAtIndex(g, 15);
    calc(g);
    data->selplyct.cpos.gobj[0] = g;
}

void mnCreateSelplyCpos2Ct(void) {
    MnGlobal* data = mnGetGlobal();
    HSD_GObj* g = mnCreateElementGObj((*data->selplyct.cpos.scene_models)->joint);
    HSD_JObj* jobj = g->hsd_obj;
    MnSelplyCtCposPanel* d;

    HSD_GObj_SetupProc(g, mnSelplyCposCtThink, 1);
    mnAddAnim(jobj, *data->selplyct.cpos.scene_models, 0.0f, 0.0f);
    d = mnAddElementData(g, 0x59);
    d->base_jobj = GObj_GetJObjAtIndex(g, 1);
    d->bottom_jobj = GObj_GetJObjAtIndex(g, 16);
    d->jobjs[0] = GObj_GetJObjAtIndex(g, 2);
    d->jobjs[1] = GObj_GetJObjAtIndex(g, 3);
    d->jobjs[2] = GObj_GetJObjAtIndex(g, 4);
    d->jobjs[3] = GObj_GetJObjAtIndex(g, 5);
    d->jobjs[4] = GObj_GetJObjAtIndex(g, 6);
    d->jobjs[5] = GObj_GetJObjAtIndex(g, 7);
    d->jobjs[6] = GObj_GetJObjAtIndex(g, 8);
    d->jobjs[7] = GObj_GetJObjAtIndex(g, 9);
    d->jobjs[8] = GObj_GetJObjAtIndex(g, 10);
    d->jobjs[9] = GObj_GetJObjAtIndex(g, 11);
    d->jobjs[10] = GObj_GetJObjAtIndex(g, 12);
    d->jobjs[11] = GObj_GetJObjAtIndex(g, 13);
    d->jobjs[12] = GObj_GetJObjAtIndex(g, 14);
    d->jobjs[13] = GObj_GetJObjAtIndex(g, 15);
    calc(g);
    data->selplyct.cpos.gobj[0] = g;
}

void mnDestroySelplyCposCt(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplyct.cpos.gobj[0] != NULL) {
        HSD_GObjFree(d->selplyct.cpos.gobj[0]);
        d->selplyct.cpos.gobj[0] = NULL;
    }
}
