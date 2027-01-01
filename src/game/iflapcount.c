#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/gmglobal.h"
#include "game/lbarchive.h"
#include "game/plclearchecker.h"
#include "game/iflib.h"
#include "game/lbairride.h"

void ifShowLapCount(s32 i) {
    IfWork* w = ifGetWork();
    if (w->lapcount.gobj[i] != NULL) {
        ifSetVisible(w->lapcount.gobj[i]);
    }
}

void ifHideLapCount(s32 i) {
    IfWork* w = ifGetWork();
    if (w->lapcount.gobj[i] != NULL) {
        ifSetHidden(w->lapcount.gobj[i]);
    }
}

static inline void shiftJObj(IfData* ud)
{
    Vec3 pos;
    if (ud->u.lapcount.var_shift_jobj != NULL) {
        HSD_JObjGetTranslation(ud->u.lapcount.var_shift_jobj, &pos);
        pos.x += (-2.2f);
        HSD_JObjSetTranslate(ud->u.lapcount.var_shift_jobj, &pos);
    }
}

static inline void setDigit(HSD_GObj* gobj, s32 idx, s32 v) {
    IfData* ud = gobj->user_data;
    s32 val = v;
    if (ud->u.lapcount.digits[idx] != val) {
        ud->u.lapcount.digits[idx] = val;
        ifUpdateElement(ud->u.lapcount.jobjs[idx], val);
    }
}

void ifLapCountThink(HSD_GObj* gobj) {
    IfWork* w = ifGetWork();
    IfData* ud = gobj->user_data;
    s8 max = gmGetLaps();
    s32 v = gmGetRaceLap(ud->player) + 1;

    if (v <= 0) {
        v = 1;
    }
    if (ud->u.lapcount.var_open_ended == 0) {
        if (v >= 100) {
            v = 99;
        }
        if (v > max) {
            v = max;
        }
    }
    if (ud->u.lapcount.var_open_ended == 1) {
        if (w->screen_split == 1) {
            if (v >= 1000) {
                v = 999;
            }
        } else if (v >= 100) {
            v = 99;
        }
        if (v >= 10 && ud->u.lapcount.visible[2] == 0) {
            ud->u.lapcount.visible[2] = 1;
            HSD_JObjClearFlagsAll(ud->u.lapcount.jobjs[3], 0x10);
            shiftJObj(ud);
        }
        if (v >= 100 && ud->u.lapcount.visible[3] == 0) {
            ud->u.lapcount.visible[3] = 1;
            HSD_JObjClearFlagsAll(ud->u.lapcount.jobjs[4], 0x10);
            shiftJObj(ud);
        }
    }
    if (ud->u.lapcount.visible[4] != 0) {
        setDigit(gobj, 2, v % 10);
    }
    if (ud->u.lapcount.visible[3] != 0) {
        if (ud->u.lapcount.var_open_ended == 0) {
            setDigit(gobj, 3, (v / 10) % 10);
        } else {
            setDigit(gobj, 4, (v / 100) % 10);
        }
    }
    if (ud->u.lapcount.visible[2] != 0) {
        if (ud->u.lapcount.var_open_ended == 0) {
            setDigit(gobj, 2, v % 10);
        } else {
            setDigit(gobj, 3, (v / 10) % 10);
        }
    }
    if (ud->u.lapcount.visible[1] != 0) {
        if (max >= 10) {
            setDigit(gobj, 1, (max / 10) % 10);
        } else {
            setDigit(gobj, 1, max % 10);
        }
    }
    if (ud->u.lapcount.visible[0] != 0) {
        setDigit(gobj, 0, max % 10);
    }
}

void ifLoadLapCountSceneModels(void) {
    IfPlySceneSet3* p;
    struct HSD_Archive** arch;
    ifGetWork();
    p = &ifGetWork()->lapcount;
    arch = ifGetScreenArchive();
    switch (gmGetPlyViewNum()) {
    case 1:
        lbArchive_LoadSections(*arch, &p->scene_models[0], "ScInfLapcount_scene_models", 0);
        break;
    case 2:
        lbArchive_LoadSections(*arch, &p->scene_models[1], "ScInfLapcount2_scene_models", 0);
        break;
    default:
        lbArchive_LoadSections(*arch, &p->scene_models[2], "ScInfLapcount4_scene_models", 0);
        break;
    }
}

