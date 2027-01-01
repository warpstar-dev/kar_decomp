#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void fn_mnStartResultBoard2Intro(void) {
    HSD_GObj* gobj = mnGetGlobal()->result.board2.gobj[0];
    if (gobj != NULL) {
        MnResultBoard2Panel* o = gobj->user_data;
        o->timer = 6;
    }
}

void mnSetResultBoard2Time(s8 i, s8 min, s8 sec, s8 csec, s8 count, s8 show) {
    HSD_GObj* gobj = mnGetGlobal()->result.board2.gobj[0];
    if (gobj != NULL) {
        MnResultBoard2Panel* o = gobj->user_data;
        o->kind = 0;
        o->e[i].min = min;
        o->e[i].sec = sec;
        o->e[i].csec = csec;
        o->e[i].count = count;
        o->e[i].show = show;
    }
}

void mnSetResultBoard2Dist(s8 i, f32 dist, s8 count, s8 show) {
    HSD_GObj* gobj = mnGetGlobal()->result.board2.gobj[0];
    if (gobj != NULL) {
        MnResultBoard2Panel* o = gobj->user_data;
        o->kind = 1;
        o->e[i].dist = dist;
        o->e[i].count = count;
        o->e[i].show = show;
    }
}

void mnSetResultBoard2Retired(s8 i) {
    HSD_GObj* gobj = mnGetGlobal()->result.board2.gobj[0];
    if (gobj != NULL) {
        MnResultBoard2Panel* o = gobj->user_data;
        o->e[i].retired = 1;
    }
}

void mnSetResultBoard2Color(s8 i, s8 n) {
    HSD_GObj* gobj = mnGetGlobal()->result.board2.gobj[0];
    if (gobj != NULL) {
        MnResultBoard2Panel* o = gobj->user_data;
        o->e[i].var_color = n;
        JObj_SetFrameAndRate(o->e[i].jobj[1], n, 0.0f);
    }
}

void fn_mnReopenResultBoard2(s8 i) {
    HSD_GObj* gobj = mnGetGlobal()->result.board2.gobj[0];
    if (gobj != NULL) {
        MnResultBoard2Panel* o = gobj->user_data;
        switch (o->e[i].retired) {
        case 0:
            o->e[i].state = 2;
            o->e[i].timer = 0x2D;
            HSD_JObjReqAnim(o->e[i].jobj[0], 0.0f);
            HSD_AObjSetRate(o->e[i].jobj[0]->aobj, 1.0f);
            HSD_JObjAnim(o->e[i].jobj[0]);
            mnOpenResultRank2(i);
            mnHideResultSiconbig2(i);
            mnHideResultKicon2Board(i);
            mnDestroyResultBoard2Text(i);
            mnDestroySisSlotText(i);
            HSD_JObjSetFlagsAll(o->e[i].jobj[4], 0x10);
            break;
        case 1:
            mnCreateResultRetire2(i);
            break;
        }
    }
}

static inline void updPos(HSD_GObj* gobj) {
    MnResultBoard2Panel* o = gobj->user_data;
    s32 j;
    for (j = 0; j < 2; j++) {
        JObj_GetWorldPosition(o->e[j].jobj[2], NULL, &o->e[j].pos[1]);
        JObj_GetWorldPosition(o->e[j].jobj[3], NULL, &o->e[j].pos[2]);
        JObj_GetWorldPosition(o->e[j].jobj[5], NULL, &o->e[j].pos[3]);
        JObj_GetWorldPosition(o->e[j].jobj[0], NULL, &o->e[j].pos[0]);
    }
}

void mnSkipResultBoard2Intro(s8 i) {
    HSD_GObj* gobj = mnGetGlobal()->result.board2.gobj[0];
    if (gobj != NULL) {
        MnResultBoard2Panel* o = gobj->user_data;
        switch (o->e[i].retired) {
        case 1:
            if (o->e[i].state == 1) {
                o->e[i].timer = 0;
                o->e[i].state = 0;
                mnCreateResultRetire2(i);
            }
            mnSkipResultRetire2Intro(i);
            break;
        case 0:
            o->e[i].timer = 0;
            o->e[i].state = 0;
            HSD_JObjReqAnim(o->e[i].jobj[0], 60.0f);
            HSD_AObjSetRate(o->e[i].jobj[0]->aobj, 0.0f);
            HSD_JObjAnim(o->e[i].jobj[0]);
            mnSkipResultRank2Intro(i);
            updPos(gobj);
            mnShowResultSiconbig2(i);
            mnShowResultKicon2Board(i);
            if (o->kind == 0) {
                mnCreateResultBoard2TimeText(i, &o->e[i].pos[0], o->e[i].min, o->e[i].sec, o->e[i].csec, o->e[i].show);
            } else {
                mnCreateResultBoard2DistText(i, &o->e[i].pos[0], o->e[i].dist, o->e[i].show);
            }
            if (o->e[i].count > 0) {
                mnCreateResultBoard2CountText(i, &o->e[i].pos[0], o->e[i].count);
                HSD_JObjClearFlagsAll(o->e[i].jobj[4], 0x10);
            }
            break;
        }
    }
}

