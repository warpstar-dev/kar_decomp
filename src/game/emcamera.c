#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/cobj.h"
#include "game/cmlib.h"
#include "game/emwork.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/os/OSError.h"
#include "game/emcamera.h"

s32 lbl_805D7158 = -1;

void fn_emCameraInit(void) {
    lbl_805D7158 = -1;
}

u32 Enemy_UpdateLod(HSD_GObj* gobj)
{
    EmWork* p = gobj->user_data;
    f32 d = camCalcProjectedSize(HSD_CObjGetCurrent(), &p->pos, p->data->attr->cam_sphere_radius);
    EmAttr* q = p->data->attr;
    if (d > q->lod_dist0) {
        p->lod = 0;
    } else if (d > q->lod_dist1) {
        p->lod = 1;
    } else {
        p->lod = 2;
    }
    if (p->kind >= EMKIND_TAC && EnemyActor_FindNearestPlayerWithin(p, 50.0f) != -1) {
        p->lod = 0;
    }
    return p->lod;
}

s32 Enemy_IsInView(HSD_GObj* gobj, HSD_CObj* cobj)
{
    EmWork* p = gobj->user_data;
    if (p == NULL) {
        OSReport("===== Not Found Enemy_Struct!! =====\n");
        __assert("emcamera.c", 0x6D, "0");
    }
    return camCalcProjectedSize(cobj, (Vec3*)(&p->pos), p->data->attr->cam_sphere_radius) >= 1.0f;
}
