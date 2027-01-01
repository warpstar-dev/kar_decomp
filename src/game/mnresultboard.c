#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/aobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/mnlib.h"
#include "game/lbairride.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/lbarchive.h"
#include "game/mnmenu.h"

void mnSetResultBoardTime(s8 min, s8 sec, s8 csec, s8 count, s8 show) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.board.gobj[0];
    if (gobj != NULL) {
        MnResultBoardPanel* u = gobj->user_data;
        u->kind = 0;
        u->min = min;
        u->sec = sec;
        u->csec = csec;
        u->count = count;
        u->show = show;
    }
}

void mnSetResultBoardDist(s8 count, s8 show, f32 dist) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.board.gobj[0];
    if (gobj != NULL) {
        MnResultBoardPanel* u = gobj->user_data;
        u->kind = 1;
        u->dist = dist;
        u->count = count;
        u->show = show;
    }
}

void mnSetResultBoardRetired(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.board.gobj[0];
    if (gobj != NULL) {
        ((MnResultBoardPanel*)gobj->user_data)->retired = 1;
    }
}

void mnSetResultBoardColor(s8 color) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.board.gobj[0];
    if (gobj != NULL) {
        MnResultBoardPanel* u = gobj->user_data;
        u->color = color;
        JObj_SetFrameAndRateMOBJ(u->color_jobj, color, 0.0f);
    }
}

void fn_mnStartResultBoardIntro(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.board.gobj[0];
    if (gobj != NULL) {
        MnResultBoardPanel* u = gobj->user_data;
        HSD_JObj* jobj = gobj->hsd_obj;
        if (u->retired != 0) {
            mnCreateResultRetire();
            return;
        }
        u->state = 1;
        u->timer = 0x50;
        JObj_AddAnimSetFrameAndRate(jobj, 0, *d->result.board.scene_models, 0.0f, 0.0f);
        HSD_AObjSetRate(u->record_jobj->aobj, 1.0f);
        JObj_SetFrameAndRateMOBJ(u->color_jobj, u->color, 0.0f);
        mnOpenResultRank();
        mnHideResultSiconbig();
        mnHideResultKiconBoard();
        mnDestroySisFirstText();
        HSD_JObjSetFlagsAll(u->count_jobj, 0x10);
        mnDestroySisSecondText();
    }
}

void fn_mnReopenResultBoard(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.board.gobj[0];
    if (gobj != NULL) {
        MnResultBoardPanel* u = gobj->user_data;
        HSD_JObj* jobj = gobj->hsd_obj;
        if (u->retired != 0) {
            mnCreateResultRetire();
            return;
        }
        u->state = 2;
        u->timer = 0x32;
        JObj_AddAnimSetFrameAndRate(jobj, 0, *d->result.board.scene_models, 0.0f, 0.0f);
        HSD_AObjSetRate(u->record_jobj->aobj, 1.0f);
        JObj_SetFrameAndRateMOBJ(u->color_jobj, u->color, 0.0f);
        mnOpenResultRank();
        mnHideResultSiconbig();
        mnHideResultKiconBoard();
        mnDestroySisFirstText();
        HSD_JObjSetFlagsAll(u->count_jobj, 0x10);
        mnDestroySisSecondText();
    }
}

static inline void updatePos(HSD_GObj* gobj)
{
    MnResultBoardPanel* u = gobj->user_data;
    JObj_GetWorldPosition(u->siconbig_jobj, NULL, &u->pos[1]);
    JObj_GetWorldPosition(u->kicon_jobj, NULL, &u->pos[2]);
    JObj_GetWorldPosition(u->plynum_jobj, NULL, &u->pos[3]);
    JObj_GetWorldPosition(u->record_jobj, NULL, &u->pos[0]);
}

void mnSkipResultBoardIntro(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.board.gobj[0];
    if (gobj != NULL) {
        MnResultBoardPanel* u = gobj->user_data;
        if (u->retired != 0) {
            mnSkipResultRetireIntro();
            return;
        }
        u->timer = 0;
        u->state = 0;
        HSD_JObjReqAnim(u->record_jobj, HSD_AObjGetEndFrame(u->record_jobj->aobj));
        HSD_AObjSetRate(u->record_jobj->aobj, 0.0f);
        HSD_JObjAnim(u->record_jobj);
        mnSkipResultRankIntro();
        updatePos(gobj);
        mnShowResultSiconbig();
        mnShowResultKiconBoard();
        if (u->kind == 0) {
            mnCreateResultBoardTimeText(&u->pos[0], u->min, u->sec, u->csec, u->show);
        } else {
            mnCreateResultBoardDistText(&u->pos[0], u->dist, u->show);
        }
        if (u->count > 0) {
            mnCreateResultBoardCountText(&u->pos[0], u->count);
            HSD_JObjClearFlagsAll(u->count_jobj, 0x10);
        }
    }
}

