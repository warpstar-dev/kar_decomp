#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/jobj.h"
#include "game/mnglobal.h"
#include "game/lbairride.h"
#include "game/lbarchive.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"
#include "game/mnpanel.h"

static inline void updatePos(HSD_GObj* gobj) {
    MnSelplyCposPanel* u = gobj->user_data;
    s32 i;
    JObj_GetWorldPosition(u->base_jobj, NULL, &u->base);
    JObj_GetWorldPosition(u->bottom_jobj, NULL, &u->bottom);
    for (i = 0; i <= 13; i++) {
        HSD_JObjGetTranslation(u->jobjs[i], &u->offset[i]);
    }
}

void mnSetSelplyCposMode(s8 mode) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selply.cpos.gobj[0];
    if (gobj != NULL) {
        MnSelplyCposPanel* u = gobj->user_data;
        u->mode = mode;
        if (u->mode == 1) {
            HSD_JObjSetTranslateY(u->base_jobj, 13.9f);
            HSD_JObjSetTranslateY(u->bottom_jobj, (-10.4f));
        } else {
            HSD_JObjSetTranslateY(u->base_jobj, 13.1f);
            HSD_JObjSetTranslateY(u->bottom_jobj, (-10.1f));
        }
        updatePos(gobj);
    }
}

void AirRideSelect_GetCursorPos(s8 a, s8 i, Vec3* out) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = d->selply.cpos.gobj[0];
    if (gobj != NULL) {
        MnSelplyCposPanel* u = gobj->user_data;
        Vec3 base = u->base;
        Vec3 off = u->offset[i];
        f32 dy = u->base.y - u->bottom.y;
        switch (a) {
        case 0:
            break;
        case 1:
            base.y -= dy;
            break;
        case 2:
            off.x *= (-1.0f);
            break;
        case 3:
            base.y -= dy;
            off.x *= (-1.0f);
            break;
        }
        out->x = base.x + off.x;
        out->y = base.y + off.y;
        out->z = base.z + off.z;
    }
}

void mnSelplyCposThink(HSD_GObj* gobj) {
    HSD_JObj* jobj = gobj->hsd_obj;
    updatePos(gobj);
    HSD_JObjAnimAll(jobj);
}

void mnLoadSelplyCposSceneModels(void) {
    MnGlobal* d = mnGetGlobal();
    lbArchive_LoadSections(*mnGetSelplyArchive(), &d->selply.cpos, "ScMenSelplyCpos_scene_models", 0);
}

void mnCreateSelplyCpos(void) {
    MnGlobal* d = mnGetGlobal();
    HSD_GObj* gobj = mnCreateElementGObj((*d->selply.cpos.scene_models)->joint);
    HSD_JObj* jobj = gobj->hsd_obj;
    MnSelplyCposPanel* u;

    HSD_GObj_SetupProc(gobj, mnSelplyCposThink, 1);
    mnAddAnim(jobj, *d->selply.cpos.scene_models, 0.0f, 0.0f);
    u = mnAddElementData(gobj, 0x45);
    u->base_jobj = GObj_GetJObjAtIndex(gobj, 1);
    u->bottom_jobj = GObj_GetJObjAtIndex(gobj, 16);
    u->jobjs[0] = GObj_GetJObjAtIndex(gobj, 2);
    u->jobjs[1] = GObj_GetJObjAtIndex(gobj, 3);
    u->jobjs[2] = GObj_GetJObjAtIndex(gobj, 4);
    u->jobjs[3] = GObj_GetJObjAtIndex(gobj, 5);
    u->jobjs[4] = GObj_GetJObjAtIndex(gobj, 6);
    u->jobjs[5] = GObj_GetJObjAtIndex(gobj, 7);
    u->jobjs[6] = GObj_GetJObjAtIndex(gobj, 8);
    u->jobjs[7] = GObj_GetJObjAtIndex(gobj, 9);
    u->jobjs[8] = GObj_GetJObjAtIndex(gobj, 10);
    u->jobjs[9] = GObj_GetJObjAtIndex(gobj, 11);
    u->jobjs[10] = GObj_GetJObjAtIndex(gobj, 12);
    u->jobjs[11] = GObj_GetJObjAtIndex(gobj, 13);
    u->jobjs[12] = GObj_GetJObjAtIndex(gobj, 14);
    u->jobjs[13] = GObj_GetJObjAtIndex(gobj, 15);
    updatePos(gobj);
    d->selply.cpos.gobj[0] = gobj;
}

void mnDestroySelplyCpos(void) {
    MnGlobal* d = mnGetGlobal();
    if (d->selply.cpos.gobj[0] != NULL) {
        HSD_GObjFree(d->selply.cpos.gobj[0]);
        d->selply.cpos.gobj[0] = NULL;
    }
}
