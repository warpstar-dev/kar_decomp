#include "types.h"
#include "dolphin/gx.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/plclearchecker.h"
#include "game/lbcamera.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/gmglobal.h"
#include "game/mnmenu.h"
#include "game/machine.h"
#include "game/cmlib.h"

void ifShowWarpstarCt(void) {
    IfWork* w = ifGetWork();
    if (w->warpstarct.gobj != NULL) {
        ifSetVisible(w->warpstarct.gobj);
    }
}

void ifHideWarpstarCt(void) {
    IfWork* w = ifGetWork();
    if (w->warpstarct.gobj != NULL) {
        ifSetHidden(w->warpstarct.gobj);
    }
}

static s32 var_ifWarpstarAnimFrames[26] = {
    1, 0, 9, 8, 16, 7, 4, 3, 15, 6, 11, 5, 2,
    10, 17, -1, -1, -1, -1, -1, -1, 13, 14, 12, 13, 0,
};

/* The pooled 0.0f (.sdata2 0x805DFE4C) is read by ifCreateWarpstarCt and ifIsWarpstarIconVisible; the frame table lies in front
 * of ifCreateWarpstarCt's scene string. */

extern BOOL ifIsWarpstarIconVisible(s32 id, s32 player, s32 port, Vec3* scr);

void ifWarpstarCtGX(HSD_GObj* gobj, u32 pass) {
    HSD_JObj* anim;
    int p;
    s32 q;
    IfWarpstarSceneSet* hud;
    Vec3 pos;
    s32 i;
    HSD_JObj* jobj;
    HSD_Scissor r1;
    u32 mask;
    IfWork* data;
    s32 port;
    HSD_Scissor r2;
    IfWork* d;
    s8 a;

    data = ifGetWork();
    hud = &data->warpstarct;
    if (pass == 0) {
        for (p = 0; p < 4; p++) {
            if (plIsViewOn(p) != 0 && (a = (u8)data->player[p]) != -1) {
                for (i = 0; i < 23; i++) {
                    jobj = hud->ply_jobj[p][i];
                    if (ifIsWarpstarIconVisible(i, a, p, &pos) != 0) {
                        anim = hud->jobj[vcGetKind(Machine_GetSlotGObj(i))];
                        if (anim != NULL) {
                            HSD_JObjClearFlags(jobj, 0x10);
                            if (HSD_JObjGetFlags(jobj) & 0x1000) {
                                JObj_ClearInstance(jobj);
                            }
                            JObj_SetInstance(jobj, anim);
                            {
                                f32 scale = 0.1f;
                                pos.x = pos.x * scale;
                                pos.y = pos.y * scale;
                            }
                            HSD_JObjSetTranslateX(jobj, pos.x);
                            HSD_JObjSetTranslateY(jobj, -pos.y);
                        }
                    } else {
                        HSD_JObjSetFlags(jobj, 0x10);
                    }
                }
            }
        }
    }
    mask = HSD_GObj_GetRenderMask(pass);
    if (mask & ((hud->flags >> 28) & 7)) {
        for (q = 0; q < 4; q++) {
            if (plIsViewOn(q) != 0 && data->player[q] != -1) {
                d = ifGetWork();
                port = plGetViewIndex(q);
                switch (d->screen_split) {
                case 1:
                    break;
                case 2:
                    PlyView_GetHalfScissor(port, &r1);
                    GXSetScissor(r1.left, r1.top, r1.right - r1.left, r1.bottom - r1.top);
                    break;
                case 3:
                case 4:
                    PlyView_GetQuarterScissor(port, &r1);
                    GXSetScissor(r1.left, r1.top, r1.right - r1.left, r1.bottom - r1.top);
                    break;
                }
                for (i = 0; i < 23; i++) {
                    HSD_JObjDispAll(hud->ply_jobj[q][i], 0, mask, 0);
                }
                ifGetWork();
                plGetViewIndex(q);
                PlyView_GetFullscreenScissor(&r2);
                GXSetScissor(r2.left, r2.top, r2.right - r2.left, r2.bottom - r2.top);
            }
        }
    }
}

static inline void loadArchive(void) {
    IfWork* w = ifGetWork();
    lbArchive_LoadSections(*ifGetCityCommonArchive(), &w->warpstarct.scene_models, "ScInfWarpstarct_scene_models", 0);
}

static inline void createObj(void) {
    IfWork* w = ifGetWork();
    HSD_GObj* obj = ifCreateGObjCustomGX(0, NULL, ifWarpstarCtGX);
    ifAddData(obj, 4, 0, 0);
    w->warpstarct.gobj = obj;
}

