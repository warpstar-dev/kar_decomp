#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnglobal.h"
#include "game/lbairride.h"
#include "game/mnpanel.h"
#include "game/mnmenu.h"
#include "game/mnlib.h"
#include "game/lbarchive.h"

static inline void updatePos(HSD_GObj* gobj) {
    MnSelplyBoardPanel* u = gobj->user_data;
    s32 i;
    for (i = 0; i < 4; i++) {
        JObj_GetWorldPosition(u->e[i].jobj[3], NULL, &u->e[i].pos[0]);
        JObj_GetWorldPosition(u->e[i].jobj[4], NULL, &u->e[i].pos[1]);
    }
}

void mnSetSelplyBoardMode(s8 mode) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selply.board.gobj[0];
    if (gobj != NULL) {
        MnSelplyBoardPanel* u = gobj->user_data;
        s32 i;
        f32 y;
        u->mode = mode;
        for (i = 0; i < 4; i++) {
            if (u->mode == 1) {
                if (i & 1) {
                    y = (-10.4f);
                } else {
                    y = 13.9f;
                }
            } else {
                if (i & 1) {
                    y = (-10.1f);
                } else {
                    y = 13.1f;
                }
            }
            HSD_JObjSetTranslateY(u->e[i].jobj[0], y);
        }
        updatePos(gobj);
    }
}

void mnSetSelplyBoardCursors(s8 i, s8* src) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selply.board.gobj[0];
    if (gobj != NULL) {
        MnSelplyBoardPanel* u = gobj->user_data;
        s32 j;
        for (j = 0; j < 4; j++) {
            u->e[i].cursors[j] = src[j];
        }
        u->e[i].cur = 0;
        u->e[i].timer = 0x2D;
        for (j = 0; j < 4; j++) {
            if (u->e[i].cursors[j] != -1) {
                if (j == u->e[i].cur) {
                    mnShowSelplyCursor0(u->e[i].cursors[j]);
                } else {
                    mnHideSelplyCursor0(u->e[i].cursors[j]);
                }
            }
        }
    }
}

s32 mnSelplyBoardFrameTable[] = { 0, 10, 50, 20, 36, 40 };

void mnSetSelplyBoardKind(s8 i, s8 pkind, s8 color) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selply.board.gobj[0];
    if (gobj != NULL) {
        MnSelplyBoardPanel* u = gobj->user_data;
        s32 v;
        u->e[i].pkind = pkind;
        u->e[i].color = color;
        u->e[i].var_pkind_timer = 0;
        v = mnSelplyBoardFrameTable[pkind];
        if (pkind == 0 || pkind == 1 || pkind == 2) {
            v += color;
        }
        JObj_SetFrameAndRate(u->e[i].jobj[0], v, 0.0f);
    }
}

void mnGetSelplyBoardCpuLevelPos(s8 i, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selply.board.gobj[0];
    if (gobj != NULL) {
        MnSelplyBoardPanel* u = gobj->user_data;
        *out = u->e[i].pos[0];
    }
}

void mnGetSelplyBoardHandicapPos(s8 i, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selply.board.gobj[0];
    if (gobj != NULL) {
        MnSelplyBoardPanel* u = gobj->user_data;
        *out = u->e[i].pos[1];
    }
}

void fn_mnHideSelplyBoardHandicap(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selply.board.gobj[0];
    if (gobj != NULL) {
        MnSelplyBoardPanel* u = gobj->user_data;
        s32 i;
        for (i = 0; i < 4; i++) {
            HSD_JObjSetFlagsAll(u->e[i].jobj[4], 0x10);
        }
    }
}

