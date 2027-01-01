#include "types.h"
#include "msl/string.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/random.h"
#include "game/gmglobal.h"
#include "game/gmlib.h"
#include "game/lbnet.h"
#include "game/mnlib.h"
#include "game/gmmain.h"
#include "game/lbdvd.h"
#include "game/lbmemcard.h"
#include "game/stage.h"
#include "game/lbaudio.h"
#include "game/gmscene.h"

void CSS_airRide_InitSelectData(void) {
    GmAirRideSel* p;
    s8 i;

    p = &gmGetGlobalP()->air_ride_sel;
    memset(p, 0, 0x8D);
    for (i = 0; i < 4; i++) {
        p->cursor_state[i] = 0;
        p->cursor_order[i] = 0;
        p->state_order[i] = 0;
        p->icon_order[i] = 0;
        p->icon_row_slot[i] = 0;
        p->cursor[i] = i;
        p->hold_b_timer[i] = 0;
        p->ready[i] = 0;
        p->slot_kind[i] = 3;
        p->pkind[i] = 4;
        p->color[i] = i;
        p->hmn_handicap[i] = 8;
        p->cpu_handicap[i] = 8;
        p->cpu_level[i] = 2;
        p->icon[i] = 0;
        p->icon_saved[i] = 0;
        p->ply_icon_ckind[i] = 1;
    }
    p->var_acted_mask = 0;
    p->selecting_mask = 0;
    p->all_ready = 0;
    p->started = 0;
    p->resume = 0;
    p->screen = -1;
    p->two_rows = 0;
    p->all_unlocked = 0;
    p->cpu_edited = 0;
}

void CSS_airRide_SetLoadingLeave(void) {
    GmGlobal* p = gmGetGlobalP();
    p->air_ride_sel.loading_leave = 1;
}

void CSS_airRide_ClearLoadingLeave(void) {
    GmGlobal* p = gmGetGlobalP();
    p->air_ride_sel.loading_leave = 0;
}

static inline s8 canSelect(s8 p) {
    GmAirRideSel* g;
    s8 r;
    s32 i;
    s32 n;
    g = &gmGetGlobalP()->air_ride_sel;
    r = 0;
    if (g->sub_pad[p] == -1) {
        n = 0;
        for (i = 0; i < 4; i++) {
            if (HSD_PadCopyStatusRows[(u8)g->port[p] + 1][(u8)i].err == 0) {
                n++;
            }
        }
        if (n >= g->port_index[p] + 1) {
            for (i = 0; i < 4; i++) {
                if (!(g->sub_pad_taken[g->port[p]] & (1 << i)) &&
                    HSD_PadCopyStatusRows[(u8)g->port[p] + 1][(u8)i].err == 0) {
                    r = 1;
                    break;
                }
            }
        }
    } else if (HSD_PadCopyStatusRows[(u8)g->port[p] + 1][(u8)g->sub_pad[p]].err == 0) {
        r = 1;
    }
    return r;
}

static inline s8 countHumans(void) {
    GmAirRideSel* g;
    s8 i;
    s8 n;
    g = &gmGetGlobalP()->air_ride_sel;
    n = 0;
    for (i = 0; i < 4; i++) {
        if (g->slot_kind[i] == 0) {
            n++;
        }
    }
    return n;
}

static inline void setNone(GmAirRideSel* g, s8 q) {
    u32 j;
    u32 p = q;
    g->slot_kind[p] = 3;
    g->pkind[p] = 4;
    g->ready[p] = 0;
    g->selecting_mask &= ~(1 << p);
    if (countHumans() == 0) {
        for (j = 0; j < 4; j++) {
            if (g->slot_kind[j] == 2) {
                g->slot_kind[j] = 3;
                g->pkind[j] = 4;
                g->ready[j] = 0;
            }
        }
    }
}

static inline GmAirRideSel* getSel(GmGlobal* g) {
    return &g->air_ride_sel;
}

