#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/rdwork.h"
#include "game/rider.h"
#include "game/machine.h"
#include "game/mpcoll.h"
#include "game/lbdebug.h"

void Rider_GX(HSD_GObj* gobj, u32 pass) {
    Vec3 rot;
    Vec3 pos;
    Mtx mtx;
    RdWork* p;
    u32 invalidate;
    MtxPtr m;
    HSD_JObj* jobj;
    HSD_CObj* cobj;

    p = gobj->user_data;
    cobj = HSD_CObjGetCurrent();

    if (pass == 3) {
        p->in_view = Rider_IsInView(p, cobj);
        Rider_UpdateSimpleShadowRender(p);
        return;
    }
    if (!p->in_view) {
        return;
    }
    invalidate = 0;
    if (p->draw_switch.model && Rider_IsHidden(p) == 0) {
        Rider_ApplyLightUser(p);
        Rider_ResolveTopColAnim(p, pass);
        if (pass == 0) {
            if (p->var_force_full_detail || Rider_UsesFullDetail(p, cobj) != 0) {
                Rider_SelectDisplayChannel(p, 0);
            } else {
                Rider_SelectDisplayChannel(p, Rider_GetDisplayChannel(p, cobj));
            }
        }
        if (Rider_IsOnMachine(p) != 0) {
            MachineGObj_GetEffectTrans(p->machine_gobj, &pos, &rot);
        } else {
            rot.x = rot.y = rot.z = 0.0f;
            pos = p->hitlag_shake_offset;
        }
        m = fn_rdBuildOffsetViewMtx(cobj, &pos, &rot, mtx);
        jobj = gobj->hsd_obj;
        HSD_JObjDispAll(jobj, m, HSD_GObj_GetRenderMask(pass), 0);
        if (rdKindDescTable[p->kind]->gx != NULL) {
            rdKindDescTable[p->kind]->gx(p, pass, m);
        }
        Rider_ClearResolvedColAnim(p);
    }
    if (p->draw_switch.hit_coll && !rdIsHitCollOff(p) && Hit_DrawCollision(p->coll, pass) != 0) {
        invalidate = 1;
    }
    if (Rider_IsOnMachine(p) == 0) {
        if (p->draw_switch.trigger && !p->no_bump && Trigger_DrawCollision(&p->hit_trigger, pass, p->base_scale) != 0) {
            invalidate = 1;
        }
        if (p->draw_switch.axes && dbRiderDrawAxes(gobj, pass) != 0) {
            invalidate = 1;
        }
        if (p->draw_switch.velocity) {
            if (dbRiderDrawVelocity(gobj, pass) != 0) {
                invalidate = 1;
            }
            if (dbRiderDrawStickDir(gobj, pass) != 0) {
                invalidate |= 1;
            }
        }
    }
    if (rdKindDescTable[p->kind]->debug_draw != NULL && rdKindDescTable[p->kind]->debug_draw(p, pass) != 0) {
        invalidate = 1;
    }
    if (invalidate != 0) {
        HSD_StateInvalidate(-1);
    }
}
