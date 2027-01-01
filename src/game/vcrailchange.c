#include "types.h"
#include "game/vcwork.h"
#include "game/vcdata.h"
#include "game/grlib.h"
#include "game/machine.h"
#include "game/plclearcheckerlib.h"

static inline void count(VcWork* p)
{
    f32 v = p->nml_stickY;
    f32 lim = stc_vcCommonParam->stick_tilt_y;
    if (v >= lim) {
        p->mv.rail.stick_down_frames = 0;
        p->mv.rail.stick_up_frames++;
    } else if (v <= -lim) {
        p->mv.rail.stick_up_frames = 0;
        p->mv.rail.stick_down_frames++;
    } else {
        p->mv.rail.stick_down_frames = 0;
        p->mv.rail.stick_up_frames = 0;
    }
}

s32 vcCheckRailChange(VcWork* p)
{
    s32 n;
    count(p);
    n = stc_vcCommonParam->rail_stick_frames;
    if (p->mv.rail.stick_up_frames == n) {
        return grGetRailUpLeapTarget(p->mv.rail.rail_id, p->mv.rail.param);
    }
    if (p->mv.rail.stick_down_frames == n) {
        return grGetRailDownLeapTarget(p->mv.rail.rail_id, p->mv.rail.param);
    }
    return -1;
}

void vcStartRailChange(VcWork* p, s32 rail_id)
{
    p->on_rail = 1;
    p->mv.rail.rail_id = rail_id;
    p->mv.rail.rail_change_timer = vcGetAnimFrames(p, p->motion.id);
    vcUpdateRailFrame(p);
    p->mv.rail.blend_offset.x = p->pos.x - p->mv.rail.pos.x;
    p->mv.rail.blend_offset.y = p->pos.y - p->mv.rail.pos.y;
    p->mv.rail.blend_offset.z = p->pos.z - p->mv.rail.pos.z;
    p->mv.rail.blend_frames = p->mv.rail.rail_change_timer;
    vcClearBumpOffset(p);
    plRecordRail(vcGetRiderPly(p), rail_id);
}

BOOL vcTickRailChangeTimer(VcWork* p)
{
    p->mv.rail.rail_change_timer = p->mv.rail.rail_change_timer - 1;
    return p->mv.rail.rail_change_timer == 0;
}

void vcUpdateRailStickFrames(VcWork* p)
{
    f32 v = p->nml_stickY;
    f32 lim = stc_vcCommonParam->stick_tilt_y;
    if (v >= lim) {
        p->mv.rail.stick_down_frames = 0;
        p->mv.rail.stick_up_frames++;
    } else if (v <= -lim) {
        p->mv.rail.stick_up_frames = 0;
        p->mv.rail.stick_down_frames++;
    } else {
        p->mv.rail.stick_down_frames = 0;
        p->mv.rail.stick_up_frames = 0;
    }
}
