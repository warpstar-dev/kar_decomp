#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ifwork.h"
#include "game/gmglobal.h"
#include "game/gmlib.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/iflib.h"

void ifShowMapkirby4(s32 i) {
    IfWork* w = ifGetWork();
    if (w->map4.gobj[i] != NULL) {
        ifSetVisible(w->map4.gobj[i]);
    }
}

void ifHideMapkirby4(s32 i) {
    IfWork* w = ifGetWork();
    if (w->map4.gobj[i] != NULL) {
        ifSetHidden(w->map4.gobj[i]);
    }
}

static inline void update(HSD_GObj* gobj)
{
    IfData* ud = ifGetWork()->mapbase4.gobj->user_data;
    IfData* d = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;
    f32 len = ud->u.mapbase4.end_pos.x - ud->u.mapbase4.start_pos.x;
    Vec3 pos = ud->u.mapbase4.start_pos;
    f32 t = gmGetRaceCourseRate(d->u.map4.port);
    if (t < d->u.map4.var_rate_limit) {
        d->u.map4.var_rate_limit = 1.0f;
        pos.x += len * t;
    }
    HSD_JObjSetTranslate(jobj, &pos);
}

void ifMapkirby4Think(HSD_GObj* gobj) {
    s32 n;
    GmGlobal* g;
    IfData* d;
    ifGetWork();
    d = gobj->user_data;
    if (d->u.map4.timer > 0) {
        if (gmGetIntroState() >= 1 && gmGetIntroState() <= 3) {
            return;
        }
        d->u.map4.timer--;
        if (d->u.map4.timer >= 0xEB) {
            return;
        }
        g = gmGetGlobalP();
        if (g->race.lap[d->u.map4.port] < 0) {
            return;
        }
    }
    n = gmGetRaceRank(d->u.map4.port);
    HSD_GObjGXLinkChange(gobj, 0x15, 4 - n);
    update(gobj);
}

void ifLoadMapkirby4SceneModels(void) {
    struct HSD_Archive** arch;
    IfPlySceneSet3* out;
    ifGetWork();
    out = &ifGetWork()->map4;
    arch = ifGetCommonArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        break;
    case 2:
    default:
        lbArchive_LoadSections(*arch, &out->scene_models[0], "ScInfMapkirby4_scene_models", 0);
        lbArchive_LoadSections(*arch, &out->scene_models[1], "ScInfMapd4_scene_models", 0);
        lbArchive_LoadSections(*arch, &out->scene_models[2], "ScInfMapm4_scene_models", 0);
        break;
    }
}

static inline IfData* inline_fn(HSD_GObj* arg0)
{
    return arg0->user_data;
}

static inline HSD_JObj* __ir1(HSD_JObj* v)
{
    return v;
}

static inline HSD_JObj* getJObj(HSD_GObj* obj) { return obj->hsd_obj; }

void ifCreateMapkirby4(unsigned int port)
{
    IfPlySceneSet3* hud;
    s32 p;
    DynamicModelDesc** h;
    HSD_JObj* jobj;
    HSD_GObj* obj;
    s32 mode;
    s32 color;
    IfData* task;
    hud = &ifGetWork()->map4;
    p = port;
    if (gmGetPlyPKind(port) == 4) {
        return;
    }
    if (gmGetPlyRiderKind(port) == 1) {
        if (gmGetPlyViewNum() == 1) {
            return;
        }
        h = hud->scene_models[1];
    } else if (gmGetPlyRiderKind(port) == 2) {
        if (gmGetPlyViewNum() == 1) {
            return;
        }
        h = hud->scene_models[2];
    } else {
        if (gmGetPlyViewNum() == 1) {
            return;
        }
        h = hud->scene_models[0];
    }
    obj = ifCreateGObj((*h)->joint);
    jobj = getJObj(obj);
    HSD_GObj_SetupProc(obj, ifMapkirby4Think, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *h, 0.0f, 0.0f);
    task = ifAddData(obj, 0x25, 0, 0);
    task->u.map4.timer = 0xF0;
    task->u.map4.x18 = port;
    task->u.map4.port = port;
    task->u.map4.var_rate_limit = 0.0f;
    color = gmGetPlyColor(p);
    mode = gmGetColorAnimFrame(color);
    if (gmGetPlyPKind(p) == 1) {
        mode = 8;
    }
    if (gmGetRaceGoal(p)) {
        mode = 8;
    }
    ifUpdateElement(jobj, mode);
    JObj_SetMObjAnimFrameAndRate(jobj, mode, 0.0f);
    {
        IfData* s = ifGetWork()->mapbase4.gobj->user_data;
        IfData* tm = inline_fn(obj);
        HSD_JObj* j = __ir1(obj->hsd_obj);
        f32 d = s->u.mapbase4.end_pos.x - s->u.mapbase4.start_pos.x;
        Vec3 v = s->u.mapbase4.start_pos;
        f32 t = gmGetRaceCourseRate(tm->u.map4.port);
        if (t < tm->u.map4.var_rate_limit) {
            tm->u.map4.var_rate_limit = 1.0f;
            v.x = (d * t) + v.x;
        }
        HSD_JObjSetTranslate(j, &v);
    }
    hud->gobj[port] = obj;
}

void ifCreateAllMapkirby4(void) {
    s32 i;
    for (i = 3; i >= 0; i--) {
        ifCreateMapkirby4(i);
    }
}

void ifSetMapkirby4RateLimits(void) {
    IfData* o;
    s32 i;
    IfPlySceneSet3* s;
    IfWork* w = ifGetWork();
    s = &w->map4;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            o = s->gobj[i]->user_data;
            if (o != NULL) {
                o->u.map4.var_rate_limit = 0.005 + gmGetRaceCourseRate(o->u.map4.port);
            }
        }
    }
}

void ifDestroyAllMapkirby4(void) {
    s32 i;
    IfPlySceneSet3* s;
    IfWork* w = ifGetWork();
    s = &w->map4;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
