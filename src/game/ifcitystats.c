#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/ifwork.h"
#include "game/gmglobal.h"
#include "game/plclearchecker.h"
#include "game/plstats.h"
#include "game/rdstate.h"
#include "game/plwork.h"

void ifShowCityStats(s32 i) {
    IfWork* w = ifGetWork();
    if (w->citystats_gobj[i] != NULL) {
        ifSetVisible(w->citystats_gobj[i]);
    }
}

void ifHideCityStats(s32 i) {
    IfWork* w = ifGetWork();
    if (w->citystats_gobj[i] != NULL) {
        ifSetHidden(w->citystats_gobj[i]);
    }
}

void ifUpdateVisibleItemIcons(HSD_GObj* gobj, s32 arg1, s32 arg2) {
    IfData* data = gobj->user_data;
    HSD_GObj* n;
    s32 i;
    s8 found;

    for (i = 0; i < 32; i++) {
        if (data->u.citystats.var_box_items[i] != NULL) {
            found = 0;
            for (n = HSD_GObjPLinkHead[13]; n != NULL; n = n->next) {
                if (data->u.citystats.var_box_items[i] == n) {
                    if (ifIsBoxIndicatorVisible(n, arg1, arg2) == 1) {
                        found = 1;
                    }
                    break;
                }
            }
            if (!found) {
                data->u.citystats.var_box_items[i] = NULL;
                ifRemoveBoxIndicator(n, arg1, arg2);
            }
        }
    }
    for (n = HSD_GObjPLinkHead[13]; n != NULL; n = n->next) {
        found = 0;
        for (i = 0; i < 32; i++) {
            if (data->u.citystats.var_box_items[i] != NULL && data->u.citystats.var_box_items[i] == n) {
                found = 1;
                break;
            }
        }
        if (!found && ifIsBoxIndicatorVisible(n, arg1, arg2) == 1) {
            for (i = 0; i < 32; i++) {
                if (data->u.citystats.var_box_items[i] == NULL) {
                    data->u.citystats.var_box_items[i] = n;
                    ifCreateBoxIndicator(n, arg1, arg2);
                    break;
                }
            }
        }
    }
}

