#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnmenu.h"
#include "game/mnpanel.h"
#include "game/mnglobal.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"

void mnResultSiconThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    MnResultSiconPanel* d = gobj->user_data;
    Vec3 pos;
    HSD_JObjAnimAll(jobj);
    mnGetResultAllrankSiconPos(d->slot, &pos);
    HSD_JObjSetTranslate(jobj, &pos);
}

void mnLoadResultSiconSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetResultArchive(), &d->result.sicon.scene_models, "ScMenResultSicon_scene_models", 0);
}

void mnCreateResultSicon(s8 icon, s8 slot) {
    MnPlySceneSet* s = &mnGetGlobal()->result.sicon;
    HSD_GObj* gobj;
    HSD_JObj* jobj;
    MnResultSiconPanel* o;
    Vec3 pos;
    Vec3 scale;

    if (icon != -1) {
        gobj = mnCreateGObj((*s->scene_models)->joint, 2, 0);
        jobj = gobj->hsd_obj;
        HSD_GObj_SetupProc(gobj, mnResultSiconThink, 1);
        mnAddAnim(jobj, *s->scene_models, icon, 0.0f);
        o = mnAddElementData(gobj, 0x6D);
        o->slot = slot;
        o->icon = icon;
        mnGetResultAllrankSiconPos(slot, &pos);
        HSD_JObjSetTranslate(jobj, &pos);
        mnGetResultAllrankSiconScale(slot, &scale);
        HSD_JObjSetScale(jobj, &scale);
        s->gobj[slot] = gobj;
    }
}

static inline void kill(s8 i) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj** g = d->result.sicon.gobj;
    if (g[i] != NULL) {
        HSD_GObjFree(g[i]);
        g[i] = NULL;
    }
}

void mnDestroyResultSicon(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        kill(i);
    }
}