static inline s32 getKind(s8 p) {
    GmGlobal* g = gmGetGlobalP();
    return getSel(g)->pkind[p];
}

static inline s8 findIdx(s8 v) {
    GmAirRideSel* g;
    s32 i;
    g = &gmGetGlobalP()->air_ride_sel;
    for (i = 0; i < g->icon_num; i++) {
        if (g->icon_ckind[i] == v) {
            return i;
        }
    }
    for (i = 0; i < g->icon_num; i++) {
        if (g->icon_ckind[i] == 1) {
            return i;
        }
    }
    return 0;
}

static inline void updateIcons(s8 p) {
    GmAirRideSel* g;
    GmGlobal* gm;
    s8 a;
    s8 b;
    gm = gmGetGlobalP();
    a = gm->air_ride_sel.hmn_handicap[p];
    b = gm->air_ride_sel.cpu_handicap[p];
    switch (gm->air_ride_sel.pkind[p]) {
    case 0:
        CSS_airRide_SetSelplyHandiLevel(p, 0, a);
        CSS_airRide_DestroySelplyHnum(p, 0);
        break;
    case 1:
    case 2:
        CSS_airRide_SetSelplyHandiLevel(p, 0, b);
        CSS_airRide_DestroySelplyHnum(p, 0);
        break;
    case 3:
    case 4:
    case 5:
        CSS_airRide_HideSelplyHandi(p, 0);
        CSS_airRide_DestroySelplyHnum(p, 0);
        break;
    }
    gm = gmGetGlobalP();
    a = gm->air_ride_sel.cpu_level[p];
    if (gm->air_ride_sel.pkind[p] == 1 || gm->air_ride_sel.pkind[p] == 2) {
        CSS_airRide_SetSelplyHandiLevel(p, 1, a);
        CSS_airRide_DestroySelplyHnum(p, 1);
    } else {
        CSS_airRide_HideSelplyHandi(p, 1);
        CSS_airRide_DestroySelplyHnum(p, 1);
    }
    g = &gmGetGlobalP()->air_ride_sel;
    if ((u8)g->pkind[p] <= 1 || g->pkind[p] == 2) {
        CSS_airRide_SetSelplySicon2Kind(p, g->icon_ckind[g->icon[p]], gmGetColorAnimFrame(g->color[p]));
    } else {
        CSS_airRide_HideSelplySicon2(p);
    }
}

static inline void updState(GmAirRideSel* g, s8 p, s8 val) {
    CSS_airRide_SetSelplyBoardKind(p, val, gmGetColorAnimFrame(g->color[p]));
    updateIcons(p);
}

static inline void updateColor(s8 p, s8 c) {
    s8 kind = getKind(p);
    if (kind == 4) {
        CSS_airRide_SetSelplyCursor0Color(p, 8);
        CSS_airRide_SetSelplyCursor6Color(p, 0x14);
        CSS_airRide_SetSelplyCursor1Color(p, 0x14);
        CSS_airRide_SetSelplyCursor5Color(p, 8);
    } else {
        CSS_airRide_SetSelplyCursor0Color(p, gmGetColorAnimFrame(c));
        CSS_airRide_SetSelplyCursor6Color(p, gmGetColorAnimFrame(c));
        CSS_airRide_SetSelplyCursor1Color(p, gmGetColorAnimFrame(c));
        CSS_airRide_SetSelplyCursor5Color(p, gmGetColorAnimFrame(c));
        CSS_airRide_SetSelplySicon2Color(p, gmGetColorAnimFrame(c));
    }
}

