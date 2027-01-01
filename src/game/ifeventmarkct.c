#include "types.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/lbvector.h"
#include "game/plclearchecker.h"
#include "game/cmlib.h"
#include "game/lbarchive.h"
#include "game/lbairride.h"
#include "game/vecinline.h"

void ifShowEventmarkCt(s32 i) {
    IfWork* w = ifGetWork();
    if (w->eventmarkct.gobj[i] != NULL) {
        ifSetVisible(w->eventmarkct.gobj[i]);
    }
}

void ifHideEventmarkCt(s32 i) {
    IfWork* w = ifGetWork();
    if (w->eventmarkct.gobj[i] != NULL) {
        ifSetHidden(w->eventmarkct.gobj[i]);
    }
}

static inline void setDigit(HSD_GObj* gobj, s32 idx, s32 v) {
    IfData* ud = gobj->user_data;
    s32 val = v;
    if (ud->u.eventmarkct.digits[idx] != val) {
        ud->u.eventmarkct.digits[idx] = val;
        if (ud->u.eventmarkct.jobjs[idx] != NULL) {
            ifUpdateElement(ud->u.eventmarkct.jobjs[idx], val);
        }
    }
}

void ifEventmarkCtThink(HSD_GObj* gobj) {
    s32 id;
    IfData* ud;
    Vec3 fwd;
    Vec3 diff;
    Vec3 c;
    Vec3 tgt;
    Vec3 pos;
    f32 ang;
    f32 d;
    f32 step;
    f32 cur;

    ud = gobj->user_data;
    id = ud->player;
    camGetViewDir(id, &fwd);
    pos = ud->u.eventmarkct.pos;
    plGetPosition(id, &tgt);
    diff.x = pos.x - tgt.x;
    diff.y = pos.y - tgt.y;
    diff.z = pos.z - tgt.z;
    id = 11.428572f * PSVECDistance(&pos, &tgt) / 100.0f;
    setDigit(gobj, 2, (id / 100) % 10);
    setDigit(gobj, 1, (id / 10) % 10);
    setDigit(gobj, 0, id % 10);
    diff.y = fwd.y = 0.0f;
    ang = lbvector_AngleBetween(&fwd, &diff);
    vecCrossTo(&fwd, &diff, &c);
    if (c.y < 0.0f) {
        ang *= -1.0f;
    }
    cur = ud->u.eventmarkct.angle;
    d = ang - cur;
    if (d < 0.0f) {
        d = -d;
    }
    if (d > 3.1415927f) {
        if (cur < 0.0f) {
            ud->u.eventmarkct.angle += 6.2831855f;
        } else {
            ud->u.eventmarkct.angle -= 6.2831855f;
        }
        d = ang - ud->u.eventmarkct.angle;
        if (d < 0.0f) {
            d = -d;
        }
    }
    if (d < 0.17453292f) {
        step = 0.017453292f;
    } else if (d < 0.34906584f) {
        step = 0.034906585f;
    } else if (d < 0.6981317f) {
        step = 0.06981317f;
    } else {
        step = 0.13962634f;
    }
    if (ang > ud->u.eventmarkct.angle + step) {
        ang = ud->u.eventmarkct.angle + step;
    }
    if (ang < ud->u.eventmarkct.angle - step) {
        ang = ud->u.eventmarkct.angle - step;
    }
    ud->u.eventmarkct.angle = ang;
    HSD_JObjSetRotationZ(ud->u.eventmarkct.angle_jobj, ang);
}

void ifLoadEventmarkCtSceneModels(void) {
    struct HSD_Archive** arch;
    IfPlySceneSet3* out;
    ifGetWork();
    out = &ifGetWork()->eventmarkct;
    arch = ifGetCityScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, &out->scene_models[0], "ScInfEventmarkct_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, &out->scene_models[1], "ScInfEventmark2ct_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, &out->scene_models[2], "ScInfEventmark4ct_scene_models", 0);
        break;
    }
}

void ifCreateMessage(s32 player, s32 idx, Vec3* pos) {
    IfPlySceneSet3* s = &ifGetWork()->eventmarkct;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** arch;
    IfData* ud;

    if (gmGetPlyViewNum() == 1) {
        arch = s->scene_models[0];
    } else if (gmGetPlyViewNum() == 2) {
        arch = s->scene_models[1];
    } else {
        arch = s->scene_models[2];
    }
    gobj = ifCreatePlayerElement(idx, (*arch)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifEventmarkCtThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *arch, 0.0f, 0.0f);
    ud = ifAddData(gobj, 0x29, player, idx);
    ud->u.eventmarkct.angle_jobj = GObj_GetJObjAtIndex(gobj, 2);
    ud->u.eventmarkct.pos = *pos;
    if (gmGetPlyViewNum() <= 1) {
        ud->u.eventmarkct.jobjs[2] = GObj_GetJObjAtIndex(gobj, 4);
        ud->u.eventmarkct.jobjs[1] = GObj_GetJObjAtIndex(gobj, 5);
        ud->u.eventmarkct.jobjs[0] = GObj_GetJObjAtIndex(gobj, 6);
    } else if (gmGetPlyViewNum() == 2) {
        ud->u.eventmarkct.jobjs[2] = GObj_GetJObjAtIndex(gobj, 4);
        ud->u.eventmarkct.jobjs[1] = GObj_GetJObjAtIndex(gobj, 5);
        ud->u.eventmarkct.jobjs[0] = GObj_GetJObjAtIndex(gobj, 6);
    } else {
        ud->u.eventmarkct.jobjs[2] = GObj_GetJObjAtIndex(gobj, 4);
        ud->u.eventmarkct.jobjs[1] = GObj_GetJObjAtIndex(gobj, 5);
        ud->u.eventmarkct.jobjs[0] = GObj_GetJObjAtIndex(gobj, 6);
    }
    s->gobj[idx] = gobj;
}

void ifSetEventmarkCtPos(s32 i, Vec3* v) {
    IfWork* w = ifGetWork();
    HSD_GObj* o = w->eventmarkct.gobj[i];
    if (o != NULL) {
        ((IfData*) o->user_data)->u.eventmarkct.pos = *v;
    }
}

void ifDestroyAllEventmarkCt(void) {
    s32 i;
    IfPlySceneSet3* s;
    IfWork* w = ifGetWork();
    s = &w->eventmarkct;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