static void ifCityStatsThink(HSD_GObj* gobj) {
    s32 idx;
    IfData* data;
    s32 sub;
    s8 v;
    PlBlk24 st;

    ifGetWork();
    data = gobj->user_data;
    if ((gmGetIntroState() == 0 || gmGetIntroState() == 4) && gmIsReplay() != 1) {
        idx = data->player;
        sub = data->view_player;
        v = plGetCopyShuffleKind(idx);
        if (v != -1) {
            if (data->u.citystats.abilityKind != v) {
                ifCreateAbilityHUD(idx, sub, 1);
                data->u.citystats.abilityKind = v;
            }
            v = -1;
        } else {
            v = plGetCopyKind(idx);
            if (v != -1) {
                if (data->u.citystats.abilityKind != v) {
                    ifCreateAbilityHUD(idx, sub, 0);
                    data->u.citystats.abilityKind = v;
                }
            } else {
                data->u.citystats.abilityKind = v;
            }
        }
        switch (v) {
        case COPYKIND_SLEEP:
            v = plIsShowKeylever(idx);
            if (data->u.citystats.keylever_shown != v) {
                if (v) {
                    ifCreateKeyLever(idx, sub);
                }
                data->u.citystats.keylever_shown = v;
            }
            break;
        case COPYKIND_BOMB:
            if (0.0f == data->u.citystats.keybom_shown) {
                ifCreateKeyBom(idx, sub);
                data->u.citystats.keybom_shown = 1.0f;
            }
            break;
        case COPYKIND_PLASMA:
            if (0.0f == data->u.citystats.keypla_shown) {
                ifCreateKeyPla(idx, sub);
                data->u.citystats.keypla_shown = 1.0f;
            }
            break;
        default:
            data->u.citystats.keylever_shown = 0;
            data->u.citystats.keybom_shown = 0.0f;
            data->u.citystats.keypla_shown = 0.0f;
            break;
        }
        if (plGetBoundsDist(idx) <= 100.0f && plIsFallDeath(idx) == 0) {
            ifCreateWarningFall(idx, sub);
        }
        if (plIsChargeNone(idx) != 0) {
            ifCreateBoostCut(idx, sub);
        }
        if (plCheckIsWalking(idx) != 0) {
            if (plIsKO(idx) != 0) {
                ifCreateBoostBreak(idx, sub);
            } else {
                ifCreateWalkKby(idx, sub);
            }
        }
        if ((gmIsInCity() || gmIsInStadium()) && gmIsInCity()) {
            ifUpdateVisibleItemIcons(gobj, idx, sub);
            plGetAllStats(idx, &st);
            if (data->u.citystats.arrowTimer <= 0) {
                if (data->u.citystats.allUpCount < plGetAllUpCollected(idx)) {
                    if (data->u.citystats.shown[0] < gmGetPatchMax()) data->u.citystats.shown[0]++;
                    if (data->u.citystats.shown[1] < gmGetPatchMax()) data->u.citystats.shown[1]++;
                    if (data->u.citystats.shown[2] < gmGetPatchMax()) data->u.citystats.shown[2]++;
                    if (data->u.citystats.shown[3] < gmGetPatchMax()) data->u.citystats.shown[3]++;
                    if (data->u.citystats.shown[4] < gmGetPatchMax()) data->u.citystats.shown[4]++;
                    if (data->u.citystats.shown[5] < gmGetPatchMax()) data->u.citystats.shown[5]++;
                    if (data->u.citystats.shown[6] < gmGetPatchMax()) data->u.citystats.shown[6]++;
                    if (data->u.citystats.shown[7] < gmGetPatchMax()) data->u.citystats.shown[7]++;
                    if (data->u.citystats.shown[8] < gmGetPatchMax()) data->u.citystats.shown[8]++;
                    data->u.citystats.allUpCount++;
                    ifCreateIgetCt(idx, sub, PLSTAT_ALL, 1);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.allUpCount > plGetAllUpCollected(idx)) {
                    if (data->u.citystats.shown[0] > gmGetPatchMin()) data->u.citystats.shown[0]--;
                    if (data->u.citystats.shown[1] > gmGetPatchMin()) data->u.citystats.shown[1]--;
                    if (data->u.citystats.shown[2] > gmGetPatchMin()) data->u.citystats.shown[2]--;
                    if (data->u.citystats.shown[3] > gmGetPatchMin()) data->u.citystats.shown[3]--;
                    if (data->u.citystats.shown[4] > gmGetPatchMin()) data->u.citystats.shown[4]--;
                    if (data->u.citystats.shown[5] > gmGetPatchMin()) data->u.citystats.shown[5]--;
                    if (data->u.citystats.shown[6] > gmGetPatchMin()) data->u.citystats.shown[6]--;
                    if (data->u.citystats.shown[7] > gmGetPatchMin()) data->u.citystats.shown[7]--;
                    if (data->u.citystats.shown[8] > gmGetPatchMin()) data->u.citystats.shown[8]--;
                    data->u.citystats.allUpCount--;
                    ifCreateIgetCt(idx, sub, PLSTAT_ALL, 0);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[0] < st.a[PLSTAT_ATTACK]) {
                    data->u.citystats.shown[0]++;
                    ifCreateIgetCt(idx, sub, PLSTAT_ATTACK, 1);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[1] < st.a[PLSTAT_SPEEDMAX]) {
                    data->u.citystats.shown[1]++;
                    ifCreateIgetCt(idx, sub, PLSTAT_SPEEDMAX, 1);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[2] < st.a[PLSTAT_ACCEL]) {
                    data->u.citystats.shown[2]++;
                    ifCreateIgetCt(idx, sub, PLSTAT_ACCEL, 1);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[3] < st.a[PLSTAT_TURN]) {
                    data->u.citystats.shown[3]++;
                    ifCreateIgetCt(idx, sub, PLSTAT_TURN, 1);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[4] < st.a[PLSTAT_CHARGE]) {
                    data->u.citystats.shown[4]++;
                    ifCreateIgetCt(idx, sub, PLSTAT_CHARGE, 1);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[5] < st.a[PLSTAT_WEIGHT]) {
                    data->u.citystats.shown[5]++;
                    ifCreateIgetCt(idx, sub, PLSTAT_WEIGHT, 1);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[6] < st.a[PLSTAT_DEFENSE]) {
                    data->u.citystats.shown[6]++;
                    ifCreateIgetCt(idx, sub, PLSTAT_DEFENSE, 1);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[7] < st.a[PLSTAT_FLY]) {
                    data->u.citystats.shown[7]++;
                    ifCreateIgetCt(idx, sub, PLSTAT_FLY, 1);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[8] < st.a[PLSTAT_HPMAX]) {
                    data->u.citystats.shown[8]++;
                    ifCreateIgetCt(idx, sub, PLSTAT_HPMAX, 1);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[0] > st.a[PLSTAT_ATTACK]) {
                    data->u.citystats.shown[0]--;
                    ifCreateIgetCt(idx, sub, PLSTAT_ATTACK, 0);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[1] > st.a[PLSTAT_SPEEDMAX]) {
                    data->u.citystats.shown[1]--;
                    ifCreateIgetCt(idx, sub, PLSTAT_SPEEDMAX, 0);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[2] > st.a[PLSTAT_ACCEL]) {
                    data->u.citystats.shown[2]--;
                    ifCreateIgetCt(idx, sub, PLSTAT_ACCEL, 0);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[3] > st.a[PLSTAT_TURN]) {
                    data->u.citystats.shown[3]--;
                    ifCreateIgetCt(idx, sub, PLSTAT_TURN, 0);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[4] > st.a[PLSTAT_CHARGE]) {
                    data->u.citystats.shown[4]--;
                    ifCreateIgetCt(idx, sub, PLSTAT_CHARGE, 0);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[5] > st.a[PLSTAT_WEIGHT]) {
                    data->u.citystats.shown[5]--;
                    ifCreateIgetCt(idx, sub, PLSTAT_WEIGHT, 0);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[6] > st.a[PLSTAT_DEFENSE]) {
                    data->u.citystats.shown[6]--;
                    ifCreateIgetCt(idx, sub, PLSTAT_DEFENSE, 0);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[7] > st.a[PLSTAT_FLY]) {
                    data->u.citystats.shown[7]--;
                    ifCreateIgetCt(idx, sub, PLSTAT_FLY, 0);
                    data->u.citystats.arrowTimer = 30;
                } else if (data->u.citystats.shown[8] > st.a[PLSTAT_HPMAX]) {
                    data->u.citystats.shown[8]--;
                    ifCreateIgetCt(idx, sub, PLSTAT_HPMAX, 0);
                    data->u.citystats.arrowTimer = 30;
                }
            } else {
                data->u.citystats.arrowTimer--;
            }
        }
    }
}

