#include "types.h"
#include "dolphin/mtx.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/ifwork.h"
#include "game/lbarchive.h"
#include "game/lbaudio.h"
#include "game/gmglobal.h"
#include "game/gmlib.h"
#include "game/plclearchecker.h"
#include "game/mnmenu.h"
#include "game/lbairride.h"
#include "game/plwork.h"
#include "game/rider.h"
#include "game/cmlib.h"
#include "game/lbcamera.h"
#include "game/iflib.h"

void ifShowPlyNum(s32 i, s32 j) {
    IfWork* w = ifGetWork();
    if (w->plynum.gobj[i][j] != NULL) {
        ifSetVisible(w->plynum.gobj[i][j]);
    }
}

void ifHidePlyNum(s32 i, s32 j) {
    IfWork* w = ifGetWork();
    if (w->plynum.gobj[i][j] != NULL) {
        ifSetHidden(w->plynum.gobj[i][j]);
    }
}

void ifPlyNumThink(HSD_GObj* gobj) {
    IfData* d = gobj->user_data;
    s32 idx = d->player;
    s32 sub = d->view_player;

    if (idx == d->u.plynum.target) {
        if (d->u.plynum.mode == 1) {
            ifSetHidden(gobj);
        }
    } else if (plIsRiderMarkerVisible(d->u.plynum.target)) {
        d->u.plynum.hidden = 0;
    } else {
        d->u.plynum.hidden = 1;
    }
    if (gmGetRaceRetired(idx)) {
        ifDestroyPlyNum(sub, d->u.plynum.target);
    }
}

void ifIndexPlyNumSymbols(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCommonArchive(), &w->plynum.scene_models, "ScInfPlynum_scene_models", 0);
}

/* inlined into ifPlyNumGX; the out-of-line copy is dead-stripped by the linker */
static void tu8011F8A8_drawClipped(HSD_GObj* gobj, u32 pass) {
    HSD_Scissor r;
    if (((IfData*) gobj->user_data)->shown) {
        PlyView_GetFullscreenScissor(&r);
        GXSetScissor(r.left, (u32)(40.0f + (f32)(u32)r.top), r.right - r.left,
                        (u32)((f32)(r.bottom - r.top) - 40.0f));
        HSD_GObj_JObjCallback(gobj, pass);
        GXSetScissor(r.left, r.top, r.right - r.left, r.bottom - r.top);
    }
}

static void ifPlyNumGX(HSD_GObj* gobj, u32 pass) {
    Vec3 pos;
    Vec3 out;
    Vec3 target;
    Vec3 dir;
    Vec3 vel;
    HSD_CObj* cobj;
    f32 dist;
    s32 n;
    s32 i;
    s32 sub;
    IfData* d;
    HSD_JObj* jobj;

    ifGetWork();
    d = gobj->user_data;
    jobj = gobj->hsd_obj;
    if (!d->shown) {
        return;
    }
    if (d->u.plynum.mode == 1 && d->u.plynum.hidden != 0) {
        return;
    }
    if (pass == 0) {
        d->u.plynum.placed = 0;
    } else {
        if (d->u.plynum.placed != 0) {
            goto draw;
        }
        return;
    }
    plGetPosition(d->u.plynum.target, &pos);
    sub = d->view_player;
    if (d->u.plynum.mode == 1) {
        cobj = camGetCObj(sub);
        plGetPosition(d->player, &target);
        dist = PSVECSquareDistance(&pos, &target);
    } else if (d->u.plynum.mode == 3) {
        for (i = 5; i < 32; i++) {
            if (camIsReplay(i)) {
                break;
            }
        }
        cobj = camGetCObj(i);
        camGetEye(i, &target);
    } else if (d->u.plynum.mode == 4) {
        cobj = camGetCObj(sub);
    }
    n = gmGetPlyNumRange();
    if (dist >= (f32)(n * n)) {
        return;
    }
    plGetForwardAndUpVector(d->u.plynum.target, &dir, &vel);
    pos.x += 1.75f * vel.x;
    pos.y += 1.75f * vel.y;
    pos.z += 1.75f * vel.z;
    if (!lbcamera_ProjectWorldToScreenChecked(cobj, &pos, &out, 1)) {
        return;
    }
    out.x *= 0.1f;
    out.y *= 0.1f;
    HSD_JObjSetTranslateX(jobj, out.x);
    HSD_JObjSetTranslateY(jobj, -out.y);
    HSD_JObjSetTranslateZ(jobj, 0.0f);
    ifIndicatorUpdateScale(gobj, jobj);
    d->u.plynum.placed = 1;
draw:
    if (d->u.plynum.mode == 3) {
        tu8011F8A8_drawClipped(gobj, pass);
    } else {
        ifRender(gobj, pass);
    }
}

void ifCreatePlyNum(int a, int i, int target, int mode) {
    IfPlyNumSceneSet* res = &ifGetWork()->plynum;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    IfData* d;
    s32 flag;
    s8 frame;

    if (mode == 1) {
        if (a == target) {
            return;
        }
        if (target >= 5) {
            return;
        }
    }
    if (plGetPKind(target) == 4) {
        return;
    }
    if (!plGetCameraFlag(i)) {
        return;
    }
    gobj = ifCreateGObjCustomGX(i, (*res->scene_models)->joint, ifPlyNumGX);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc((HSD_GObj*)gobj, ifPlyNumThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *res->scene_models, (f32)target, 0.0f);
    d = ifAddData(gobj, 4, a, i);
    ifIndicatorInitScale(gobj);
    d->u.plynum.mode = mode;
    d->u.plynum.hidden = 0;
    d->u.plynum.target = target;
    d->u.plynum.placed = 0;
    flag = plGetPKind(d->u.plynum.target) == 1;
    if (gmIsTitleMode()) {
        flag = 0;
    }
    if ((s8)flag) {
        frame = 8;
        JObj_ReplaceMatAnimAll(jobj, *res->scene_models, 8.0f, 0.0f);
    } else {
        frame = gmGetColorAnimFrame(gmGetPlyColor(target));
    }
    JObj_SetMObjAnimFrameAndRate(jobj, frame, 0.0f);
    ifSetHidden(gobj);
    res->gobj[i][target] = gobj;
}

void ifCreateAllPlyNum(s32 a, s32 i) {
    s32 j;
    for (j = 4; j >= 0; j--) {
        ifCreatePlyNum(a, i, j, 1);
    }
}

void ifDestroyPlyNum(s32 i, s32 j) {
    IfWork* w = ifGetWork();
    if (w->plynum.gobj[i][j] != NULL) {
        ifDestroyGObj(w->plynum.gobj[i][j]);
        w->plynum.gobj[i][j] = NULL;
    }
}

/* the per-slot IfWork window: plynum.gobj[i][j] read as w->plynum.gobj[0][0] of an IfWork shifted by the slot */
static inline void remove_one(s32 i, s32 j) {
    u8* p = (u8*)ifGetWork() + i * 0x14;
    IfWork* w = (IfWork*)(p + j * 4);
    if (w->plynum.gobj[0][0] != NULL) {
        ifDestroyGObj(w->plynum.gobj[0][0]);
        w->plynum.gobj[0][0] = NULL;
    }
}

void ifDestroyAllPlyNum(void) {
    IfWork* w = ifGetWork();
    s32 i;
    s32 j;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 5; j++) {
            remove_one(i, j);
        }
    }
}