void CSS_airRide_RaceUpdate(void) {
    GmAirRideSel* g;
    s8 a;
    u8 mask;
    s32 t;
    u8 prev;
    s8 i;
    s8 old;
    s8 o;
    s8 st[4];

    g = &gmGetGlobalP()->air_ride_sel;
    old = g->screen;
    mask = 0;
    g->screen = 0;
    mnInitSelply();
    AirRideSelect_CreateAllPlayers();
    mnInitSelplySis();
    a = gmGetAirRideRule();
    if (a == 0) {
        if (gmGetAirRideLaps() == 0) {
            t = gmGetSelectedStage();
        } else {
            t = gmGetAirRideLaps();
        }
    } else {
        t = gmGetAirRideTimeLimit() / 60;
    }
    CSS_airRide_CreateSelplyScore(a, t, gmGetAirRideHitpoint());
    if (g->resume == 0) {
        if (DbLevel >= 3 && (HSD_PadCopyStatusRows[0][0].button & 0x28) == 0x28) {
            g->all_unlocked = 1;
        } else {
            g->all_unlocked = 0;
        }
    }
    AirRide_PopulateSelectIcons();
    CSS_airRide_SetSelplyMode(g->two_rows);
    prev = g->mask;
    if ((s32)lbNetIsLinked() != 0) {
        for (i = 0; i < 4; i++) {
            if (canSelect(i)) {
                mask |= 1 << i;
            }
        }
    } else {
        for (i = 0; i < 4; i++) {
            if (HSD_PadCopyStatusRows[0][(u8)i].err == 0) {
                mask |= 1 << i;
            }
        }
    }
    g->mask = mask;
    if (g->resume != 0) {
        for (i = 0; i < 4; i++) {
            o = g->cursor[i];
            if (!(g->mask & (1 << i)) && (prev & (1 << i))) {
                switch (g->cursor_state[i]) {
                case 0:
                    break;
                case 3:
                    break;
                case 2:
                    if (o != i) {
                        g->pkind[o] = 2;
                        g->selecting_mask &= ~(1 << o);
                    } else {
                        g->ready[o] = 0;
                    }
                    break;
                case 1:
                    if (o != i) {
                        g->pkind[o] = 2;
                        g->selecting_mask &= ~(1 << o);
                        g->ready[o] = 2;
                    }
                    CSS_airRide_RemoveIconRowSlot(i, g->icon[o]);
                    break;
                }
                g->cursor[i] = i;
                if (g->slot_kind[i] == 0) {
                    setNone(g, i);
                }
                if ((s32)lbNetIsLinked() != 0 && g->sub_pad[i] != -1) {
                    HSD_PadState.port[i].a = -1;
                    HSD_PadState.port[i].b = -1;
                    g->sub_pad_taken[g->port[i]] &= ~(1 << g->sub_pad[i]);
                    g->sub_pad[i] = -1;
                    if (canSelect(i)) {
                        g->mask |= 1 << i;
                    } else {
                        g->mask &= ~(1 << i);
                    }
                }
                g->cursor_state[i] = 0;
            }
        }
        for (i = 0; i < 4; i++) {
            o = g->cursor[i];
            CSS_airRide_DeactivateSelplyCursor0(i);
            CSS_airRide_HideSelplyCursor1(i);
            CSS_airRide_HideSelplyCursor6(i);
            CSS_airRide_HideSelplyCursor5(i);
            CSS_airRide_SetSelplyCursor0Pos(i, o);
            CSS_airRide_SetSelplyCursor0Kind(i, g->pkind[o]);
            if (g->pkind[o] >= 4) {
                CSS_airRide_SetSelplyCursor6Pos(i, o, 1);
            } else {
                CSS_airRide_SetSelplyCursor6Pos(i, o, 0);
            }
            updateColor(i, g->color[i]);
            switch (g->cursor_state[i]) {
            case 0:
                if (g->mask & (1 << i)) {
                    CSS_airRide_CreateSelplyAbtn(i, g->pkind[i]);
                }
                break;
            case 1:
                CSS_airRide_ActivateSelplyCursor0(i);
                CSS_airRide_ShowSelplyCursor1(i);
                CSS_airRide_SetSelplyCursor1PosIcon(i, o, g->icon[o]);
                CSS_airRide_ShowSelplyCursor5(i, o, g->icon[o]);
                mnOpenSelplyWin(o, i, g->icon_ckind[g->icon[o]]);
                CSS_airRide_SetSelplyCursor0Translucent(i, 1);
                break;
            case 2:
                CSS_airRide_ActivateSelplyCursor0(i);
                CSS_airRide_ShowSelplyCursor1(i);
                CSS_airRide_SetSelplyCursor1PosBar(i, o, g->bar[i]);
                CSS_airRide_CreateSelplyCursor3(i, o, g->bar[i]);
                CSS_airRide_UpdateSelplyCursor3(i, g->bar[i]);
                CSS_airRide_SetSelplyCursor0Translucent(i, 1);
                break;
            case 3:
                CSS_airRide_ActivateSelplyCursor0(i);
                CSS_airRide_ShowSelplyCursor6(i);
                break;
            }
            updState(g, i, g->pkind[i]);
            if (g->ready[i] == 1) {
                CSS_airRide_CreateSelplyEntryNoIntro(i);
            }
        }
        CSS_airRide_RestoreCursorOrder();
        CSS_airRide_RestoreStateOrder(1);
        CSS_airRide_RestoreStateOrder(2);
        CSS_airRide_RestoreIconOrder();
        CSS_airRide_RestoreIconRowSlots();
    } else {
        for (i = 0; i < 4; i++) {
            st[i] = g->slot_kind[i];
        }
        for (i = 0; i < 4; i++) {
            g->cursor_state[i] = 0;
            g->slot_kind[i] = 3;
        }
        for (i = 0; i < 4; i++) {
            g->cursor[i] = i;
            g->state_order[i] = 0;
            g->icon_order[i] = 0;
            g->icon_row_slot[i] = 0;
            g->ready[i] = 0;
            g->prev_slot_kind[i] = 2;
        }
        if (old != g->screen) {
            for (i = 0; i < 4; i++) {
                g->color[i] = i;
                g->hmn_handicap[i] = 8;
                g->cpu_handicap[i] = 8;
                g->cpu_level[i] = 2;
                g->ply_icon_ckind[i] = 1;
                st[i] = 3;
            }
        }
        for (i = 0; i < 4; i++) {
            if (g->slot_kind[i] == 0 && !(g->mask & (1 << i))) {
                g->slot_kind[i] = 2;
            }
        }
        if (countHumans() == 0) {
            for (i = 0; i < 4; i++) {
                g->slot_kind[i] = 3;
            }
        }
        for (i = 0; i < 4; i++) {
            o = g->cursor[i];
            CSS_airRide_DeactivateSelplyCursor0(i);
            CSS_airRide_HideSelplyCursor1(i);
            CSS_airRide_HideSelplyCursor6(i);
            CSS_airRide_HideSelplyCursor5(i);
            CSS_airRide_SetSelplyCursor0Pos(i, o);
            if (g->pkind[o] >= 4) {
                CSS_airRide_SetSelplyCursor6Pos(i, o, 1);
            } else {
                CSS_airRide_SetSelplyCursor6Pos(i, o, 0);
            }
            g->icon[i] = findIdx(g->ply_icon_ckind[i]);
            if (st[i] == 0) {
                g->icon_saved[i] = g->icon[i];
            } else {
                g->icon_saved[i] = findIdx(1);
            }
            switch (g->slot_kind[i]) {
            case 0:
                g->prev_slot_kind[i] = 3;
                g->cursor_state[i] = 1;
                g->pkind[o] = 0;
                break;
            case 2:
                g->prev_slot_kind[i] = 3;
                g->cursor_state[i] = 0;
                g->pkind[o] = 2;
                g->ready[o] = 2;
                g->icon[o] = HSD_Randi(g->icon_num);
                g->ply_icon_ckind[o] = g->icon_ckind[g->icon[o]];
                break;
            case 3:
                g->prev_slot_kind[i] = 3;
                g->cursor_state[i] = 0;
                g->pkind[o] = 4;
                break;
            }
            updState(g, o, g->pkind[o]);
            if (g->cursor_state[i] == 0) {
                if (g->mask & (1 << i)) {
                    CSS_airRide_CreateSelplyAbtn(i, g->pkind[i]);
                }
            } else if (g->cursor_state[i] == 1) {
                CSS_airRide_ActivateSelplyCursor0(i);
                CSS_airRide_ShowSelplyCursor1(i);
                CSS_airRide_SetSelplyCursor1PosIcon(i, o, g->icon[o]);
                CSS_airRide_ShowSelplyCursor5(i, o, g->icon[o]);
                mnOpenSelplyWin(o, i, g->icon_ckind[g->icon[o]]);
            }
            CSS_airRide_SetSelplyCursor0Kind(i, g->pkind[o]);
            updateColor(i, g->color[i]);
        }
        CSS_airRide_InitIconRowSlots();
        CSS_airRide_InitStateOrder(1);
        CSS_airRide_InitStateOrder(2);
        CSS_airRide_InitIconOrder();
        g->var_acted_mask = 0;
        g->selecting_mask = 0;
        g->cpu_edited = 0;
    }
    for (i = 0; i < 4; i++) {
        g->hold_b_timer[i] = 0;
    }
    g->resume = 0;
    g->all_ready = 0;
    g->started = 0;
}

