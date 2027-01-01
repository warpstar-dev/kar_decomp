#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/lobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/rider.h"
#include "game/lblight.h"
#include "game/lbcolanim.h"
#include "game/grlib.h"
#include "game/rdwork.h"
#include "game/lbarealight.h"
#include "game/lbarealightuser.h"

void Rider_StageLightProc(HSD_GObj* gobj)
{
    HSD_LObjAnimAll(gobj->hsd_obj);
}

void Rider_StageLightGX(HSD_GObj* gobj, u32 pass) {
    HSD_LObjSetCurrentAll(gobj->hsd_obj);
    HSD_LObjSetupInit(HSD_CObjGetCurrent());
}

void Rider_CreateStageLight(void) {
    LightList** desc;
    HSD_GObj* gobj;
    HSD_LObj* lobj;
    desc = grGetKirbyLight();
    if (desc != NULL) {
        gobj = (void*)GObj_Create(0x13, 1, 0);
        lobj = LObj_CreateAll(desc);
        rdStageLObj = lobj;
        rdInfiniteLObj = LObj_FindInfinite(lobj);
        rdAmbientLObj = LObj_FindAmbient(lobj);
        GObj_AddObject(gobj, HSD_GObj_LightKind, lobj);
        GObj_SetupGXLink(gobj, Rider_StageLightGX, 4, 1);
        HSD_LObjReqAnimAll(lobj, 0.0f);
        HSD_GObj_SetupProc(gobj, Rider_StageLightProc, 1);
    } else {
        rdStageLObj = rdAmbientLObj = NULL;
    }
}

void Rider_InitColAnim(RdWork* p) {
    lbcolanim_Init(&p->colanim, rdStageLObj, rdInfiniteLObj);
}

void Rider_CreateLightUser(RdWork* p) {
    p->light_user = lbarealight_CreateUser();
}

void Rider_SetLightUserPos(RdWork* p) {
    fn_lbarealightuser_Update(p->light_user, &p->center);
}

void Rider_UpdateLightUser(RdWork* p) {
    lbarealight_UpdateUser(p->light_user, &p->center);
}

void Rider_ApplyLightUser(RdWork* rd) {
    GXColor amb;
    GXColor dif;
    Vec3 pos;
    if (rdStageLObj != NULL) {
        lbarealight_GetUserAmbDif(rd->light_user, &amb, &dif, &pos);
        HSD_LObjSetColor(rdAmbientLObj, amb);
        HSD_LObjSetColor(rdInfiniteLObj, dif);
        HSD_LObjSetPosition(rdInfiniteLObj, &pos);
    }
}

void Rider_FreeLightUser(RdWork* p) {
    lbarealight_FreeUser(p->light_user);
}
