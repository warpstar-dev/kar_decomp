#include "types.h"
#include "game/vcwork.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "dolphin/mtxtypes.h"
#include "game/machine.h"
#include "game/vccommonstate.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/vcdata.h"

void MachineGObj_EnterBlueImpulseMove(HSD_GObj* gobj, Vec3* a, Vec3* b, s32 c, s32 d) {
    vcBlueImpulseMove_Enter(gobj->user_data, a, b, c, d);
}

void vcBlueImpulseMove_Enter(VcWork* p, Vec3* a, Vec3* b, s32 c, s32 return_timer) {
    Machine_ActionStateChange(p, 7, -1, 0, 0.0f, 1.0f);
    p->mv.blueimpulse.turn_timer = c;
    p->mv.blueimpulse.return_timer = return_timer;
    p->mv.blueimpulse.vanish_timer = c;
    p->mv.blueimpulse.return_vel.x = a->x;
    p->mv.blueimpulse.return_vel.y = a->y;
    p->mv.blueimpulse.return_vel.z = a->z;
    p->mv.blueimpulse.turn_vel.x = b->x;
    p->mv.blueimpulse.turn_vel.y = b->y;
    p->mv.blueimpulse.turn_vel.z = b->z;
    p->vel.x = a->x;
    p->vel.y = a->y;
    p->vel.z = a->z;
    p->in_formation = 0;
    HurtData_EndIntangibility(p->coll);
    p->model_hidden = 0;
    vcApplyColAnim(p, 0x32, 0);
    p->no_item_pickup = 1;
    p->no_zones = 1;
    p->no_rail_attach = 1;
}

void vcBlueImpulseMove_Anim(VcWork* p) {
    if (p->rider_gobj != NULL || p->boarding_rider != NULL) {
        vcEndColAnim(p, 0x33);
    } else if (p->formation_slot != 5) {
        if (p->mv.blueimpulse.turn_timer > 0) {
            p->mv.blueimpulse.turn_timer = p->mv.blueimpulse.turn_timer - 1;
            if (p->mv.blueimpulse.turn_timer == 0) {
                p->vel.x = p->mv.blueimpulse.turn_vel.x;
                p->vel.y = p->mv.blueimpulse.turn_vel.y;
                p->vel.z = p->mv.blueimpulse.turn_vel.z;
            }
        } else if (p->mv.blueimpulse.return_timer > 0) {
            p->mv.blueimpulse.return_timer = p->mv.blueimpulse.return_timer - 1;
            if (p->mv.blueimpulse.return_timer == 0) {
                p->vel.x = p->mv.blueimpulse.return_vel.x;
                p->vel.y = p->mv.blueimpulse.return_vel.y;
                p->vel.z = p->mv.blueimpulse.return_vel.z;
                p->in_formation = 1;
                if (vcFormationIsByeSfxPlayed() == 0) {
                    vcSetAudioRadius(p, vcSoundCommon->var_leave_radius);
                    vcPlaySFX(p, SFX_event_teamfly_bye, (1.0f));
                    p->bye_sfx_played = 1;
                }
            }
        } else if (p->mv.blueimpulse.vanish_timer > 0) {
            p->mv.blueimpulse.vanish_timer = p->mv.blueimpulse.vanish_timer - 1;
            if (p->mv.blueimpulse.vanish_timer == 0x3C) {
                vcApplyColAnim(p, 0x33, 0);
            } else if (p->mv.blueimpulse.vanish_timer == 0) {
                HSD_GObjFree(p->gobj);
            }
        }
    }
}

void vcBlueImpulseMove_Input(struct VcWork* p)
{
}

void vcBlueImpulseMove_Phys(struct VcWork* p)
{
}

void vcBlueImpulseMove_Coll(struct VcWork* p)
{
}