static inline s8 findEntry(s8 v) {
    GmAirRideSel* s = &gmGetGlobalP()->air_ride_sel;
    s32 i;

    for (i = 0; i < s->icon_num; i++) {
        if (s->icon_ckind[i] == v) {
            return i;
        }
    }
    for (i = 0; i < s->icon_num; i++) {
        if (s->icon_ckind[i] == 1) {
            return i;
        }
    }
    return 0;
}

static inline void updateName(s8 p) {
    GmAirRideSel* s = &gmGetGlobalP()->air_ride_sel;
    u8 v = s->pkind[p];
    if (v <= 1 || (s8)v == 2) {
        CSS_airRide_SetSelplySicon2Kind(p, s->icon_ckind[s->icon[p]], gmGetColorAnimFrame(s->color[p]));
    } else {
        CSS_airRide_HideSelplySicon2(p);
    }
}

static inline void setIcons(s8 p, s8 v) {
    GmGlobal* g = gmGetGlobalP();
    if (getSel(g)->pkind[p] == 4) {
        CSS_airRide_SetSelplyCursor0Color(p, 8);
        CSS_airRide_SetSelplyCursor6Color(p, 0x14);
        CSS_airRide_SetSelplyCursor1Color(p, 0x14);
        CSS_airRide_SetSelplyCursor5Color(p, 8);
    } else {
        CSS_airRide_SetSelplyCursor0Color(p, gmGetColorAnimFrame(v));
        CSS_airRide_SetSelplyCursor6Color(p, gmGetColorAnimFrame(v));
        CSS_airRide_SetSelplyCursor1Color(p, gmGetColorAnimFrame(v));
        CSS_airRide_SetSelplyCursor5Color(p, gmGetColorAnimFrame(v));
        CSS_airRide_SetSelplySicon2Color(p, gmGetColorAnimFrame(v));
    }
}