void ifCreateLapNumElement(s32 slot, s32 idx) {
    IfWork* w;
    IfPlySceneSet3* set;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    void** sel;
    IfData* h;
    s8 n;

    w = ifGetWork();
    set = &w->lapcount;
    if (gmGetPlyViewNum() == 1) {
        sel = (void**)set->scene_models[0];
    } else if (gmGetPlyViewNum() == 2) {
        sel = (void**)set->scene_models[1];
    } else {
        sel = (void**)set->scene_models[2];
    }
    gobj = ifCreatePlayerElement(idx, *(void**)*sel);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, ifLapCountThink, 0x14);
    JObj_ReplaceMatAnimAll(jobj, *sel, 0.0f, 0.0f);
    h = ifAddData(gobj, 9, slot, idx);
    n = gmGetLaps();
    h->u.lapcount.digits[0] = 0;
    h->u.lapcount.digits[1] = 0;
    h->u.lapcount.digits[2] = 0;
    h->u.lapcount.digits[3] = 0;
    h->u.lapcount.digits[4] = 0;
    switch (gmGetRule()) {
    case 0:
    case 4:
    case 15:
        h->u.lapcount.var_open_ended = 0;
        break;
    case 1:
    case 16:
        ;
    default:
        h->u.lapcount.var_open_ended = 1;
        break;
    }
    if (h->u.lapcount.var_open_ended == 0) {
        h->u.lapcount.visible[4] = 0;
        if (n >= 10) {
            h->u.lapcount.visible[3] = 1;
            h->u.lapcount.visible[2] = 1;
            h->u.lapcount.visible[1] = 1;
            h->u.lapcount.visible[0] = 1;
            if (w->screen_split == 1) {
                h->u.lapcount.jobjs[3] = GObj_GetJObjAtIndex(gobj, 6);
                h->u.lapcount.jobjs[2] = GObj_GetJObjAtIndex(gobj, 5);
                h->u.lapcount.jobjs[1] = GObj_GetJObjAtIndex(gobj, 4);
                h->u.lapcount.jobjs[0] = GObj_GetJObjAtIndex(gobj, 3);
                h->u.lapcount.var_shift_jobj = GObj_GetJObjAtIndex(gobj, 2);
            } else {
                h->u.lapcount.jobjs[3] = GObj_GetJObjAtIndex(gobj, 5);
                h->u.lapcount.jobjs[2] = GObj_GetJObjAtIndex(gobj, 4);
                h->u.lapcount.jobjs[1] = GObj_GetJObjAtIndex(gobj, 3);
                h->u.lapcount.jobjs[0] = GObj_GetJObjAtIndex(gobj, 2);
                h->u.lapcount.var_shift_jobj = 0;
            }
        } else {
            h->u.lapcount.visible[3] = 0;
            h->u.lapcount.visible[2] = 1;
            h->u.lapcount.visible[1] = 1;
            h->u.lapcount.visible[0] = 0;
            if (w->screen_split == 1) {
                h->u.lapcount.jobjs[2] = GObj_GetJObjAtIndex(gobj, 5);
                h->u.lapcount.jobjs[1] = GObj_GetJObjAtIndex(gobj, 4);
                h->u.lapcount.var_shift_jobj = GObj_GetJObjAtIndex(gobj, 2);
            } else {
                h->u.lapcount.jobjs[2] = GObj_GetJObjAtIndex(gobj, 4);
                h->u.lapcount.jobjs[1] = GObj_GetJObjAtIndex(gobj, 3);
                h->u.lapcount.var_shift_jobj = 0;
            }
        }
        if (h->u.lapcount.var_shift_jobj != 0) {
            HSD_JObjSetFlagsAll(h->u.lapcount.var_shift_jobj, 0x10);
        }
    }
    if (h->u.lapcount.var_open_ended == 1) {
        h->u.lapcount.visible[3] = 0;
        h->u.lapcount.visible[2] = 0;
        h->u.lapcount.visible[4] = 1;
        h->u.lapcount.visible[1] = 0;
        h->u.lapcount.visible[0] = 0;
        if (w->screen_split == 1) {
            h->u.lapcount.jobjs[4] = GObj_GetJObjAtIndex(gobj, 6);
            h->u.lapcount.jobjs[3] = GObj_GetJObjAtIndex(gobj, 5);
            h->u.lapcount.jobjs[2] = GObj_GetJObjAtIndex(gobj, 7);
            h->u.lapcount.var_shift_jobj = GObj_GetJObjAtIndex(gobj, 2);
            HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 1), 0x10);
        } else {
            h->u.lapcount.jobjs[4] = GObj_GetJObjAtIndex(gobj, 5);
            h->u.lapcount.jobjs[3] = GObj_GetJObjAtIndex(gobj, 4);
            h->u.lapcount.jobjs[2] = GObj_GetJObjAtIndex(gobj, 6);
            h->u.lapcount.var_shift_jobj = 0;
            HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 1), 0x10);
        }
    }
    if (w->screen_split == 1) {
        if (!h->u.lapcount.visible[4]) HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 7), 0x10);
        if (!h->u.lapcount.visible[3]) HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 6), 0x10);
        if (!h->u.lapcount.visible[2]) HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 5), 0x10);
        if (!h->u.lapcount.visible[1]) HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 4), 0x10);
        if (!h->u.lapcount.visible[0]) HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 3), 0x10);
    } else {
        if (!h->u.lapcount.visible[4]) HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 6), 0x10);
        if (!h->u.lapcount.visible[3]) HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 5), 0x10);
        if (!h->u.lapcount.visible[2]) HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 4), 0x10);
        if (!h->u.lapcount.visible[1]) HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 3), 0x10);
        if (!h->u.lapcount.visible[0]) HSD_JObjSetFlagsAll(GObj_GetJObjAtIndex(gobj, 2), 0x10);
    }
    set->gobj[idx] = gobj;
}

void ifDestroyAllLapCount(void) {
    IfWork* w = ifGetWork();
    IfPlySceneSet3* s = &w->lapcount;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (s->gobj[i] != NULL) {
            ifDestroyGObj(s->gobj[i]);
            s->gobj[i] = NULL;
        }
    }
}
