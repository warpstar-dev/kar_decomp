#include "types.h"
#include "sysdolphin/baselib/hsdproto.h"
#include "game/vcdata.h"
#include "game/vcwork.h"
#include "game/grlib.h"
#include "game/mpcoll.h"
#include "game/machine.h"

s32 Machine_CheckFallDeath(VcWork* p) {
    s32 r;
    CoursePos* v;
    if (!p->wait_stop && !p->fall_death) {
        r = mpGetLocalDeadZone(p->env_sphere);
        if (grIsInvalidZone(r) == 0) {
            Machine_SetFallDead(p, r, &p->course_pos);
            return 1;
        }
        if (grGetDistToBounds(&p->pos) < 0.0f) {
            v = p->off_course ? &p->last_course_pos : &p->course_pos;
            Machine_SetFallDead(p, r, v);
            return 1;
        }
    }
    return 0;
}

void Machine_SetFallDead(VcWork* p, s32 dead_zone, CoursePos* v) {
    f32 d;
    if (p->rider_gobj != NULL) {
        p->mv.falldeath.dead_zone = dead_zone;
        p->mv.falldeath.respawn_pos = *v;
        p->mv.falldeath.fall_timer = stc_vcCommonParam->fall_death_frames;
        if (vcKindDescTable[p->kind]->falldeath_enter != NULL) {
            vcKindDescTable[p->kind]->falldeath_enter(p);
        }
        p->fall_death = 1;
        vcClearKnockbackVel(p);
        d = p->vel.x * p->gravity_dir.x + p->vel.y * p->gravity_dir.y + p->vel.z * p->gravity_dir.z;
        if (d < 0.0f) {
            p->vel.x = p->vel.y = p->vel.z = 0.0f;
        } else {
            p->vel.x = p->gravity_dir.x * d;
            p->vel.y = p->gravity_dir.y * d;
            p->vel.z = p->gravity_dir.z * d;
        }
        vcDisableColl(p);
        p->no_arrow = 1;
        p->no_trail |= 1;
        vcApplyCamFlash(p, 0xB, 0, 0, vcGetRiderPly(p));
    } else {
        HSD_GObjFree(p->gobj);
    }
}

void vcFallDeath_Anim(VcWork* p) {
    if (vcRebirth_CheckEnter(p) == 0) {
        if (p->mv.falldeath.fall_timer != 0) {
            p->mv.falldeath.fall_timer = p->mv.falldeath.fall_timer - 1;
            if (p->mv.falldeath.fall_timer == 0) {
                vcClearAllVel(p);
            }
        }
    }
}