static inline GmAirRideSel* getAirRideSel(GmGlobal* arg0) {
    return &arg0->air_ride_sel;
}

void CSS_airRide_FreeTimeUpdate(s8 player) {
    s32 i;
    GmAirRideSel* s;
    u8 mask;
    s8 c;
    s32 old0;
    s8 j;
    s8 new_var;
    s8 st;
    s32 old1;

    s = getAirRideSel(gmGetGlobalP());
    mask = 0;
    old0 = s->var_solo_port;
    s->var_solo_port = player;
    old1 = s->screen;
    s->screen = 2;
    mnInitSelply();
    AirRideSelect_CreateFreePlayer(player);
    mnInitSelplySis();
    if (s->resume == 0 && DbLevel >= 3 &&
        (HSD_PadCopyStatus[(u8)player].button & 0x28) == 0x28) {
        s->all_unlocked = 1;
    } else {
        s->all_unlocked = 0;
    }
    AirRide_PopulateSelectIcons();
    fn_CSS_airRide_HideSelplyBoardHandicap();
    CSS_airRide_SetSelplyMode(s->two_rows);
    for (i = 0; i < 4; i++) {
        if (HSD_PadCopyStatus[(u8)i].err == 0) {
            mask |= 1 << i;
        }
    }
    s->mask = mask;
    for (i = 0; i < 4; i++) {
        s->cursor_order[i] = 0;
        s->state_order[i] = 0;
        s->icon_order[i] = 0;
        s->icon_row_slot[i] = 0;
        s->cursor[i] = i;
        s->ready[i] = 0;
        s->prev_slot_kind[i] = 2;
    }
    if (old1 != s->screen || old0 != s->var_solo_port) {
        for (i = 0; i < 4; i++) {
            s->color[i] = i;
            s->hmn_handicap[i] = 8;
            s->cpu_handicap[i] = 8;
            s->cpu_level[i] = 2;
            s->ply_icon_ckind[i] = 1;
        }
    }
    for (i = 0; i < 4; i++) {
        if (i == player) {
            s->slot_kind[i] = 0;
        } else {
            s->slot_kind[i] = 3;
        }
    }
    for (j = 0; j < 4; j++) {
        c = s->cursor[j];
        CSS_airRide_DeactivateSelplyCursor0(j);
        CSS_airRide_HideSelplyCursor1(j);
        CSS_airRide_HideSelplyCursor6(j);
        CSS_airRide_HideSelplyCursor5(j);
        CSS_airRide_SetSelplyCursor0Pos(j, c);
        new_var = c;
        if (s->pkind[new_var] >= 4) {
            CSS_airRide_SetSelplyCursor6Pos(j, c, 1);
        } else {
            CSS_airRide_SetSelplyCursor6Pos(j, c, 0);
        }
        s->icon[j] = findEntry(s->ply_icon_ckind[j]);
        if (s->slot_kind[j] == 0) {
            s->cursor_state[j] = 1;
            s->pkind[new_var] = 0;
            CSS_airRide_ActivateSelplyCursor0(j);
            CSS_airRide_ShowSelplyCursor1(j);
            CSS_airRide_SetSelplyCursor1PosIcon(j, c, s->icon[new_var]);
            CSS_airRide_ShowSelplyCursor5(j, c, s->icon[new_var]);
            mnOpenSelplyWin(c, j, s->icon_ckind[s->icon[new_var]]);
        } else {
            s->cursor_state[j] = 0;
            s->pkind[new_var] = 5;
        }
        st = s->pkind[new_var];
        CSS_airRide_SetSelplyBoardKind(c, st, gmGetColorAnimFrame(s->color[new_var]));
        updateName(c);
        CSS_airRide_SetSelplyCursor0Kind(j, s->pkind[new_var]);
        setIcons(j, s->color[j]);
    }
    CSS_airRide_InitIconRowSlots();
    CSS_airRide_InitStateOrder(1);
    CSS_airRide_InitStateOrder(2);
    CSS_airRide_InitIconOrder();
    for (i = 0; i < 4; i++) {
        s->hold_b_timer[i] = 0;
    }
    s->var_acted_mask = 0;
    s->selecting_mask = 0;
    s->all_ready = 0;
    s->started = 0;
    s->resume = 0;
}