void fn_mnCloseResultBoard2(s8 i) {
    HSD_GObj* gobj = mnGetGlobal()->result.board2.gobj[0];
    if (gobj != NULL) {
        MnResultBoard2Panel* o = gobj->user_data;
        switch (o->e[i].retired) {
        case 0:
            o->e[i].state = 3;
            o->e[i].timer = 0xA;
            HSD_JObjReqAnim(o->e[i].jobj[0], 60.0f);
            HSD_AObjSetRate(o->e[i].jobj[0]->aobj, 1.0f);
            HSD_JObjAnim(o->e[i].jobj[0]);
            mnCloseResultRank2(i);
            mnDestroyResultBoard2Text(i);
            mnDestroySisSlotText(i);
            HSD_JObjSetFlagsAll(o->e[i].jobj[4], 0x10);
            break;
        case 1:
            mnDestroyResultRetire2(i);
            break;
        }
    }
}

void mnGetResultBoard2SiconbigPos(s8 i, Vec3* out) {
    HSD_GObj* gobj = mnGetGlobal()->result.board2.gobj[0];
    if (gobj != NULL) {
        MnResultBoard2Panel* o = gobj->user_data;
        *out = o->e[i].pos[1];
    }
}

void mnGetResultBoard2KiconPos(s8 i, Vec3* out) {
    HSD_GObj* gobj = mnGetGlobal()->result.board2.gobj[0];
    if (gobj != NULL) {
        MnResultBoard2Panel* o = gobj->user_data;
        *out = o->e[i].pos[2];
    }
}

void mnGetResultBoard2PlynumPos(s8 i, Vec3* out) {
    HSD_GObj* gobj = mnGetGlobal()->result.board2.gobj[0];
    if (gobj != NULL) {
        MnResultBoard2Panel* o = gobj->user_data;
        *out = o->e[i].pos[3];
    }
}

static inline void start(s8 i) {
    HSD_GObj* gobj = mnGetGlobal()->result.board2.gobj[0];
    if (gobj != NULL) {
        MnResultBoard2Panel* o = gobj->user_data;
        switch (o->e[i].retired) {
        case 0:
            o->e[i].state = 1;
            o->e[i].timer = 0x50;
            HSD_JObjReqAnim(o->e[i].jobj[0], 0.0f);
            HSD_AObjSetRate(o->e[i].jobj[0]->aobj, 1.0f);
            HSD_JObjAnim(o->e[i].jobj[0]);
            mnOpenResultRank2(i);
            mnHideResultSiconbig2(i);
            mnHideResultKicon2Board(i);
            mnDestroyResultBoard2Text(i);
            mnDestroySisSlotText(i);
            HSD_JObjSetFlagsAll(o->e[i].jobj[4], 0x10);
            break;
        case 1:
            o->e[i].state = 1;
            o->e[i].timer = 0x11;
            break;
        }
    }
}

