#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"

static inline void updPos(HSD_GObj* g) {
    MnResultAllrank2Panel* w = g->user_data;
    JObj_GetWorldPosition(w->j[0], NULL, &w->pos[0]);
    JObj_GetWorldPosition(w->j[1], NULL, &w->pos[1]);
}

static inline void updScl(HSD_GObj* g) {
    MnResultAllrank2Panel* w = g->user_data;
    HSD_JObjGetScale(w->j[0], &w->scl[0]);
    HSD_JObjGetScale(w->j[1], &w->scl[1]);
}

void mnSkipResultAllrank2Intro(s8 i) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.allrank2.gobj[i];
    if (g != NULL) {
        MnResultAllrank2Panel* w = g->user_data;
        HSD_JObj* jobj = g->hsd_obj;
        Vec3 pos;
        mnSkipResultRpos2Intro();
        mnGetResultRpos2Pos(w->slot, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
        updPos(g);
        updScl(g);
        w->delay = 0;
        mnGetResultRpos2Pos(w->slot, &pos);
        if (w->kind == 0) {
            mnCreateResultAllrank2TimeText(w->slot, &pos, w->min, w->sec, w->csec, w->show);
        } else {
            mnCreateResultAllrank2DistText(w->slot, &pos, w->dist, w->show);
        }
    }
}

void mnSetResultAllrank2Time(s8 i, s8 min, s8 sec, s8 csec, s8 show) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.allrank2.gobj[i];
    if (g != NULL) {
        MnResultAllrank2Panel* w = g->user_data;
        w->kind = 0;
        w->min = min;
        w->sec = sec;
        w->csec = csec;
        w->show = show;
        w->delay = i * 10 + 0x41;
    }
}

void mnSetResultAllrank2Dist(s8 i, s8 show, f32 dist) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.allrank2.gobj[i];
    if (g != NULL) {
        MnResultAllrank2Panel* w = g->user_data;
        w->kind = 1;
        w->dist = dist;
        w->show = show;
        w->delay = i * 10 + 0x41;
    }
}

void mnGetResultAllrank2SiconScale(s8 i, Vec3* out) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.allrank2.gobj[i];
    if (g != NULL) {
        MnResultAllrank2Panel* w = g->user_data;
        *out = w->scl[0];
    }
}

void mnGetResultAllrank2KiconScale(s8 i, Vec3* out) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.allrank2.gobj[i];
    if (g != NULL) {
        MnResultAllrank2Panel* w = g->user_data;
        *out = w->scl[1];
    }
}

void mnGetResultAllrank2SiconPos(s8 i, Vec3* out) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.allrank2.gobj[i];
    if (g != NULL) {
        MnResultAllrank2Panel* w = g->user_data;
        *out = w->pos[0];
    }
}

void mnGetResultAllrank2KiconPos(s8 i, Vec3* out) {
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->result.allrank2.gobj[i];
    if (g != NULL) {
        MnResultAllrank2Panel* w = g->user_data;
        *out = w->pos[1];
    }
}

void mnResultAllrank2Think(HSD_GObj* g) {
    HSD_JObj* jobj = g->hsd_obj;
    MnResultAllrank2Panel* w = g->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultRpos2Pos(w->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    updPos(g);
    updScl(g);
    if (w->delay > 0 && --w->delay <= 0) {
        mnGetResultRpos2Pos(w->slot, &pos);
        if (w->kind == 0) {
            mnCreateResultAllrank2TimeText(w->slot, &pos, w->min, w->sec, w->csec, w->show);
        } else {
            mnCreateResultAllrank2DistText(w->slot, &pos, w->dist, w->show);
        }
    }
}

void mnLoadResultAllrank2SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult2Archive(), &d->result.allrank2, "ScMenResultAllrank2_scene_models", 0);
}

void mnCreateResultAllrank2(s8 slot, s8 a, s8 b, s8 c) {
    MnPlySceneSet* s = &mnGetGlobal()->result.allrank2;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultAllrank2Panel* w;
    Vec3 pos;

    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultAllrank2Think, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    w = mnAddElementData(gobj, 0x7B);
    w->slot = slot;
    w->var_player = a;
    w->var_color = b;
    w->var_placement = c;
    w->delay = 0;
    w->j[0] = GObj_GetJObjAtIndex(gobj, 5);
    w->j[1] = GObj_GetJObjAtIndex(gobj, 3);
    w->j[2] = GObj_GetJObjAtIndex(gobj, 1);
    w->j[3] = GObj_GetJObjAtIndex(gobj, 4);
    if (a < 4) {
        JObj_SetFrameAndRateMOBJ(w->j[2], b, 0.0f);
    } else {
        JObj_SetFrameAndRateMOBJ(w->j[2], 8, 0.0f);
    }
    JObj_SetFrameAndRateTOBJ(w->j[2], a, 0.0f);
    JObj_SetFrameAndRate(w->j[3], c, 0.0f);
    mnGetResultRpos2Pos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    updPos(gobj);
    updScl(gobj);
    s->gobj[slot] = gobj;
}

static inline void del(s8 i) {
    MnGlobal* s = mnGetGlobal();
    HSD_GObj** g = s->result.allrank2.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroyResultAllrank2(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        del(i);
    }
}
