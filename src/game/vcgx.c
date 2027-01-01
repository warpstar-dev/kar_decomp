#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/vcwork.h"
#include "game/lbdebug.h"
#include "game/machine.h"

static inline void drawModel(HSD_GObj* gobj, u32 pass, HSD_CObj* cobj)
{
    Mtx mtx;
    Vec3 pos;
    Vec3 rot;
    Vec3 eye;
    VcWork* q = gobj->user_data;
    HSD_JObj* jobj;
    void* m;
    HSD_JObj* hobj;
    f32 d;

    if (q->param.var_view_scale_joint != -1) {
        jobj = q->joints[q->param.var_view_scale_joint].jobj;
        if (!(HSD_JObjGetFlags(jobj) & 0x10) && pass == 0) {
            HSD_CObjGetEyeVector(cobj, (Vec3*)&eye);
            d = eye.x * q->base_up.x + eye.y * q->base_up.y + eye.z * q->base_up.z;
            if (d < 0.0f) {
                d = -d;
            }
            if (d > 1.0f) {
                d = 1.0f;
            }
            HSD_JObjSetScaleY(jobj, 0.6f * d + 0.4f);
        }
    }
    MachineGObj_GetEffectTrans(q->gobj, &pos, &rot);
    m = fn_MachineGObj_BuildDisplayMatrix(cobj, &pos, &rot, mtx);
    hobj = gobj->hsd_obj;
    HSD_JObjDispAll(hobj, m, HSD_GObj_GetRenderMask(pass), 0);
}
void vcGX(HSD_GObj* gobj, u32 pass) {
    VcWork* p;
    HSD_CObj* cobj;
    u32 invalidate;

    p = gobj->user_data;
    cobj = HSD_CObjGetCurrent();

    if (pass == 3) {
        p->in_view = vcIsInView(p, cobj);
        vcUpdateSimpleShadowRender(p);
        return;
    }
    if (!p->in_view) {
        return;
    }
    invalidate = 0;
    if (!p->model_hidden && p->draw_switch.model) {
        vcApplyLightUser(p);
        vcResolveTopColAnim(p, pass);
        if (pass == 0) {
            if (p->var_force_full_detail || vcIsFullDetail(p, cobj) != 0) {
                vcSelectDisplayChannel(p, 0);
            } else {
                vcSelectDisplayChannel(p, vcGetDisplayChannel(p, cobj));
            }
        }
        drawModel(gobj, pass, cobj);
        vcClearResolvedColAnim(p);
        if (!p->draw_switch.var_no_arrow) {
            vcRenderArrow(p, cobj, pass);
        }
    }
    if (p->draw_switch.hit_coll && Hit_DrawCollision(p->coll, pass) != 0) {
        invalidate = 1;
    }
    if (p->draw_switch.trigger && !p->no_bump && Trigger_DrawCollision(&p->hit_trigger, pass, p->model_scale) != 0) {
        invalidate = 1;
    }
    if (p->draw_switch.axes && dbMachineDrawAxes(gobj, pass) != 0) {
        invalidate = 1;
    }
    if (p->draw_switch.velocity && dbMachineDrawVelocity(gobj, pass) != 0) {
        invalidate = 1;
    }
    if (invalidate != 0) {
        HSD_StateInvalidate(-1);
    }
}
