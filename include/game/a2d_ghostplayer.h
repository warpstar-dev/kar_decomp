#ifndef _GAME_A2D_GHOSTPLAYER_H_
#define _GAME_A2D_GHOSTPLAYER_H_

/*
 * GhostPlayer (vtable __vt__11GhostPlayer, Singleton<GhostPlayer>; built by __ct__11GhostPlayerFP6ArcHdr from "GHOST.tm", a
 * member at 0x9C8, a2d_gameobj.h; the ctor is in a2d_ghostplayer.cpp with GhostPlayer_FinishLap / GhostPlayer_Update): the replay ghost. Every 5th frame the position and heading go into
 * `record` (GhostPlayer_Update); while a `best` run is loaded the model follows it (cursor), the CONS_DIR_NULL joint takes the
 * camera eye and arrow_null the heading; at the end of a lap GhostPlayer_FinishLap keeps the shorter run as `best`. the ctor's view folded in (Singleton<GhostPlayer>
 * base, the model held by a kar::auto_ptr, the two vectors constructed empty). the file's Vector<GhostPoint> members
 * (assign, insert, reserve) are defined there too, so insert takes the vector and an unsigned count. C++ only.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "msl/vector_t.h"
#include "game/kar_cpp.h"
#include "game/singleton.h"

struct ArcHdr;          /* game/fl_dvd.h */

struct FL_JObj;
struct HSD_JObj;

/* a ghost point: position and heading */
struct GhostPoint {
    Vec pos;
    f32 ang;
    GhostPoint(const Vec3& p, f32 a) : pos(p), ang(a) {}
    GhostPoint& operator=(const GhostPoint& o)
    {
        pos = o.pos;
        ang = o.ang;
        return *this;
    }
};


struct GhostPlayer : Singleton<GhostPlayer> {
    kar::auto_ptr<FL_JObj> model;   /* 0x04 the GHOST.tm model */
    struct HSD_JObj* consDirJoint;  /* 0x08 "CONS_DIR_NULL" */
    struct HSD_JObj* arrowJoint;    /* 0x0C "arrow_null" */
    /* the point vectors as the ctor builds them: Vector<GhostPoint> under two levels with declared dtors; only that
     * nesting gives the ctor's register choice */
    typedef Vector<GhostPoint> Vec12;
    Vec12 record;                   /* 0x10 this run's points */
    Vec12 best;                     /* 0x1C the best run's points */
    GhostPoint* cursor;                     /* 0x28 the best-run point being followed */
    s32 x2C;
    u32 frame;                      /* 0x30 */
    u32 bestFrame;                  /* 0x34 the frame count of the lap kept as `best` */
    u8 var_discardLap;                      /* 0x38: set: the lap is not kept */
    GhostPlayer(ArcHdr* arc);
    ~GhostPlayer();
};                                  /* 0x3C */

extern "C" void GhostPlayer_FinishLap(GhostPlayer* s); /* a lap ends: a faster one replaces best */
extern "C" void GhostPlayer_Update(GhostPlayer* t, const Vec3* pos, const Vec3* dir); /* one frame: records, moves the model */

#endif
