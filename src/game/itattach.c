#include "types.h"
#include "game/itcommonstate.h"
#include "game/itwork.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/itdata.h"
#include "game/plclearchecker.h"
#include "game/lbvector.h"
#include "game/plwork.h"
#include "game/machine.h"
#include "game/rider.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/itmap.h"

void Item_AttachToOwner(HSD_GObj* gobj, HSD_GObj* owner, s32 mode)
{
    ItWork* o = gobj->user_data;
    s32 neg;
    f32 d;

    o->attach_gobj = owner;
    if (mode == 1) {
        o->attach_ply = MachineGObj_GetRiderPly(owner);
    } else {
        o->attach_ply = RiderGObj_GetPly(owner);
    }
    Item_ClearMotionAccelAndVelocity(o);
    Item_SetDespawnPauseFlag(o);
    Item_FreeShadow(o);
    if (o->vanish_on_pickup) {
        o->attach_timer = 2;
        Item_DisablePickup(gobj);
        Item_HideModel(gobj);
        Item_ActionStateChange(gobj, 2, 0, 0.0f, 1.0f, 0.0f);
        return;
    }
    if (CityItem_IsGoodPatch(o->kind) == 1) {
        neg = 0;
        o->attach_param = &itCommonParam->attach[0];
    } else {
        neg = 1;
        o->attach_param = &itCommonParam->attach[1];
    }
    o->scale = o->attach_param->scale_start;
    if (mode == 1) {
        MachineGObj_GetUp(o->attach_gobj, &o->up);
        MachineGObj_GetForward(o->attach_gobj, &o->forward);
    } else {
        Rider_GetUp(o->attach_gobj, &o->up);
        Rider_GetForward(o->attach_gobj, &o->forward);
    }
    o->owner_offset.x = o->up.x * o->attach_param->up_offset;
    o->owner_offset.y = o->up.y * o->attach_param->up_offset;
    o->owner_offset.z = o->up.z * o->attach_param->up_offset;
    if (neg) {
        o->grow_frames = o->attach_param->grow_frames;
        o->rise_step.x = o->up.x * -o->attach_param->rise_step;
        o->rise_step.y = o->up.y * -o->attach_param->rise_step;
        o->rise_step.z = o->up.z * -o->attach_param->rise_step;
    } else {
        o->grow_frames = o->attach_param->grow_frames;
        o->rise_step.x = o->up.x * o->attach_param->rise_step;
        o->rise_step.y = o->up.y * o->attach_param->rise_step;
        o->rise_step.z = o->up.z * o->attach_param->rise_step;
    }
    {
        ItAttachParam* e = o->attach_param;
        s32 n = e->grow_frames;
        d = e->scale_end - e->scale_start;
        if (d < 0.0f) {
            d = -d;
        }
        o->scale_step = d / (f32)n;
    }
    if (mode == 1) {
        MachineGObj_GetPos(o->attach_gobj, &o->pos);
    } else {
        Rider_GetPos(o->attach_gobj, &o->pos);
    }
    o->owner_offset.x = o->owner_offset.x + o->rise_step.x;
    o->owner_offset.y = o->owner_offset.y + o->rise_step.y;
    o->owner_offset.z = o->owner_offset.z + o->rise_step.z;
    o->pos.x = o->pos.x + o->owner_offset.x;
    o->pos.y = o->pos.y + o->owner_offset.y;
    o->pos.z = o->pos.z + o->owner_offset.z;
    o->attach_timer = o->attach_param->hold_frames;
    o->attach_phase = 0;
    Item_DisablePickup(gobj);
    Item_HideModel(gobj);
    Item_BeginModelFadeIn(gobj, 1.0f / (f32)o->attach_param->fade_in_frames);
    Item_ActionStateChange(o->gobj, 2, 4, 0.0f, 1.0f, 0.0f);
    Item_StartAttachAnim(o);
    HSD_GObjGXLinkChange(gobj, gobj->gx_link, gobj->render_priority);
    Item_RegisterPickupItemGobj(o);
    itUpdateGravity(o);
}

