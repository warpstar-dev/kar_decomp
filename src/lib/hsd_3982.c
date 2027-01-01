/* HSD performance overlay camera GObj (Melee sysdolphin baselib hsd_3982.c). */
#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"


#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/wobj.h"
#include "sysdolphin/baselib/hsd_3924.h"
#include "sysdolphin/baselib/hsd_392A.h"
#include "sysdolphin/baselib/gobjgxlink.h"




static void HSD_DebugText_CameraGX(HSD_GObj* gobj, u32 unused)
{
    HSD_CObjSetCurrent(gobj->hsd_obj);
    HSD_PerfUpdatePeaks();
    HSD_DebugText_Draw();
}

static HSD_WObjDesc var_debugCameraEye = { NULL, { 0.0f, 0.0f, 1.0f }, NULL };
static HSD_WObjDesc var_debugCameraInterest = { NULL, { 0.0f, 0.0f, 0.0f }, NULL };

static HSD_CameraDescFrustum var_debugCameraDesc = {
    NULL,
    0,
    3,
    0, 640, 0, 480,
    0, 640, 0, 480,
    &var_debugCameraEye,
    &var_debugCameraInterest,
    0.0f,
    NULL,
    0.0f,
    32768.0f,
    -445.0f,
    35.0f,
    -20.0f,
    620.0f,
};

HSD_GObj* HSD_DebugText_CreateCamera(u16 class_id, u8 p_link, u8 obj_kind, u8 render_prio)
{
    HSD_GObj* gobj;
    HSD_CObj* cobj;

    gobj = GObj_Create(class_id, p_link, obj_kind);
    if (gobj == NULL) {
        return NULL;
    }
    cobj = HSD_CObjLoadDesc((HSD_CObjDesc*)&var_debugCameraDesc);
    GObj_AddObject(gobj, HSD_GObj_CameraKind, cobj);
    GObj_SetupGXLinkMax(gobj, HSD_DebugText_CameraGX, render_prio);
    HSD_DebugText_AddCallback(HSD_PerfGetDispItems);
    HSD_PerfSetDisplay(4, 1, 0);
    return gobj;
}
