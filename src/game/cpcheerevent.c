#include "types.h"
#include "game/cpdata.h"
#include "game/rdwork.h"
#include "game/wnwork.h"
#include "game/rider.h"
#include "game/vcwork.h"
#include "game/gmglobal.h"
#include "game/itdata.h"
#include "game/greventgenerator.h"
#include "game/plclearchecker.h"
#include "game/plclearcheckerlib.h"
#include "game/gryakulib.h"
#include "game/grlib.h"

void cpCheerGoal(s32 a, s32 b) {
    switch (b) {
    case 0:
        cpCheerRequestForPlayer(Cp_Cheer_kansei_l, a, 1);
        break;
    case 1:
        cpCheerRequestForPlayer(Cp_Cheer_kansei_m, a, 0);
        break;
    case 2:
        cpCheerRequestForPlayer(Cp_Cheer_appl_l, a, 0);
        break;
    case 3:
        cpCheerRequestForPlayer(Cp_Cheer_appl_l, a, 0);
        break;
    }
}

void cpCheerPerfectLanding(s32 i) {
    CpCheerPlayer* p = &cpCheerState.pl[i];
    if (p->super_jump) {
        cpCheerRequestForPlayer(Cp_Cheer_doyo_s, i, 0);
    } else if (p->air_frames > 0xF0) {
        cpCheerRequestForPlayer(Cp_Cheer_appl_l, i, 0);
    } else if ((f32)p->air_frames > 90.0f) {
        cpCheerRequestForPlayer(Cp_Cheer_appl_s, i, 0);
    }
}

void cpCheerRiderWeaponHit(RdWork* a, WnWork* b) {
    switch (b->kind) {
    case 4:
        cpCheerRequestForPlayer(Cp_Cheer_doyo_l, a->player, 0);
        break;
    case 10:
        cpCheerRequestForPlayer(Cp_Cheer_doyo_s, a->player, 0);
        break;
    }
}

void cpCheerMachineWeaponHit(VcWork* p, WnWork* weapon) {
    switch (weapon->kind) {
    case 4:
        if (p->rider_gobj != NULL) {
            cpCheerRequestForPlayer(Cp_Cheer_doyo_l, RiderGObj_GetPly(p->rider_gobj), 0);
        }
        break;
    case 10:
        if (p->rider_gobj != NULL) {
            cpCheerRequestForPlayer(Cp_Cheer_doyo_s, RiderGObj_GetPly(p->rider_gobj), 0);
        }
        break;
    }
}

void cpCheerTimeUp(void) {
    if (gmGetRule() == 5) {
        cpCheerState.sfx_timer = 30;
    }
}

void cpCheerRiderKO(s32 i) {
    s32 r = (s8)gmGetRule();
    cpCheerState.pl[i].var_ko = TRUE;
    if (r != 5) {
        cpCheerRequestForPlayer(Cp_Cheer_kansei_l, i, 0);
    }
}

void cpCheerGetOn(s32 i) {
    CpCheerPlayer* p = &cpCheerState.pl[i];
    if (gmGetRule() == 5 && p->var_ko) {
        cpCheerRequestForPlayer(Cp_Cheer_appl_l, i, 0);
    }
    p->var_ko = 0;
}

void cpCheerFallDeath(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_doyo_l, x, 0);
}

void cpCheerSleepGet(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_doyo_s, x, 0);
}

void cpCheerBombGet(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_doyo_s, x, 0);
}

void cpCheerPlasmaShot(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_kansei_m, x, 0);
}

void cpCheerSleepEnd(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_kansei_m, x, 0);
}

void cpCheerLap(s32 a, s32 b) {
    if (gmGetRule() == 3) {
        if (b != 0) {
            cpCheerRequestForPlayer(Cp_Cheer_kansei_m, a, 0);
        } else {
            cpCheerRequestForPlayer(Cp_Cheer_appl_s, a, 0);
        }
    } else if (b != 0) {
        cpCheerRequestForPlayer(Cp_Cheer_appl_l, a, 0);
    }
}

void cpCheerDeathReturn(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_appl_l, x, 0);
}

void cpCheerGetOffDamage(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_doyo_s, x, 0);
}

void cpCheerPointStrikeGet(s32 port) {
    cpCheerRequestForPlayer(Cp_Cheer_appl_s, port, 0);
}

void cpCheerPointStrikeMax(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_kansei_l, x, 0);
}

void cpCheerPointStrikeFail(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_doyo_l, x, 0);
}

void cpCheerDashRing(s32 x) {
    if (gmGetRule() == 5) {
        cpCheerRequestForPlayer(Cp_Cheer_appl_l, x, 0);
    }
}

void cpCheerItemGet(s32 a, s32 b, s32 c, s32 d) {
    s32 rule = gmGetRule();
    s32 x = CityEvent_GetActiveKind();
    if (rule != 5) {
        return;
    }
    switch (b) {
    case 0x19:
        cpCheerRequestForPlayer(Cp_Cheer_doyo_s, a, 0);
        break;
    case 0x1A:
        cpCheerRequestForPlayer(Cp_Cheer_doyo_l, a, 0);
        break;
    }
    if (x == 0xD) {
        if (d == 0x14) {
            cpCheerRequestForPlayer(Cp_Cheer_appl_s, a, 0);
        } else if (b >= 3 && b <= 0x14 && CityItem_IsGoodPatch(b) == 1) {
            cpCheerRequestForPlayer(Cp_Cheer_appl_l, a, 0);
        }
    } else if (x == 0xF) {
        if (d == 0x18) {
            cpCheerRequestForPlayer(Cp_Cheer_doyo_s, a, 0);
        } else if (b >= 3 && b <= 0x14 && CityItem_IsGoodPatch(b) == 1) {
            cpCheerRequestForPlayer(Cp_Cheer_appl_l, a, 0);
        }
    }
    switch (c) {
    case 8:
        if (b == 0x14) {
            cpCheerRequestForPlayer(Cp_Cheer_kansei_l, a, 0);
        }
        break;
    }
}

