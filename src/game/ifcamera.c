#include "types.h"
#include "msl/math.h"
#include "msl/trig_inline.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/gobjgxlink.h"
#include "sysdolphin/baselib/wobj.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/ifwork.h"
#include "game/lbcamera.h"
#include "game/mnglobal.h"
#include "game/greventlighthouse.h"
#include "game/gmglobal.h"
#include "game/plclearchecker.h"

void ifHudCameraGX(HSD_GObj* gobj, u32 pass) {
    if (ifIsHudDrawEnabled() != 0 && (s32)HSD_CObjSetCurrent(gobj->hsd_obj) != 0) {
        GObj_RenderGXLinks(gobj, 7);
        HSD_CObjEndCurrent();
    }
}

void ifInitPlayerHUD(void) {
    IfWork* w = ifGetWork();
    union HSD_CObjDesc* desc = w->gpanel_scene_data->cameras->desc;
    HSD_GObj* gobj = GObj_Create(5, 0x13, 0);
    HSD_CObj* cobj = lbcamera_LoadDescUpdateAspect(desc);
    GObj_AddObject(gobj, HSD_GObj_CameraKind, cobj);
    GObj_SetupGXLinkMax(gobj, ifHudCameraGX, 5);
    gobj->gxlink_prios = 0x220000;
    w->hud_camera = gobj;
    lbcamera_SetHudFullScreenView(cobj);
}

void ifIndicatorCameraGX(HSD_GObj* gobj, u32 pass) {
    if (ifIsHudDrawEnabled() != 0 && (s32)HSD_CObjSetCurrent(gobj->hsd_obj) != 0) {
        GObj_RenderGXLinks(gobj, 7);
        HSD_CObjEndCurrent();
    }
}

HSD_WObjDesc var_ifIndicatorCameraEyeDesc = { NULL, { 0.0f, 0.0f, 30.0f }, NULL };
HSD_WObjDesc var_ifIndicatorCameraInterestDesc = { NULL, { 0.0f, 0.0f, 0.0f }, NULL };

/* the HUD indicators' camera: orthographic, 64 x 48 */
HSD_CameraDescFrustum var_ifIndicatorCameraDesc = {
    NULL, 0, 3, { 0, 640, 0, 480 }, { 0, 640, 0, 480 }, &var_ifIndicatorCameraEyeDesc, &var_ifIndicatorCameraInterestDesc, 0.0f, NULL, 0.1f, 32768.0f, 0.0f, -48.0f, 0.0f, 64.0f,
};

void ifInitIndicatorHUD(void) {
    IfWork* w = ifGetWork();
    HSD_GObj* gobj = GObj_Create(5, 0x13, 0);
    HSD_CObj* cobj = lbcamera_LoadDescUpdateAspect(&var_ifIndicatorCameraDesc);
    GObj_AddObject(gobj, HSD_GObj_CameraKind, cobj);
    GObj_SetupGXLinkMax(gobj, ifIndicatorCameraGX, 4);
    gobj->gxlink_prios = 0x40000;
    w->indicator_camera = gobj;
    lbcamera_SetHudFullScreenView(cobj);
}

void ifInitMapDotsCamera(void) {
    IfWork* w = ifGetWork();
    HSD_GObj* gobj = GObj_Create(5, 0x13, 0);
    GObj_AddObject(gobj, HSD_GObj_CameraKind, lbcamera_LoadDescUpdateAspect(&var_ifIndicatorCameraDesc));
    GObj_SetupGXLinkMax(gobj, ifIndicatorCameraGX, 4);
    gobj->gxlink_prios = 0x100000;
    w->map_dots_camera = gobj;
}

void ifInitPromptCamera(s32 i, s32 view) {
    IfWork* w = ifGetWork();
    union HSD_CObjDesc* desc = w->gpanel_scene_data->cameras->desc;
    HSD_GObj* gobj = GObj_Create(5, 0x13, 0);
    HSD_CObj* cobj = lbcamera_LoadDescUpdateAspect(desc);
    GObj_AddObject(gobj, HSD_GObj_CameraKind, cobj);
    GObj_SetupGXLinkMax(gobj, ifHudCameraGX, 5);
    gobj->gxlink_prios = (1LL << (i + 0x16)) | 0x20000;
    w->prompt_cameras[i] = gobj;
    if (w->screen_split == 1) {
        lbcamera_SetHudFullScreenView(cobj);
    } else if (w->screen_split == 2) {
        lbcamera_SetHudHalfScreenView(cobj, view);
    } else if (w->screen_split == 4) {
        lbcamera_SetHudQuarterScreenView(cobj, view);
    }
}

/* The start position of the map camera. A plain static ahead of ifMapCameraThink, not next to its caller ifInitMapCamera: its four
 * constants open the pool (the linker drops the out-of-line copy). */
static void resetMapCamera(IfData* cam, f32 neg)
{
    cam->u.map.pitch = 0.31415927f;
    cam->u.map.yaw = 0.61086524f;
    cam->u.map.x20 = 0.0f;
    cam->u.map.eye.x = neg;
    cam->u.map.eye.y = 120.0f;
    cam->u.map.eye.z = 0.0f;
}

