#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnpanel.h"
#include "game/mnglobal.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

static inline void updPos(HSD_GObj* gobj) {
    MnResultAllrankPanel* r = gobj->user_data;
    JObj_GetWorldPosition(r->j[0], NULL, &r->pos[0]);
    JObj_GetWorldPosition(r->j[1], NULL, &r->pos[1]);
}

static inline void updScale(HSD_GObj* gobj) {
    MnResultAllrankPanel* r = gobj->user_data;
    HSD_JObjGetScale(r->j[0], &r->scl[0]);
    HSD_JObjGetScale(r->j[1], &r->scl[1]);
}

static inline HSD_GObj* getRing(s8 i) {
    MnGlobal* d = mnGetGlobal();
    return d->result.allrank.gobj[i];
}

void mnSkipResultAllrankIntro(s8 i) {
    HSD_GObj* gobj = getRing(i);
    MnResultAllrankPanel* r;
    HSD_JObj* jobj;
    Vec3 pos;

    if (gobj != NULL) {
        r = gobj->user_data;
        jobj = gobj->hsd_obj;
        mnSkipResultRposIntro();
        mnGetResultRposPos(r->slot, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
        updPos(gobj);
        updScale(gobj);
        r->delay = 0;
        mnGetResultRposPos(r->slot, &pos);
        if (r->kind == 0) {
            mnCreateResultAllrankTimeText(r->slot, &pos, r->min, r->sec, r->csec, r->show);
        } else {
            mnCreateResultAllrankDistText(r->slot, &pos, r->dist, r->show);
        }
    }
}

void mnSetResultAllrankTime(s8 i, s8 min, s8 sec, s8 csec, s8 show) {
    HSD_GObj* gobj = getRing(i);
    if (gobj != NULL) {
        MnResultAllrankPanel* r = gobj->user_data;
        r->kind = 0;
        r->min = min;
        r->sec = sec;
        r->csec = csec;
        r->show = show;
        r->delay = i * 10 + 0x41;
    }
}

void mnSetResultAllrankDist(s8 i, f32 dist, s8 show) {
    HSD_GObj* gobj = getRing(i);
    if (gobj != NULL) {
        MnResultAllrankPanel* r = gobj->user_data;
        r->kind = 1;
        r->dist = dist;
        r->show = show;
        r->delay = i * 10 + 0x41;
    }
}

void mnGetResultAllrankSiconScale(s8 i, Vec3* out) {
    HSD_GObj* gobj = getRing(i);
    if (gobj != NULL) {
        MnResultAllrankPanel* r = gobj->user_data;
        *out = r->scl[0];
    }
}

void mnGetResultAllrankKiconScale(s8 i, Vec3* out) {
    HSD_GObj* gobj = getRing(i);
    if (gobj != NULL) {
        MnResultAllrankPanel* r = gobj->user_data;
        *out = r->scl[1];
    }
}

void mnGetResultAllrankSiconPos(s8 i, Vec3* out) {
    HSD_GObj* gobj = getRing(i);
    if (gobj != NULL) {
        MnResultAllrankPanel* r = gobj->user_data;
        *out = r->pos[0];
    }
}

void mnGetResultAllrankKiconPos(s8 i, Vec3* out) {
    HSD_GObj* gobj = getRing(i);
    if (gobj != NULL) {
        MnResultAllrankPanel* r = gobj->user_data;
        *out = r->pos[1];
    }
}

void mnResultAllrankThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultAllrankPanel* r = gobj->user_data;
    Vec3 pos;

    HSD_JObjAnimAll(jobj);
    mnGetResultRposPos(r->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    updPos(gobj);
    updScale(gobj);
    if (r->delay > 0) {
        if (--r->delay <= 0) {
            mnGetResultRposPos(r->slot, &pos);
            if (r->kind == 0) {
                mnCreateResultAllrankTimeText(r->slot, &pos, r->min, r->sec, r->csec, r->show);
            } else {
                mnCreateResultAllrankDistText(r->slot, &pos, r->dist, r->show);
            }
        }
    }
}

void mnLoadResultAllrankSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultArchive(), &d->result.allrank, "ScMenResultAllrank_scene_models", 0);
}

void mnCreateResultAllrank(s8 slot, s8 b, s8 c, s8 e) {
    MnPlySceneSet* s = &mnGetGlobal()->result.allrank;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultAllrankPanel* r;
    Vec3 pos;

    gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultAllrankThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    r = mnAddElementData(gobj, 0x70);
    r->slot = slot;
    r->var_player = b;
    r->var_color = c;
    r->var_placement = e;
    r->show = 0;
    r->delay = 0;
    r->j[0] = GObj_GetJObjAtIndex(gobj, 5);
    r->j[1] = GObj_GetJObjAtIndex(gobj, 3);
    r->j[2] = GObj_GetJObjAtIndex(gobj, 1);
    r->j[3] = GObj_GetJObjAtIndex(gobj, 4);
    if (b < 4) {
        JObj_SetFrameAndRateMOBJ(r->j[2], c, 0.0f);
    } else {
        JObj_SetFrameAndRateMOBJ(r->j[2], 8, 0.0f);
    }
    JObj_SetFrameAndRateTOBJ(r->j[2], b, 0.0f);
    JObj_SetFrameAndRate(r->j[3], e, 0.0f);
    mnGetResultRposPos(slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
    updPos(gobj);
    updScale(gobj);
    s->gobj[slot] = gobj;
}

static inline void kill(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->result.allrank.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultAllrank(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        kill(i);
    }
}