void cpCheerPatchGet(s32 a, s32 b) {
    if (gmGetRule() == 5) {
        if (b != 0) {
            cpCheerRequestForPlayer(Cp_Cheer_kansei_m, a, 0);
        } else {
            cpCheerRequestForPlayer(Cp_Cheer_doyo_l, a, 0);
        }
    }
}

void cpCheerLegendaryMachine(s32 a, s32 b) {
    switch (b) {
    case 1:
        cpCheerRequestForPlayer(Cp_Cheer_appl_s, a, 0);
        break;
    case 2:
        cpCheerRequestForPlayer(Cp_Cheer_appl_l, a, 0);
        break;
    case 3:
        cpCheerRequestForPlayer(Cp_Cheer_doyo_l, a, 0);
        break;
    case 4:
        cpCheerRequestForPlayer(Cp_Cheer_kansei_l, a, 0);
        cpCheerRequestForPlayer(Cp_Cheer_appl_l, a, 0);
        break;
    case 5:
        cpCheerRequestForPlayer(Cp_Cheer_kansei_l, a, 0);
        break;
    }
}

void cpCheerFullHeal(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_kansei_s, x, 0);
}

s32 var_cpCheerEventRequests[] = { 6, 6, 3, 3, 6, 1, 3, 6, 1, 1, -1, 6, 3, 6, 6, 6 };

void cpCheerEventStart(s32 i) {
    cpCheerRequest(var_cpCheerEventRequests[i], 0);
}

void cpCheerDamage(s32 b, s32 i) {
    CpCheerState* s = &cpCheerState;
    if (i >= 8) {
        i = 0;
    }
    if (s->ent[i].players & (1 << b)) {
        return;
    }
    s->ent[i].count++;
    s->ent[i].players |= (1 << b);
}

void cpCheerShuffle(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_appl_s, x, 0);
}

void cpCheerYakuBreak(s32 a, s32 kind) {
    s32 r = -1;
    s32 i;
    s32 cnt = 0;
    if (kind == 0x26 || kind == 0x21 || kind == 0x22) {
        for (i = 0; i < 4; i++) {
            if (plGetPKind(i) != 4) {
                cnt += plGetYakuBreakNumKind(i, kind);
            }
        }
    }
    switch (kind) {
    case 0x1D:
        r = 6;
        break;
    case 0x20:
        r = 2;
        break;
    case 0x26:
        if (cnt == gryakulib_GetStageYakuNum(kind)) {
            r = 5;
        } else {
            r = 0;
        }
        break;
    case 0x21:
        if (cnt == gryakulib_GetStageYakuNum(kind)) {
            r = 4;
        }
        break;
    case 0x22:
        if (cnt == gryakulib_GetStageYakuNum(kind)) {
            r = 4;
        }
        break;
    case 0x28:
        r = 1;
        break;
    }
    if (r != -1) {
        cpCheerRequestForPlayer(r, a, 0);
    }
}

void cpCheerUpdateZone(s32 idx, s32 face) {
    CpCheerPlayer* f = &cpCheerState.pl[idx];
    if (face == -1) {
        f->var_on_sky_garden = 0;
        f->var_on_kansei = 0;
        f->var_on_doyo = 0;
        return;
    }
    if (grIsSkyGardenFace(face) != 0) {
        if (!f->var_on_sky_garden) {
            plSetSkyGarden(idx);
            cpCheerRequestForPlayer(Cp_Cheer_kansei_m, idx, 0);
            f->var_on_sky_garden = 1;
        }
    } else {
        f->var_on_sky_garden = 0;
    }
    if (grIsKanseiFace(face) != 0) {
        if (!f->var_on_kansei) {
            cpCheerRequestForPlayer(Cp_Cheer_kansei_m, idx, 0);
            f->var_on_kansei = 1;
        }
    } else {
        f->var_on_kansei = 0;
    }
    if (grIsDoyoFace(face) != 0) {
        if (!f->var_on_doyo) {
            cpCheerRequestForPlayer(Cp_Cheer_doyo_l, idx, 0);
            f->var_on_doyo = 1;
        }
    } else {
        f->var_on_doyo = 0;
    }
}

void cpCheerRecoveryZone(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_doyo_l, x, 0);
}

void fn_cpCheerBoardFormation(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_kansei_m, x, 0);
}

void cpCheerPlainsHole(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_appl_s, x, 0);
}

void cpCheerDoyoLift(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_doyo_l, x, 0);
}

void cpCheerKanseiLift(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_kansei_s, x, 0);
}

void cpCheerStationFireHit(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_doyo_l, x, 0);
}

void cpCheerStationFireRail(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_doyo_s, x, 0);
}

void cpCheerWhispyWoods(s32 x) {
    cpCheerRequestForPlayer(Cp_Cheer_doyo_l, x, 0);
}
