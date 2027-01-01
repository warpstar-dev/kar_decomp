#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnglobal.h"
#include "game/mnpanel.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"
#include "game/lbarchive.h"

void mnSetSelplyScorem2dVisible(s32 visible, s8 b, s8 c) {
    HSD_GObj* e = mnGetGlobal()->selplym2d.score.gobj[0];
    if (e != NULL) {
        ((MnSelplyM2dScorePanel*)e->user_data)->visible = visible;
        if (visible == 0) {
            mnHideElement(e);
            mnDestroySelply2dRuleText();
        } else {
            mnShowElement(e);
            mnCreateSelply2dRuleText(b, c);
        }
    }
}

void mnSelplyScorem2dThink(HSD_GObj* gobj) {
}

void mnLoadSelplyScorem2dSceneModels(void) {
    MnGlobal* g = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplym2dArchive(), &g->selplym2d.score, "ScMenSelplyScorem2d_scene_models", 0);
}

void mnCreateSelplyScorem2d(void) {
    MnGlobal* g = mnGetGlobal();
    HSD_GObj* e = mnCreateElementGObj((*g->selplym2d.score.scene_models)->joint);
    HSD_GObj_SetupProc(e, mnSelplyScorem2dThink, 1);
    mnAddElementData(e, 0x30);
    g->selplym2d.score.gobj[0] = e;
}

void mnDestroySelplyScorem2d(void) {
    MnGlobal* g = mnGetGlobal();
    if (g->selplym2d.score.gobj[0] != NULL) {
        HSD_GObjFree(g->selplym2d.score.gobj[0]);
        g->selplym2d.score.gobj[0] = NULL;
    }
}