static void mnResultBoard2Think(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnResultBoard2Panel* o;
    s32 i;

    o = gobj->user_data;
    jobj = gobj->hsd_obj;

    if (o->timer > 0) {
        o->timer--;
        if (o->timer == 5) {
            start(0);
        } else if (o->timer <= 0) {
            start(1);
        }
    }
    HSD_JObjAnimAll(jobj);
    updPos(gobj);
    i = 0;
    do {
        switch (o->e[i].retired) {
        case 0:
            switch (o->e[i].state) {
            case 0:
                break;
            case 1:
                o->e[i].timer--;
                if (o->e[i].timer <= 0) {
                    o->e[i].state = 0;
                } else if (o->e[i].timer == 30) {
                    mnShowResultSiconbig2(i);
                } else if (o->e[i].timer == 20) {
                    HSD_AObjSetRate(o->e[i].jobj[0]->aobj, 0.0f);
                    mnShowResultKicon2Board(i);
                } else if (o->e[i].timer == 35) {
                    if (o->kind == 0) {
                        mnCreateResultBoard2TimeText(i, &o->e[i].pos[0], o->e[i].min, o->e[i].sec, o->e[i].csec, o->e[i].show);
                    } else {
                        mnCreateResultBoard2DistText(i, &o->e[i].pos[0], o->e[i].dist, o->e[i].show);
                    }
                } else if (o->e[i].timer == 10) {
                    if (o->e[i].count > 0) {
                        mnCreateResultBoard2CountText(i, &o->e[i].pos[0], o->e[i].count);
                        HSD_JObjClearFlagsAll(o->e[i].jobj[4], 0x10);
                    }
                }
                break;
            case 2:
                o->e[i].timer--;
                if (o->e[i].timer <= 0) {
                    o->e[i].state = 0;
                    if (o->kind == 0) {
                        mnCreateResultBoard2TimeText(i, &o->e[i].pos[0], o->e[i].min, o->e[i].sec, o->e[i].csec, o->e[i].show);
                    } else {
                        mnCreateResultBoard2DistText(i, &o->e[i].pos[0], o->e[i].dist, o->e[i].show);
                    }
                    mnShowResultSiconbig2(i);
                    HSD_AObjSetRate(o->e[i].jobj[0]->aobj, 0.0f);
                    mnShowResultKicon2Board(i);
                    if (o->e[i].count > 0) {
                        mnCreateResultBoard2CountText(i, &o->e[i].pos[0], o->e[i].count);
                        HSD_JObjClearFlagsAll(o->e[i].jobj[4], 0x10);
                    }
                }
                break;
            case 3:
                o->e[i].timer--;
                if (o->e[i].timer <= 0) {
                    o->e[i].state = 0;
                    HSD_AObjSetRate(o->e[i].jobj[0]->aobj, 0.0f);
                    mnHideResultSiconbig2(i);
                    mnHideResultKicon2Board(i);
                }
                break;
            }
            break;
        case 1:
            switch (o->e[i].state) {
            case 0:
                break;
            case 2:
                break;
            case 1:
                o->e[i].timer--;
                if (o->e[i].timer <= 0) {
                    o->e[i].state = 0;
                    mnCreateResultRetire2(i);
                }
                break;
            }
            break;
        }
        i++;
    } while (i < 2);
}

void mnLoadResultBoard2SceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResult2Archive(), &d->result.board2, "ScMenResultBoard2_scene_models", 0);
}

void mnCreateResultBoard2(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateGObj((*d->result.board2.scene_models)->joint, 2, 0);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultBoard2Panel* o;
    HSD_GObj_SetupProc(gobj, mnResultBoard2Think, 1);
    mnAddAnim(jobj, *d->result.board2.scene_models, 0.0f, 0.0f);
    o = mnAddElementData(gobj, 0x73);
    o->e[0].timer = 0;
    o->e[0].retired = 0;
    o->e[0].show = 0;
    o->e[1].timer = 0;
    o->e[1].retired = 0;
    o->e[1].show = 0;
    o->timer = 0;
    o->e[0].jobj[0] = GObj_GetJObjAtIndex(gobj, 1);
    o->e[0].jobj[1] = GObj_GetJObjAtIndex(gobj, 3);
    o->e[0].jobj[2] = GObj_GetJObjAtIndex(gobj, 7);
    o->e[0].jobj[3] = GObj_GetJObjAtIndex(gobj, 5);
    o->e[0].jobj[4] = GObj_GetJObjAtIndex(gobj, 8);
    o->e[0].jobj[5] = GObj_GetJObjAtIndex(gobj, 6);
    o->e[1].jobj[0] = GObj_GetJObjAtIndex(gobj, 9);
    o->e[1].jobj[1] = GObj_GetJObjAtIndex(gobj, 0xB);
    o->e[1].jobj[2] = GObj_GetJObjAtIndex(gobj, 0xF);
    o->e[1].jobj[3] = GObj_GetJObjAtIndex(gobj, 0xD);
    o->e[1].jobj[4] = GObj_GetJObjAtIndex(gobj, 0x10);
    o->e[1].jobj[5] = GObj_GetJObjAtIndex(gobj, 0xE);
    d->result.board2.gobj[0] = gobj;
    updPos(gobj);
}

void mnDestroyResultBoard2(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.board2.gobj[0] != NULL) {
        HSD_GObjFree(d->result.board2.gobj[0]);
        d->result.board2.gobj[0] = NULL;
    }
}
