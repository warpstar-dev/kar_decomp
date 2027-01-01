#ifndef _GAME_A2D_RUMBLEINFO_H_
#define _GAME_A2D_RUMBLEINFO_H_

/*
 * RumbleInfo : Singleton<RumbleInfo> (RTTI: vtable __vt__10RumbleInfo 804BE260, 1 slot, the dtor
 * __dt__10RumbleInfoFv; Singleton<RumbleInfo>::__vt 804BE26C). The a2d rumble-curve table
 * (RumbleInfo_GetByName, game/a2d_bginfo.h), next to RumbleMgr (game/a2d_rumble.h, vtable 804BE2A8).
 *
 * The pad library's rumble block (PadLibData::rumble_info, sysdolphin/baselib/controller.h) has the same name in melee; it is
 * HSD_RumbleInfo here, since files of the game include both.
 */

#include "game/singleton.h"
#include "game/a2d_linearcurve.h"

extern "C++" {
/* ctor inlined in the GameModeOperate_Component ctor (a2d_gamemodeoperate.cpp) */
struct RumbleInfo : Singleton<RumbleInfo> {
    RumbleInfo() { }
    ~RumbleInfo();
};
typedef struct RumbleInfo RumbleInfo;
}

extern "C" {
u32 RumbleInfo_GetNum(RumbleInfo* self);
void RumbleInfo_RegisterCurves(RumbleInfo* self);
void RumbleInfo_Print(RumbleInfo* self);
LinearCurve RumbleInfo_GetCurve(RumbleInfo* self, s32 id);   /* the curve of entry id */
}

#endif
