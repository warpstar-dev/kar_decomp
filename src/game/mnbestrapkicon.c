#include "types.h"
#include "game/gmglobal.h"
#include "game/gmlib.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnmenu.h"
#include "game/mnbestrapsicon.h"

void mnBestrapKiconLoadSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetBestrapArchive(), &d->sboard.kicon, "ScMenSboardKicon_scene_models", 0);
}

void mnBestrapKiconCreate(void) {
    MnSceneSet18* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    s32 i;
    s32 idx;
    u8 kind;
    Vec3 pos;
    f32 f;

    s = &mnGetGlobal()->sboard.kicon;
    for (i = 0; i < 18; i++) {
        if (i >= 9) {
            idx = i - 9;
            kind = 1;
        } else {
            idx = i;
            kind = 2;
        }
        gobj = mnCreateElementGObj((*s->scene_models)->joint);
        f = 0.0f;
        jobj = gobj->hsd_obj;
        mnAddAnim(jobj, *s->scene_models, f, f);
        mnBestrapPosGetPos(idx, kind, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
        mnAddElementData(gobj, 0xC7);
        s->gobj[i] = gobj;
    }
}

void mnBestrapKiconDestroy(void) {
    s32 i;
    MnGlobal* w = mnGetGlobal();
    MnSceneSet18* s = &w->sboard.kicon;
    for (i = 0; i < 18; i++) {
        if (s->gobj[i] != NULL) {
            HSD_GObjFree(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}

static inline void set(s32 i, s32 on) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->sboard.kicon.gobj[i];
    if (on) {
        mnShowElement(g);
    } else {
        mnHideElement(g);
    }
}

void mnBestrapKiconSetVisible(u8 i, u8 flags, s32 on) {
    if (flags & 2) {
        set(i, on);
    }
    if (flags & 1) {
        set(i + 9, on);
    }
}

static inline void setKiconFrame(s32 i, s8 a, s8 b) {
    MnGlobal* d;
    HSD_JObj* jobj;
    s8 frame;
    HSD_GObj* g;

    d = mnGetGlobal();
    g = d->sboard.kicon.gobj[i];
    jobj = g->hsd_obj;
    if (a != -1 && b >= 0) {
        frame = a * 10 + gmGetColorAnimFrame(b);
    } else {
        frame = -1;
    }
    if (frame < 0) {
        mnHideElement(g);
    } else {
        mnShowElement(g);
        HSD_JObjReqAnimAll(jobj, frame);
        HSD_JObjAnimAll(jobj);
    }
}

void mnBestrapKiconSetRider(u8 i, u8 flags, s8 kind, s8 a, s8 b) {
    if (flags & 2) {
        setKiconFrame(i, a, b);
    }
    if (flags & 1) {
        setKiconFrame(i + 9, a, b);
    }
}
