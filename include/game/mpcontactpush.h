#ifndef _KAR_GAME_MPCONTACTPUSH_H_
#define _KAR_GAME_MPCONTACTPUSH_H_

#include "types.h"
#include "dolphin/mtxtypes.h"

/* a per-frame ground push (0x20), the same block in the machine (VcWork.ground_push / conveyor_push) and the rider
 * (RdWork.ground_push / conveyor_push). push = the contact's displacement times its rate (mpGetFaceMoveDelta for the
 * moving-ground push, mpGetConveyorSpeed for the conveyor push), added to pos by the physics step (VcWork: machine.c;
 * RdWork: Rider_Phys) and taken out of the move delta (vcmap.c / Rider_GroundEnvColl); id = the ground face id it
 * came from (VcWork.cur_ground_tri / probe_tri, RdWork cur_ground_tri; -1 = none); prev_push / prev_id = last frame's
 * copies (vcShadowThink / Rider_UpdatePrevPos). When prev_id is a conveyor face and id is none or on another conveyor
 * (fn_grIsConveyorFace / grIsConveyorFaceChanged), prev_push - push is added to accel (vcstarmove.c addDiff,
 * vcwheelmove.c, Rider_UpdateGroundPush / Rider_UpdateConveyorPush). It is shared with RdWork. */
typedef struct MpContactPush {
    Vec3 push;
    Vec3 prev_push;
    s32 id;
    s32 prev_id;
} MpContactPush;

#endif
