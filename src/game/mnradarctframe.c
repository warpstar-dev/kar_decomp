#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/mnmenu.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

void mnRadarctFrameThink(HSD_GObj* gobj) {
}

void mnLoadRadarctFrameSceneModels(void) {
    DynamicModelDesc*** p = &mnGetGlobal()->radarct.frame2;
    struct HSD_Archive** arch = mnGetRadarctArchive();
    lbArchive_LoadSections(*arch, &p[0], "ScMenRadarctFrame2_scene_models", 0);
    lbArchive_LoadSections(*arch, &p[1], "ScMenRadarctFrame4_scene_models", 0);
}

void mnCreateRadarctFrame(void) {
    MnGlobal* d;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    DynamicModelDesc** arch;

    d = mnGetGlobal();
    if (mnGetRadarctPosViewNum() <= 2) {
        arch = d->radarct.frame2;
    } else {
        arch = d->radarct.frame4;
    }
    gobj = mnCreateElementGObj((*arch)->joint);
    jobj = gobj->hsd_obj;
    HSD_GObj_SetupProc(gobj, mnRadarctFrameThink, 1);
    mnAddAnim(jobj, *arch, 0.0f, 1.0f);
    mnAddElementData(gobj, 0xB1);
    d->radarct.frame_gobj = gobj;
}

void mnDestroyRadarctFrame(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->radarct.frame_gobj != NULL) {
        HSD_GObjFree(d->radarct.frame_gobj);
        d->radarct.frame_gobj = NULL;
    }
}
