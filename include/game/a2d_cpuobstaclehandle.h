#ifndef _GAME_A2D_CPUOBSTACLEHANDLE_H_
#define _GAME_A2D_CPUOBSTACLEHANDLE_H_

#include "types.h"
#include "game/a2d_base.h" /* CpuObstacleMgr */

/*
 * CpuObstacleHandle: a handle on one obstacle of the CPU players' obstacle manager (no RTTI; named after its item), 4 bytes. Its
 * out-of-line ctor __ct__17CpuObstacleHandleFv clears it; its dtor __dt__17CpuObstacleHandleFv (self, flag) releases the item (CpuObstacleHandle_Disable), sets the
 * item's released and clears the handle. Owners embed it by value (BG0000::Bomb::cpuObstacle) or in arrays
 * (__construct_array(.., __ct__17CpuObstacleHandleFv, __dt__17CpuObstacleHandleFv, 4, n)).
 * The item is a CpuObstacleMgr::CpuObstacle (game/a2d_effector.h): CpuObstacleHandle_SetJObj / CpuObstacleHandle_SetPos fill the handle with one
 * (CpuObstacle** arguments), CpuObstacleHandle_Disable / CpuObstacleHandle_Enable clear / set its active and the dtor sets its released.
 */
extern "C" {
void CpuObstacleHandle_Disable(CpuObstacleMgr::CpuObstacle** handle);
void CpuObstacleHandle_Enable(CpuObstacleMgr::CpuObstacle** handle);
void CpuObstacleHandle_SetId(CpuObstacleMgr::CpuObstacle** handle, s32 id);
void CpuObstacleHandle_SetRadius(CpuObstacleMgr::CpuObstacle** handle, f32 radius);
void CpuObstacleHandle_MoveTo(CpuObstacleMgr::CpuObstacle** handle, Vec3* pos);
void CpuObstacleHandle_SetJObj(CpuObstacleMgr::CpuObstacle** handle, s32 id, struct HSD_JObj* jobj, f32 radius);
void CpuObstacleHandle_SetPos(CpuObstacleMgr::CpuObstacle** handle, s32 id, Vec3* pos, f32 radius);
}

struct CpuObstacleHandle {
    CpuObstacleMgr::CpuObstacle* item; /* 0x00 */
    CpuObstacleHandle();
    ~CpuObstacleHandle();
};                          /* 0x04 */

#endif
