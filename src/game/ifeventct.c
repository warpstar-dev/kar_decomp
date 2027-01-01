#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/lbaudio.h"
#include "game/gmglobal.h"
#include "game/iflib.h"

void ifShowEventCt(void) {
    HSD_GObj* o = ifGetWork()->eventct.gobj;
    if (o != NULL) {
        IfData* d;
        ifSetVisible((struct HSD_GObj*)o);
        d = o->user_data;
        if (d->u.prediction.shown != 0) {
            ifSetEventText(ifEventTextIds[d->u.prediction.kind]);
        }
    }
}

void ifHideEventCt(void) {
    IfWork* w = ifGetWork();
    if (w->eventct.gobj != NULL) {
        ifSetHidden(w->eventct.gobj);
        ifDestroyEventText();
    }
}

static inline void show(HSD_GObj* gobj)
{
    IfData* d;
    ifGetWork();
    d = gobj->user_data;
    if (d->u.prediction.shown == 0) {
        d->u.prediction.shown = 1;
        ifSetEventText(ifEventTextIds[d->u.prediction.kind]);
    }
}

void ifEventCtThink(HSD_GObj* gobj) {
    IfWork* w = ifGetWork();
    HSD_JObj* jobj = gobj->hsd_obj;
    IfData* d = gobj->user_data;

    HSD_JObjAnimAll(jobj);
    if (d->u.prediction.text_time <= 0) {
        if (JObj_IsAnimPlaying(jobj) == 0) {
            ifDestroyEventCt();
        }
    } else if (d->u.prediction.text_time == 1) {
        d->u.prediction.text_time--;
        ifDestroyEventText();
        if (w->screen_split >= 2) {
            ifCreateTimer();
        }
        JObj_ReplaceAnimAll(jobj, 2, *w->eventct.scene_models[0], 0.0f, 1.0f);
    } else {
        d->u.prediction.text_time--;
        if (JObj_IsAnimPlaying(jobj) == 0) {
            show(gobj);
            JObj_ReplaceAnimAll(jobj, 1, *w->eventct.scene_models[0], 0.0f, 1.0f);
        }
    }
}

void ifLoadEventCtSceneModels(void) {
    struct HSD_Archive** arch;
    IfSceneSet2* out;
    out = &ifGetWork()->eventct;
    arch = ifGetCityCommonArchive();
    lbArchive_LoadSections(*arch, &out->scene_models[0], "ScInfEventct_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[1], "ScInfEvent4ct_scene_models", 0);
}

void ifCreateEventCt(s32 kind, s32 arg, s32 a2) {
    IfWork* g;
    void* B;
    void* A;
    DynamicModelDesc** m;
    IfData* p;

    g = ifGetWork();
    A = g->eventct.gobj;
    if (A != NULL) {
        B = ((HSD_GObj*)A)->hsd_obj;
        p = ((HSD_GObj*)A)->user_data;
        p->u.prediction.shown = 0;
        p->u.prediction.kind = kind;
        p->u.prediction.text_time = arg;
        ifDestroyEventText();
        ifGetWork();
        p = ((HSD_GObj*)A)->user_data;
        if (p->u.prediction.shown == 0) {
            p->u.prediction.shown = 1;
            ifSetEventText(ifEventTextIds[p->u.prediction.kind]);
        }
        JObj_ReplaceAnimAll(B, 1, *g->eventct.scene_models[0], 0.0f, 1.0f);
        return;
    }
    if ((s32)(u8)g->screen_split == 1) {
        m = g->eventct.scene_models[0];
    } else {
        m = g->eventct.scene_models[1];
    }
    B = ifCreateGObjEx((*m)->joint, 0x1a, 0x15, 2);
    A = ((HSD_GObj*)B)->hsd_obj;
    HSD_GObj_SetupProc(B, ifEventCtThink, 0x14);
    JObj_ReplaceAnimAll(A, a2, *m, 0.0f, 1.0f);
    p = ifAddData(B, 0x28, 0, 0);
    if (kind == 10) {
        if (HSD_Randi(5) == 0) {
            kind = HSD_Randi(0x18);
            kind += 0x10;
        } else {
            kind = gmGetCurrentStadiumKind() + 0x10;
        }
        lbaudio_PlaySFXFullVolume(SFX_city_info_chime);
    }
    p->u.prediction.shown = 0;
    p->u.prediction.kind = kind;
    p->u.prediction.text_time = arg;
    if (g->screen_split >= 2) {
        ifDestroyTimer();
    }
    g->eventct.gobj = B;
}

void ifDestroyEventCt(void) {
    IfWork* w = ifGetWork();
    if (w->eventct.gobj != NULL) {
        ifDestroyGObj(w->eventct.gobj);
        w->eventct.gobj = NULL;
    }
    ifDestroyEventText();
}