/* the point the camera looks at (x, y and z alike) and its height in the top view: returned by inlines, so that `- 0.0f` stays in
 * the code and the height is the right operand of its compare */
static inline f32 mapCamOrigin(void) { return 0.0f; }
static inline f32 mapCamTopHeight(void) { return 120.0f; }

void ifMapCameraThink(HSD_GObj* gobj)
{
    HSD_CObj* cobj;
    IfData* data;
    Vec3 up;
    f32 new_var;
    f32 target_x;
    f32 target_y;
    f64 cos_y;
    f32 zero;
    f32 len;
    f32 target_z;
    f32 neg_zero;

    ifGetWork();
    data = gobj->user_data;
    cobj = gobj->hsd_obj;

    target_x = 80.0f * ifMapCamera_sin(data->u.map.yaw) - mapCamOrigin();
    target_y = 80.0f * ifMapCamera_sin(data->u.map.pitch) - mapCamOrigin();
    cos_y = cos(data->u.map.yaw);
    len = 80.0f;
    target_z = len * ifMapCamera_cos(data->u.map.pitch);
    zero = mapCamOrigin();
    neg_zero = -zero;
    target_z = target_z * cos_y - zero;

    if (data->u.map.var_top_view == 0) {
        new_var = data->u.map.eye.y;
        if (new_var != target_y) {
            if (new_var < 0.001f + target_y) {
                data->u.map.eye.x = target_x;
                data->u.map.eye.y = target_y;
                data->u.map.eye.z = target_z;
            } else {
                data->u.map.eye.x += data->u.map.step.x;
                data->u.map.eye.y += data->u.map.step.y;
                data->u.map.eye.z += data->u.map.step.z;
            }
        }
    } else {
        if (data->u.map.eye.y != mapCamTopHeight()) {
            if (data->u.map.eye.y > 119.999f) {
                data->u.map.eye.x = neg_zero;
                data->u.map.eye.y = 120.0f;
                data->u.map.eye.z = neg_zero;
            } else {
                data->u.map.eye.x += data->u.map.step.x;
                data->u.map.eye.y += data->u.map.step.y;
                data->u.map.eye.z += data->u.map.step.z;
            }
        }
    }

    if ((s8) gmIsInCity() != 0) {
        data->u.map.eye.x = neg_zero;
        data->u.map.eye.y = 120.0f;
        data->u.map.eye.z = neg_zero;
    }

    HSD_CObjSetEyePosition(cobj, &data->u.map.eye);
    HSD_CObjSetFlags(cobj, 1);
    if (data->u.map.var_top_view == 0) {
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
    } else {
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = -1.0f;
    }
    HSD_CObjSetUpVector(cobj, &up);
}

f32 ifMapCamera_cos(f32 x)
{
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}

f32 ifMapCamera_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

void ifInitMapCamera(void) {
    IfWork* w = ifGetWork();
    union HSD_CObjDesc* desc = w->gpanel_scene_data->cameras->desc;
    HSD_GObj* gobj = GObj_Create(5, 0x13, 0);
    HSD_CObj* cobj = lbcamera_LoadDescUpdateAspect(desc);
    IfData* cam;
    s32 i;
    f32 neg;
    f32 org;
    Vec3 v;

    GObj_AddObject(gobj, HSD_GObj_CameraKind, cobj);
    GObj_SetupGXLinkMax(gobj, ifHudCameraGX, 4);
    gobj->gxlink_prios = 0xA0000;
    w->map_camera = gobj;
    cam = ifAddData(gobj, 0x10, 0, 0);
    if (gmGetPlyViewNum() == 3) {
        for (i = 0; i < 4; i++) {
            if (plIsViewOn(i) == 0) {
                break;
            }
        }
        lbcamera_SetHudQuarterScreenView(cobj, i);
    } else if (gmGetPlyViewNum() == 2) {
        lbcamera_SetMapHalfScreenView(cobj);
    } else if (!gmIsInCity()) {
        lbcamera_SetMapRaceView(cobj);
    } else {
        lbcamera_SetMapCityView(cobj);
    }
    org = 0.0f;
    v.x = 80.0 * sin(cam->u.map.yaw) - org;
    v.y = 80.0 * sin(cam->u.map.pitch) - org;
    v.z = 80.0 * cos(cam->u.map.pitch) * cos(cam->u.map.yaw) - org;
    HSD_CObjSetEyePosition(cobj, &v);
    neg = -org;
    v.x = neg;
    v.y = neg;
    v.z = neg;
    HSD_CObjSetInterest(cobj, &v);
    HSD_CObjSetFar(cobj, 32768.0f);
    cam = gobj->user_data;
    cam->u.map.var_top_view = 1;
    resetMapCamera(cam, neg);
    HSD_GObj_SetupProc(gobj, ifMapCameraThink, 0x14);
}