void fn_mnCloseResultBoard(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.board.gobj[0];
    if (gobj != NULL) {
        MnResultBoardPanel* u = gobj->user_data;
        HSD_JObj* jobj = gobj->hsd_obj;
        if (u->retired != 0) {
            mnDestroyResultRetire();
            return;
        }
        JObj_AddAnimSetFrameAndRate(jobj, 1, *d->result.board.scene_models, 0.0f, 0.0f);
        HSD_AObjSetRate(u->record_jobj->aobj, 1.0f);
        JObj_SetFrameAndRateMOBJ(u->color_jobj, u->color, 0.0f);
        mnCloseResultRank();
        mnDestroySisFirstText();
        HSD_JObjSetFlagsAll(u->count_jobj, 0x10);
        mnDestroySisSecondText();
    }
}

void mnGetResultBoardSiconbigPos(Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.board.gobj[0];
    if (gobj != NULL) {
        *out = ((MnResultBoardPanel*)gobj->user_data)->pos[1];
    }
}

void mnGetResultBoardKiconPos(Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.board.gobj[0];
    if (gobj != NULL) {
        *out = ((MnResultBoardPanel*)gobj->user_data)->pos[2];
    }
}

void mnGetResultBoardPlynumPos(Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->result.board.gobj[0];
    if (gobj != NULL) {
        *out = ((MnResultBoardPanel*)gobj->user_data)->pos[3];
    }
}

static void mnResultBoardThink(HSD_GObj* gobj) {
    MnResultBoardPanel* u = gobj->user_data;
    HSD_JObjAnimAll(gobj->hsd_obj);
    updatePos(gobj);
    switch (u->state) {
    case 0:
        break;
    case 1:
        u->timer--;
        if (u->timer <= 0) {
            u->state = 0;
        } else if (u->timer == 30) {
            mnShowResultSiconbig();
        } else if (u->timer == 20) {
            HSD_AObjSetRate(u->record_jobj->aobj, 0.0f);
            mnShowResultKiconBoard();
        } else if (u->timer == 35) {
            if (u->kind == 0) {
                mnCreateResultBoardTimeText(&u->pos[0], u->min, u->sec, u->csec, u->show);
            } else {
                mnCreateResultBoardDistText(&u->pos[0], u->dist, u->show);
            }
        } else if (u->timer == 10) {
            if (u->count > 0) {
                mnCreateResultBoardCountText(&u->pos[0], u->count);
                HSD_JObjClearFlagsAll(u->count_jobj, 0x10);
            }
        }
        break;
    case 2:
        u->timer--;
        if (u->timer <= 0) {
            u->state = 0;
            if (u->kind == 0) {
                mnCreateResultBoardTimeText(&u->pos[0], u->min, u->sec, u->csec, u->show);
            } else {
                mnCreateResultBoardDistText(&u->pos[0], u->dist, u->show);
            }
            mnShowResultSiconbig();
            HSD_AObjSetRate(u->record_jobj->aobj, 0.0f);
            mnShowResultKiconBoard();
        } else if (u->timer == 10) {
            if (u->count > 0) {
                mnCreateResultBoardCountText(&u->pos[0], u->count);
                HSD_JObjClearFlagsAll(u->count_jobj, 0x10);
            }
        }
        break;
    case 3:
        u->timer--;
        if (u->timer <= 0) {
            u->state = 0;
            HSD_AObjSetRate(u->record_jobj->aobj, 0.0f);
            mnHideResultSiconbig();
            mnHideResultKiconBoard();
        }
        break;
    }
}

void mnLoadResultBoardSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultArchive(), &d->result.board, "ScMenResultBoard_scene_models", 0);
}

void mnCreateResultBoard(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultBoardPanel* u;
    gobj = mnCreateGObj((*d->result.board.scene_models)->joint, 2, 0);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnResultBoardThink, 1);
    mnAddAnim(jobj, *d->result.board.scene_models, 0.0f, 0.0f);
    u = mnAddElementData(gobj, 0x68);
    u->timer = 0;
    u->retired = 0;
    u->show = 0;
    u->record_jobj = GObj_GetJObjAtIndex(gobj, 1);
    u->color_jobj = GObj_GetJObjAtIndex(gobj, 3);
    u->count_jobj = GObj_GetJObjAtIndex(gobj, 8);
    u->siconbig_jobj = GObj_GetJObjAtIndex(gobj, 7);
    u->kicon_jobj = GObj_GetJObjAtIndex(gobj, 5);
    u->plynum_jobj = GObj_GetJObjAtIndex(gobj, 6);
    d->result.board.gobj[0] = gobj;
    updatePos(gobj);
}

void mnDestroyResultBoard(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->result.board.gobj[0] != NULL) {
        HSD_GObjFree(d->result.board.gobj[0]);
        d->result.board.gobj[0] = NULL;
    }
}
