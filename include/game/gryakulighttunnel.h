#ifndef _GAME_GRYAKULIGHTTUNNEL_H_
#define _GAME_GRYAKULIGHTTUNNEL_H_

/*
 * gryakulighttunnel (0x801002DC-0x801007FC; the DOL file string): prototypes of this file's functions.
 */

#include "types.h"

struct HSD_GObj;
struct HSD_GObj;
void grYakuLightTunnelIdle_Enter(struct HSD_GObj* gobj);
void grYakuLightTunnel_Trigger(struct HSD_GObj* gobj);

void grYakuLightTunnel_Create(struct HSD_GObj* gobj, s32 data_kind);

s32 fn_grYakuPushOutWallCtrl_IsActive(struct HSD_GObj* gobj);
void grYakuLightTunnel_Init(struct HSD_GObj* gobj, struct HSD_GObj* ground);

struct HSD_GObj;
void grYakuLightTunnelOpen_Anim(struct HSD_GObj* gobj);
void grYakuLightTunnelWait_Anim(struct HSD_GObj* gobj);
void grYakuLightTunnelClose_Anim(struct HSD_GObj* gobj);

#endif
