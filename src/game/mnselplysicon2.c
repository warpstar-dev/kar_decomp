#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/mobj.h"
#include "game/mnglobal.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"

static inline HSD_MObj* getMObj(HSD_JObj* jobj)
{
    HSD_DObj* dobj = HSD_JObjGetDObj(jobj);
    return dobj != NULL ? dobj->mobj : NULL;
}

void mnSetSelplySicon2WinClosed(s8 idx, u8 val)
{
    MnGlobal* m = mnGetGlobal();
    HSD_GObj* g = m->selply.sicon2.gobj[idx];
    MnSelplySicon2Panel* d;
    HSD_JObj* jobj;
    Vec3 pos;
    if (g != NULL) {
        ((MnSelplySicon2Panel*) g->user_data)->win_closed = val;
        d = g->user_data;
        jobj = g->hsd_obj;
        AirRideSelect_GetCursorPos(d->port, 0xD, &pos);
        if (d->win_closed == 1) {
            if (d->port < 2) {
                pos.x += 3.0f;
            } else {
                pos.x -= 3.0f;
            }
            pos.y += 1.0f;
            HSD_MObjSetAlpha(getMObj(d->alpha_jobjs[0]), 0.47000003f);
            HSD_MObjSetAlpha(getMObj(d->alpha_jobjs[1]), 0.99f);
        } else {
            if (d->port < 2) {
                pos.x += 1.0f;
            } else {
                pos.x -= 1.0f;
            }
            HSD_MObjSetAlpha(getMObj(d->alpha_jobjs[0]), 0.0f);
            HSD_MObjSetAlpha(getMObj(d->alpha_jobjs[1]), 0.39999998f);
        }
        HSD_JObjSetTranslate(jobj, &pos);
    }
}

void mnSetSelplySicon2Color(s8 idx, s8 val)
{
    MnGlobal* m = mnGetGlobal();
    MnPlySceneSet* s = &m->selply.sicon2;
    HSD_GObj* g = s->gobj[idx];
    MnSelplySicon2Panel* d;
    s8 v;
    if (g != NULL) {
        d = g->user_data;
        d->color = val;
        if (d->ckind == 0x12) {
            v = val + 0x14;
        } else if (d->ckind == 0x13) {
            v = val + 0x1E;
        } else {
            v = d->ckind;
        }
        mnAddAnim(g->hsd_obj, *s->scene_models, v, 0.0f);
    }
}

void mnSetSelplySicon2Kind(s8 idx, s8 ckind, s8 val)
{
    MnGlobal* m = mnGetGlobal();
    MnPlySceneSet* s = &m->selply.sicon2;
    HSD_GObj* g = s->gobj[idx];
    MnSelplySicon2Panel* d;
    s8 v;
    if (g != NULL) {
        d = g->user_data;
        d->ckind = ckind;
        d->color = val;
        if (ckind == 0x12) {
            v = val + 0x14;
        } else if (ckind == 0x13) {
            v = val + 0x1E;
        } else {
            v = ckind;
        }
        mnAddAnim(g->hsd_obj, *s->scene_models, v, 0.0f);
        mnShowElement(g);
    }
}

void mnHideSelplySicon2(s8 idx)
{
    MnGlobal* sl = mnGetGlobal();
    HSD_GObj* g = sl->selply.sicon2.gobj[idx];
    if (g != NULL) {
        mnHideElement(g);
    }
}

static void mnSelplySicon2Think(HSD_GObj* gobj)
{
}

void mnLoadSelplySicon2SceneModels(void)
{
    MnGlobal* m = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &m->selply.sicon2, "ScMenSelplySicon2_scene_models", 0);
}

static inline void update(HSD_GObj* g)
{
    MnSelplySicon2Panel* d = g->user_data;
    HSD_JObj* jobj = g->hsd_obj;
    Vec3 pos;
    AirRideSelect_GetCursorPos(d->port, 0xD, &pos);
    if (d->win_closed == 1) {
        if (d->port < 2) {
            pos.x += 3.0f;
        } else {
            pos.x -= 3.0f;
        }
        pos.y += 1.0f;
        HSD_MObjSetAlpha(getMObj(d->alpha_jobjs[0]), 0.47000003f);
        HSD_MObjSetAlpha(getMObj(d->alpha_jobjs[1]), 0.99f);
    } else {
        if (d->port < 2) {
            pos.x += 1.0f;
        } else {
            pos.x -= 1.0f;
        }
        HSD_MObjSetAlpha(getMObj(d->alpha_jobjs[0]), 0.0f);
        HSD_MObjSetAlpha(getMObj(d->alpha_jobjs[1]), 0.39999998f);
    }
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnCreateSelplySicon2(s8 idx)
{
    MnGlobal* m = mnGetGlobal();
    MnPlySceneSet* s = &m->selply.sicon2;
    HSD_GObj* g = mnCreateGObj((*s->scene_models)->joint, 2, 0x50);
    HSD_JObj* jobj = g->hsd_obj;
    MnSelplySicon2Panel* d;
    HSD_GObj_SetupProc(g, mnSelplySicon2Think, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    d = mnAddElementData(g, 0x51);
    d->port = idx;
    d->win_closed = 1;
    d->alpha_jobjs[0] = GObj_GetJObjAtIndex(g, 1);
    d->alpha_jobjs[1] = GObj_GetJObjAtIndex(g, 2);
    update(g);
    s->gobj[idx] = g;
}

static inline void destroy(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selply.sicon2.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroySelplySicon2(void)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        destroy(i);
    }
}
