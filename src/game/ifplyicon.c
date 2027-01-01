#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/wobj.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/cmlib.h"
#include "game/plclearchecker.h"
#include "game/gmglobal.h"
#include "game/gmlib.h"
#include "game/plwork.h"
#include "game/iflib.h"
#include "game/lbvector.h"
#include "game/lbairride.h"
#include "game/vecinline.h"

void ifShowPlyIcon(s32 i, s32 j) {
    IfWork* w = ifGetWork();
    if (w->plicon.gobj[i][j] != NULL) {
        ifSetVisible(w->plicon.gobj[i][j]);
    }
}

void ifHidePlyIcon(s32 i, s32 j) {
    IfWork* w = ifGetWork();
    if (w->plicon.gobj[i][j] != NULL) {
        ifSetHidden(w->plicon.gobj[i][j]);
    }
}

/* inlined into ifPliconThink and ifCreatePlIcon; the out-of-line copy is dead-stripped */
static void tu801200AC_resetAnim(HSD_GObj* gobj)
{
    IfWork* w = ifGetWork();
    IfData* d = gobj->user_data;
    HSD_JObj* jobj = gobj->hsd_obj;
    DynamicModelDesc** desc;
    s8 frame;

    if (gmGetPlyRiderKind(d->u.plicon.target) == 1) {
        desc = w->plicon.scene_models[1];
    } else if (gmGetPlyRiderKind(d->u.plicon.target) == 2) {
        desc = w->plicon.scene_models[2];
    } else {
        desc = w->plicon.scene_models[0];
    }
    frame = gmGetColorAnimFrame(gmGetPlyColor(d->u.plicon.target));
    if (plGetPKind(d->u.plicon.target) == 1) {
        frame = 8;
    }
    JObj_ReplaceAnimAll(jobj, 0, *desc, frame, 0.0f);
    JObj_SetMObjAnimFrameAndRate(jobj, frame, 0.0f);
    JObj_PauseTOBJAnimOnFrame(jobj, frame);
}

static void ifPliconThink(HSD_GObj* gobj) {
    IfData* d;
    HSD_JObj* jobj;
    IfWork* w;
    DynamicModelDesc** desc;
    f32 cur;

    w = ifGetWork();
    jobj = gobj->hsd_obj;
    d = gobj->user_data;

    HSD_JObjAnimAll(jobj);
    if (gmGetPlyRiderKind(d->u.plicon.target) == 1) {
        desc = w->plicon.scene_models[1];
    } else if (gmGetPlyRiderKind(d->u.plicon.target) == 2) {
        desc = w->plicon.scene_models[2];
    } else {
        desc = w->plicon.scene_models[0];
    }
    if (d->player == d->u.plicon.target) {
        ifSetHidden(gobj);
    } else if (plIsRiderMarkerVisible(d->u.plicon.target)) {
        d->u.plicon.hidden = 0;
    } else {
        d->u.plicon.hidden = 1;
    }
    cur = plGetHp(d->u.plicon.target);
    if (d->u.plicon.hit_anim != 0) {
        if (!JObj_IsAnimPlaying(jobj)) {
            d->u.plicon.hit_anim = 0;
            d->u.plicon.last_hp = cur;
            tu801200AC_resetAnim(gobj);
        }
    } else {
        if (cur < d->u.plicon.last_hp) {
            d->u.plicon.hit_anim = 1;
            JObj_ReplaceAnimAll(jobj, 1, *desc, 0.0f, 1.0f);
            JObj_SetMObjAnimFrameAndRate(jobj, 0, 1.0f);
            JObj_SetTOBJAnimFrameAndRate(jobj, 0, 1.0f);
        }
        d->u.plicon.last_hp = cur;
    }
}

