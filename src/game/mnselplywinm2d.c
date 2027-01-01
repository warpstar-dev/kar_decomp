#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnpanel.h"
#include "game/mnglobal.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

s32 mnIsSelplyWinm2dOpening(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.win.gobj;
    HSD_GObj* gobj;
    gobj = g[i];
    if (gobj == NULL) {
        return 0;
    }
    return ((MnSelplyM2dWinPanel*) gobj->user_data)->state == 1;
}

void mnSkipSelplyWinm2dOpening(s8 i) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.win;
    HSD_GObj* gobj = s->gobj[i];
    if (gobj != NULL) {
        MnSelplyM2dWinPanel* it = gobj->user_data;
        mnShowElement(gobj);
        JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, 0, *s->scene_models, 4.0f, 0.0f);
        it->state = 2;
        it->frame = 4;
    }
}

void mnOpenSelplyWinm2d(s8 i) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.win;
    HSD_GObj* gobj = s->gobj[i];
    if (gobj != NULL) {
        MnSelplyM2dWinPanel* it;
        mnShowElement(gobj);
        it = gobj->user_data;
        if (it->state == 0) {
            it->state = 1;
            it->frame = 0;
            JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, 0, *s->scene_models, 0.0f, 1.0f);
        } else if (it->state == 3) {
            it->state = 1;
            JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, 0, *s->scene_models, it->frame, 1.0f);
        }
    }
}

void mnCloseSelplyWinm2d(s8 i) {
    MnPlySceneSet* s = &mnGetGlobal()->selplym2d.win;
    HSD_GObj* gobj = s->gobj[i];
    if (gobj != NULL) {
        MnSelplyM2dWinPanel* it = gobj->user_data;
        if (it->state == 2) {
            it->state = 3;
            it->frame = 4;
            JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, 1, *s->scene_models, 0.0f, 1.0f);
            CSS_topRide_ShowSelplyPlayer(i);
            CSS_topRide_HideSelplyWinItems(i);
        } else if (it->state == 1) {
            it->state = 3;
            JObj_AddAnimSetFrameAndRate(gobj->hsd_obj, 1, *s->scene_models, it->frame, 1.0f);
        }
    }
}

void mnSelplyWinm2dThink(HSD_GObj* gobj) {
    Vec3 pos;
    HSD_JObj* jobj;
    MnSelplyM2dWinPanel* it;

    (void*)mnGetGlobal();
    it = gobj->user_data;
    jobj = gobj->hsd_obj;
    mnGetSelplyPosm2dPos(it->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    HSD_JObjAnimAll(jobj);
    if (it->state == 1) {
        it->frame++;
        if (JObj_IsAnimPlaying(jobj) == 0) {
            it->state = 2;
            CSS_topRide_HideSelplyPlayer(it->slot);
            CSS_topRide_ShowSelplyWinItems(it->slot);
        }
    } else if (it->state == 3) {
        it->frame--;
        if (JObj_IsAnimPlaying(jobj) == 0) {
            it->state = 0;
            mnHideElement(gobj);
        }
    }
}

void mnLoadSelplyWinm2dSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &d->selplym2d.win, "ScMenSelplyWinm2d_scene_models", 0);
}

void mnCreateSelplyWinm2d(s8 idx) {
    MnPlySceneSet* s;
    HSD_GObj* gobj;
    MnSelplyM2dWinPanel* it;
    s = &mnGetGlobal()->selplym2d.win;
    gobj = mnCreateGObj((*s->scene_models)->joint, 4, 0);
    HSD_GObj_SetupProc(gobj, mnSelplyWinm2dThink, 1);
    it = mnAddElementData(gobj, 0x37);
    it->slot = idx;
    it->state = 0;
    s->gobj[idx] = gobj;
    mnHideElement(gobj);
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selplym2d.win.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroySelplyWinm2d(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
