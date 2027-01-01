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

void mnGetSelruleFposPos(s8 a, s8 b, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** gobjs = d->selrule.fpos.gobj;
    HSD_GObj* g = gobjs[a];
    if (g != NULL) {
        MnSelruleFposPanel* p = g->user_data;
        *out = p->pos[b];
    }
}

void mnSlideSelruleFposInFromLeft(s8 idx) {
    MnGlobal* s = mnGetGlobal();
    HSD_GObj* gobj = s->selrule.fpos.gobj[idx];
    if (gobj != NULL) {
        MnSelruleFposPanel* u = gobj->user_data;
        u->state = 1;
        u->timer = 5;
        u->translate_x = (-60.0f);
        HSD_JObjSetTranslateX(gobj->hsd_obj, u->translate_x);
    }
}

void mnSlideSelruleFposOutLeft(s8 idx) {
    MnGlobal* s = mnGetGlobal();
    HSD_GObj* gobj = s->selrule.fpos.gobj[idx];
    if (gobj != NULL) {
        MnSelruleFposPanel* u = gobj->user_data;
        u->state = 2;
        u->timer = 5;
        u->translate_x = 0.0f;
        HSD_JObjSetTranslateX(gobj->hsd_obj, u->translate_x);
    }
}

void mnSlideSelruleFposInFromRight(s8 idx) {
    MnGlobal* s = mnGetGlobal();
    HSD_GObj* gobj = s->selrule.fpos.gobj[idx];
    if (gobj != NULL) {
        MnSelruleFposPanel* u = gobj->user_data;
        u->state = 3;
        u->timer = 5;
        u->translate_x = 60.0f;
        HSD_JObjSetTranslateX(gobj->hsd_obj, u->translate_x);
    }
}

void mnSlideSelruleFposOutRight(s8 idx) {
    MnGlobal* s = mnGetGlobal();
    HSD_GObj* gobj = s->selrule.fpos.gobj[idx];
    if (gobj != NULL) {
        MnSelruleFposPanel* u = gobj->user_data;
        u->state = 4;
        u->timer = 5;
        u->translate_x = 0.0f;
        HSD_JObjSetTranslateX(gobj->hsd_obj, u->translate_x);
    }
}

static inline void upd(HSD_GObj* gobj)
{
    MnSelruleFposPanel* d = gobj->user_data;
    s32 i;
    for (i = 0; i < 5; i++) {
        JObj_GetWorldPosition(d->jobj[i], NULL, &d->pos[i]);
    }
}

void mnSelruleFposThink(HSD_GObj* gobj)
{
    MnSelruleFposPanel* d;
    HSD_JObj* jobj;

    d = gobj->user_data;
    jobj = gobj->hsd_obj;
    switch (d->state) {
    case 0:
        break;
    case 1:
    case 4:
        d->translate_x += 12.0f;
        HSD_JObjSetTranslateX(jobj, d->translate_x);
        if (--d->timer <= 0) {
            d->state = 0;
        }
        break;
    case 2:
    case 3:
        d->translate_x -= 12.0f;
        HSD_JObjSetTranslateX(jobj, d->translate_x);
        if (--d->timer <= 0) {
            d->state = 0;
        }
        break;
    }
    upd(gobj);
}

void mnLoadSelruleFposSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelruleArchive(), &d->selrule.fpos, "ScMenSelruleFpos_scene_models", 0);
}

void mnCreateSelruleFpos(s8 row, s8 anim_frame)
{
    MnGlobal* m;
    s32 i;
    MnSceneSet2* pp;
    MnSelruleFposPanel* q;
    MnSelruleFposPanel* ud;
    HSD_GObj* g;
    MnSelruleFposPanel* r;
    HSD_JObj* j;

    m = mnGetGlobal();
    pp = &m->selrule.fpos;
    g = mnCreateElementGObj((*pp->scene_models)->joint);
    j = g->hsd_obj;
    HSD_GObj_SetupProc(g, mnSelruleFposThink, 0);
    mnAddAnim(j, *pp->scene_models, anim_frame, 0.0f);
    ud = mnAddElementData(g, 0xA4);
    ud->row = row;
    ud->anim_frame = anim_frame;
    ud->jobj[0] = GObj_GetJObjAtIndex(g, 1);
    ud->jobj[1] = GObj_GetJObjAtIndex(g, 2);
    ud->jobj[2] = GObj_GetJObjAtIndex(g, 3);
    ud->jobj[3] = GObj_GetJObjAtIndex(g, 4);
    ud->jobj[4] = GObj_GetJObjAtIndex(g, 5);
    ud->jobj[5] = GObj_GetJObjAtIndex(g, 6);
    ud->translate_x = 60.0f;
    HSD_JObjSetTranslateX(j, ud->translate_x);
    if (row == 0) {
        ud->state = 3;
        ud->timer = 5;
    } else {
        ud->state = 0;
        ud->timer = 0;
    }
    q = g->user_data;
    i = 0;
    r = q;
    do {
        JObj_GetWorldPosition(r->jobj[0], 0, &q->pos[0]);
        i++;
        q = (MnSelruleFposPanel*)((u8*)q + sizeof(Vec3));
        r = (MnSelruleFposPanel*)((u8*)r + sizeof(HSD_JObj*));
    } while (i < 5);
    pp->gobj[row] = g;
}

static inline void del(s8 i) {
    MnGlobal* s = mnGetGlobal();
    HSD_GObj** g = s->selrule.fpos.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}
void mnDestroySelruleFpos(void) {
    s32 i;
    for (i = 0; i < 2; i++) {
        del(i);
    }
}