static void mnCycleSelplyBoardCursor(MnSelplyBoardPanel* u, s8 i) {
    s8 cur;
    s8 sel;
    s8 k;
    s8 v;
    s32 j;

    if (u->e[i].timer > 0) {
        cur = u->e[i].cur;
        sel = cur;
        if (mnGetSelplyCursor0Panel(u->e[i].cursors[cur]) != i) {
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
                if (v != -1 && mnGetSelplyCursor0Panel(v) == i) {
                    break;
                }
            }
            u->e[i].cur = sel;
            u->e[i].timer = 0x2D;
            for (j = 0; j < 4; j++) {
                if (u->e[i].cursors[j] != -1 && mnGetSelplyCursor0Panel(u->e[i].cursors[j]) == i) {
                    if (j == u->e[i].cur) {
                        mnShowSelplyCursor0(u->e[i].cursors[j]);
                    } else {
                        mnHideSelplyCursor0(u->e[i].cursors[j]);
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
                if (v != -1 && mnGetSelplyCursor0Panel(v) == i) {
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
            } while (mnGetSelplyCursor0Panel(u->e[i].cursors[k]) != i);
            mnGXLinkSelplyCursor0After(u->e[i].cursors[cur], u->e[i].cursors[k]);
            u->e[i].cur = sel;
            u->e[i].timer = 0x2D;
            for (j = 0; j < 4; j++) {
                if (u->e[i].cursors[j] != -1 && mnGetSelplyCursor0Panel(u->e[i].cursors[j]) == i) {
                    if (j == u->e[i].cur) {
                        mnShowSelplyCursor0(u->e[i].cursors[j]);
                    } else {
                        mnHideSelplyCursor0(u->e[i].cursors[j]);
                    }
                }
            }
        }
    }
}

static void mnSelplyBoardThink(HSD_GObj* gobj) {
    HSD_JObj* jobj;
    s32 i;
    MnSelplyBoardPanel* u;
    u = gobj->user_data;
    jobj = gobj->hsd_obj;

    updatePos(gobj);
    HSD_JObjAnimAll(jobj);
    for (i = 0; i < 4; i++) {
        mnCycleSelplyBoardCursor(u, i);
    }
}

void mnLoadSelplyBoardSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &d->selply.board, "ScMenSelplyBoard_scene_models", 0);
}

void mnCreateSelplyBoard(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateElementGObj((*d->selply.board.scene_models)->joint);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnSelplyBoardPanel* u;

    HSD_GObj_SetupProc(gobj, mnSelplyBoardThink, 1);
    mnAddAnim(jobj, *d->selply.board.scene_models, 0.0f, 0.0f);
    u = mnAddElementData(gobj, 0x42);
    u->e[0].jobj[0] = GObj_GetJObjAtIndex(gobj, 1);
    u->e[1].jobj[0] = GObj_GetJObjAtIndex(gobj, 7);
    u->e[2].jobj[0] = GObj_GetJObjAtIndex(gobj, 13);
    u->e[3].jobj[0] = GObj_GetJObjAtIndex(gobj, 19);
    u->e[0].jobj[1] = GObj_GetJObjAtIndex(gobj, 2);
    u->e[1].jobj[1] = GObj_GetJObjAtIndex(gobj, 8);
    u->e[2].jobj[1] = GObj_GetJObjAtIndex(gobj, 14);
    u->e[3].jobj[1] = GObj_GetJObjAtIndex(gobj, 20);
    u->e[0].jobj[2] = GObj_GetJObjAtIndex(gobj, 5);
    u->e[1].jobj[2] = GObj_GetJObjAtIndex(gobj, 11);
    u->e[2].jobj[2] = GObj_GetJObjAtIndex(gobj, 17);
    u->e[3].jobj[2] = GObj_GetJObjAtIndex(gobj, 23);
    u->e[0].jobj[3] = GObj_GetJObjAtIndex(gobj, 4);
    u->e[1].jobj[3] = GObj_GetJObjAtIndex(gobj, 10);
    u->e[2].jobj[3] = GObj_GetJObjAtIndex(gobj, 16);
    u->e[3].jobj[3] = GObj_GetJObjAtIndex(gobj, 22);
    u->e[0].jobj[4] = GObj_GetJObjAtIndex(gobj, 6);
    u->e[1].jobj[4] = GObj_GetJObjAtIndex(gobj, 12);
    u->e[2].jobj[4] = GObj_GetJObjAtIndex(gobj, 18);
    u->e[3].jobj[4] = GObj_GetJObjAtIndex(gobj, 24);
    {
        s32 i;
        for (i = 0; i < 4; i++) {
            u->e[i].pkind = 0;
            u->e[i].color = 0;
            u->e[i].var_pkind_timer = 0;
            u->e[i].cursors[0] = -1;
            u->e[i].cursors[1] = -1;
            u->e[i].cursors[2] = -1;
            u->e[i].cursors[3] = -1;
            u->e[i].cur = 0;
            u->e[i].timer = 0;
        }
    }
    updatePos(gobj);
    d->selply.board.gobj[0] = gobj;
}

void mnDestroySelplyBoard(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selply.board.gobj[0] != NULL) {
        HSD_GObjFree(d->selply.board.gobj[0]);
        d->selply.board.gobj[0] = NULL;
    }
}
