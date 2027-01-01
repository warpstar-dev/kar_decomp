#include "types.h"
#include "game/gmglobal.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/machine.h"
#include "game/mnmenu.h"
#include "game/mnbestrapsicon.h"

void mnBestrapSiconLoadSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetBestrapArchive(), &d->sboard.sicon, "ScMenSboardSicon_scene_models", 0);
}

void mnBestrapSiconCreate(void) {
    MnSceneSet18* s;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    s32 i;
    s32 idx;
    u8 kind;
    Vec3 pos;
    f32 f;

    s = &mnGetGlobal()->sboard.sicon;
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
        mnAddElementData(gobj, 0xC6);
        s->gobj[i] = gobj;
    }
}

void mnBestrapSiconDestroy(void) {
    s32 i;
    MnGlobal* w = mnGetGlobal();
    MnSceneSet18* s = &w->sboard.sicon;
    for (i = 0; i < 18; i++) {
        if (s->gobj[i] != NULL) {
            HSD_GObjFree(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}

static inline void set(s32 i, s32 on) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* g = d->sboard.sicon.gobj[i];
    if (on) {
        mnShowElement(g);
    } else {
        mnHideElement(g);
    }
}

void mnBestrapSiconSetVisible(u8 i, u8 flags, s32 on) {
    if (flags & 2) {
        set(i, on);
    }
    if (flags & 1) {
        set(i + 9, on);
    }
}

static inline void setSiconFrame(s32 i, s8 kind, s8 a, s8 b) {
    MnGlobal* d;
    HSD_JObj* jobj;
    s8 frame;
    HSD_GObj* g;

    d = mnGetGlobal();
    g = d->sboard.sicon.gobj[i];
    jobj = g->hsd_obj;
    switch (kind) {
    case 0:
    case 2:
        if (a != -1 && b != -1) {
            frame = Machine_GetCKind(a, b);
        } else {
            frame = -1;
        }
        break;
    case 1:
        if (b >= 0) {
            frame = b + 0x12;
        } else {
            frame = -1;
        }
        break;
    default:
        __assert("mnbestrapsicon.c", 0xD2, "0");
        break;
    }
    if (frame < 0) {
        mnHideElement(g);
    } else {
        mnShowElement(g);
        HSD_JObjReqAnimAll(jobj, frame);
        HSD_JObjAnimAll(jobj);
    }
}

void mnBestrapSiconSetMachine(u8 i, u8 flags, s8 kind, s8 a, s8 b) {
    if (flags & 2) {
        setSiconFrame(i, kind, a, b);
    }
    if (flags & 1) {
        setSiconFrame(i + 9, kind, a, b);
    }
}
