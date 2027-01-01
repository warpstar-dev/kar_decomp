#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"

void mnSetSelplyBoardCtCursors(s8 idx, s8* src) {
    HSD_GObj* g = mnGetGlobal()->selplyct.board.gobj[0];
    if (g != NULL) {
        MnSelplyCtBoardPanel* d = g->user_data;
        MnSelplyBoardEntry* e;
        s32 i;
        e = &d->e[idx];
        e->cursors[0] = src[0];
        e->cursors[1] = src[1];
        e->cursors[2] = src[2];
        e->cursors[3] = src[3];
        e->cur = 0;
        e->timer = 0x2D;
        for (i = 0; i < 4; i++) {
            if (d->e[idx].cursors[i] != -1) {
                if (i == e->cur) {
                    mnShowSelplyCursor0Ct(d->e[idx].cursors[i]);
                } else {
                    mnHideSelplyCursor0Ct(d->e[idx].cursors[i]);
                }
            }
        }
    }
}

s32 mnSelplyBoardCtFrameTable[] = { 0, 10, 50, 20, 36, 37 };

void mnSetSelplyBoardCtKind(s8 idx, s8 pkind, s8 color) {
    HSD_GObj* g = mnGetGlobal()->selplyct.board.gobj[0];
    if (g != NULL) {
        MnSelplyCtBoardPanel* base = g->user_data;
        s32 v;
        base->e[idx].pkind = pkind;
        base->e[idx].color = color;
        base->e[idx].var_pkind_timer = 0;
        v = mnSelplyBoardCtFrameTable[pkind];
        if ((u8)pkind <= 1 || pkind == 2) {
            v += color;
        }
        JObj_SetFrameAndRate(base->e[idx].jobj[0], v, 0.0f);
    }
}

void fn_mnGetSelplyBoardCtCpuLevelPos(s8 idx, Vec3* out) {
    HSD_GObj* g = mnGetGlobal()->selplyct.board.gobj[0];
    if (g != NULL) {
        MnSelplyCtBoardPanel* base = g->user_data;
        *out = base->e[idx].pos[0];
    }
}

void mnGetSelplyBoardCtHandicapPos(s8 idx, Vec3* out) {
    HSD_GObj* g = mnGetGlobal()->selplyct.board.gobj[0];
    if (g != NULL) {
        MnSelplyCtBoardPanel* base = g->user_data;
        *out = base->e[idx].pos[1];
    }
}

void fn_mnHideSelplyBoardCtHandicap(void) {
    HSD_GObj* g = mnGetGlobal()->selplyct.board.gobj[0];
    if (g != NULL) {
        MnSelplyCtBoardPanel* p = g->user_data;
        s32 i;
        for (i = 0; i < 4; i++) {
            HSD_JObjSetFlagsAll(p->e[i].jobj[4], 0x10);
        }
    }
}

static void mnCycleSelplyBoardCtCursor(MnSelplyCtBoardPanel* u, s8 i) {
    s8 cur;
    s8 sel;
    s8 k;
    s8 v;
    s32 j;

    if (u->e[i].timer > 0) {
        cur = u->e[i].cur;
        sel = cur;
        if (mnGetSelplyCursor0CtPanel(u->e[i].cursors[cur]) != i) {
            u->e[i].timer = 0;
            while (1) {
                sel++;
                if (sel > 3) {
                    sel = 0;
                }
                v = u->e[i].cursors[sel];
                if (sel == u->e[i].cur) {
                    return;
                }
                if (v != -1 && mnGetSelplyCursor0CtPanel(v) == i) {
                    break;
                }
            }
            u->e[i].cur = sel;
            u->e[i].timer = 0x2D;
            for (j = 0; j < 4; j++) {
                if (u->e[i].cursors[j] != -1 && mnGetSelplyCursor0CtPanel(u->e[i].cursors[j]) == i) {
                    if (j == u->e[i].cur) {
                        mnShowSelplyCursor0Ct(u->e[i].cursors[j]);
                    } else {
                        mnHideSelplyCursor0Ct(u->e[i].cursors[j]);
                    }
                }
            }
        } else if (--u->e[i].timer <= 0) {
            while (1) {
                sel++;
                if (sel > 3) {
                    sel = 0;
                }
                v = u->e[i].cursors[sel];
                if (sel == u->e[i].cur) {
                    return;
                }
                if (v != -1 && mnGetSelplyCursor0CtPanel(v) == i) {
                    break;
                }
            }
            k = cur;
            do {
                do {
                    k--;
                    if (k < 0) {
                        k = 3;
                    }
                    if (k == cur) {
                        return;
                    }
                } while (u->e[i].cursors[k] == -1);
            } while (mnGetSelplyCursor0CtPanel(u->e[i].cursors[k]) != i);
            mnGXLinkSelplyCursor0CtAfter(u->e[i].cursors[cur], u->e[i].cursors[k]);
            u->e[i].cur = sel;
            u->e[i].timer = 0x2D;
            for (j = 0; j < 4; j++) {
                if (u->e[i].cursors[j] != -1 && mnGetSelplyCursor0CtPanel(u->e[i].cursors[j]) == i) {
                    if (j == u->e[i].cur) {
                        mnShowSelplyCursor0Ct(u->e[i].cursors[j]);
                    } else {
                        mnHideSelplyCursor0Ct(u->e[i].cursors[j]);
                    }
                }
            }
        }
    }
}