void CSS_airRide_MinorLoad(void) {
    GmGlobal* g = gmGetGlobalP();

    if (g->air_ride_sel.resume == 0) {
        if ((s32)lbNetIsLinked() != 0) {
            HSD_PadState.port[0].a = -1;
            HSD_PadState.port[0].b = -1;
            HSD_PadState.port[1].a = -1;
            HSD_PadState.port[1].b = -1;
            HSD_PadState.port[2].a = -1;
            HSD_PadState.port[2].b = -1;
            HSD_PadState.port[3].a = -1;
            HSD_PadState.port[3].b = -1;
            if (lbNetGetLinkMode() == 1) {
                g->air_ride_sel.sub_pad_taken[0] = 0; g->air_ride_sel.port_index[0] = 0; g->air_ride_sel.port[0] = 0; g->air_ride_sel.sub_pad[0] = -1;
                g->air_ride_sel.sub_pad_taken[1] = 0; g->air_ride_sel.port_index[1] = 0; g->air_ride_sel.port[1] = 1; g->air_ride_sel.sub_pad[1] = -1;
                g->air_ride_sel.sub_pad_taken[2] = 0; g->air_ride_sel.port_index[2] = 0; g->air_ride_sel.port[2] = 2; g->air_ride_sel.sub_pad[2] = -1;
                g->air_ride_sel.sub_pad_taken[3] = 0; g->air_ride_sel.port_index[3] = 0; g->air_ride_sel.port[3] = 3; g->air_ride_sel.sub_pad[3] = -1;
            } else if (lbNetGetLinkMode() == 2) {
                g->air_ride_sel.sub_pad_taken[0] = 0; g->air_ride_sel.port_index[0] = 0; g->air_ride_sel.port[0] = 0; g->air_ride_sel.sub_pad[0] = -1;
                g->air_ride_sel.sub_pad_taken[1] = 0; g->air_ride_sel.port_index[1] = 1; g->air_ride_sel.port[1] = 0; g->air_ride_sel.sub_pad[1] = -1;
                g->air_ride_sel.sub_pad_taken[2] = 0; g->air_ride_sel.port_index[2] = 0; g->air_ride_sel.port[2] = 1; g->air_ride_sel.sub_pad[2] = -1;
                g->air_ride_sel.sub_pad_taken[3] = 0; g->air_ride_sel.port_index[3] = 1; g->air_ride_sel.port[3] = 1; g->air_ride_sel.sub_pad[3] = -1;
            }
        } else {
            g->air_ride_sel.sub_pad_taken[0] = 0; g->air_ride_sel.port_index[0] = 0; g->air_ride_sel.port[0] = 0; g->air_ride_sel.sub_pad[0] = -1;
            g->air_ride_sel.sub_pad_taken[1] = 0; g->air_ride_sel.port_index[1] = 1; g->air_ride_sel.port[1] = 0; g->air_ride_sel.sub_pad[1] = -1;
            g->air_ride_sel.sub_pad_taken[2] = 0; g->air_ride_sel.port_index[2] = 2; g->air_ride_sel.port[2] = 0; g->air_ride_sel.sub_pad[2] = -1;
            g->air_ride_sel.sub_pad_taken[3] = 0; g->air_ride_sel.port_index[3] = 3; g->air_ride_sel.port[3] = 0; g->air_ride_sel.sub_pad[3] = -1;
        }
    }
    if (gmGetAirRideMode() == 0) {
        CSS_airRide_RaceUpdate();
    } else {
        CSS_airRide_FreeTimeUpdate(gmGetAirRideMenuPort());
    }
    if ((s32)g->air_ride_sel.loading_leave == 1) {
        MnLoading_CreateLeaveAnim(3, -1, 2);
    }
    MainMenu_PlayBGM();
    lbMemCardReqSave();
    if (gmGetAirRideMode() == 2) {
        lbDvd_RequestGhostData();
        lbDvd_PreloadUpdate();
    }
    if (gmGetAirRideMode() == 0) {
        lbDvd_RequestInputSamples();
        lbDvd_PreloadUpdate();
    }
    lbDvd_SetPreloadGrKind(gmGetMap());
    lbDvd_PreloadUpdate();
    lbaudio_LoadStageFGM(stGetGroundId(gmGetMap()));
}

void CSS_airRide_MinorExit(void) {
    mnExitSelply();
}

void CSS_airRide_MinorThink(void) {
    CSS_airRide_Main();
}