void ifCreateCityStats(s32 idx, s32 sub) {
    IfWork* w = ifGetWork();
    HSD_GObj* gobj;
    IfData* data;
    s32 i;
    PlBlk24 st;

    if (idx >= 4 || sub >= 4) {
        return;
    }
    gobj = (void*)GObj_Create(0x1B, 0x1A, 0);
    HSD_GObj_SetupProc(gobj, ifCityStatsThink, 0x14);
    data = ifAddData(gobj, 0, idx, sub);
    data->u.citystats.abilityKind = -1;
    data->u.citystats.keylever_shown = 0;
    data->u.citystats.keybom_shown = 0.0f;
    data->u.citystats.keypla_shown = 0.0f;
    data->u.citystats.x20 = 1;
    plGetAllStats(idx, &st);
    data->u.citystats.shown[0] = st.a[PLSTAT_ATTACK];
    data->u.citystats.shown[1] = st.a[PLSTAT_SPEEDMAX];
    data->u.citystats.shown[2] = st.a[PLSTAT_ACCEL];
    data->u.citystats.shown[3] = st.a[PLSTAT_TURN];
    data->u.citystats.shown[4] = st.a[PLSTAT_CHARGE];
    data->u.citystats.shown[5] = st.a[PLSTAT_WEIGHT];
    data->u.citystats.shown[6] = st.a[PLSTAT_DEFENSE];
    data->u.citystats.shown[7] = st.a[PLSTAT_FLY];
    data->u.citystats.shown[8] = st.a[PLSTAT_HPMAX];
    data->u.citystats.arrowTimer = 0;
    for (i = 0; i < 32; i++) {
        data->u.citystats.var_box_items[i] = NULL;
    }
    w->citystats_gobj[sub] = gobj;
}

void ifClearCityStatsKeyBomShown(s8 i) {
    IfWork* w = ifGetWork();
    HSD_GObj* o = w->citystats_gobj[i];
    if (o != NULL) {
        IfData* s = o->user_data;
        if (s != NULL) {
            s->u.citystats.keybom_shown = 0.0f;
        }
    }
}

void ifClearCityStatsKeyPlaShown(s8 i) {
    IfWork* w = ifGetWork();
    HSD_GObj* o = w->citystats_gobj[i];
    if (o != NULL) {
        IfData* s = o->user_data;
        if (s != NULL) {
            s->u.citystats.keypla_shown = 0.0f;
        }
    }
}

void ifDestroyAllCityStats(void) {
    s32 i;
    IfWork* w = ifGetWork();
    for (i = 0; i < 4; i++) {
        if (w->citystats_gobj[i] != NULL) {
            ifDestroyGObj(w->citystats_gobj[i]);
            w->citystats_gobj[i] = NULL;
        }
    }
}
