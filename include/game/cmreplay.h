#ifndef _GAME_CMREPLAY_H_
#define _GAME_CMREPLAY_H_

/*
 * cmreplay (0x800C2BF4-0x800C9294; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"
#include "game/cmwork.h"
#include "game/grcoursespline.h"

struct CmRegion;
struct CmRegion* camReplayGetRegions(void); /* grGetCamRegions(), the stage's CmRegion array (the db camera block table) */
s32 camReplayGetRegionNum(void);              /* grGetCamRegionNum(), their count */
s32 camReplayIsEnteringRegion(s32 a, struct CmRegion* b);
s32 camReplayIsInRegion(s32 a, struct CmRegion* b);

struct CmMainData;
struct CmCameraParam;
s32 camReplayRegionUpdate(struct CmMainData* a, struct CmCameraParam* out);

/* one replay camera type (var_cmReplayTypeDescs[7], indexed by CmReplaySel.type): pick returns a selection (type -1 =
 * none), apply starts it, update drives the view each frame (camReplayUpdateShot); weight / group / var_can_repeat
 * steer the random choice (camReplayPickShot), limit is the frames before a re-pick (-1 none; camReplayRegionApply
 * patches type 6's from its region). */
typedef struct CmReplayTypeDesc {
    CmReplaySel (*pick)(CmMainData* p);
    s32 (*apply)(CmMainData* p, CmReplaySel sel);
    s32 (*update)(CmMainData* p, CmCameraParam* out);
    u8 weight;
    u8 group;
    s16 limit;
    u8 var_long_blend : 1; /* camReplayThink: restart the hold timers on apply */
    u8 b40 : 1;
    u8 var_can_repeat : 1; /* camReplayPickShot: may be picked again right after itself */
    u8 : 5;
    u8 pad11[3];
} CmReplayTypeDesc;

/* the replay camera's own functions (cmreplay.c declared them ahead of its type table) */
f32 camReplayGetZoomStick(CmMainData* o);
s32 camReplayCheckRegion(s32 player, CmRegion* region, s32 arg2);
s32 camReplayGetPlayer(CmMainData* p);
CmReplaySel camReplayFrontPick(CmMainData* p);
s32 camReplayFrontApply(CmMainData* a, CmReplaySel b);
s32 camReplayFrontUpdate(CmMainData* a, CmCameraParam* out);
CmReplaySel camReplayOrbitPick(CmMainData* p);
s32 camReplayOrbitApply(CmMainData* a, CmReplaySel b);
s32 camReplayOrbitUpdate(CmMainData* a, CmCameraParam* out);
CmReplaySel camReplayPanPick(CmMainData* p);
s32 camReplayPanApply(CmMainData* a, CmReplaySel b);
s32 camReplayPanUpdate(CmMainData* a, CmCameraParam* out);
CmReplaySel camReplayGroupPick(CmMainData* p);
s32 camReplayGroupApply(CmMainData *a, CmReplaySel b);
s32 camReplayGroupUpdate(CmMainData* a, CmCameraParam* out);
CmReplaySel fn_camReplayWatchPick(CmMainData* p);
s32 fn_camReplayWatchApply(CmMainData* a, CmReplaySel b);
s32 fn_camReplayWatchUpdate(CmMainData* a, CmCameraParam* out);
CmReplaySel camReplayDragPick(CmMainData* p);
s32 camReplayDragApply(CmMainData* a, CmReplaySel b);
s32 camReplayDragUpdate(CmMainData* a, CmCameraParam* out);
CmReplaySel camReplayRegionPick(CmMainData* p);
s32 camReplayRegionApply(CmMainData* a, CmReplaySel b);
f32 camReplayGetCourseRate(Vec3* pos, CoursePos* sp);
s32 camReplayBlend(CmMainData* c, CmCameraParam* a, CmCameraParam* b, CmCameraParam* out);
s32 camReplayUpdateShot(CmMainData* data);
CmReplaySel camReplayPickShot(CmMainData* p, CmReplaySel cur);
s32 camReplayThink(CmMainData* p, u8 pad);
void camReplayUpdateGoal(CmMainData* c, s32 reset);
void camReplayUpdateView(CmMainData* c);

#endif
