#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"

BOOL mnIsSelplyWin2m2dOpening(s8 i) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplym2d.win2.gobj[i] == NULL) {
        return FALSE;
    }
    return ((MnSelplyM2dWin2Panel*) d->selplym2d.win2.gobj[i]->user_data)->state == 1;
}

void mnOpenSelplyWin2m2d(s8 i) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.win2;
    HSD_GObj* g = s->gobj[i];
    MnSelplyM2dWin2Panel* d;
    if (g != NULL) {
        mnShowElement(g);
        d = g->user_data;
        if (d->state == 0) {
            d->state = 1;
            d->frame = 0;
            JObj_AddAnimSetFrameAndRate(g->hsd_obj, 0, *s->scene_models, 0.0f, 1.0f);
        } else if (d->state == 3) {
            d->state = 1;
            JObj_AddAnimSetFrameAndRate(g->hsd_obj, 0, *s->scene_models, d->frame, 1.0f);
        }
    }
}

void mnCloseSelplyWin2m2d(s8 i) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.win2;
    HSD_GObj* g = s->gobj[i];
    MnSelplyM2dWin2Panel* d;
    if (g != NULL) {
        d = g->user_data;
        if (d->state == 2) {
            d->state = 3;
            d->frame = 4;
            JObj_AddAnimSetFrameAndRate(g->hsd_obj, 1, *s->scene_models, 0.0f, 1.0f);
            CSS_topRide_ShowSelplySoloPlayer(i);
            CSS_topRide_HideSelplySoloWinItems(i);
        } else if (d->state == 1) {
            d->state = 3;
            JObj_AddAnimSetFrameAndRate(g->hsd_obj, 1, *s->scene_models, d->frame, 1.0f);
        }
    }
}

void mnSelplyWin2m2dThink(HSD_GObj* gobj) {
    MnSelplyM2dWin2Panel* d;
    HSD_JObj* jobj;
    Vec3 pos;

    (void*)mnGetGlobal();
    d = gobj->user_data;
    jobj = gobj->hsd_obj;
    mnGetSelplyPosm2dPos(d->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    HSD_JObjAnimAll(jobj);
    if (d->state == 1) {
        d->frame++;
        if (JObj_IsAnimPlaying(jobj) == 0) {
            d->state = 2;
            CSS_topRide_HideSelplySoloPlayer(d->slot);
            CSS_topRide_ShowSelplySoloWinItems(d->slot);
        }
    } else if (d->state == 3) {
        d->frame--;
        if (JObj_IsAnimPlaying(jobj) == 0) {
            d->state = 0;
            mnHideElement(gobj);
        }
    }
}

void mnLoadSelplyWin2m2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &d->selplym2d.win2, "ScMenSelplyWin2m2d_scene_models", 0);
}

void mnCreateSelplyWin2m2d(s8 slot) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.win2;
    HSD_GObj* g = mnCreateGObj((*s->scene_models)->joint, 4, 0);
    MnSelplyM2dWin2Panel* d;
    HSD_GObj_SetupProc(g, mnSelplyWin2m2dThink, 1);
    d = mnAddElementData(g, 0xC1);
    d->slot = slot;
    d->state = 0;
    d->frame = 0;
    s->gobj[slot] = g;
    mnHideElement(g);
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.win2.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelplyWin2m2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
