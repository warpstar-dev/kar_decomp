#ifndef GAME_GRYAKUFUNCS_H
#define GAME_GRYAKUFUNCS_H

#include "game/grwork.h"
#include "sysdolphin/baselib/gobj.h"

/* the creators of the kinds below Gr_YakuKind_CommonTerminate and the descriptor of every kind: the rows of the two
 * tables of gryakudata.c */

typedef HSD_GObj* (*GrYakuCommonCreateFn)(HSD_GObj* ground, s32 kind, s32 data_kind);

extern GrYakuCommonCreateFn var_grYakuCommonCreateFuncs[Gr_YakuKind_CommonTerminate];

HSD_GObj* fn_grYakuDashZoneLong_Create(HSD_GObj* gobj, s32 kind, s32 data_kind);
HSD_GObj* fn_grYakuDashZoneLong_CreateMoving(HSD_GObj* gobj, s32 kind, s32 data_kind);
HSD_GObj* fn_grYakuDashZoneShort_Create(HSD_GObj* gobj, s32 kind, s32 data_kind);
HSD_GObj* fn_grYakuDashZoneShort_CreateMoving(HSD_GObj* gobj, s32 kind, s32 data_kind);
HSD_GObj* fn_grYakuDashZoneDirLong_Create(HSD_GObj* ground, s32 kind, s32 data_kind);
HSD_GObj* fn_grYakuDashZoneDirLong_CreateMoving(HSD_GObj* ground, s32 kind, s32 data_kind);
HSD_GObj* fn_grYakuDashZoneDirShort_Create(HSD_GObj* ground, s32 kind, s32 data_kind);
HSD_GObj* fn_grYakuDashZoneDirShort_CreateMoving(HSD_GObj* ground, s32 kind, s32 data_kind);
HSD_GObj* fn_grYakuSpinZoneLeft_Create(HSD_GObj* ground, s32 kind, s32 data_kind);
HSD_GObj* fn_grYakuSpinZoneLeft_CreateMoving(HSD_GObj* ground, s32 kind, s32 data_kind);
HSD_GObj* fn_grYakuSpinZoneRight_Create(HSD_GObj* ground, s32 kind, s32 data_kind);
HSD_GObj* fn_grYakuSpinZoneRight_CreateMoving(HSD_GObj* ground, s32 kind, s32 data_kind);
HSD_GObj* fn_grYakuCopyWheelZone_Create(HSD_GObj* ground, s32 kind, s32 data_kind);
HSD_GObj* fn_grYakuCopyWheelZone_CreateMoving(HSD_GObj* ground, s32 kind, s32 data_kind);
HSD_GObj* fn_grYakuJumpPanel_Create(HSD_GObj* ground, s32 kind, s32 data_kind);
HSD_GObj* fn_grYakuJumpPanel_CreateMoving(HSD_GObj* ground, s32 kind, s32 data_kind);

extern GroundYakuFuncs var_grYakuDashZoneLong_Funcs;
extern GroundYakuFuncs var_grYakuDashZoneShort_Funcs;
extern GroundYakuFuncs var_grYakuDashZoneDirLong_Funcs;
extern GroundYakuFuncs var_grYakuDashZoneDirShort_Funcs;
extern GroundYakuFuncs var_grYakuSpinZoneLeft_Funcs;
extern GroundYakuFuncs var_grYakuSpinZoneRight_Funcs;
extern GroundYakuFuncs var_grYakuCopyWheelZone_Funcs;
extern GroundYakuFuncs var_grYakuJumpPanel_Funcs;
extern GroundYakuFuncs grYakuDownForceZone_Funcs;
extern GroundYakuFuncs grYakuCatchZone_Funcs;
extern GroundYakuFuncs var_grYakuReleaseZone_Funcs;
extern GroundYakuFuncs var_grYakuContactZone_Funcs;
extern GroundYakuFuncs grYakuRecoveryZone_Funcs;
extern GroundYakuFuncs var_grYakuBreakDoor_Funcs;
extern GroundYakuFuncs grYakuBreakHouse_Funcs;
extern GroundYakuFuncs var_grYakuBreakHouseColosseum_Funcs;
extern GroundYakuFuncs grYakuBreakCoral_Funcs;
extern GroundYakuFuncs grYakuKind25_Funcs;
extern GroundYakuFuncs grYakuKind26_Funcs;
extern GroundYakuFuncs grYakuKind27_Funcs;
extern GroundYakuFuncs grYakuBreakCoralGate_Funcs;
extern GroundYakuFuncs grYakuBreakCoralStar_Funcs;
extern GroundYakuFuncs grYakuBreakFan_Funcs;
extern GroundYakuFuncs grYakuBreakIcicle_Funcs;
extern GroundYakuFuncs grYakuBreakFloor_Funcs;
extern GroundYakuFuncs grYakuBreakCollCoral_Funcs;
extern GroundYakuFuncs grYakuBreakCollTree_Funcs;
extern GroundYakuFuncs grYakuBreakCollStone_Funcs;
extern GroundYakuFuncs grYakuBreakHpCollDoor_Funcs;
extern GroundYakuFuncs grYakuKind37_Funcs;
extern GroundYakuFuncs grYakuBreakHpCollHouse_Funcs;
extern GroundYakuFuncs var_grYakuIcePillar_Funcs;
extern GroundYakuFuncs grYakuBreakRock_Funcs;
extern GroundYakuFuncs grYakuRotJumpHill_Funcs;
extern GroundYakuFuncs grYakuRotJumpHillCtrl_Funcs;
extern GroundYakuFuncs grYakuInvisibleBall_Funcs;
extern GroundYakuFuncs grYakuRisingCube_Funcs;
extern GroundYakuFuncs grYakuRisingCubeCtrl_Funcs;
extern GroundYakuFuncs grYakuGondola_Funcs;
extern GroundYakuFuncs var_grYakuGondolaCtrl_Funcs;
extern GroundYakuFuncs grYakuCannon_Funcs;
extern GroundYakuFuncs grYakuPushOutWall_Funcs;
extern GroundYakuFuncs grYakuPushOutWallCtrl_Funcs;
extern GroundYakuFuncs grYakuLightTunnel_Funcs;
extern GroundYakuFuncs grYakuPillar_Funcs;
extern GroundYakuFuncs grYakuPillarCtrl_Funcs;
extern GroundYakuFuncs grYakuAnimFloor_Funcs;
extern GroundYakuFuncs var_grYakuSwingFloor_Funcs;
extern GroundYakuFuncs var_grYakuTimedGate_Funcs;
extern GroundYakuFuncs grYakuLaserGate_Funcs;
extern GroundYakuFuncs grYakuLaserGateCtrl_Funcs;
extern GroundYakuFuncs var_grYakuEnemyMover_Funcs;
extern GroundYakuFuncs grYakuKind60_Funcs;
extern GroundYakuFuncs var_grYakuTimedMotion_Funcs;
extern GroundYakuFuncs var_grYakuPointPanel_Funcs;
extern GroundYakuFuncs var_grYakuPointTarget_Funcs;
extern GroundYakuFuncs var_grYakuAirGliderMarker_Funcs;
extern GroundYakuFuncs grYakuStationFire_Funcs;
extern GroundYakuFuncs grYakuSecretChamber_Funcs;
extern GroundYakuFuncs grYakuUFO_Funcs;
extern GroundYakuFuncs Lighthouse_Funcs;
extern GroundYakuFuncs grYakuWhispyWoods_Funcs;

#endif