void fn_itAttach_Anim(HSD_GObj* gobj) {
    ItWork* p = gobj->user_data;
    if (p->vanish_on_pickup) {
        if (p->attach_timer < 0) {
            Item_Destroy(gobj);
            return;
        }
        p->attach_timer -= 1;
    }
}

void fn_itAttach_Phys(struct HSD_GObj* gobj)
{
}

void fn_itAttach_Coll(struct HSD_GObj* gobj)
{
}
void itAttach_PostColl(HSD_GObj* gobj)
{
    ItWork* o = gobj->user_data;
    Vec3 v;
    Vec3 w;
    f32 sc;
    HSD_GObj* t;
    if (!o->vanish_on_pickup) {
        if (o->grow_frames > 0) {
            o->scale = o->scale + o->scale_step;
            o->grow_frames = o->grow_frames - 1;
        } else {
            o->rise_step.z = 0.0f;
            o->rise_step.y = 0.0f;
            o->rise_step.x = 0.0f;
        }
        switch (o->attach_phase) {
        case 0:
            if (Item_TickModelFadeIn(gobj) == 0) {
                o->attach_phase = 1;
                Item_StartAttachAnim(o);
            }
            break;
        case 1:
            if (o->attach_timer <= 0) {
                o->attach_phase = 2;
                Item_BeginModelFadeOut(gobj, 1.0f / (f32)o->attach_param->fade_out_frames);
            } else {
                o->attach_timer = o->attach_timer - 1;
            }
            break;
        case 2:
            if (Item_TickModelFadeOut(gobj) == 0) {
                Item_UnregisterPickupItemGobj(o);
                Item_Destroy(gobj);
                return;
            }
            break;
        }
        t = plGetMachineGObj(o->attach_ply);
        if (t != NULL) {
            MachineGObj_GetSitPos(t, &o->pos);
            MachineGObj_GetCamFront(t, &v);
        } else {
            t = plGetRiderGObj(o->attach_ply);
            Rider_GetPos(t, &o->pos);
            RiderGObj_GetCameraViewDir(t, &v);
        }
        lbvector_CrossNormalize(&o->gravity_dir, &v, &w);
        sc = Item_GetPickupSlotOffset(o);
        o->pos.x = w.x * sc + o->pos.x;
        o->pos.y = w.y * sc + o->pos.y;
        o->pos.z = w.z * sc + o->pos.z;
        {
            f32 neg = -1.0f;
            v.x = v.x * neg;
            v.y = v.y * neg;
            v.z = v.z * neg;
        }
        o->pos.x = v.x * o->attach_param->back_offset + o->pos.x;
        o->pos.y = v.y * o->attach_param->back_offset + o->pos.y;
        o->pos.z = v.z * o->attach_param->back_offset + o->pos.z;
        o->owner_offset.x = o->owner_offset.x + o->rise_step.x;
        o->owner_offset.y = o->owner_offset.y + o->rise_step.y;
        o->owner_offset.z = o->owner_offset.z + o->rise_step.z;
        o->pos.x = o->pos.x + o->owner_offset.x;
        o->pos.y = o->pos.y + o->owner_offset.y;
        o->pos.z = o->pos.z + o->owner_offset.z;
    }
}

void Item_StartAttachAnim(ItWork* p) {
    if (p->attach_anim != -1) {
        p->anim = p->attach_anim;
        p->anim_row = &p->data->anims[p->anim];
        if (p->anim_row != NULL) {
            Item_BindJobjAnimation(p->gobj, 0.0f, 1.0f);
            itanim_AdvanceJobjAnimationFrame(p);
            if (p->anim_row->root_motion) {
                p->local_move.z = 0.0f;
                p->local_move.y = 0.0f;
                p->local_move.x = 0.0f;
                p->prev_root_offset = p->root_offset;
            }
        }
    }
}

