#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/lbairride.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

void MnRadar_Think(HSD_GObj* gobj) {
    MnRadarctIconPanel* mn = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;
    s32 n;
    s32 idx;
    Vec3 pos;
    f32 f;

    HSD_JObjAnimAll(jobj);
    n = mn->count;
    idx = mn->slot;
    if (n < 45) {
        if (n % 5 == 0) {
            MnRadar_CreateStat(mn->player, mn->slot, n / 5);
        }
        n++;
        mn->count = n;
        mnGetRadarctPosPos(idx, &pos, &f);
        if (f >= 50.0f) {
            for (; n < 45; n++) {
                if (n % 5 == 0) {
                    MnRadar_CreateStat(mn->player, mn->slot, n / 5);
                }
            }
            JObj_SetAllAOBJRateByFlags(jobj, 0xFFFF, f);
            mn->rate = f;
            mn->count = n;
        }
    }
}

void mnLoadRadarctIconSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetRadarctArchive(), &d->radarct.icon, "ScMenRadarctIcon_scene_models", 0);
}

void mnCreateRadarctIcon(s32 player, s32 idx) {
    Vec3 pos;
    MnPlySceneSet* s;
    DynamicModelDesc** arch;
    MnRadarctIconPanel* mn;
    HSD_GObj* gobj;
    HSD_JObj* jobj;

    s = &mnGetGlobal()->radarct.icon;
    arch = s->scene_models;
    gobj = mnCreateElementGObj((*arch)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, MnRadar_Think, 1);
    mnAddAnim(jobj, *arch, 0.0f, 1.0f);
    mn = mnAddElementData(gobj, 0xB0);
    mn->player = player;
    mn->slot = idx;
    mn->count = 0;
    mn->rate = 1.0f;
    mnGetRadarctPosPos(idx, &pos, NULL);
    HSD_JObjSetTranslate(jobj, &pos);
    mn->jobj[0] = GObj_GetJObjAtIndex(gobj, 10);
    mn->jobj[1] = GObj_GetJObjAtIndex(gobj, 11);
    mn->jobj[2] = GObj_GetJObjAtIndex(gobj, 12);
    mn->jobj[3] = GObj_GetJObjAtIndex(gobj, 13);
    mn->jobj[4] = GObj_GetJObjAtIndex(gobj, 14);
    mn->jobj[5] = GObj_GetJObjAtIndex(gobj, 15);
    mn->jobj[6] = GObj_GetJObjAtIndex(gobj, 16);
    mn->jobj[7] = GObj_GetJObjAtIndex(gobj, 17);
    mn->jobj[8] = GObj_GetJObjAtIndex(gobj, 18);
    JObj_GetWorldPosition(mn->jobj[0], NULL, &mn->pos[0]);
    JObj_GetWorldPosition(mn->jobj[1], NULL, &mn->pos[1]);
    JObj_GetWorldPosition(mn->jobj[2], NULL, &mn->pos[2]);
    JObj_GetWorldPosition(mn->jobj[3], NULL, &mn->pos[3]);
    JObj_GetWorldPosition(mn->jobj[4], NULL, &mn->pos[4]);
    JObj_GetWorldPosition(mn->jobj[5], NULL, &mn->pos[5]);
    JObj_GetWorldPosition(mn->jobj[6], NULL, &mn->pos[6]);
    JObj_GetWorldPosition(mn->jobj[7], NULL, &mn->pos[7]);
    JObj_GetWorldPosition(mn->jobj[8], NULL, &mn->pos[8]);
    s->gobj[idx] = gobj;
}

void mnGetRadarctIconPos(s32 i, s32 j, Vec3* out, f32* f) {
    MnGlobal* d = mnGetGlobal();
    MnRadarctIconPanel* mn = d->radarct.icon.gobj[i]->user_data;
    *out = mn->pos[j];
    if (f != NULL) {
        *f = mn->rate;
    }
}

static inline void clear(s32 i) {
    MnGlobal* d = (MnGlobal*)((u8*)mnGetGlobal() + i * 4);
    if (d->radarct.icon.gobj[0] != NULL) {
        HSD_GObjFree(d->radarct.icon.gobj[0]);
        d->radarct.icon.gobj[0] = NULL;
    }
}

void mnDestroyRadarctIcon(void) {
    s32 i;

    (u8*)mnGetGlobal();
    for (i = 0; i < 4; i++) {
        clear(i);
    }
}
