#ifndef _GAME_A2D_COURSEPOLICY_H_
#define _GAME_A2D_COURSEPOLICY_H_

/* Course::ControlPolicy as the class it is. Every slot is written
 * in the class body: each file that builds a BGxxxx has its own copies of them and of the table, the linker keeps the first. The casts put
 * Course's records where this header stands among a file's class records: behind game/a2d_effectlists.h. */

#include "game/a2d_base.h"

class Course::ControlPolicy {
public:
    virtual ~ControlPolicy() {}
    virtual void Update() {}
    virtual void Draw() {}
    virtual u32 GetYakumono() { return dynamic_cast<Course*>(Singleton<Course>::instance)->yakumono; }
    virtual u8 IsYakumonoOn() { return dynamic_cast<Course*>(Singleton<Course>::instance)->yakumono != 0; }
    virtual u8 IsFreeRun() { return dynamic_cast<Course*>(Singleton<Course>::instance)->freeRun; }
    virtual void OnWallHit(WallQuery* q) {}
    virtual void OnGroundHit(GroundQuery* q) {}
    virtual void OnSegmentHit(SegmentQuery* q) {}
};

#endif
