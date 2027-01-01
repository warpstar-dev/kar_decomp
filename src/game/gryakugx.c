#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/pobj.h"
#include "game/grwork.h"
#include "game/grglobal.h"
#include "game/gryakuanim.h"
#include "game/grlib.h"
#include "game/hitcoll.h"

void fn_gryakuanim_RenderForDebugBbox(HSD_GObj* gobj, HSD_CObj* cobj, GrDispBBoxCameraState* view, u32 pass) {
    GrGlobal* gp = grGlobalP;
    GroundYaku* gyp = gobj->user_data;
    if (gyp->data->model_data != NULL) {
        if (pass == 0) {
            if (gp->dispbbox_dirty) {
                gryakuanim_UpdateDisplayBboxRecords(gyp);
            }
            gryakuanim_UpdateVisibleModelParts(gyp, cobj, view);
        }
        {
            HSD_JObj* jobj = gobj->hsd_obj;
            HSD_JObjDispAll(jobj, 0, HSD_GObj_GetRenderMask(pass), 0);
        }
    }
}

static inline void render(HSD_GObj* gobj, GroundYaku* gyp, GrGlobal* gp, HSD_CObj* cobj, GrDispBBoxCameraState* view, u32 pass)
{
    if (pass == 0) {
        if (gp->dispbbox_dirty) {
            gryakuanim_UpdateDisplayBboxRecords(gyp);
        }
        gryakuanim_UpdateVisibleModelParts(gyp, cobj, view);
    }
    {
        HSD_JObj* jobj = gobj->hsd_obj;
        HSD_JObjDispAll(jobj, 0, HSD_GObj_GetRenderMask(pass), 0);
    }
}

void grYakuGX(HSD_GObj* gobj, HSD_CObj* cobj, GrDispBBoxCameraState* view, u32 pass) {
    GrGlobal* gp = grGlobalP;
    GroundYaku* gyp = gobj->user_data;
    s32 invalidate = 0;

    if (!gyp->var_inactive && gp->disp_model && gyp->data->model_data != NULL) {
        render(gobj, gyp, gp, cobj, view, pass);
    }
    if (gp->disp_yaku_hit && Hit_DrawCollision(gyp->hit_coll, pass)) {
        invalidate = 1;
    }
    if (invalidate) {
        HSD_StateInvalidate(-1);
        HSD_StateInitTev();
        HSD_ClearVtxDesc();
        grEnableFog();
    }
}
