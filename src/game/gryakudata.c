#include "types.h"
#include "game/gryakufuncs.h"
#include "game/lbarchive.h"
#include "game/lbdvd.h"
#include "game/stage.h"
#include "game/gryaku.h"
#include "game/gryakulib.h"

/* the creator of each common kind, then the descriptor of each kind (GroundYaku.kind); no code */
GrYakuCommonCreateFn var_grYakuCommonCreateFuncs[Gr_YakuKind_CommonTerminate] = {
    fn_grYakuDashZoneLong_Create,
    fn_grYakuDashZoneLong_CreateMoving,
    fn_grYakuDashZoneShort_Create,
    fn_grYakuDashZoneShort_CreateMoving,
    fn_grYakuDashZoneDirLong_Create,
    fn_grYakuDashZoneDirLong_CreateMoving,
    fn_grYakuDashZoneDirShort_Create,
    fn_grYakuDashZoneDirShort_CreateMoving,
    fn_grYakuSpinZoneLeft_Create,
    fn_grYakuSpinZoneLeft_CreateMoving,
    fn_grYakuSpinZoneRight_Create,
    fn_grYakuSpinZoneRight_CreateMoving,
    fn_grYakuCopyWheelZone_Create,
    fn_grYakuCopyWheelZone_CreateMoving,
    fn_grYakuJumpPanel_Create,
    fn_grYakuJumpPanel_CreateMoving,
};