static inline void loadModels(void) {
    IfWarpstarSceneSet* s = &ifGetWork()->warpstarct;
    s32 i;
    s32 k;
    HSD_JObj* jobj;
    u32 flags;

    for (i = 0; i < 26; i++) {
        k = ifGetWarpstarAnimFrame(i);
        if (k == -1) {
            jobj = NULL;
        } else {
            jobj = HSD_JObjLoadJoint((*s->scene_models)->joint);
            JObj_ReplaceMatAnimAll(jobj, *s->scene_models, (f32)k, 0.0f);
            flags = HSD_JObjGetFlags(jobj);
            HSD_JObjClearFlags(jobj, 0x70000000);
            JObj_SetAllMOBJFlags(jobj, 0x28000000);
        }
        s->jobj[i] = jobj;
    }
    s->flags = flags;
}

static inline void loadPlayers(void) {
    IfWork* w = ifGetWork();
    IfWarpstarSceneSet* s = &w->warpstarct;
    s32 i;
    s32 j;
    int k;
    HSD_JObj* jobj;
    Vec3 scale;
    f32 f;

    f = ifGetViewScale();
    scale.z = f;
    scale.y = f;
    scale.x = f;
    for (i = 0; i < 4; i++) {
        if (plIsViewOn(i) != 0) {
            if (w->player[i] != -1) {
                for (j = 0; j < 23; j++) {
                    jobj = HSD_JObjLoadJoint(lbGetDummyJoint());
                    s->ply_jobj[i][j] = jobj;
                    HSD_JObjSetFlags(jobj, s->flags);
                    HSD_JObjSetScale(jobj, &scale);
                    HSD_JObjSetTranslateZ(jobj, 0.0f);
                }
            } else {
                for (k = 0; k < 23; k++) {
                    s->ply_jobj[i][k] = NULL;
                }
            }
        }
    }
}

void ifCreateWarpstarCt(void) {
    if (gmIsReplay() || gmIsTitleMode()) {
        return;
    }
    if (gmGetCurrentMajor() == 6 && gmGetCityMode() == 2) {
        return;
    }
    loadArchive();
    createObj();
    loadModels();
    loadPlayers();
}

static inline void clear1(void) {
    IfWarpstarSceneSet* s = &ifGetWork()->warpstarct;
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 23; j++) {
            if (s->ply_jobj[i][j] != NULL) {
                HSD_JObjRemove(s->ply_jobj[i][j]);
                s->ply_jobj[i][j] = NULL;
            }
        }
    }
}

static inline void clear2(void) {
    IfWarpstarSceneSet* s = &ifGetWork()->warpstarct;
    s32 i;

    for (i = 0; i < 26; i++) {
        if (s->jobj[i] != NULL) {
            HSD_JObjRemove(s->jobj[i]);
            s->jobj[i] = NULL;
        }
    }
}

static inline void clear3(void) {
    IfWork* w = ifGetWork();
    if (w->warpstarct.gobj != NULL) {
        HSD_GObjFree(w->warpstarct.gobj);
        w->warpstarct.gobj = NULL;
    }
}

void ifDestroyWarpstarCt(void) {
    clear1();
    clear2();
    clear3();
}

BOOL ifIsWarpstarIconVisible(s32 id, s32 player, s32 port, Vec3* scr) {
    Vec3 pos;
    Vec3 tgt;
    f32 dist;
    HSD_GObj* p;
    IfWork* w = ifGetWork();

    if (w->warpstarct.gobj == NULL) {
        return FALSE;
    }
    if (w->warpstarct.gobj->user_data == NULL) {
        return FALSE;
    }
    if (!((IfData*) w->warpstarct.gobj->user_data)->shown) {
        return FALSE;
    }
    p = Machine_GetSlotGObj(id);
    if (p == 0) {
        return FALSE;
    }
    if (plCheckIsWalking(player) != 0) {
        dist = 360000.0f;
    } else {
        dist = 40000.0f;
    }
    MachineGObj_GetCenter(p, &pos);
    plGetPosition(player, &tgt);
    if (PSVECSquareDistance(&pos, &tgt) >= dist) {
        return FALSE;
    }
    pos.y += gmGetWarpstarIconHeight(MachineGObj_GetKind(p), MachineGObj_GetMachineKind(p));
    pos.y += 1.0f;
    if (lbcamera_ProjectWorldToScreenChecked(camGetCObj(port), &pos, scr, 1) == 0) {
        return FALSE;
    }
    return ifIndicatorIsInView(w->screen_split, port, scr, 0.0f, 20.0f,
                       0.0f, 0.0f) == 1;
}

s32 ifGetWarpstarAnimFrame(s32 i) {
    return var_ifWarpstarAnimFrames[i];
}