void ifIndexPlIconSymbols(void) {
    IfPlyIconSceneSet* out = &ifGetWork()->plicon;
    struct HSD_Archive** arch = ifGetCommonArchive();

    lbArchive_LoadSections(*arch, &out->scene_models[0], "ScInfPlicon_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[1], "ScInfPlicond_scene_models", 0);
    lbArchive_LoadSections(*arch, &out->scene_models[2], "ScInfPliconm_scene_models", 0);
}

/* inlined into ifAdjustPliconEdge; the out-of-line copy is dead-stripped */
static s32 tu801200AC_getSide(HSD_GObj* gobj, Vec2* out)
{
    IfData* d = gobj->user_data;
    s32 show = 0;
    s32 n;

    if (gmIsInCity() == 1) {
        show = 1;
    }
    if (gmIsInStadium() == 1) {
        switch (gmGetCurrentStadiumGroup()) {
        case 4:
        case 5:
        case 7:
            show = 1;
            break;
        }
    }
    if (show == 0) {
        return 0;
    }
    n = d->u.plicon.target;
    if (n > d->player) {
        n--;
    }
    out->y = 30.0f * n + 130.0f;
    if (d->u.plicon.angle < 0.0f) {
        return 2;
    }
    return 3;
}

static s32 ifAdjustPliconEdge(HSD_GObj* gobj, Vec3* a, Vec3* b, Vec2* out, Vec3* c) {
    Vec3 v1;
    Vec3 v2;
    Vec3 cr;
    f32 angle;
    f32 absang;
    f32 rot;
    s32 ret;
    HSD_JObj* jobj;
    IfData* d = gobj->user_data;

    v1.x = a->x - b->x;
    v1.y = a->y - b->y;
    v1.z = a->z - b->z;
    v2.x = c->x - b->x;
    v2.y = c->y - b->y;
    v2.z = c->z - b->z;
    v2.y = 0.0f;
    v1.y = 0.0f;
    angle = lbvector_AngleBetween(&v1, &v2);
    vecCrossTo(&v2, &v1, &cr);
    if (cr.y < 0.0f) {
        angle *= -1.0f;
    }
    d->u.plicon.angle = angle;
    if (angle < 0.0f) {
        absang = -angle;
    } else {
        absang = angle;
    }
    if (absang > 1.0471976f) {
        ret = tu801200AC_getSide(gobj, out);
    } else {
        if (angle <= 0.0001f && angle >= -0.0001f) {
            out->x = 320.0f;
        } else {
            out->x = 160.0f * (angle / 1.0471976f) + 320.0f;
        }
        ret = 1;
    }
    jobj = gobj->hsd_obj;
    switch (ret) {
    case 1:
        rot = 0.0f;
        break;
    case 2:
        rot = -0.7853982f;
        break;
    case 3:
        rot = 0.7853982f;
        break;
    }
    HSD_JObjSetRotationZ(jobj, rot);
    return ret;
}

#define DF8 0.5f

static void ifPliconGX(HSD_GObj* o, u32 pass) {
    Vec3 a;
    Vec3 scr;
    Vec3 b;
    Vec3 eye;
    Vec3 v14;
    Vec3 off;
    HSD_GObj* other;
    f32 dist;
    f32 lim;
    s32 port;
    s32 r;
    IfWork* w = ifGetWork();
    IfData* d = o->user_data;
    HSD_JObj* jobj = o->hsd_obj;

    if (d->shown && d->shown && (other = w->plynum.gobj[d->view_player][d->u.plicon.target]) != NULL && other->user_data != NULL &&
        ((IfData*)other->user_data)->u.plynum.placed == 0 && d->u.plicon.hidden == 0) {
        if (pass == 0) {
            d->u.plicon.placed = 0;
        } else {
            if (d->u.plicon.placed != 0) {
                goto link;
            }
            return;
        }
        plGetPosition(d->u.plicon.target, &a);
        plGetPosition(d->player, &b);
        dist = PSVECDistance(&a, &b);
        lim = (f32)gmGetPliconRange();
        if (dist >= lim) {
            return;
        }
        if (dist <= 2.0f) {
            return;
        }
        port = d->view_player;
        plGetForwardAndUpVector(d->u.plicon.target, &v14, &off);
        a.x = a.x + off.x;
        a.y = a.y + off.y;
        a.z = a.z + off.z;
        eye = camGetCObj(port)->eyepos->pos;
        r = plGetViewIndex(port);
        switch (w->screen_split) {
        case 1:
            switch (r) {
            case 0:
                switch (ifAdjustPliconEdge(o, (Vec3*)&a, (Vec3*)&b, (Vec2*)&scr, (Vec3*)&eye)) {
                case 0:
                    return;
                case 1:
                    scr.y = 455.0f;
                    break;
                case 2:
                    scr.x = 10.0f;
                    break;
                case 3:
                    scr.x = 630.0f;
                    break;
                }
                break;
            }
            break;
        case 2:
            switch (r) {
            case 0:
                switch (ifAdjustPliconEdge(o, (Vec3*)&a, (Vec3*)&b, (Vec2*)&scr, (Vec3*)&eye)) {
                case 0:
                    return;
                case 1:
                    scr.y = 233.0f;
                    break;
                case 2:
                    scr.x = 10.0f;
                    scr.y = DF8 * scr.y;
                    break;
                case 3:
                    scr.x = 630.0f;
                    scr.y = DF8 * scr.y;
                    break;
                }
                break;
            case 1:
                switch (ifAdjustPliconEdge(o, (Vec3*)&a, (Vec3*)&b, (Vec2*)&scr, (Vec3*)&eye)) {
                case 0:
                    return;
                case 1:
                    scr.y = 455.0f;
                    break;
                case 2:
                    scr.x = 10.0f;
                    scr.y = DF8 * scr.y + 252.0f;
                    break;
                case 3:
                    scr.x = 630.0f;
                    scr.y = DF8 * scr.y + 252.0f;
                    break;
                }
                break;
            }
            break;
        case 4:
            switch (r) {
            case 0:
                switch (ifAdjustPliconEdge(o, (Vec3*)&a, (Vec3*)&b, (Vec2*)&scr, (Vec3*)&eye)) {
                case 0:
                    return;
                case 1:
                    scr.x = DF8 * scr.x;
                    scr.y = 233.0f;
                    break;
                case 2:
                    scr.x = 10.0f;
                    scr.y = DF8 * scr.y;
                    break;
                case 3:
                    scr.x = 310.0f;
                    scr.y = DF8 * scr.y;
                    break;
                }
                break;
            case 1:
                switch (ifAdjustPliconEdge(o, (Vec3*)&a, (Vec3*)&b, (Vec2*)&scr, (Vec3*)&eye)) {
                case 0:
                    return;
                case 1:
                    scr.x = DF8 * scr.x;
                    scr.y = 455.0f;
                    break;
                case 2:
                    scr.x = 10.0f;
                    scr.y = DF8 * scr.y + 252.0f;
                    break;
                case 3:
                    scr.x = 310.0f;
                    scr.y = DF8 * scr.y + 252.0f;
                    break;
                }
                break;
            case 2:
                switch (ifAdjustPliconEdge(o, (Vec3*)&a, (Vec3*)&b, (Vec2*)&scr, (Vec3*)&eye)) {
                case 0:
                    return;
                case 1:
                    scr.x = DF8 * scr.x + 320.0f;
                    scr.y = 233.0f;
                    break;
                case 2:
                    scr.x = 330.0f;
                    scr.y = DF8 * scr.y;
                    break;
                case 3:
                    scr.x = 630.0f;
                    scr.y = DF8 * scr.y;
                    break;
                }
                break;
            case 3:
                switch (ifAdjustPliconEdge(o, (Vec3*)&a, (Vec3*)&b, (Vec2*)&scr, (Vec3*)&eye)) {
                case 0:
                    return;
                case 1:
                    scr.x = DF8 * scr.x + 320.0f;
                    scr.y = 455.0f;
                    break;
                case 2:
                    scr.x = 330.0f;
                    scr.y = DF8 * scr.y + 252.0f;
                    break;
                case 3:
                    scr.x = 630.0f;
                    scr.y = DF8 * scr.y + 252.0f;
                    break;
                }
                break;
            }
            break;
        }
        scr.x *= 0.1f;
        scr.y *= 0.1f;
        HSD_JObjSetTranslateX(jobj, scr.x);
        HSD_JObjSetTranslateY(jobj, -scr.y);
        HSD_JObjSetTranslateZ(jobj, 0.0f);
        ifIndicatorScaleByDistance(o, jobj, dist, lim);
        d->u.plicon.placed = 1;
link:
        HSD_GObj_JObjCallback(o, pass);
    }
}

static void ifCreatePlIcon(s32 port, s32 i, s32 target) {
    IfPlyIconSceneSet* s = &ifGetWork()->plicon;
    HSD_JObj* jobj;
    DynamicModelDesc** list;
    HSD_GObj* obj;
    IfData* info;

    if (port == target) {
        return;
    }
    if (target >= 5) {
        return;
    }
    if (plGetPKind(target) == 4) {
        return;
    }
    if (plIsViewOn(i) == 0) {
        return;
    }
    if (gmGetPlyRiderKind(target) == 1) {
        list = s->scene_models[1];
    } else if (gmGetPlyRiderKind(target) == 2) {
        list = s->scene_models[2];
    } else {
        list = s->scene_models[0];
    }
    obj = ifCreateGObjCustomGX(i, (*list)->joint, ifPliconGX);
    jobj = obj->hsd_obj;
    HSD_GObj_SetupProc(obj, ifPliconThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *list, (f32)target, 0.0f);
    info = ifAddData(obj, 5, port, i);
    ifIndicatorInitScale(obj);
    info->u.plicon.hidden = 0;
    info->u.plicon.hit_anim = 0;
    info->u.plicon.target = target;
    info->u.plicon.placed = 0;
    info->u.plicon.angle = 0.0f;
    info->u.plicon.last_hp = 0.0f;
    tu801200AC_resetAnim(obj);
    ifSetHidden(obj);
    s->gobj[i][target] = obj;
}

void ifCreateAllPlIcons(s32 arg0, s32 arg1) {
    s32 i;

    i = 4;
    do {
        ifCreatePlIcon(arg0, arg1, i);
        i--;
    } while (i >= 0);
}

void ifDestroyAllPlIcons(void) {
    IfWork* w = ifGetWork();
    IfPlyIconSceneSet* s = &w->plicon;
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 5; j++) {
            if (s->gobj[i][j] != NULL) {
                ifDestroyGObj(s->gobj[i][j]);
                s->gobj[i][j] = NULL;
            }
        }
    }
}