GroundYakuFuncs* grYakuFuncTable[70] = {
    /* 0x00 */ &var_grYakuDashZoneLong_Funcs,
    /* 0x01 */ &var_grYakuDashZoneLong_Funcs,
    /* 0x02 */ &var_grYakuDashZoneShort_Funcs,
    /* 0x03 */ &var_grYakuDashZoneShort_Funcs,
    /* 0x04 */ &var_grYakuDashZoneDirLong_Funcs,
    /* 0x05 */ &var_grYakuDashZoneDirLong_Funcs,
    /* 0x06 */ &var_grYakuDashZoneDirShort_Funcs,
    /* 0x07 */ &var_grYakuDashZoneDirShort_Funcs,
    /* 0x08 */ &var_grYakuSpinZoneLeft_Funcs,
    /* 0x09 */ &var_grYakuSpinZoneLeft_Funcs,
    /* 0x0A */ &var_grYakuSpinZoneRight_Funcs,
    /* 0x0B */ &var_grYakuSpinZoneRight_Funcs,
    /* 0x0C */ &var_grYakuCopyWheelZone_Funcs,
    /* 0x0D */ &var_grYakuCopyWheelZone_Funcs,
    /* 0x0E */ &var_grYakuJumpPanel_Funcs,
    /* 0x0F */ &var_grYakuJumpPanel_Funcs,
    /* 0x10 */ &grYakuDownForceZone_Funcs,
    /* 0x11 */ &grYakuCatchZone_Funcs,
    /* 0x12 */ &var_grYakuReleaseZone_Funcs,
    /* 0x13 */ &var_grYakuContactZone_Funcs,
    /* 0x14 */ &grYakuRecoveryZone_Funcs,
    /* 0x15 */ &var_grYakuBreakDoor_Funcs,
    /* 0x16 */ &grYakuBreakHouse_Funcs,
    /* 0x17 */ &var_grYakuBreakHouseColosseum_Funcs,
    /* 0x18 */ &grYakuBreakCoral_Funcs,
    /* 0x19 */ &grYakuKind25_Funcs,
    /* 0x1A */ &grYakuKind26_Funcs,
    /* 0x1B */ &grYakuKind27_Funcs,
    /* 0x1C */ &grYakuBreakCoralGate_Funcs,
    /* 0x1D */ &grYakuBreakCoralStar_Funcs,
    /* 0x1E */ &grYakuBreakFan_Funcs,
    /* 0x1F */ &grYakuBreakIcicle_Funcs,
    /* 0x20 */ &grYakuBreakFloor_Funcs,
    /* 0x21 */ &grYakuBreakCollCoral_Funcs,
    /* 0x22 */ &grYakuBreakCollTree_Funcs,
    /* 0x23 */ &grYakuBreakCollStone_Funcs,
    /* 0x24 */ &grYakuBreakHpCollDoor_Funcs,
    /* 0x25 */ &grYakuKind37_Funcs,
    /* 0x26 */ &grYakuBreakHpCollHouse_Funcs,
    /* 0x27 */ &var_grYakuIcePillar_Funcs,
    /* 0x28 */ &grYakuBreakRock_Funcs,
    /* 0x29 */ &grYakuRotJumpHill_Funcs,
    /* 0x2A */ &grYakuRotJumpHillCtrl_Funcs,
    /* 0x2B */ &grYakuInvisibleBall_Funcs,
    /* 0x2C */ &grYakuRisingCube_Funcs,
    /* 0x2D */ &grYakuRisingCubeCtrl_Funcs,
    /* 0x2E */ &grYakuGondola_Funcs,
    /* 0x2F */ &var_grYakuGondolaCtrl_Funcs,
    /* 0x30 */ &grYakuCannon_Funcs,
    /* 0x31 */ &grYakuPushOutWall_Funcs,
    /* 0x32 */ &grYakuPushOutWallCtrl_Funcs,
    /* 0x33 */ &grYakuLightTunnel_Funcs,
    /* 0x34 */ &grYakuPillar_Funcs,
    /* 0x35 */ &grYakuPillarCtrl_Funcs,
    /* 0x36 */ &grYakuAnimFloor_Funcs,
    /* 0x37 */ &var_grYakuSwingFloor_Funcs,
    /* 0x38 */ &var_grYakuTimedGate_Funcs,
    /* 0x39 */ &grYakuLaserGate_Funcs,
    /* 0x3A */ &grYakuLaserGateCtrl_Funcs,
    /* 0x3B */ &var_grYakuEnemyMover_Funcs,
    /* 0x3C */ &grYakuKind60_Funcs,
    /* 0x3D */ &var_grYakuTimedMotion_Funcs,
    /* 0x3E */ &var_grYakuPointPanel_Funcs,
    /* 0x3F */ &var_grYakuPointTarget_Funcs,
    /* 0x40 */ &var_grYakuAirGliderMarker_Funcs,
    /* 0x41 */ &grYakuStationFire_Funcs,
    /* 0x42 */ &grYakuSecretChamber_Funcs,
    /* 0x43 */ &grYakuUFO_Funcs,
    /* 0x44 */ &Lighthouse_Funcs,
    /* 0x45 */ &grYakuWhispyWoods_Funcs,
};

/* Yakumono archive loading (grLoadYakumonoCommon, grLoadYakumonoMain, grPreloadYakumono). The four strings are defined, not
 * literals: a literal order would put each function's two strings together. */

/* the two archive names, then their root symbols */
char String__YkCommon_dat[] = "YkCommon.dat";
char String__Yakumono_dat[] = "Yakumono.dat";

void grLoadYakumonoCommon(void) {
    if (ykDataCommon == NULL) {
        lbLoadArchive(0, String__YkCommon_dat, &ykDataCommon, "ykDataCommon", 0);
    }
}

void grLoadYakumonoMain(void) {
    if (ykDataAll == NULL) {
        lbLoadArchive(0, String__Yakumono_dat, &ykDataAll, "ykDataAll", 0);
    }
}

/* kind: the stage kind Preload_StageFiles hands every preload, passed straight on */
void grPreloadYakumono(s32 kind) {
    if (stGetYakumono(kind) != 0) {
        lbDvd_CreatePreloadEntry(2, String__Yakumono_dat, 4, 4, 0, 1, 8, 0x10, 0);
    }
}
