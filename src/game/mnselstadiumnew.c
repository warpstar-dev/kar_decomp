#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"

void mnShowSelstadiumMarkedNew(void) {
    s32 i;
    MnGlobal* d = mnGetGlobal();
    MnSceneSet8* s = &d->selstadium.newmark;
    HSD_GObj* g;

    for (i = 0; i < 8; i++) {
        g = s->gobj[i];
        if (g != NULL && (s8)((MnSelstadiumNewmarkPanel*)g->user_data)->visible != 0) {
            mnShowElement(g);
        }
    }
}

static inline void setFlag(HSD_GObj* g, s32 on) {
    MnSelstadiumNewmarkPanel* d = g->user_data;
    if (on) {
        d->visible = 1;
    } else {
        d->visible = 0;
    }
}

static inline void updateOne(HSD_GObj* g) {
    HSD_JObj* jobj = g->hsd_obj;
    Vec3 v;

    StadiumSelect_GetSelstadiumPosPos(((MnSelstadiumNewmarkPanel*) g->user_data)->idx, &v);
    HSD_JObjSetTranslate(jobj, &v);
    mnHideElement(g);
}

void mnInitSelstadiumNewMask(s32 mask) {
    HSD_GObj* g;
    s32 i;
    MnGlobal* d = mnGetGlobal();
    MnSceneSet8* s = &d->selstadium.newmark;

    for (i = 0; i < 8; i++) {
        g = s->gobj[i];
        if (g != NULL) {
            setFlag(g, mask & (1 << i));
        }
        updateOne(g);
    }
}

void mnSetSelstadiumNewMask(s32 mask) {
    s32 i;

    for (i = 0; i < 8; i++) {
        if (mask & (1 << i)) {
            mnShowSelstadiumNew(i);
        } else {
            mnHideSelstadiumNew(i);
        }
    }
}

void mnShowSelstadiumNew(s8 i) {
    MnGlobal* p = mnGetGlobal();
    HSD_GObj* gobj = p->selstadium.newmark.gobj[i];
    if (gobj != NULL) {
        mnShowElement(gobj);
    }
}

void mnHideSelstadiumNew(s8 i) {
    MnGlobal* p = mnGetGlobal();
    HSD_GObj* gobj = p->selstadium.newmark.gobj[i];
    if (gobj != NULL) {
        mnHideElement(gobj);
    }
}

void mnSelstadiumNewThink(HSD_GObj* gobj)
{
    HSD_JObj* jobj;
    Vec3 pos;

    HSD_JObjAnimAll(gobj->hsd_obj);
    jobj = gobj->hsd_obj;
    StadiumSelect_GetSelstadiumPosPos(((MnSelstadiumNewmarkPanel*) gobj->user_data)->idx, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadSelstadiumNewSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelstadiumArchive(), &d->selstadium.newmark, "ScMenSelstadiumNew_scene_models", 0);
}

void mnCreateSelstadiumNew(s8 idx) {
    HSD_GObj** slot;
    MnSceneSet8* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    s = &mnGetGlobal()->selstadium.newmark;
    slot = s->gobj;
    if (slot[idx] != NULL) {
        mnDestroySelstadiumNew(idx);
    }
    gobj = mnCreateElementGObj((*s->scene_models)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnSelstadiumNewThink, 1);
    mnAddAnim(jobj, *s->scene_models, 0.0f, 0.0f);
    ((MnSelstadiumNewmarkPanel*)mnAddElementData(gobj, 0x1D))->idx = idx;
    slot[idx] = gobj;
}

void mnDestroySelstadiumNew(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->selstadium.newmark.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyAllSelstadiumNew(void) {
    s32 i;
    (void*)mnGetGlobal();
    for (i = 0; i < 8; i++) {
        mnDestroySelstadiumNew(i);
    }
}