static inline void updatePos(HSD_GObj* gobj) {
    MnSelplyCtBoardPanel* p;
    s32 i;
    p = gobj->user_data;
    for (i = 0; i < 4; i++) {
        JObj_GetWorldPosition(p->e[i].jobj[3], NULL, &p->e[i].pos[0]);
        JObj_GetWorldPosition(p->e[i].jobj[4], NULL, &p->e[i].pos[1]);
    }
}

void mnSelplyBoardCtThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    MnSelplyCtBoardPanel* d;
    s32 i;

    d = gobj->user_data;
    jobj = gobj->hsd_obj;
    updatePos(gobj);
    HSD_JObjAnimAll(jobj);
    for (i = 0; i < 4; i++) {
        if (d->e[i].pkind == 3) {
            if (d->e[i].var_pkind_timer > 0) {
                d->e[i].var_pkind_timer--;
                if (d->e[i].var_pkind_timer <= 0) {
                    JObj_SetFrameAndRate(d->e[i].jobj[0], 0x24, 0.0f);
                    d->e[i].pkind = 4;
                }
            }
        }
        mnCycleSelplyBoardCtCursor(d, i);
    }
}

void mnLoadSelplyBoardCtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.board, "ScMenSelplyBoardCt_scene_models", 0);
}

void mnLoadSelplyBoard2CtSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyCtArchive(), &d->selplyct.board, "ScMenSelplyBoard2Ct_scene_models", 0);
}

void mnCreateSelplyBoardCt(void) {
    MnGlobal* data = mnGetGlobal();
    HSD_GObj* g = mnCreateElementGObj((*data->selplyct.board.scene_models)->joint);
    HSD_JObj* jobj = g->hsd_obj;
    MnSelplyCtBoardPanel* d;
    MnSelplyCtBoardPanel* p;
    s32 i;

    HSD_GObj_SetupProc(g, mnSelplyBoardCtThink, 1);
    mnAddAnim(jobj, *data->selplyct.board.scene_models, 0.0f, 0.0f);
    d = mnAddElementData(g, 0x56);
    d->e[0].jobj[0] = GObj_GetJObjAtIndex(g, 1);
    d->e[1].jobj[0] = GObj_GetJObjAtIndex(g, 8);
    d->e[2].jobj[0] = GObj_GetJObjAtIndex(g, 15);
    d->e[3].jobj[0] = GObj_GetJObjAtIndex(g, 22);
    d->e[0].jobj[1] = GObj_GetJObjAtIndex(g, 2);
    d->e[1].jobj[1] = GObj_GetJObjAtIndex(g, 9);
    d->e[2].jobj[1] = GObj_GetJObjAtIndex(g, 16);
    d->e[3].jobj[1] = GObj_GetJObjAtIndex(g, 23);
    d->e[0].jobj[2] = GObj_GetJObjAtIndex(g, 5);
    d->e[1].jobj[2] = GObj_GetJObjAtIndex(g, 12);
    d->e[2].jobj[2] = GObj_GetJObjAtIndex(g, 19);
    d->e[3].jobj[2] = GObj_GetJObjAtIndex(g, 26);
    d->e[0].jobj[3] = GObj_GetJObjAtIndex(g, 4);
    d->e[1].jobj[3] = GObj_GetJObjAtIndex(g, 11);
    d->e[2].jobj[3] = GObj_GetJObjAtIndex(g, 18);
    d->e[3].jobj[3] = GObj_GetJObjAtIndex(g, 25);
    d->e[0].jobj[4] = GObj_GetJObjAtIndex(g, 6);
    d->e[1].jobj[4] = GObj_GetJObjAtIndex(g, 13);
    d->e[2].jobj[4] = GObj_GetJObjAtIndex(g, 20);
    d->e[3].jobj[4] = GObj_GetJObjAtIndex(g, 27);
    for (i = 0; i < 4; i++) {
        d->e[i].pkind = 0;
        d->e[i].color = 0;
        d->e[i].var_pkind_timer = 0;
        d->e[i].cursors[0] = -1;
        d->e[i].cursors[1] = -1;
        d->e[i].cursors[2] = -1;
        d->e[i].cursors[3] = -1;
        d->e[i].cur = 0;
        d->e[i].timer = 0;
    }
    p = g->user_data;
    for (i = 0; i < 4; i++) {
        JObj_GetWorldPosition(p->e[i].jobj[3], NULL, &p->e[i].pos[0]);
        JObj_GetWorldPosition(p->e[i].jobj[4], NULL, &p->e[i].pos[1]);
    }
    data->selplyct.board.gobj[0] = g;
}

