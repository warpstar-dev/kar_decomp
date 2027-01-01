#include "types.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/random.h"
#include "game/gmglobal.h"
#include "game/gmlib.h"
#include "game/lbnet.h"
#include "game/lbaudio.h"
#include "game/mnlib.h"
#include "game/lbdvd.h"
#include "game/ent.h"
#include "game/pltrick.h"

static inline void updateIcons2(s8 p, s8 raw) {
    GmAirRideSel* g;
    s8 a;
    s8 b;
    g = &gmGetGlobalP()->air_ride_sel;
    a = g->hmn_handicap[p];
    b = g->cpu_handicap[p];
    switch (g->pkind[p]) {
    case 0:
        CSS_airRide_SetSelplyHandiLevel(raw, 0, a);
        CSS_airRide_DestroySelplyHnum(raw, 0);
        break;
    case 1:
    case 2:
        CSS_airRide_SetSelplyHandiLevel(raw, 0, b);
        CSS_airRide_DestroySelplyHnum(raw, 0);
        break;
    case 3:
    case 4:
    case 5:
        CSS_airRide_HideSelplyHandi(raw, 0);
        CSS_airRide_DestroySelplyHnum(raw, 0);
        break;
    }
    g = &gmGetGlobalP()->air_ride_sel;
    a = g->cpu_level[p];
    if (g->pkind[p] == 1 || g->pkind[p] == 2) {
        CSS_airRide_SetSelplyHandiLevel(raw, 1, a);
        CSS_airRide_DestroySelplyHnum(raw, 1);
    } else {
        CSS_airRide_HideSelplyHandi(raw, 1);
        CSS_airRide_DestroySelplyHnum(raw, 1);
    }
    g = gmGetAirRideSel();
    if ((u8)g->pkind[p] <= 1 || g->pkind[p] == 2) {
        CSS_airRide_SetSelplySicon2Kind(raw, g->icon_ckind[g->icon[p]], gmGetColorAnimFrame(g->color[p]));
    } else {
        CSS_airRide_HideSelplySicon2(raw);
    }
}
static inline void setState2(s8 p, s8 raw, s8 val, s32 flag) {
    s32 i;
    GmAirRideSel* g;
    g = gmGetAirRideSel();
    if (g->pkind[p] != val) {
        g->pkind[p] = val;
        for (i = 0; i < 4; i++) {
            if (g->cursor[i] == p) {
                CSS_airRide_SetSelplyCursor0Kind(i, val);
                CSS_airRide_SetSelplyCursor6Pos(i, raw, flag);
            }
        }
        CSS_airRide_SetSelplyBoardKind(raw, val, gmGetColorAnimFrame(g->color[p]));
        updateIcons2(p, raw);
    }
}
static inline void updateIconsG(s8 p) {
    GmAirRideSel* g;
    GmGlobal* m;
    s8 a;
    s8 b;
    m = gmGetGlobalP();
    a = m->air_ride_sel.hmn_handicap[p];
    b = m->air_ride_sel.cpu_handicap[p];
    switch (m->air_ride_sel.pkind[p]) {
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
    m = gmGetGlobalP();
    a = m->air_ride_sel.cpu_level[p];
    if (m->air_ride_sel.pkind[p] == 1 || m->air_ride_sel.pkind[p] == 2) {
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
static inline void setStateG(s8 p, s8 val, s32 flag) {
    s32 i;
    GmAirRideSel* g;
    g = &gmGetGlobalP()->air_ride_sel;
    if (g->pkind[p] != val) {
        g->pkind[p] = val;
        for (i = 0; i < 4; i++) {
            if (g->cursor[i] == p) {
                CSS_airRide_SetSelplyCursor0Kind(i, val);
                CSS_airRide_SetSelplyCursor6Pos(i, p, flag);
            }
        }
        CSS_airRide_SetSelplyBoardKind(p, val, gmGetColorAnimFrame(g->color[p]));
        updateIconsG(p);
    }
}
static inline void resetSel(s8 p) {
    GmAirRideSel* g = &gmGetGlobalP()->air_ride_sel;
    s8 a = g->cursor_state[p];
    s8 o = g->cursor[p];
    if (a == 1) {
        CSS_airRide_RemoveIconRowSlot(p, g->icon[o]);
        fn_CSS_airRide_LowerSelplyCursor1(p);
        CSS_airRide_HideSelplyCursor1(p);
        CSS_airRide_HideSelplyCursor5(p);
        CSS_airRide_SetSelplyCursor0Translucent(p, 0);
    }
}
static inline void resetCPU(s8 p) {
    GmGlobal* g = gmGetGlobalP();
    if (g->air_ride_sel.cursor_state[p] != 3) {
        fn_CSS_airRide_StartSelplyCursor6(p);
        CSS_airRide_PushCursorOrder(p);
        g->air_ride_sel.cursor_state[p] = 3;
    }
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
    } else if (HSD_PadQueueStatus[(u8)g->port[p]][(u8)g->sub_pad[p]].err == 0) {
        r = 1;
    }
    return r;
}
static inline s32 getKind(s8 c) {
    GmGlobal* gm = gmGetGlobalP();
    return gm->air_ride_sel.pkind[c];
}
static inline void kindUpdate(GmAirRideSel* g, s8 p) {
    s8 b = g->color[p];
    if (getKind(p) == 4) {
        CSS_airRide_SetSelplyCursor0Color(p, 8);
        CSS_airRide_SetSelplyCursor6Color(p, 0x14);
        CSS_airRide_SetSelplyCursor1Color(p, 0x14);
        CSS_airRide_SetSelplyCursor5Color(p, 8);
    } else {
        CSS_airRide_SetSelplyCursor0Color(p, gmGetColorAnimFrame(b));
        CSS_airRide_SetSelplyCursor6Color(p, gmGetColorAnimFrame(b));
        CSS_airRide_SetSelplyCursor1Color(p, gmGetColorAnimFrame(b));
        CSS_airRide_SetSelplyCursor5Color(p, gmGetColorAnimFrame(b));
        CSS_airRide_SetSelplySicon2Color(p, gmGetColorAnimFrame(b));
    }
}
static inline void stopCPU(s8 p) {
    GmGlobal* g = gmGetGlobalP();
    if (g->air_ride_sel.cursor_state[p] == 2) {
        CSS_airRide_HideSelplyCursor1(p);
        CSS_airRide_DestroySelplyCursor3(p);
        CSS_airRide_SetSelplyCursor0Translucent(p, 0);
    }
}
static inline s8 countHumans(void) {
    GmAirRideSel* s = &gmGetGlobalP()->air_ride_sel;
    s8 i;
    s8 n = 0;
    for (i = 0; i < 4; i++) {
        if (s->slot_kind[i] == 0) {
            n++;
        }
    }
    return n;
}
static inline s8 get(GmAirRideSel* g3, s8 p) { return g3->cursor[p]; }
static inline void __blk1(s8 p, GmAirRideSel* g3) {
    s8 o = get(g3, p);
    if (g3->cursor_state[p] != 1) {
        CSS_airRide_ShowSelplyCursor1(p);
        CSS_airRide_SetSelplyCursor1PosIcon(p, o, g3->icon[o]);
        fn_CSS_airRide_RaiseSelplyCursor1(p);
        CSS_airRide_PushStateOrder(p, 1);
        CSS_airRide_ShowSelplyCursor5(p, o, g3->icon[o]);
        CSS_airRide_PushIconOrder(p, g3->icon[o]);
        CSS_airRide_AddIconRowSlot(p, g3->icon[o], 1);
        CSS_airRide_SetSelplyCursor0Translucent(p, 1);
        g3->cursor_state[p] = 1;
    }
}
static inline void __blk2(s8 p, GmAirRideSel* g2) {
    s8 o = g2->cursor[p];
    if (g2->cursor_state[p] == 0) {
        CSS_airRide_DestroySelplyAbtn(p);
        CSS_airRide_SetSelplyCursor0Pos(p, o);
        if (g2->pkind[o] >= 4) {
            CSS_airRide_SetSelplyCursor6Pos(p, o, 1);
        } else {
            CSS_airRide_SetSelplyCursor6Pos(p, o, 0);
        }
        CSS_airRide_SetSelplyCursor0Kind(p, g2->pkind[o]);
        {
            s8 b = g2->color[p];
            if (getKind(p) == 4) {
                CSS_airRide_SetSelplyCursor0Color(p, 8);
                CSS_airRide_SetSelplyCursor6Color(p, 0x14);
                CSS_airRide_SetSelplyCursor1Color(p, 0x14);
                CSS_airRide_SetSelplyCursor5Color(p, 8);
            } else {
                CSS_airRide_SetSelplyCursor0Color(p, gmGetColorAnimFrame(b));
                CSS_airRide_SetSelplyCursor6Color(p, gmGetColorAnimFrame(b));
                CSS_airRide_SetSelplyCursor1Color(p, gmGetColorAnimFrame(b));
                CSS_airRide_SetSelplyCursor5Color(p, gmGetColorAnimFrame(b));
                CSS_airRide_SetSelplySicon2Color(p, gmGetColorAnimFrame(b));
            }
        }
        CSS_airRide_ActivateSelplyCursor0(p);
        CSS_airRide_PushCursorOrder(p);
    }
}

s8 CSS_airRide_JoinInput(s8 p) {
    GmAirRideSel* g;
    s8 found;
    s32 i;
    s32 m;
    s8 port;

    g = &gmGetGlobalP()->air_ride_sel;
    found = 0;
    port = p;
    if (lbNetIsLinked()) {
        for (i = 0; i < 4; i++) {
            if (!(g->sub_pad_taken[g->port[p]] & (1 << i)) &&
                (HSD_PadCopyStatusRows[(u8)g->port[p] + 1][(u8)i].trigger & 0x1160)) {
                HSD_PadState.port[p].a = g->port[p];
                HSD_PadState.port[p].b = i;
                g->sub_pad_taken[g->port[p]] |= 1 << i;
                g->sub_pad[p] = i;
                if (canSelect(p)) {
                    g->mask |= 1 << p;
                } else {
                    g->mask &= ~(1 << p);
                }
                found = 1;
                port = p;
                break;
            }
        }
    } else if (HSD_PadCopyStatus[(u8)p].trigger & 0x1160) {
        found = 1;
        port = p;
    }
    if (found) {
        g->cursor[port] = port;
        m = 1 << port;
        if (g->selecting_mask & m) {
            for (i = 0; i < 4; i++) {
                if (i != port && g->cursor[i] == port && (g->cursor_state[i] == 2 || g->cursor_state[i] == 1)) {
                    if (g->cursor_state[i] == 2) {
                        stopCPU(i);
                        resetCPU(i);
                    } else if (g->cursor_state[i] == 1) {
                        resetSel(i);
                        resetCPU(i);
                        mnCloseSelplyWin(port);
                    }
                    setState2((s16)port, p, 2, 0);
                    g->selecting_mask &= ~(1 << (s8)port);
                    break;
                }
            }
        }
        lbaudio_PlayKetteiPreSFX();
        if (g->slot_kind[port] == 2) {
            CSS_airRide_DestroySelplyEntry(port);
            g->ready[(s16)port] = 0;
        }
        g->prev_slot_kind[port] = g->slot_kind[port];
        g->slot_kind[port] = 0;
        g->icon[port] = g->icon_saved[port];
        g->ply_icon_ckind[port] = g->icon_ckind[g->icon[port]];
        setState2((s16)port, p, 0, 0);
        kindUpdate(g, port);
        { __blk2(port, &gmGetGlobalP()->air_ride_sel); }
        { __blk1(port, &gmGetGlobalP()->air_ride_sel); }
        mnOpenSelplyWin(port, port, g->icon_ckind[g->icon[(s16)port]]);
        {
            if (countHumans() >= 2 && g->cpu_edited == 0) {
                for (i = 0; i < 4; i++) {
                    if (g->slot_kind[i] == 2) {
                        g->slot_kind[i] = 3;
                        setStateG(i, 4, 1);
                        if (g->mask & (1 << i)) {
                            CSS_airRide_SetSelplyAbtnKind(i, g->pkind[i]);
                        }
                        CSS_airRide_DestroySelplyEntry(i);
                        g->ready[i] = 0;
                    }
                }
            }
        }
        g->selecting_mask |= m;
        return 1;
    }
    return 0;
}

static inline void setInside(s8 port, s8 kind, s8 color)
{
    CSS_airRide_SetSelplyBoardKind(port, kind, gmGetColorAnimFrame(color));
}

static inline void setOutside(s8 port, s8 color)
{
    GmGlobal* g = gmGetGlobalP();
    if (g->air_ride_sel.pkind[port] == 4) {
        CSS_airRide_SetSelplyCursor0Color(port, 8);
        CSS_airRide_SetSelplyCursor6Color(port, 0x14);
        CSS_airRide_SetSelplyCursor1Color(port, 0x14);
        CSS_airRide_SetSelplyCursor5Color(port, 8);
    } else {
        CSS_airRide_SetSelplyCursor0Color(port, gmGetColorAnimFrame(color));
        CSS_airRide_SetSelplyCursor6Color(port, gmGetColorAnimFrame(color));
        CSS_airRide_SetSelplyCursor1Color(port, gmGetColorAnimFrame(color));
        CSS_airRide_SetSelplyCursor5Color(port, gmGetColorAnimFrame(color));
        CSS_airRide_SetSelplySicon2Color(port, gmGetColorAnimFrame(color));
    }
}

static inline void setHandi(s8 port)
{
    GmAirRideSel* s = gmGetAirRideSel();
    s8 kind = s->pkind[port];
    s8 hmn = s->hmn_handicap[port];
    s8 cpu = s->cpu_handicap[port];
    switch (kind) {
    case 0:
        CSS_airRide_SetSelplyHandiLevel(port, 0, hmn);
        CSS_airRide_DestroySelplyHnum(port, 0);
        break;
    case 1:
    case 2:
        CSS_airRide_SetSelplyHandiLevel(port, 0, cpu);
        CSS_airRide_DestroySelplyHnum(port, 0);
        break;
    case 3:
    case 4:
    case 5:
        CSS_airRide_HideSelplyHandi(port, 0);
        CSS_airRide_DestroySelplyHnum(port, 0);
        break;
    }
}

static inline void setLevel(s8 port)
{
    GmAirRideSel* s = gmGetAirRideSel();
    s8 kind = s->pkind[port];
    s8 v = s->cpu_level[port];
    if (kind == 1 || kind == 2) {
        CSS_airRide_SetSelplyHandiLevel(port, 1, v);
        CSS_airRide_DestroySelplyHnum(port, 1);
    } else {
        CSS_airRide_HideSelplyHandi(port, 1);
        CSS_airRide_DestroySelplyHnum(port, 1);
    }
}

static inline void updateImage(s8 port)
{
    GmAirRideSel* s = gmGetAirRideSel();
    s8 kind = s->pkind[port];
    if (kind == 0 || kind == 1 || kind == 2) {
        CSS_airRide_SetSelplySicon2Kind(port, s->icon_ckind[s->icon[port]], gmGetColorAnimFrame(s->color[port]));
    } else {
        CSS_airRide_HideSelplySicon2(port);
    }
}

static inline void setState(s8 port, s32 state, s32 flag)
{
    GmAirRideSel* s = gmGetAirRideSel();
    s32 j;
    if (s->pkind[port] != state) {
        s->pkind[port] = state;
        for (j = 0; j < 4; j++) {
            if (s->cursor[j] == port) {
                CSS_airRide_SetSelplyCursor0Kind(j, state);
                CSS_airRide_SetSelplyCursor6Pos(j, port, flag);
            }
        }
        setInside(port, state, s->color[port]);
        setHandi(port);
        setLevel(port);
        updateImage(port);
    }
}

static inline u32 padTrigger(u8 p) { return HSD_PadCopyStatus[p].trigger; }
static inline s8 colorInput(s32 port)
{
    GmAirRideSel* s = gmGetAirRideSel();
    s8 cur = s->cursor[port];
    u32 btn = padTrigger(port);
    s8 r;

    if (btn & 0xC00) {
        if ((s->slot_kind[cur] == 0 && cur == port) || s->slot_kind[cur] == 2) {
            if (s->slot_kind[cur] == 2) {
                s->cpu_edited = 1;
            }
            r = 0;
            if (btn & 0x400) {
                r = CSS_airRide_ChangeColor(cur, 0);
            } else if (btn & 0x800) {
                r = CSS_airRide_ChangeColor(cur, 1);
            }
            if (r != 0) {
                lbaudio_PlayCountSFX();
                setInside(cur, s->pkind[cur], s->color[cur]);
                setOutside(cur, s->color[cur]);
            } else {
                lbaudio_PlayBeepSFX();
            }
        } else {
            lbaudio_PlayBeepSFX();
        }
        return 1;
    }
    return 0;
}

static inline void resetSelMachine(s8 p) {
    GmAirRideSel* g = gmGetAirRideSel();
    s8 a = g->cursor_state[p];
    s8 o = g->cursor[p];
    if (a == 1) {
        CSS_airRide_RemoveIconRowSlot(p, g->icon[o]);
        fn_CSS_airRide_LowerSelplyCursor1(p);
        CSS_airRide_HideSelplyCursor1(p);
        CSS_airRide_HideSelplyCursor5(p);
        CSS_airRide_SetSelplyCursor0Translucent(p, 0);
    }
}

static inline s8 canSelectMachine(s8 p) {
    GmAirRideSel* g;
    s8 r;
    s32 i;
    s32 n;
    g = gmGetAirRideSel();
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
    } else if (((HSD_PadStatus(*)[4])&HSD_PadCopyStatus[4])[(u8)g->port[p]][(u8)g->sub_pad[p]].err == 0) {
        r = 1;
    }
    return r;
}

s8 fn_CSS_airRide_chooseVehicleInputGrabber(s8 p) {
    GmAirRideSel* g;
    s8 owner;
    u32 btn;

    g = gmGetAirRideSel();
    owner = g->cursor[p];
    btn = padTrigger(p);
    if (colorInput(p)) {
        return 1;
    }
    if (btn & 0x1160) {
        lbaudio_PlayKetteiPreSFX();
        if (g->slot_kind[owner] == 0) {
            CSS_airRide_CreateSelplyEntryWithIntro(owner);
        }
        if (g->slot_kind[owner] == 0) {
            g->ready[owner] = 1;
        } else {
            g->ready[owner] = 2;
            setState(owner, 2, 0);
        }
        resetSelMachine(p);
        resetCPU(p);
        mnCloseSelplyWin(owner);
        g->selecting_mask &= ~(1 << owner);
        if (owner == p) {
            CSS_airRide_FillCpuPlayers(p);
        }
        return 1;
    }
    if (btn & 0x200) {
        lbaudio_PlayCancelSFX();
        g->slot_kind[owner] = 3;
        setState(owner, 4, 1);
        resetSelMachine(p);
        if (owner == p) {
            if ((s32)lbNetIsLinked()) {
                HSD_PadState.port[p].a = -1;
                HSD_PadState.port[p].b = -1;
                g->sub_pad_taken[g->port[p]] &= ~(1 << g->sub_pad[p]);
                g->sub_pad[p] = -1;
                if (canSelectMachine(p)) {
                    g->mask |= 1 << p;
                } else {
                    g->mask &= ~(1 << p);
                }
            }
            g->icon_saved[p] = g->icon[p];
            {
                GmAirRideSel* g2 = gmGetAirRideSel();
                if (g2->cursor_state[p]) {
                    if (g2->mask & (1 << p)) {
                        CSS_airRide_CreateSelplyAbtn(p, g2->pkind[p]);
                    }
                    CSS_airRide_DeactivateSelplyCursor0(p);
                    g2->cursor_state[p] = 0;
                }
            }
            CSS_airRide_RemoveCpuPlayers(p);
        } else {
            resetCPU(p);
            if (g->mask & (1 << owner)) {
                CSS_airRide_SetSelplyAbtnKind(owner, g->pkind[owner]);
            }
        }
        mnCloseSelplyWin(owner);
        g->selecting_mask &= ~(1 << owner);
        return 1;
    }
    return CSS_airRide_MoveMachineCursor(p) ? 1 : 0;
}

static inline void updateIcons(s8 p) {
    GmAirRideSel* g;
    s8 a;
    s8 b;
    g = &gmGetGlobalP()->air_ride_sel;
    a = g->hmn_handicap[p];
    b = g->cpu_handicap[p];
    switch (g->pkind[p]) {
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
    g = &gmGetGlobalP()->air_ride_sel;
    a = g->cpu_level[p];
    if (g->pkind[p] == 1 || g->pkind[p] == 2) {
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

static inline void setStateCpu(s8 p, s8 val, s32 flag) {
    s32 i;
    GmAirRideSel* g;
    g = gmGetAirRideSel();
    if (g->pkind[p] != val) {
        g->pkind[p] = val;
        for (i = 0; i < 4; i++) {
            if (g->cursor[i] == p) {
                CSS_airRide_SetSelplyCursor0Kind(i, val);
                CSS_airRide_SetSelplyCursor6Pos(i, p, flag);
            }
        }
        CSS_airRide_SetSelplyBoardKind(p, val, gmGetColorAnimFrame(g->color[p]));
        updateIcons(p);
    }
}

static inline void updUp(s8 p) {
    GmAirRideSel* g;
    s8 a;
    s8 b;
    g = &gmGetGlobalP()->air_ride_sel;
    a = g->hmn_handicap[p];
    b = g->cpu_handicap[p];
    switch (g->pkind[p]) {
    case 0:
        CSS_airRide_RaiseSelplyHandiLevel(p, 0, a);
        CSS_airRide_CreateSelplyHnum(p, 0, a + 1);
        break;
    case 1:
    case 2:
        CSS_airRide_RaiseSelplyHandiLevel(p, 0, b);
        CSS_airRide_CreateSelplyHnum(p, 0, b + 1);
        break;
    case 3:
    case 4:
    case 5:
        CSS_airRide_HideSelplyHandi(p, 0);
        CSS_airRide_DestroySelplyHnum(p, 0);
        break;
    }
}

static inline void updDown(s8 p) {
    GmAirRideSel* g;
    s8 a;
    s8 b;
    g = &gmGetGlobalP()->air_ride_sel;
    a = g->hmn_handicap[p];
    b = g->cpu_handicap[p];
    switch (g->pkind[p]) {
    case 0:
        CSS_airRide_SetSelplyHandiLevel(p, 0, a);
        CSS_airRide_CreateSelplyHnum(p, 0, a + 1);
        break;
    case 1:
    case 2:
        CSS_airRide_SetSelplyHandiLevel(p, 0, b);
        CSS_airRide_CreateSelplyHnum(p, 0, b + 1);
        break;
    case 3:
    case 4:
    case 5:
        CSS_airRide_HideSelplyHandi(p, 0);
        CSS_airRide_DestroySelplyHnum(p, 0);
        break;
    }
}

static inline void upd5DUp(s8 p) {
    GmAirRideSel* g;
    s8 a;
    g = &gmGetGlobalP()->air_ride_sel;
    a = g->cpu_level[p];
    if (g->pkind[p] == 1 || g->pkind[p] == 2) {
        CSS_airRide_RaiseSelplyHandiLevel(p, 1, a);
        CSS_airRide_CreateSelplyHnum(p, 1, a + 1);
    } else {
        CSS_airRide_HideSelplyHandi(p, 1);
        CSS_airRide_DestroySelplyHnum(p, 1);
    }
}

static inline void upd5DDown(s8 p) {
    GmAirRideSel* g;
    s8 a;
    g = &gmGetGlobalP()->air_ride_sel;
    a = g->cpu_level[p];
    if (g->pkind[p] == 1 || g->pkind[p] == 2) {
        CSS_airRide_SetSelplyHandiLevel(p, 1, a);
        CSS_airRide_CreateSelplyHnum(p, 1, a + 1);
    } else {
        CSS_airRide_HideSelplyHandi(p, 1);
        CSS_airRide_DestroySelplyHnum(p, 1);
    }
}

static inline s8 __ir11(s8 v) { return v; }
static inline s8 getColor(GmAirRideSel* g, s8 owner) { return g->color[owner]; }
static inline s8 colorInputCpu(s32 p) {
    s8 owner;
    GmAirRideSel* g;
    u32 btn;
    s8 r;
    g = gmGetAirRideSel();
    owner = g->cursor[p];
    btn = HSD_PadCopyStatus[(u8)p].trigger;
    if (btn & 0xC00) {
        if ((g->slot_kind[owner] == 0 && owner == p) || g->slot_kind[owner] == 2) {
            if (g->slot_kind[owner] == 2) {
                g->cpu_edited = 1;
            }
            r = 0;
            if (btn & 0x400) {
                r = CSS_airRide_ChangeColor(owner, 0);
            } else if (btn & 0x800) {
                r = CSS_airRide_ChangeColor(owner, 1);
            }
            if (r) {
                s8 c;
                lbaudio_PlayCountSFX();
                c = __ir11(g->pkind[owner]);
                CSS_airRide_SetSelplyBoardKind(owner, c, gmGetColorAnimFrame(g->color[owner]));
                c = getColor(g, owner);
                if (getKind(owner) == 4) {
                    CSS_airRide_SetSelplyCursor0Color(owner, 8);
                    CSS_airRide_SetSelplyCursor6Color(owner, 0x14);
                    CSS_airRide_SetSelplyCursor1Color(owner, 0x14);
                    CSS_airRide_SetSelplyCursor5Color(owner, 8);
                } else {
                    CSS_airRide_SetSelplyCursor0Color(owner, gmGetColorAnimFrame(c));
                    CSS_airRide_SetSelplyCursor6Color(owner, gmGetColorAnimFrame(c));
                    CSS_airRide_SetSelplyCursor1Color(owner, gmGetColorAnimFrame(c));
                    CSS_airRide_SetSelplyCursor5Color(owner, gmGetColorAnimFrame(c));
                    CSS_airRide_SetSelplySicon2Color(owner, gmGetColorAnimFrame(c));
                }
            } else {
                lbaudio_PlayBeepSFX();
            }
        } else {
            lbaudio_PlayBeepSFX();
        }
        return 1;
    }
    return 0;
}

/* Two-level getters, as colorInputCpu reads them: written as inlines for the original's registers. */
static inline GmAirRideSel* airRideSelMainP(void) { GmAirRideSel* s = &gmGetGlobalP()->air_ride_sel; return s; }
static inline u32 padTriggerV(s8 p) { u32 b = HSD_PadCopyStatus[(u8)p].trigger; return b; }
static inline u32 padRepeatV(s8 p) { u32 b = HSD_PadCopyStatus[(u8)p].repeat; return b; }
static inline GmAirRideSel* airRideSel(void) { return airRideSelMainP(); }
static inline u32 padTriggerCpu(s8 p) { return padTriggerV(p); }
static inline u32 padRepeat(s8 p) { return padRepeatV(p); }

s8 CSS_airRide_CpuSettingInput(s8 p) {
    s8 owner;
    GmAirRideSel* g;
    u32 btn;
    u32 btn2;
    s8 changed;

    g = airRideSel();
    owner = g->cursor[p];
    btn = padTriggerCpu(p);
    btn2 = padRepeat(p);
    if (colorInputCpu(p)) {
        return 1;
    }
    if (btn & 0x1360) {
        if (btn & 0x200) {
            lbaudio_PlayCancelSFX();
        } else {
            lbaudio_PlayKetteiPreSFX();
        }
        stopCPU(p);
        resetCPU(p);
        if (g->slot_kind[owner] == 2) {
            setStateCpu(owner, 2, 0);
        }
        g->selecting_mask &= ~(1 << owner);
        return 1;
    }
    if (g->slot_kind[owner] == 2) {
        changed = 0;
        if (btn2 & 0x10008) {
            if (g->bar[p] == 1) {
                changed = 1;
                g->bar[p] = 0;
            }
        } else if (btn2 & 0x20004) {
            if (g->bar[p] == 0) {
                changed = 1;
                g->bar[p] = 1;
            }
        }
        if (changed) {
            lbaudio_PlayCursorSFX();
            CSS_airRide_SetSelplyCursor3Bar(p, g->bar[p]);
            CSS_airRide_SetSelplyCursor1PosBar(p, owner, g->bar[p]);
            CSS_airRide_UpdateSelplyCursor3(p, g->bar[p]);
            CSS_airRide_PushStateOrder(p, 2);
            return 1;
        }
    }
    if (g->bar[p] == 0) {
        changed = 0;
        if (btn2 & 0x80002) {
            if (g->slot_kind[owner] == 0) {
                if (g->hmn_handicap[owner] < 8) {
                    changed = 1;
                    g->hmn_handicap[owner]++;
                }
            } else if (g->slot_kind[owner] == 2) {
                if (g->cpu_handicap[owner] < 8) {
                    changed = 1;
                    g->cpu_handicap[owner]++;
                }
            }
        }
        if (changed) {
            lbaudio_PlayCursorSFX();
            updUp(owner);
            CSS_airRide_UpdateSelplyCursor3(p, g->bar[p]);
            CSS_airRide_PushStateOrder(p, 2);
            return 1;
        }
        changed = 0;
        if (btn2 & 0x40001) {
            if (g->slot_kind[owner] == 0) {
                if (g->hmn_handicap[owner] > 0) {
                    changed = 1;
                    g->hmn_handicap[owner]--;
                }
            } else if (g->slot_kind[owner] == 2) {
                if (g->cpu_handicap[owner] > 0) {
                    changed = 1;
                    g->cpu_handicap[owner]--;
                }
            }
        }
        if (changed) {
            lbaudio_PlayCursorSFX();
            updDown(owner);
            CSS_airRide_UpdateSelplyCursor3(p, g->bar[p]);
            CSS_airRide_PushStateOrder(p, 2);
            return 1;
        }
    } else {
        if (btn2 & 0x80002) {
            if (g->cpu_level[owner] < 8) {
                g->cpu_level[owner]++;
                lbaudio_PlayCursorSFX();
                upd5DUp(owner);
                CSS_airRide_UpdateSelplyCursor3(p, g->bar[p]);
                CSS_airRide_PushStateOrder(p, 2);
                return 1;
            }
        }
        if (btn2 & 0x40001) {
            if (g->cpu_level[owner] > 0) {
                g->cpu_level[owner]--;
                lbaudio_PlayCursorSFX();
                upd5DDown(owner);
                CSS_airRide_UpdateSelplyCursor3(p, g->bar[p]);
                CSS_airRide_PushStateOrder(p, 2);
                return 1;
            }
        }
    }
    return 0;
}

static inline u32 padRepeatReady(u8 p) { return HSD_PadCopyStatus[p].repeat; }

static inline void cpuOff(s8 port)
{
    GmGlobal* g = gmGetGlobalP();
    if (g->air_ride_sel.cursor_state[port] == 3) {
        CSS_airRide_HideSelplyCursor6(port);
    }
}

static inline void toStage(s8 port)
{
    GmAirRideSel* s = gmGetAirRideSel();
    s8 cur = s->cursor[port];
    if (s->cursor_state[port] != 2) {
        CSS_airRide_ShowSelplyCursor1(port);
        CSS_airRide_SetSelplyCursor1PosBar(port, cur, s->bar[port]);
        CSS_airRide_PushStateOrder(port, 2);
        CSS_airRide_CreateSelplyCursor3(port, cur, s->bar[port]);
        CSS_airRide_UpdateSelplyCursor3(port, s->bar[port]);
        CSS_airRide_SetSelplyCursor0Translucent(port, 1);
        s->cursor_state[port] = 2;
    }
}

static inline void toVehicle(s8 port)
{
    GmAirRideSel* s = gmGetAirRideSel();
    s8 cur = s->cursor[port];
    if (s->cursor_state[port] != 1) {
        CSS_airRide_ShowSelplyCursor1(port);
        CSS_airRide_SetSelplyCursor1PosIcon(port, cur, s->icon[cur]);
        fn_CSS_airRide_RaiseSelplyCursor1(port);
        CSS_airRide_PushStateOrder(port, 1);
        CSS_airRide_ShowSelplyCursor5(port, cur, s->icon[cur]);
        CSS_airRide_PushIconOrder(port, s->icon[cur]);
        CSS_airRide_AddIconRowSlot(port, s->icon[cur], 1);
        CSS_airRide_SetSelplyCursor0Translucent(port, 1);
        s->cursor_state[port] = 1;
    }
}

static inline void pick(GmAirRideSel* g, s8 p, s8 n) {
    CSS_airRide_SetSelplyCursor0Kind(p, g->pkind[n]);
    CSS_airRide_SetSelplyCursor0Pos(p, n);
    if (g->pkind[n] >= 4) {
        CSS_airRide_SetSelplyCursor6Pos(p, n, 1);
    } else {
        CSS_airRide_SetSelplyCursor6Pos(p, n, 0);
    }
    fn_CSS_airRide_StartSelplyCursor6(p);
    CSS_airRide_PushCursorOrder(p);
}

s8 fn_CSS_airRide_inputGrabberReadyScreen(s8 p) {
    GmAirRideSel* g = gmGetAirRideSel();
    s8 cur;
    u32 btn;
    u32 rep;
    s32 bit;

    cur = g->cursor[p];
    btn = padTrigger(p);
    rep = padRepeatReady(p);

    if (colorInput(p)) {
        return 1;
    }
    if (p == cur) {
        if (btn & 0x160) {
            lbaudio_PlayKetteiPreSFX();
            g->bar[p] = 0;
            cpuOff(p);
            toStage(p);
            g->selecting_mask |= 1 << cur;
            return 1;
        }
        if (btn & 0x200) {
            lbaudio_PlayCancelSFX();
            CSS_airRide_DestroySelplyEntry(cur);
            g->ready[cur] = 0;
            cpuOff(p);
            toVehicle(p);
            mnOpenSelplyWin(cur, p, g->icon_ckind[g->icon[cur]]);
            g->selecting_mask |= 1 << cur;
            return 1;
        }
    } else if (btn & 0x160) {
        if (g->slot_kind[cur] == 0 || (g->selecting_mask & (bit = 1 << cur))) {
            lbaudio_PlayBeepSFX();
            return 1;
        }
        g->cpu_edited = 1;
        lbaudio_PlayKetteiPreSFX();
        if (g->slot_kind[cur] == 3) {
            g->icon[cur] = HSD_Randi(g->icon_num);
            g->ply_icon_ckind[cur] = g->icon_ckind[g->icon[cur]];
            g->slot_kind[cur] = 2;
            setState(cur, 1, 0);
            cpuOff(p);
            toVehicle(p);
            mnOpenSelplyWin(cur, p, g->icon_ckind[g->icon[cur]]);
            g->selecting_mask |= bit;
            if (g->mask & (1 << p)) {
                CSS_airRide_SetSelplyAbtnKind(cur, g->pkind[cur]);
            }
            return 1;
        }
        if (g->slot_kind[cur] == 2) {
            lbaudio_PlayKetteiPreSFX();
            g->bar[p] = 1;
            cpuOff(p);
            toStage(p);
            setState(cur, 1, 0);
            g->selecting_mask |= bit;
            return 1;
        }
    } else if (btn & 0x200) {
        if (g->slot_kind[cur] == 2) {
            if ((bit = 1 << cur) & g->selecting_mask) {
                lbaudio_PlayBeepSFX();
                return 1;
            }
            lbaudio_PlayCancelSFX();
            g->cpu_edited = 1;
            g->slot_kind[cur] = 3;
            setState(cur, 4, 1);
            if (g->mask & bit) {
                CSS_airRide_SetSelplyAbtnKind(cur, g->pkind[cur]);
            }
            CSS_airRide_DestroySelplyEntry(cur);
            g->ready[cur] = 0;
            return 1;
        }
        lbaudio_PlayCursorSFX();
        pick(g, p, g->cursor[p] = p);
        return 1;
    }
    if (rep & 0x10008) {
        switch (g->cursor[p]) {
        case 1:
        case 3:
            g->cursor[p]--;
            break;
        }
    } else if (rep & 0x20004) {
        switch (g->cursor[p]) {
        case 0:
        case 2:
            g->cursor[p]++;
            break;
        }
    } else if (rep & 0x40001) {
        switch (g->cursor[p]) {
        case 2:
        case 3:
            g->cursor[p] -= 2;
            break;
        }
    } else if (rep & 0xC0003) {
        switch (g->cursor[p]) {
        case 0:
        case 1:
            g->cursor[p] += 2;
            break;
        }
    }
    if (g->cursor[p] != cur) {
        s8 n;
        lbaudio_PlayCursorSFX();
        n = g->cursor[p];
        CSS_airRide_ActivateSelplyCursor0(p);
        pick(g, p, n);
        return 1;
    }
    return 0;
}

#define GLOB() gmGetGlobalP()

static inline GmAirRideSel* at(GmAirRideSel* g, s32 i) {
    return (GmAirRideSel*)((u8*)g + i);
}

static inline GmAirRideSel* getGP(s8 p) {
    return (GmAirRideSel*)((u8*)&GLOB()->air_ride_sel + p);
}

static inline void updateIconsPlayer(s8 p) {
    GmAirRideSel* g;
    GmGlobal* gp;
    s8 st;
    s8 a;
    s8 b;
    gp = GLOB();
    st = gp->air_ride_sel.pkind[p];
    a = gp->air_ride_sel.hmn_handicap[p];
    b = gp->air_ride_sel.cpu_handicap[p];
    switch (st) {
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
    gp = GLOB();
    st = gp->air_ride_sel.pkind[p];
    a = gp->air_ride_sel.cpu_level[p];
    if (st == 1 || st == 2) {
        CSS_airRide_SetSelplyHandiLevel(p, 1, a);
        CSS_airRide_DestroySelplyHnum(p, 1);
    } else {
        CSS_airRide_HideSelplyHandi(p, 1);
        CSS_airRide_DestroySelplyHnum(p, 1);
    }
    g = &GLOB()->air_ride_sel;
    if ((u8)g->pkind[p] <= 1 || g->pkind[p] == 2) {
        CSS_airRide_SetSelplySicon2Kind(p, g->icon_ckind[g->icon[p]], gmGetColorAnimFrame(g->color[p]));
    } else {
        CSS_airRide_HideSelplySicon2(p);
    }
}

static inline void updateIconsP(s8 p, s32 pp) {
    GmAirRideSel* g;
    GmGlobal* gp;
    s8 st;
    s8 a;
    s8 b;
    gp = GLOB();
    st = gp->air_ride_sel.pkind[pp];
    a = gp->air_ride_sel.hmn_handicap[pp];
    b = gp->air_ride_sel.cpu_handicap[pp];
    switch (st) {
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
    gp = GLOB();
    st = gp->air_ride_sel.pkind[pp];
    a = gp->air_ride_sel.cpu_level[pp];
    if (st == 1 || st == 2) {
        CSS_airRide_SetSelplyHandiLevel(p, 1, a);
        CSS_airRide_DestroySelplyHnum(p, 1);
    } else {
        CSS_airRide_HideSelplyHandi(p, 1);
        CSS_airRide_DestroySelplyHnum(p, 1);
    }
    g = &GLOB()->air_ride_sel;
    if ((u8)g->pkind[pp] <= 1 || g->pkind[pp] == 2) {
        CSS_airRide_SetSelplySicon2Kind(p, g->icon_ckind[g->icon[pp]], gmGetColorAnimFrame(g->color[pp]));
    } else {
        CSS_airRide_HideSelplySicon2(p);
    }
}

static inline void setStatePlayer(s8 p, s8 val, s32 flag, GmAirRideSel* g) {
    s32 i;
    if (g->pkind[p] != val) {
        g->pkind[p] = val;
        for (i = 0; i < 4; i++) {
            if (g->cursor[i] == p) {
                CSS_airRide_SetSelplyCursor0Kind(i, val);
                CSS_airRide_SetSelplyCursor6Pos(i, p, flag);
            }
        }
        CSS_airRide_SetSelplyBoardKind(p, val, gmGetColorAnimFrame(g->color[p]));
        updateIconsPlayer(p);
    }
}

static inline void resetSelPlayer(s8 p) {
    GmAirRideSel* g = &GLOB()->air_ride_sel;
    s8 o = g->cursor[p];
    if (g->cursor_state[p] == 1) {
        CSS_airRide_RemoveIconRowSlot(p, g->icon[o]);
        fn_CSS_airRide_LowerSelplyCursor1(p);
        CSS_airRide_HideSelplyCursor1(p);
        CSS_airRide_HideSelplyCursor5(p);
        CSS_airRide_SetSelplyCursor0Translucent(p, 0);
    }
}

static inline s8 canSelectPlayer(s8 p) {
    GmAirRideSel* g;
    s8 r;
    s32 i;
    s32 n;
    g = &GLOB()->air_ride_sel;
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

static inline void show(GmAirRideSel* g, s8 p, s32 q) {
    s8 sel = q;
    CSS_airRide_CreateSelplyAbtn(p, g->pkind[sel]);
}

static inline void forceQuit(GmAirRideSel* g, s8 p) {
    GmAirRideSel* q2;
    GmAirRideSel* q;
    GmAirRideSel* s;
    s32 i;
    q = (GmAirRideSel*)((u8*)g + (int)(s8)p);
    q->slot_kind[0] = 3;
    s = &GLOB()->air_ride_sel;
    q2 = (GmAirRideSel*)((u8*)s + (int)(s8)p);
    if (q2->pkind[0] != 4) {
        q2->pkind[0] = 4;
        for (i = 0; i < 4; i++) {
            if (s->cursor[i] == p) {
                CSS_airRide_SetSelplyCursor0Kind(i, 4);
                CSS_airRide_SetSelplyCursor6Pos(i, p, 1);
            }
        }
        CSS_airRide_SetSelplyBoardKind(p, 4, gmGetColorAnimFrame(q2->color[0]));
        updateIconsP(p, (int)(s8)p);
    }
    CSS_airRide_DestroySelplyEntry(p);
    q->ready[0] = 0;
    g->selecting_mask &= ~(1 << p);
    CSS_airRide_RemoveCpuPlayers(p);
}

static inline HSD_PadStatus* __ir11Player(HSD_PadStatus* v) { return v; }

void fn_CSS_airRide_inputGrabber(void) {
    GmAirRideSel* q;
    s8 prev;
    s8 mask;
    s8 i;
    s32 bit;
    GmAirRideSel* g;
    s32 ii;
    s8 k;
    s8 o;
    s8 r;
    s8 a;
    s8 b;
    s8 c;

    g = &GLOB()->air_ride_sel;
    mask = 0;
    prev = g->mask;
    if (lbNetIsLinked()) {
        for (i = 0; i < 4; i++) {
            if (canSelectPlayer(i)) {
                mask |= 1 << i;
            }
        }
    } else {
        for (i = 0; i < 4; i++) {
            if (HSD_PadCopyStatus[(u8)i].err == 0) {
                mask |= 1 << i;
            }
        }
    }
    g->mask = mask;

    for (k = 0; k < 4; k++) {
        ii = k;
        q = (GmAirRideSel*)((u8*)g + ii);
        o = q->cursor[0];
        if (g->mask & (bit = 1 << ii)) {
            if (!(prev & bit)) {
                q->cursor[0] = k;
                show(g, k, ii);
                lbaudio_PlayKetteiPreSFX();
            }
        } else if (prev & bit) {
            bit = 1 << ii;
            q = (GmAirRideSel*)((u8*)g + ii);
            lbaudio_PlayCancelSFX();
            switch (q->cursor_state[0]) {
            case 0:
                break;
            case 3:
                if ((s32)getGP(ii)->cursor_state[0] == 3) {
                    CSS_airRide_HideSelplyCursor6(k);
                }
                break;
            case 2:
                if (o != k) {
                    setStatePlayer(o, 2, 0, &GLOB()->air_ride_sel);
                    g->selecting_mask &= ~(1 << o);
                } else {
                    CSS_airRide_DestroySelplyEntry(o);
                    g->ready[0, o] = 0;
                }
                if ((s32)getGP(ii)->cursor_state[0] == 2) {
                    CSS_airRide_HideSelplyCursor1(k);
                    CSS_airRide_DestroySelplyCursor3(k);
                    CSS_airRide_SetSelplyCursor0Translucent(k, 0);
                }
                break;
            case 1:
                if (o != k) {
                    setStatePlayer(o, 2, 0, &GLOB()->air_ride_sel);
                    g->selecting_mask &= ~(1 << o);
                    g->ready[o] = 2;
                }
                mnCloseSelplyWin(o);
                resetSelPlayer(k);
                break;
            }
            q->cursor[0] = k;
            if (q->slot_kind[0] == 0) {
                forceQuit(g, k);
            }
            if (lbNetIsLinked() && q->sub_pad[0] != -1) {
                HSD_PadState.port[k].a = -1;
                HSD_PadState.port[k].b = -1;
                g->sub_pad_taken[q->port[0]] &= ~(1 << q->sub_pad[0]);
                q->sub_pad[0] = -1;
                if (canSelectPlayer(k)) {
                    g->mask |= bit;
                } else {
                    g->mask &= ~bit;
                }
            }
            q->icon_saved[0] = q->icon[0];
            CSS_airRide_DestroySelplyAbtn(k);
            {
                GmAirRideSel* s = &GLOB()->air_ride_sel;
                GmAirRideSel* r2 = at(s, ii);
                if (r2->cursor_state[0]) {
                    if (s->mask & bit) {
                        CSS_airRide_CreateSelplyAbtn(k, r2->pkind[0]);
                    }
                    CSS_airRide_DeactivateSelplyCursor0(k);
                    r2->cursor_state[0] = 0;
                }
            }
        }
    }
    if (g->all_ready) {
        for (i = 0; i < 4; i++) {
            if ((HSD_PadCopyStatus[(u8)i].trigger & 0x1000) && g->ready[i] == 1) {
                GLOB();
                lbaudio_PlayKetteiSFX();
                CSS_airRide_StorePlayers();
                gmStoreDirectionPort(i);
                MnLoading_CreateLeaveAnim(7, gmGetMap(), 0);
                gmSetMinorExitTimer(0x12);
                lbaudio_StopBGM();
                g->started = 1;
                gmSetAirRideLoserPort(-1);
                return;
            }
        }
    }
    for (i = 0; i < 20; i++) {
        HSD_PadStatus* in = __ir11Player(&HSD_PadCopyStatus[(u8)i]);
        u32 held = in->button;
        u32 btn = in->trigger;
        if (held & 0x200) {
            if (++g->hold_b_timer[i] > 30) {
                lbaudio_PlayCancelSFX();
                gmStoreDirectionPort(i);
                gmStoreDirection(0x200);
                gmExitMinor();
                return;
            }
        } else {
            g->hold_b_timer[i] = 0;
        }
        if (btn & 0x10) {
            lbaudio_PlayKetteiSFX();
            gmStoreDirectionPort(i);
            gmStoreDirection(0x10);
            gmExitMinor();
            g->resume = 1;
            return;
        }
    }
    for (i = 0; i < 4; i++) {
        if (g->mask & (bit = 1 << i)) {
            r = 0;
            switch (g->cursor_state[i]) {
            case 3:
                r = fn_CSS_airRide_inputGrabberReadyScreen(i);
                break;
            case 2:
                r = CSS_airRide_CpuSettingInput(i);
                break;
            case 1:
                r = fn_CSS_airRide_chooseVehicleInputGrabber(i);
                break;
            case 0:
                r = CSS_airRide_JoinInput(i);
                break;
            }
            if (!(g->var_acted_mask & bit) && r) {
                g->var_acted_mask |= bit;
            }
        }
    }
    a = 0;
    b = 0;
    c = 0;
#define CNT(k) if (g->ready[k] == 1) { a++; } else if (g->ready[k] == 2) { b++; } if (g->cursor_state[k] == 1) { c++; }
    CNT(0) CNT(1) CNT(2) CNT(3)
    if (c == 0 && a >= 1 && a + b > 1) {
        if (g->all_ready == 0) {
            lbaudio_PlayMenuSFX(SFX_info_start_ok);
            CSS_airRide_CreateSelplyPstart(g->two_rows);
            g->all_ready = 1;
        }
    } else if (g->all_ready) {
        CSS_airRide_DestroySelplyPstart();
        g->all_ready = 0;
    }
}

static inline s8 colorInputFree(s32 p) {
    s8 owner;
    GmAirRideSel* g;
    u32 btn;
    s8 r;
    g = gmGetAirRideSel();
    owner = g->cursor[p];
    btn = HSD_PadCopyStatus[(u8)p].trigger;
    if (btn & 0xC00) {
        if ((g->slot_kind[owner] == 0 && owner == p) || g->slot_kind[owner] == 2) {
            if (g->slot_kind[owner] == 2) {
                g->cpu_edited = 1;
            }
            r = 0;
            if (btn & 0x400) {
                r = CSS_airRide_ChangeColor(owner, 0);
            } else if (btn & 0x800) {
                r = CSS_airRide_ChangeColor(owner, 1);
            }
            if (r) {
                s8 c;
                lbaudio_PlayCountSFX();
                c = g->pkind[owner];
                CSS_airRide_SetSelplyBoardKind(owner, c, gmGetColorAnimFrame(g->color[owner]));
                c = g->color[owner];
                if ((s32)(u8)((GmAirRideSel*)&gmGetGlobalP()->air_ride_sel)->pkind[owner] == 4) { /* read unsigned here: lbz + cmpwi, no extsb */
                    CSS_airRide_SetSelplyCursor0Color(owner, 8);
                    CSS_airRide_SetSelplyCursor6Color(owner, 0x14);
                    CSS_airRide_SetSelplyCursor1Color(owner, 0x14);
                    CSS_airRide_SetSelplyCursor5Color(owner, 8);
                } else {
                    CSS_airRide_SetSelplyCursor0Color(owner, gmGetColorAnimFrame(c));
                    CSS_airRide_SetSelplyCursor6Color(owner, gmGetColorAnimFrame(c));
                    CSS_airRide_SetSelplyCursor1Color(owner, gmGetColorAnimFrame(c));
                    CSS_airRide_SetSelplyCursor5Color(owner, gmGetColorAnimFrame(c));
                    CSS_airRide_SetSelplySicon2Color(owner, gmGetColorAnimFrame(c));
                }
            } else {
                lbaudio_PlayBeepSFX();
            }
        } else {
            lbaudio_PlayBeepSFX();
        }
        return 1;
    }
    return 0;
}

void CSS_airRide_FreeTimeInputGrabber(void) {
    GmAirRideSel* g;
    s8 m;
    s32 i;
    s8 p;
    u32 btn;
    u32 held;
    s8 owner;

    g = gmGetAirRideSel();
    m = 0;
    for (i = 0; i < 4; i++) {
        if (HSD_PadCopyStatus[(u8)i].err == 0) {
            m |= 1 << i;
        }
    }
    g->mask = m;
    p = g->var_solo_port;
    btn = HSD_PadCopyStatus[(u8)p].trigger;
    held = HSD_PadCopyStatus[(u8)p].button;
    if (g->all_ready && (btn & 0x1000)) {
        gmGetGlobalP();
        lbaudio_PlayKetteiSFX();
        CSS_airRide_StorePlayers();
        gmStoreDirectionPort(p);
        MnLoading_CreateLeaveAnim(7, gmGetMap(), 0);
        gmSetMinorExitTimer(0x12);
        lbaudio_StopBGM();
        g->started = 1;
        gmSetAirRideLoserPort(-1);
        return;
    }
    if (held & 0x200) {
        if (++g->hold_b_timer[p] > 0x1E) {
            lbaudio_PlayCancelSFX();
            gmStoreDirectionPort(p);
            gmStoreDirection(0x200);
            gmExitMinor();
        }
    } else {
        g->hold_b_timer[p] = 0;
    }
    owner = g->cursor[p];
    switch (g->cursor_state[p]) {
    case 0:
    case 2:
        break;
    case 3:
        if (!colorInputFree(p) && (btn & 0x200)) {
            lbaudio_PlayCancelSFX();
            mnOpenSelplyWin(owner, p, g->icon_ckind[g->icon[owner]]);
            CSS_airRide_ShowSelplyCursor1(p);
            CSS_airRide_SetSelplyCursor1PosIcon(p, owner, g->icon[owner]);
            fn_CSS_airRide_RaiseSelplyCursor1(p);
            CSS_airRide_PushStateOrder(p, 1);
            CSS_airRide_ShowSelplyCursor5(p, owner, g->icon[owner]);
            CSS_airRide_DestroySelplyEntry(owner);
            g->ready[owner] = 0;
            g->cursor_state[p] = 1;
            g->selecting_mask |= 1 << owner;
        }
        break;
    case 1:
        if (!colorInputFree(p)) {
            if (btn & 0x1160) {
                lbaudio_PlayKetteiPreSFX();
                CSS_airRide_CreateSelplyEntryWithIntro(owner);
                g->ready[owner] = 1;
                mnCloseSelplyWin(owner);
                fn_CSS_airRide_LowerSelplyCursor1(p);
                CSS_airRide_HideSelplyCursor1(p);
                CSS_airRide_HideSelplyCursor5(p);
                g->cursor_state[p] = 3;
                g->selecting_mask &= ~(1 << owner);
            } else {
                CSS_airRide_MoveMachineCursor(p);
            }
        }
        break;
    }
    if (((s8*)g->ready)[p] == 1) {
        if (g->all_ready == 0) {
            lbaudio_PlayMenuSFX(SFX_info_start_ok);
            CSS_airRide_CreateSelplyPstart(g->two_rows);
            g->all_ready = 1;
        }
    } else if (g->all_ready != 0) {
        CSS_airRide_DestroySelplyPstart();
        g->all_ready = 0;
    }
}

void CSS_airRide_Main(void) {
    EntSet buf;
    GmAirRideSel* p;
    s32 i;
    CharacterDesc* r;

    p = &gmGetGlobalP()->air_ride_sel;
    if (p->loading_leave == 1) {
        if (gmIsBeforeMinorFrame(0x1E) == 1) {
            return;
        }
    } else if (gmIsBeforeMinorFrame(5) == 1) {
        return;
    }
    if (gmGetMinorExitTimer() != 0xFFFFFFFF) {
        if (gmTickMinorExitTimer() == 1) {
            gmStoreDirection(0x1000);
            gmExitMinor();
        }
        return;
    }
    if (p->screen == 2) {
        CSS_airRide_FreeTimeInputGrabber();
    } else {
        fn_CSS_airRide_inputGrabber();
    }
    PreloadEntry_InitAll(buf.e);
    for (i = 0; i < 4; i++) {
        switch (p->ready[i]) {
        case 1:
        case 2:
            r = Character_GetDesc(p->icon_ckind[p->icon[i]]);
            PreloadEntry_SetRiderKind(buf.e, i, r->rider_kind);
            PreloadEntry_SetVcKind(buf.e, i, r->is_bike);
            PreloadEntry_SetMachineKind(buf.e, i, r->machine_kind);
            break;
        }
    }
    Preload_CommitEntries(&buf);
    lbDvd_PreloadUpdate();
}