void mnCreateSelplyBoard2Ct(void) {
    MnGlobal* data = mnGetGlobal();
    HSD_GObj* g = mnCreateElementGObj((*data->selplyct.board.scene_models)->joint);
    HSD_JObj* jobj = g->hsd_obj;
    MnSelplyCtBoardPanel* d;
    MnSelplyCtBoardPanel* p;
    s32 i;

    HSD_GObj_SetupProc(g, mnSelplyBoardCtThink, 1);
    mnAddAnim(jobj, *data->selplyct.board.scene_models, 0.0f, 0.0f);
    d = mnAddElementData(g, 0x56);
    d->e[0].jobj[0] = GObj_GetJObjAtIndex(g, 1);
    d->e[1].jobj[0] = GObj_GetJObjAtIndex(g, 8);
    d->e[2].jobj[0] = GObj_GetJObjAtIndex(g, 15);
    d->e[3].jobj[0] = GObj_GetJObjAtIndex(g, 22);
    d->e[0].jobj[1] = GObj_GetJObjAtIndex(g, 2);
    d->e[1].jobj[1] = GObj_GetJObjAtIndex(g, 9);
    d->e[2].jobj[1] = GObj_GetJObjAtIndex(g, 16);
    d->e[3].jobj[1] = GObj_GetJObjAtIndex(g, 23);
    d->e[0].jobj[2] = GObj_GetJObjAtIndex(g, 5);
    d->e[1].jobj[2] = GObj_GetJObjAtIndex(g, 12);
    d->e[2].jobj[2] = GObj_GetJObjAtIndex(g, 19);
    d->e[3].jobj[2] = GObj_GetJObjAtIndex(g, 26);
    d->e[0].jobj[3] = GObj_GetJObjAtIndex(g, 4);
    d->e[1].jobj[3] = GObj_GetJObjAtIndex(g, 11);
    d->e[2].jobj[3] = GObj_GetJObjAtIndex(g, 18);
    d->e[3].jobj[3] = GObj_GetJObjAtIndex(g, 25);
    d->e[0].jobj[4] = GObj_GetJObjAtIndex(g, 6);
    d->e[1].jobj[4] = GObj_GetJObjAtIndex(g, 13);
    d->e[2].jobj[4] = GObj_GetJObjAtIndex(g, 20);
    d->e[3].jobj[4] = GObj_GetJObjAtIndex(g, 27);
    for (i = 0; i < 4; i++) {
        d->e[i].pkind = 0;
        d->e[i].color = 0;
        d->e[i].var_pkind_timer = 0;
        d->e[i].cursors[0] = -1;
        d->e[i].cursors[1] = -1;
        d->e[i].cursors[2] = -1;
        d->e[i].cursors[3] = -1;
        d->e[i].cur = 0;
        d->e[i].timer = 0;
    }
    p = g->user_data;
    for (i = 0; i < 4; i++) {
        JObj_GetWorldPosition(p->e[i].jobj[3], NULL, &p->e[i].pos[0]);
        JObj_GetWorldPosition(p->e[i].jobj[4], NULL, &p->e[i].pos[1]);
    }
    data->selplyct.board.gobj[0] = g;
}

void mnDestroySelplyBoardCt(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selplyct.board.gobj[0] != NULL) {
        HSD_GObjFree(d->selplyct.board.gobj[0]);
        d->selplyct.board.gobj[0] = NULL;
    }
}
