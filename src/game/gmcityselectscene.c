#include "types.h"
#include "msl/string.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/random.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"
#include "game/gmlib.h"
#include "game/lbnet.h"
#include "game/gmcityselect.h"
#include "game/lbdvd.h"
#include "game/ent.h"
#include "game/pltrick.h"
#include "game/stage.h"
#include "game/gmracecommon.h"
#include "game/gmmain.h"
#include "game/lbmemcard.h"
#include "game/gmscene.h"

static inline void raiseHandicapLevel(s8 m)
{
    GmCitySel* g = &gmGetGlobalP()->city_sel;
    s8 kind = g->pkind[m];
    s8 v = g->cpu_level[m];
    if (kind == 1 || kind == 2) {
        CitySelect_RaiseSelplyHandiCtLevel(m, 1, v);
        CitySelect_CreateSelplyHnumCt(m, 1, v + 1);
    } else {
        CitySelect_HideSelplyHandiCt(m, 1);
        CitySelect_DestroySelplyHnumCt(m, 1);
    }
}

static inline void setHandicapLevel(s8 m)
{
    GmCitySel* g = &gmGetGlobalP()->city_sel;
    s8 kind = g->pkind[m];
    s8 v = g->cpu_level[m];
    if (kind == 1 || kind == 2) {
        CitySelect_SetSelplyHandiCtLevel(m, 1, v);
        CitySelect_CreateSelplyHnumCt(m, 1, v + 1);
    } else {
        CitySelect_HideSelplyHandiCt(m, 1);
        CitySelect_DestroySelplyHnumCt(m, 1);
    }
}

s8 CitySelect_HandicapInput(s8 player)
{
    u32 btn;
    GmCitySel* s;
    s8 changed;
    s8 m;

    s = gmGetCitySel();
    m = s->cursor[player];
    btn = HSD_PadCopyStatus[(u8)player].repeat;
    if (s->screen == 1 && s->slot_kind[m] == 2) {
        changed = 0;
        if (btn & 0x10008) {
            if (s->bar[player] == 1) {
                changed = 1;
                s->bar[player] = 0;
            }
        } else if (btn & 0x20004) {
            if (s->bar[player] == 0) {
                changed = 1;
                s->bar[player] = 1;
            }
        }
        if (changed) {
            lbaudio_PlayCursorSFX();
            CitySelect_SetSelplyCursor3CtBar(player, s->bar[player]);
            CitySelect_SetSelplyCursor1CtPosBar(player, m, s->bar[player]);
            CitySelect_UpdateSelplyCursor3Ct(player, s->bar[player]);
            CitySelect_PushStateOrder(player, 2);
            return 1;
        }
    }
    if (s->bar[player] == 0) {
        if (btn & 0x80002) {
            changed = 0;
            if (s->slot_kind[m] == 0) {
                if (s->hmn_handicap[m] < 8) {
                    changed = 1;
                    s->hmn_handicap[m]++;
                }
            } else if (s->slot_kind[m] == 2) {
                if (s->cpu_handicap[m] < 8) {
                    changed = 1;
                    s->cpu_handicap[m]++;
                }
            }
            if (changed) {
                lbaudio_PlayCursorSFX();
                CitySelect_UpdateSelplyHandiCtLevel(m, 1, 1);
                CitySelect_UpdateSelplyCursor3Ct(player, s->bar[player]);
                CitySelect_PushStateOrder(player, 2);
                return 1;
            }
        }
        if (btn & 0x40001) {
            changed = 0;
            if (s->slot_kind[m] == 0) {
                if (s->hmn_handicap[m] > 0) {
                    changed = 1;
                    s->hmn_handicap[m]--;
                }
            } else if (s->slot_kind[m] == 2) {
                if (s->cpu_handicap[m] > 0) {
                    changed = 1;
                    s->cpu_handicap[m]--;
                }
            }
            if (changed) {
                lbaudio_PlayCursorSFX();
                CitySelect_UpdateSelplyHandiCtLevel(m, 0, 1);
                CitySelect_UpdateSelplyCursor3Ct(player, s->bar[player]);
                CitySelect_PushStateOrder(player, 2);
                return 1;
            }
        }
    } else {
        if ((btn & 0x80002) && s->cpu_level[m] < 8) {
            s->cpu_level[m]++;
            lbaudio_PlayCursorSFX();
            raiseHandicapLevel(m);
            CitySelect_UpdateSelplyCursor3Ct(player, s->bar[player]);
            CitySelect_PushStateOrder(player, 2);
            return 1;
        }
        if ((btn & 0x40001) && s->cpu_level[m] > 0) {
            s->cpu_level[m]--;
            lbaudio_PlayCursorSFX();
            setHandicapLevel(m);
            CitySelect_UpdateSelplyCursor3Ct(player, s->bar[player]);
            CitySelect_PushStateOrder(player, 2);
            return 1;
        }
    }
    return 0;
}

s8 CitySelect_PanelCursorInput(s8 player)
{
    GmCitySel* s;
    u32 btn;
    u8 cur;
    s8 v;

    s = gmGetCitySel();
    cur = s->cursor[player];
    btn = HSD_PadCopyStatus[(u8)player].repeat;
    if (btn & 0x10008) {
        switch ((s8)cur) {
        case 1:
        case 3:
            s->cursor[player]--;
            break;
        }
    } else if (btn & 0x20004) {
        switch ((s8)cur) {
        case 0:
        case 2:
            s->cursor[player]++;
            break;
        }
    } else if (btn & 0x40001) {
        switch ((s8)cur) {
        case 2:
        case 3:
            s->cursor[player] = cur - 2;
            break;
        }
    } else if (btn & 0xC0003) {
        switch ((s8)cur) {
        case 0:
        case 1:
            s->cursor[player] = cur + 2;
            break;
        }
    }
    if (s->cursor[player] != (s8)cur) {
        lbaudio_PlayCursorSFX();
        v = s->cursor[player];
        CitySelect_ActivateSelplyCursor0Ct(player);
        CitySelect_SetSelplyCursor0CtKind(player, s->pkind[v]);
        CitySelect_SetSelplyCursor0CtPos(player, v);
        if (s->pkind[v] >= 4) {
            CitySelect_SetSelplyCursor6CtPos(player, v, 1);
        } else {
            CitySelect_SetSelplyCursor6CtPos(player, v, 0);
        }
        fn_CitySelect_StartSelplyCursor6Ct(player);
        CitySelect_PushCursorOrder(player);
        return 1;
    }
    return 0;
}

static inline HSD_PadStatus* subPad(u8 c, u8 k)
{
    return &(HSD_PadCopyStatusRows + 1)[c][k];
}
static inline s8 isAvail(s8 port)
{
    GmCitySel* g = gmGetCitySel();
    s8 ok = 0;
    s8 sel = g->sub_pad[port];
    s32 k;
    if (sel == -1) {
        s32 n = 0;
        for (k = 0; k < 4; k++) {
            if (subPad(g->port[port], k)->err == 0) {
                n++;
            }
        }
        if (n >= g->port_index[port] + 1) {
            for (k = 0; k < 4; k++) {
                s8 c = g->port[port];
                if (!(g->sub_pad_taken[c] & (1 << k)) && subPad(c, k)->err == 0) {
                    ok = 1;
                    break;
                }
            }
        }
    } else if (((HSD_PadStatus(*)[4])&HSD_PadCopyStatus[4])[(u8)g->port[port]][(u8)sel].err == 0) {
        ok = 1;
    }
    return ok;
}
static inline GmCitySel* __ir1(GmCitySel* v) { return v; }
static inline void setState(s8 port, s32 state)
{
    s32 j;
    GmCitySel* s = __ir1(&gmGetGlobalP()->city_sel);
    if (s->pkind[port] != state) {
        s->pkind[port] = state;
        for (j = 0; j < 4; j++) {
            if (s->cursor[j] == port) {
                CitySelect_SetSelplyCursor0CtKind(j, state);
                CitySelect_SetSelplyCursor6CtPos(j, port, state == 4);
            }
        }
        {
            s8 c = s->color[port];
            GmGlobal* g = gmGetGlobalP();
            if (state == 4 && g->city_sel.screen == 2 && !(g->city_sel.mask & (1 << port))) {
                CitySelect_SetSelplyBoardCtKind(port, 5, gmGetColorAnimFrame(c));
            } else {
                CitySelect_SetSelplyBoardCtKind(port, state, gmGetColorAnimFrame(c));
            }
        }
        CitySelect_UpdateSelplyHandiCtLevel(port, 0, 0);
        CitySelect_UpdateHandicap(port);
        CitySelect_UpdatePlayerIcon(port);
    }
}
static inline void setKindG(s8 port)
{
    GmGlobal* g = gmGetGlobalP();
    s8 kind = g->city_sel.pkind[port];
    s8 v = g->city_sel.cpu_level[port];
    if (kind == 1 || kind == 2) {
        CitySelect_SetSelplyHandiCtLevel(port, 1, v);
        CitySelect_DestroySelplyHnumCt(port, 1);
    } else {
        CitySelect_HideSelplyHandiCt(port, 1);
        CitySelect_DestroySelplyHnumCt(port, 1);
    }
}
static inline void setStateG(s8 port, s32 state)
{
    s32 j;
    GmCitySel* s = gmGetCitySel();
    if (s->pkind[port] != state) {
        s->pkind[port] = state;
        for (j = 0; j < 4; j++) {
            if (s->cursor[j] == port) {
                CitySelect_SetSelplyCursor0CtKind(j, state);
                CitySelect_SetSelplyCursor6CtPos(j, port, state == 4);
            }
        }
        {
            s8 c = s->color[port];
            GmGlobal* g = gmGetGlobalP();
            if (state == 4 && g->city_sel.screen == 2 && !(g->city_sel.mask & (1 << port))) {
                CitySelect_SetSelplyBoardCtKind(port, 5, gmGetColorAnimFrame(c));
            } else {
                CitySelect_SetSelplyBoardCtKind(port, state, gmGetColorAnimFrame(c));
            }
        }
        CitySelect_UpdateSelplyHandiCtLevel(port, 0, 0);
        setKindG(port);
        CitySelect_UpdatePlayerIcon(port);
    }
}

static inline void unready(s8 j)
{
    GmGlobal* g = gmGetGlobalP();
    if (g->city_sel.cursor_state[j] == 2) {
        CitySelect_HideSelplyCursor1Ct(j);
        CitySelect_SetSelplyCursor0CtTranslucent(j, 0);
        CitySelect_DestroySelplyCursor3Ct(j);
    }
}
static inline s8 countHumans(void)
{
    GmCitySel* s = gmGetCitySel();
    s8 i;
    s8 n = 0;
    for (i = 0; i < 4; i++) {
        if (s->slot_kind[i] == 0) {
            n++;
        }
    }
    return n;
}

static inline s8 get(GmCitySel* s2, s8 port) { return s2->cursor[port]; }

s8 CitySelect_TrialJoinInput(s8 port)
{
    GmCitySel* s = gmGetCitySel();
    s8 found = 0;
    s8 m = s->cursor[port];
    s32 i;

    if (lbNetIsLinked()) {
        for (i = 0; i < 4; i++) {
            s8 c = s->port[port];
            if (!(s->sub_pad_taken[c] & (1 << i)) && (subPad(c, i)->trigger & 0x1160)) {
                HSD_PadState.port[port].a = s->port[port];
                HSD_PadState.port[port].b = i;
                s->sub_pad_taken[s->port[port]] |= 1 << i;
                s->sub_pad[port] = i;
                if (isAvail(port)) {
                    s->mask |= 1 << port;
                } else {
                    s->mask &= ~(1 << port);
                }
                found = 1;
                break;
            }
        }
    } else if (HSD_PadCopyStatus[(u8)port].trigger & 0x1160) {
        found = 1;
    }
    if (found) {
    if (s->selecting_mask & (1 << port)) {
        for (i = 0; i < 4; i++) {
            if (i != port && s->cursor[i] == m && s->cursor_state[i] == 2) {
                if (s->cursor_state[i] == 2) {
                    unready(i);
                    fn_CitySelect_FinishCursor(i);
                }
                setState(m, 2);
                s->selecting_mask &= ~(1 << m);
                break;
            }
        }
    }
    lbaudio_PlayKetteiPreSFX();
    m = s->cursor[port] = port;
    if (s->slot_kind[port] == 2) {
        CitySelect_DestroySelplyEntryCt(port);
        s->ready[(s8)port] = 0;
    }
    s->prev_slot_kind[port] = s->slot_kind[port];
    s->slot_kind[port] = 0;
    setState(m, 0);
    CitySelect_SetCursorColor(port, s->color[port]);
    {
        GmCitySel* s2 = gmGetCitySel();
        s8 m2 = get(s2, port);
        if (s2->cursor_state[port] == 0) {
            CitySelect_DestroySelplyAbtnCt(port);
            CitySelect_SetSelplyCursor0CtPos(port, m2);
            if (s2->pkind[m2] >= 4) {
                CitySelect_SetSelplyCursor6CtPos(port, m2, 1);
            } else {
                CitySelect_SetSelplyCursor6CtPos(port, m2, 0);
            }
            CitySelect_SetSelplyCursor0CtKind(port, s2->pkind[m2]);
            CitySelect_SetCursorColor(port, s2->color[port]);
            CitySelect_ActivateSelplyCursor0Ct(port);
            CitySelect_PushCursorOrder(port);
        }
    }
    fn_CitySelect_FinishCursor(port);
    CitySelect_CreateSelplyEntryCtWithIntro(port);
    s->ready[port] = 1;
    CitySelect_AddCpuPlayers(port);
    if (countHumans() >= 2 && s->cpu_edited == 0) {
        for (i = 0; i < 4; i++) {
            if (s->slot_kind[i] == 2) {
                s->slot_kind[i] = 3;
                setStateG(i, 4);
                if (s->mask & (1 << i)) {
                    CitySelect_SetSelplyAbtnCtKind(i, s->pkind[i]);
                }
                CitySelect_DestroySelplyEntryCt(i);
                s->ready[i] = 0;
            }
        }
    }
    return 1;
    }
    return 0;
}

static inline void setStateTrialSetting(s8 port, s32 state, s32 flag)
{
    GmCitySel* s = gmGetCitySel();
    s32 j;
    if (s->pkind[port] != state) {
        s->pkind[port] = state;
        for (j = 0; j < 4; j++) {
            if (s->cursor[j] == port) {
                CitySelect_SetSelplyCursor0CtKind(j, state);
                CitySelect_SetSelplyCursor6CtPos(j, port, flag);
            }
        }
        CitySelect_SetBoardKind(port, state, s->color[port]);
        CitySelect_UpdateSelplyHandiCtLevel(port, 0, 0);
        CitySelect_UpdateHandicap(port);
        CitySelect_UpdatePlayerIcon(port);
    }
}

static inline u32 getPadTrigger(u8 port)
{
  return HSD_PadCopyStatus[port].trigger;
}

s8 CitySelect_TrialSettingInput(s8 port)
{
  GmCitySel *s;
  s8 cur;
  u32 btn;
  GmGlobal *g;
  s = gmGetCitySel();
  cur = s->cursor[port];
  btn = getPadTrigger(port);
  if (CitySelect_HandleColorInput(port))
  {
    return 1;
  }
  if (btn & 0x1360)
  {
    lbaudio_PlayKetteiPreSFX();
    g = gmGetGlobalP();
    if (((s32) g->city_sel.cursor_state[port]) == 2)
    {
      CitySelect_HideSelplyCursor1Ct(port);
      CitySelect_SetSelplyCursor0CtTranslucent(port, 0);
      CitySelect_DestroySelplyCursor3Ct(port);
    }
    g = gmGetGlobalP();
    if (((s32) g->city_sel.cursor_state[port]) != 3)
    {
      fn_CitySelect_StartSelplyCursor6Ct(port);
      CitySelect_PushCursorOrder(port);
      g->city_sel.cursor_state[port] = 3;
    }
    if (((s32) s->slot_kind[cur]) == 2)
    {
      setStateTrialSetting(cur, 2, 0);
    }
    s->selecting_mask &= ~(1 << cur);
    return 1;
  }
  return CitySelect_HandicapInput(port) != 0;
}

static inline void setInside(s8 port, s8 kind, s8 color)
{
    GmGlobal* g = gmGetGlobalP();
    if (g->city_sel.screen == 2 && !(g->city_sel.mask & (1 << port)) && kind == 4) {
        CitySelect_SetSelplyBoardCtKind(port, 5, gmGetColorAnimFrame(color));
    } else {
        CitySelect_SetSelplyBoardCtKind(port, kind, gmGetColorAnimFrame(color));
    }
}
static inline u32 padTrigger(u8 p) { return HSD_PadCopyStatus[p].trigger; }
static inline s8 colorInput(s32 port)
{
    GmCitySel* s = gmGetCitySel();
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
                r = CitySelect_ChangeColor(cur, 0);
            } else if (btn & 0x800) {
                r = CitySelect_ChangeColor(cur, 1);
            }
            if (r != 0) {
                lbaudio_PlayCountSFX();
                setInside(cur, s->pkind[cur], s->color[cur]);
                CitySelect_SetCursorColor(cur, s->color[cur]);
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
static inline void setStateInput(s8 port, s32 state, s32 flag)
{
    GmCitySel* s = gmGetCitySel();
    s32 j;
    if (s->pkind[port] != state) {
        s->pkind[port] = state;
        for (j = 0; j < 4; j++) {
            if (s->cursor[j] == port) {
                CitySelect_SetSelplyCursor0CtKind(j, state);
                CitySelect_SetSelplyCursor6CtPos(j, port, flag);
            }
        }
        setInside(port, state, s->color[port]);
        CitySelect_UpdateSelplyHandiCtLevel(port, 0, 0);
        CitySelect_UpdateHandicap(port);
        CitySelect_UpdatePlayerIcon(port);
    }
}
static inline s8 canSelect(s8 p)
{
    GmCitySel* s;
    s8 r;
    s32 i;
    s32 n;
    s = gmGetCitySel();
    r = 0;
    if (s->sub_pad[p] == -1) {
        n = 0;
        for (i = 0; i < 4; i++) {
            if (HSD_PadCopyStatusRows[(u8)s->port[p] + 1][(u8)i].err == 0) {
                n++;
            }
        }
        if (n >= s->port_index[p] + 1) {
            for (i = 0; i < 4; i++) {
                if (!(s->sub_pad_taken[s->port[p]] & (1 << i)) &&
                    HSD_PadCopyStatusRows[(u8)s->port[p] + 1][(u8)i].err == 0) {
                    r = 1;
                    break;
                }
            }
        }
    } else if (((HSD_PadStatus(*)[4])&HSD_PadCopyStatus[4])[(u8)s->port[p]][(u8)s->sub_pad[p]].err == 0) {
        r = 1;
    }
    return r;
}

static inline void toCursor(s8 port)
{
    GmCitySel* s2 = gmGetCitySel();
    s8 a = s2->cursor[port];
    if (s2->cursor_state[port] != 2) {
        CitySelect_ShowSelplyCursor1Ct(port);
        CitySelect_SetSelplyCursor1CtPosBar(port, a, s2->bar[port]);
        CitySelect_PushStateOrder(port, 2);
        CitySelect_CreateSelplyCursor3Ct(port, a, s2->bar[port]);
        CitySelect_UpdateSelplyCursor3Ct(port, s2->bar[port]);
        CitySelect_SetSelplyCursor0CtTranslucent(port, 1);
        s2->cursor_state[port] = 2;
    }
}
static inline void chk3(s8 port)
{
    GmGlobal* g = gmGetGlobalP();
    if (g->city_sel.cursor_state[port] == 3) {
        CitySelect_HideSelplyCursor6Ct(port);
    }
}
static inline void toIdle(s8 port)
{
    GmCitySel* s2 = gmGetCitySel();
    if (s2->cursor_state[port]) {
        if (s2->mask & (1 << port)) {
            CitySelect_CreateSelplyAbtnCt(port, s2->pkind[port]);
        }
        CitySelect_DeactivateSelplyCursor0Ct(port);
        s2->cursor_state[port] = 0;
    }
}

s8 CitySelect_InputUpdate(s8 port)
{
    GmCitySel* s;
    s8 cur;
    u32 btn;
    s32 bit;

    s = gmGetCitySel();
    cur = s->cursor[port];
    btn = padTrigger(port);
    if (colorInput(port)) {
        return 1;
    }
    if (cur == port) {
        if (btn & 0x200) {
            lbaudio_PlayCancelSFX();
            s->slot_kind[cur] = 3;
            setStateInput(cur, 4, 1);
            CitySelect_DestroySelplyEntryCt(cur);
            s->ready[cur] = 0;
            if (lbNetIsLinked()) {
                HSD_PadState.port[port].a = -1;
                HSD_PadState.port[port].b = -1;
                s->sub_pad_taken[s->port[port]] &= ~(1 << s->sub_pad[port]);
                s->sub_pad[port] = -1;
                if (canSelect(port)) {
                    s->mask |= 1 << port;
                } else {
                    s->mask &= ~(1 << port);
                }
            }
            chk3(port);
            toIdle(port);
            CitySelect_RemoveCpuPlayers(port);
            return 1;
        }
    } else {
        if (btn & 0x160) {
            bit = 1 << cur;
            if ((s->selecting_mask & bit) || s->slot_kind[cur] == 0) {
                lbaudio_PlayBeepSFX();
                return 1;
            }
            s->cpu_edited = 1;
            if (s->slot_kind[cur] == 3) {
                lbaudio_PlayKetteiPreSFX();
                s->slot_kind[cur] = 2;
                setStateInput(cur, 2, 0);
                CitySelect_SetSelplyAbtnCtKind(cur, s->pkind[cur]);
                CitySelect_DestroySelplyEntryCt(cur);
                s->ready[cur] = 2;
                return 1;
            }
            if (s->slot_kind[cur] == 2) {
                lbaudio_PlayKetteiPreSFX();
                s->bar[port] = 1;
                chk3(port);
                toCursor(port);
                setStateInput(cur, 1, 0);
                s->selecting_mask |= bit;
                return 1;
            }
        } else if (btn & 0x200) {
            if (s->slot_kind[cur] == 2) {
                if (s->selecting_mask & (bit = 1 << cur)) {
                    lbaudio_PlayBeepSFX();
                    return 1;
                }
                lbaudio_PlayCancelSFX();
                s->cpu_edited = 1;
                s->slot_kind[cur] = 3;
                setStateInput(cur, 4, 1);
                if (s->mask & bit) {
                    CitySelect_SetSelplyAbtnCtKind(cur, s->pkind[cur]);
                }
                CitySelect_DestroySelplyEntryCt(cur);
                s->ready[cur] = 0;
                return 1;
            }
            lbaudio_PlayCursorSFX();
            s->cursor[port] = port;
            CitySelect_SetSelplyCursor0CtKind(port, s->pkind[(s16)port]);
            CitySelect_SetSelplyCursor0CtPos(port, port);
            if (s->pkind[(s16)port] >= 4) {
                CitySelect_SetSelplyCursor6CtPos(port, port, 1);
            } else {
                CitySelect_SetSelplyCursor6CtPos(port, port, 0);
            }
            fn_CitySelect_StartSelplyCursor6Ct(port);
            CitySelect_PushCursorOrder(port);
            return 1;
        }
    }
    return CitySelect_PanelCursorInput(port) != 0;
}

static inline HSD_PadStatus* subPadStadium(u8 c, u8 k)
{
    return HSD_PadCopyStatus + 4 + c * 4 + k;
}
static inline s8 isAvailStadium(s8 port)
{
    GmCitySel* g = gmGetCitySel();
    s8 ok = 0;
    s8 sel = g->sub_pad[port];
    s32 k;
    if (sel == -1) {
        s32 n = 0;
        for (k = 0; k < 4; k++) {
            if (subPadStadium(g->port[port], k)->err == 0) {
                n++;
            }
        }
        if (n >= g->port_index[port] + 1) {
            for (k = 0; k < 4; k++) {
                s8 c = g->port[port];
                if (!(g->sub_pad_taken[c] & (1 << k)) && subPadStadium(c, k)->err == 0) {
                    ok = 1;
                    break;
                }
            }
        }
    } else if (HSD_PadQueueStatus[(u8)g->port[port]][(u8)sel].err == 0) {
        ok = 1;
    }
    return ok;
}
static inline void updateImage(s8 port)
{
    GmCitySel* s = gmGetCitySel();
    s8 kind = s->pkind[port];
    if (s->screen == 0) {
        CitySelect_HideSelplySicon2Ct(port);
    } else if ((u8)kind <= 1 || kind == 2) {
        CitySelect_SetSelplySicon2CtKind(port, s->icon_ckind[s->icon[port]], gmGetColorAnimFrame(s->color[port]));
    } else {
        CitySelect_HideSelplySicon2Ct(port);
    }
}
static inline void indicator(s8 port, s8 c, u8 state)
{
    GmGlobal* g = gmGetGlobalP();
    if (g->city_sel.screen == 2 && !(g->city_sel.mask & (1 << port)) && (s8)state == 4) {
        CitySelect_SetSelplyBoardCtKind(port, 5, gmGetColorAnimFrame(c));
    } else {
        CitySelect_SetSelplyBoardCtKind(port, state, gmGetColorAnimFrame(c));
    }
}

static inline void setStateGStadium(s8 port, s32 state)
{
    s32 j;
    GmCitySel* s = gmGetCitySel();
    if (s->pkind[port] != state) {
        s->pkind[port] = state;
        for (j = 0; j < 4; j++) {
            if (s->cursor[j] == port) {
                CitySelect_SetSelplyCursor0CtKind(j, state);
                CitySelect_SetSelplyCursor6CtPos(j, port, state == 4);
            }
        }
        indicator(port, s->color[port], state);
        CitySelect_UpdateSelplyHandiCtLevel(port, 0, 0);
        setKindG(port);
        updateImage(port);
    }
}

static inline void setOutside(s8 port, s8 color)
{
    GmCitySel* s = gmGetCitySel();
    if ((s32)s->pkind[port] == 4) {
        CitySelect_SetSelplyCursor0CtColor(port, 8);
        CitySelect_SetSelplyCursor6CtColor(port, 0x14);
        CitySelect_SetSelplyCursor1CtColor(port, 0x14);
        if (s->screen != 0) {
            CitySelect_SetSelplyCursor5CtColor(port, 8);
        }
    } else {
        CitySelect_SetSelplyCursor0CtColor(port, gmGetColorAnimFrame(color));
        CitySelect_SetSelplyCursor6CtColor(port, gmGetColorAnimFrame(color));
        CitySelect_SetSelplyCursor1CtColor(port, gmGetColorAnimFrame(color));
        if (s->screen != 0) {
            CitySelect_SetSelplyCursor5CtColor(port, gmGetColorAnimFrame(color));
        }
        CitySelect_SetSelplySicon2CtColor(port, gmGetColorAnimFrame(color));
    }
}
static inline void cancelReady(s8 port)
{
    GmCitySel* g = gmGetCitySel();
    s8 mm = g->cursor[port];
    if (g->cursor_state[port] == 1) {
        CitySelect_RemoveIconRowSlot(port, g->icon[mm]);
        fn_CitySelect_LowerSelplyCursor1Ct(port);
        CitySelect_HideSelplyCursor1Ct(port);
        CitySelect_HideSelplyCursor5Ct(port);
        CitySelect_SetSelplyCursor0CtTranslucent(port, 0);
    }
}
static inline void setKind2(s8 port, s8 raw)
{
    GmCitySel* g = gmGetCitySel();
    s8 kind = g->pkind[port];
    s8 v = g->cpu_level[port];
    if (kind == 1 || kind == 2) {
        CitySelect_SetSelplyHandiCtLevel(raw, 1, v);
        CitySelect_DestroySelplyHnumCt(raw, 1);
    } else {
        CitySelect_HideSelplyHandiCt(raw, 1);
        CitySelect_DestroySelplyHnumCt(raw, 1);
    }
}
static inline void updateImage2(s8 port, s8 raw)
{
    GmCitySel* s = gmGetCitySel();
    s8 kind = s->pkind[port];
    if (s->screen == 0) {
        CitySelect_HideSelplySicon2Ct(raw);
    } else if ((u8)kind <= 1 || kind == 2) {
        CitySelect_SetSelplySicon2CtKind(raw, s->icon_ckind[s->icon[port]], gmGetColorAnimFrame(s->color[port]));
    } else {
        CitySelect_HideSelplySicon2Ct(raw);
    }
}
static inline void indicator2(s8 port, s8 raw, s8 c, u8 state)
{
    GmGlobal* g = gmGetGlobalP();
    if (g->city_sel.screen == 2 && !(g->city_sel.mask & (1 << port)) && (s8)state == 4) {
        CitySelect_SetSelplyBoardCtKind(raw, 5, gmGetColorAnimFrame(c));
    } else {
        CitySelect_SetSelplyBoardCtKind(raw, state, gmGetColorAnimFrame(c));
    }
}
static inline void setState2(s8 port, s8 raw, s32 state)
{
    s32 j;
    GmCitySel* s = gmGetCitySel();
    if (s->pkind[port] != state) {
        s->pkind[port] = state;
        for (j = 0; j < 4; j++) {
            if (s->cursor[j] == port) {
                CitySelect_SetSelplyCursor0CtKind(j, state);
                CitySelect_SetSelplyCursor6CtPos(j, raw, state == 4);
            }
        }
        indicator2(port, raw, s->color[port], state);
        CitySelect_UpdateSelplyHandiCtLevel(raw, 0, 0);
        setKind2(port, raw);
        updateImage2(port, raw);
    }
}

static inline void selInit(s8 port)
    {
        GmCitySel* g = gmGetCitySel();
        s8 m = g->cursor[port];
        if (g->cursor_state[port] == 0) {
            CitySelect_DestroySelplyAbtnCt(port);
            CitySelect_SetSelplyCursor0CtPos(port, m);
            if (g->pkind[m] >= 4) {
                CitySelect_SetSelplyCursor6CtPos(port, m, 1);
            } else {
                CitySelect_SetSelplyCursor6CtPos(port, m, 0);
            }
            CitySelect_SetSelplyCursor0CtKind(port, g->pkind[m]);
            setOutside(port, g->color[port]);
            CitySelect_ActivateSelplyCursor0Ct(port);
            CitySelect_PushCursorOrder(port);
        }
    }
static inline void toFrame(s8 port)
    {
        GmCitySel* g = gmGetCitySel();
        s8 m = g->cursor[port];
        if ((s32)(u8)g->cursor_state[port] != 1) {
            CitySelect_ShowSelplyCursor1Ct(port);
            CitySelect_SetSelplyCursor1CtPosIcon(port, m, g->icon[m]);
            fn_CitySelect_RaiseSelplyCursor1Ct(port);
            CitySelect_PushStateOrder(port, 1);
            CitySelect_ShowSelplyCursor5Ct(port, m, g->icon[m]);
            CitySelect_PushIconOrder(port, g->icon[m]);
            CitySelect_AddIconRowSlot(port, g->icon[m], 1);
            CitySelect_SetSelplyCursor0CtTranslucent(port, 1);
            g->cursor_state[port] = 1;
        }
    }

s8 CitySelect_StadiumJoinInput(s8 p)
{
    GmCitySel* s = gmGetCitySel();
    s8 ok = 0;
    s32 k;
    s32 j;
    s32 bit;
    s8 port;

    port = p;
    if (lbNetIsLinked()) {
        for (k = 0; k < 4; k++) {
            if (!(s->sub_pad_taken[s->port[p]] & (1 << k)) && (subPadStadium(s->port[p], k)->trigger & 0x1160)) {
                HSD_PadState.port[p].a = s->port[p];
                HSD_PadState.port[p].b = k;
                s->sub_pad_taken[s->port[p]] |= 1 << k;
                s->sub_pad[p] = k;
                if (isAvailStadium(p)) {
                    s->mask |= 1 << p;
                } else {
                    s->mask &= ~(1 << p);
                }
                ok = 1;
                port = p;
                break;
            }
        }
    } else if (padTrigger(p) & 0x1160) {
        ok = 1;
        port = p;
    }
    if (ok) {
        s->cursor[port] = port;
        bit = (1 << port);
        if (s->selecting_mask & bit) {
            for (j = 0; j < 4; j++) {
                if (j != port && s->cursor[j] == port && (s->cursor_state[j] == 2 || s->cursor_state[j] == 1)) {
                    if (s->cursor_state[j] == 2) {
                        unready(j);
                        fn_CitySelect_FinishCursor(j);
                    } else if (s->cursor_state[j] == 1) {
                        cancelReady(j);
                        fn_CitySelect_FinishCursor(j);
                        mnCloseSelplyWinCt(port);
                    }
                    setState2((s16)port, p, 2);
                    s->selecting_mask &= ~(1 << (s8)port);
                    break;
                }
            }
        }
        lbaudio_PlayKetteiPreSFX();
        if ((s32)s->slot_kind[port] == 2) {
            CitySelect_DestroySelplyEntryCt(port);
            s->ready[(s16)port] = 0;
        }
        s->prev_slot_kind[port] = s->slot_kind[port];
        s->slot_kind[port] = 0;
        s->icon[port] = s->icon_saved[port];
        s->ply_icon_ckind[port] = s->icon_ckind[s->icon[port]];
        setState2((s16)port, p, 0);
        setOutside(port, s->color[port]);
        selInit(port);
        toFrame(port);
        mnOpenSelplyWinCt(port, port, s->icon_ckind[s->icon[(s16)port]]);
        s->selecting_mask |= bit;
        {
            if (countHumans() >= 2 && s->cpu_edited == 0) {
                for (j = 0; j < 4; j++) {
                    if ((s32)s->slot_kind[j] == 2) {
                        s->slot_kind[j] = 3;
                        setStateGStadium(j, 4);
                        if (s->mask & (1 << j)) {
                            CitySelect_SetSelplyAbtnCtKind(j, s->pkind[j]);
                        }
                        CitySelect_DestroySelplyEntryCt(j);
                        s->ready[j] = 0;
                    }
                }
            }
        }
        return 1;
    }
    return 0;
}

static inline void setStateStadium(s8 port, s32 state)
{
    s32 j;
    GmCitySel* s = gmGetCitySel();
    if (s->pkind[port] != state) {
        s->pkind[port] = state;
        for (j = 0; j < 4; j++) {
            if (s->cursor[j] == port) {
                CitySelect_SetSelplyCursor0CtKind(j, state);
                CitySelect_SetSelplyCursor6CtPos(j, port, state == 4);
            }
        }
        indicator(port, s->color[port], state);
        CitySelect_UpdateSelplyHandiCtLevel(port, 0, 0);
        CitySelect_UpdateHandicap(port);
        CitySelect_UpdatePlayerIcon(port);
    }
}

s8 CitySelect_StadiumMachineInput(s8 port)
{
    GmCitySel* s = gmGetCitySel();
    s8 m = s->cursor[port];
    u32 btn = padTrigger(port);

    if (CitySelect_HandleColorInput(port)) {
        return 1;
    }
    if (btn & 0x1160) {
        lbaudio_PlayKetteiPreSFX();
        if (s->slot_kind[m] == 0) {
            CitySelect_CreateSelplyEntryCtWithIntro(m);
        }
        if (s->slot_kind[m] == 0) {
            s->ready[m] = 1;
        } else {
            s->ready[m] = 2;
            setStateStadium(m, 2);
        }
        cancelReady(port);
        fn_CitySelect_FinishCursor(port);
        mnCloseSelplyWinCt(m);
        s->selecting_mask &= ~(1 << m);
        if (m == port && (s32)s->var_stadium_group == 6) {
            CitySelect_AddCpuPlayers(port);
        }
        return 1;
    }
    if (btn & 0x200) {
        lbaudio_PlayCancelSFX();
        s->slot_kind[m] = 3;
        setStateStadium(m, 4);
        cancelReady(port);
        if (m == port) {
            if ((s32)lbNetIsLinked()) {
                HSD_PadState.port[port].a = -1;
                HSD_PadState.port[port].b = -1;
                s->sub_pad_taken[s->port[port]] &= ~(1 << s->sub_pad[port]);
                s->sub_pad[port] = -1;
                if (isAvail(port)) {
                    s->mask |= 1 << port;
                } else {
                    s->mask &= ~(1 << port);
                }
            }
            s->icon_saved[port] = s->icon[port];
            {
                GmCitySel* g = gmGetCitySel();
                if (g->cursor_state[port] != 0) {
                    if (g->mask & (1 << port)) {
                        CitySelect_CreateSelplyAbtnCt(port, g->pkind[port]);
                    }
                    CitySelect_DeactivateSelplyCursor0Ct(port);
                    g->cursor_state[port] = 0;
                }
            }
            CitySelect_RemoveCpuPlayers(port);
        } else {
            fn_CitySelect_FinishCursor(port);
            if (s->mask & (1 << m)) {
                CitySelect_SetSelplyAbtnCtKind(m, s->pkind[m]);
            }
        }
        mnCloseSelplyWinCt(m);
        s->selecting_mask &= ~(1 << m);
        return 1;
    }
    return CitySelect_MoveMachineCursor(port) != 0;
}

static inline void setStateStadiumSetting(s8 port, s32 state)
{
    GmCitySel* s = gmGetCitySel();
    s32 j;
    if (s->pkind[port] != state) {
        s->pkind[port] = state;
        for (j = 0; j < 4; j++) {
            if (s->cursor[j] == port) {
                CitySelect_SetSelplyCursor0CtKind(j, state);
                CitySelect_SetSelplyCursor6CtPos(j, port, 0);
            }
        }
        CitySelect_SetBoardKind(port, state, s->color[port]);
        CitySelect_UpdateSelplyHandiCtLevel(port, 0, 0);
        CitySelect_UpdateHandicap(port);
        CitySelect_UpdatePlayerIcon(port);
    }
}

s8 CitySelect_StadiumSettingInput(s8 port)
{
  GmCitySel *s;
  s8 cur;
  u32 btn;
  GmGlobal *g;
  s = gmGetCitySel();
  cur = s->cursor[port];
  btn = getPadTrigger(port);
  if (CitySelect_HandleColorInput(port))
  {
    return 1;
  }
  if (btn & 0x1360)
  {
    if (btn & 0x200)
    {
      lbaudio_PlayCancelSFX();
    }
    else
    {
      lbaudio_PlayKetteiPreSFX();
    }
    g = gmGetGlobalP();
    if (((s32) g->city_sel.cursor_state[port]) == 2)
    {
      CitySelect_HideSelplyCursor1Ct(port);
      CitySelect_SetSelplyCursor0CtTranslucent(port, 0);
      CitySelect_DestroySelplyCursor3Ct(port);
    }
    g = gmGetGlobalP();
    if (((s32) g->city_sel.cursor_state[port]) != 3)
    {
      fn_CitySelect_StartSelplyCursor6Ct(port);
      CitySelect_PushCursorOrder(port);
      g->city_sel.cursor_state[port] = 3;
    }
    if (((s32) s->slot_kind[cur]) == 2)
    {
      setStateStadiumSetting(cur, 2);
    }
    s->selecting_mask &= ~(1 << cur);
    return 1;
  }
  return CitySelect_HandicapInput(port) != 0;
}

static inline void chk3Stadium(s8 port)
{
    GmGlobal* g = gmGetGlobalP();
    if ((s32)g->city_sel.cursor_state[port] == 3) {
        CitySelect_HideSelplyCursor6Ct(port);
    }
}

static inline void toCursorStadium(s8 port)
{
    GmCitySel* s = gmGetCitySel();
    s8 m = s->cursor[port];
    if ((s32)s->cursor_state[port] != 2) {
        CitySelect_ShowSelplyCursor1Ct(port);
        CitySelect_SetSelplyCursor1CtPosBar(port, m, s->bar[port]);
        CitySelect_PushStateOrder(port, 2);
        CitySelect_CreateSelplyCursor3Ct(port, m, s->bar[port]);
        CitySelect_UpdateSelplyCursor3Ct(port, s->bar[port]);
        CitySelect_SetSelplyCursor0CtTranslucent(port, 1);
        s->cursor_state[port] = 2;
    }
}

static inline void toFrameStadium(s8 port)
{
    GmCitySel* s = gmGetCitySel();
    s8 m = s->cursor[port];
    if ((s32)s->cursor_state[port] != 1) {
        CitySelect_ShowSelplyCursor1Ct(port);
        CitySelect_SetSelplyCursor1CtPosIcon(port, m, s->icon[m]);
        fn_CitySelect_RaiseSelplyCursor1Ct(port);
        CitySelect_PushStateOrder(port, 1);
        CitySelect_ShowSelplyCursor5Ct(port, m, s->icon[m]);
        CitySelect_PushIconOrder(port, s->icon[m]);
        CitySelect_AddIconRowSlot(port, s->icon[m], 1);
        CitySelect_SetSelplyCursor0CtTranslucent(port, 1);
        s->cursor_state[port] = 1;
    }
}

static inline u32 padTriggerStadium(u8 port)
{
    return HSD_PadCopyStatus[port].trigger;
}

s8 CitySelect_StadiumReadyInput(s8 port)
{
    GmCitySel* s;
    s8 cur;
    u32 btn;
    s32 bit;

    s = gmGetCitySel();
    cur = s->cursor[port];
    btn = padTriggerStadium(port);
    if (CitySelect_HandleColorInput(port)) {
        return 1;
    }
    if (port == cur) {
        if (btn & 0x160) {
            lbaudio_PlayKetteiPreSFX();
            s->bar[port] = 0;
            chk3Stadium(port);
            toCursorStadium(port);
            s->selecting_mask |= 1 << cur;
            return 1;
        }
        if (btn & 0x200) {
            lbaudio_PlayCancelSFX();
            CitySelect_DestroySelplyEntryCt(cur);
            s->ready[cur] = 0;
            chk3Stadium(port);
            toFrameStadium(port);
            mnOpenSelplyWinCt(cur, port, s->icon_ckind[s->icon[cur]]);
            s->selecting_mask |= 1 << cur;
            return 1;
        }
    } else if (btn & 0x160) {
        if (s->slot_kind[cur] == 0 || (s->selecting_mask & (bit = 1 << cur))) {
            lbaudio_PlayBeepSFX();
            return 1;
        }
        s->cpu_edited = 1;
        lbaudio_PlayKetteiPreSFX();
        if (s->slot_kind[cur] == 3) {
            s->icon[cur] = HSD_Randi(s->icon_num);
            s->ply_icon_ckind[cur] = s->icon_ckind[s->icon[cur]];
            s->slot_kind[cur] = 2;
            setStateTrialSetting(cur, 1, 0);
            chk3Stadium(port);
            toFrameStadium(port);
            mnOpenSelplyWinCt(cur, port, s->icon_ckind[s->icon[cur]]);
            s->selecting_mask |= bit;
            if (s->mask & (1 << port)) {
                CitySelect_SetSelplyAbtnCtKind(cur, s->pkind[cur]);
            }
            return 1;
        }
        if (s->slot_kind[cur] == 2) {
            lbaudio_PlayKetteiPreSFX();
            s->bar[port] = 1;
            chk3Stadium(port);
            toCursorStadium(port);
            setStateTrialSetting(cur, 1, 0);
            s->selecting_mask |= bit;
            return 1;
        }
    } else if (btn & 0x200) {
        if (s->slot_kind[cur] == 2) {
            if (s->selecting_mask & (bit = 1 << cur)) {
                lbaudio_PlayBeepSFX();
                return 1;
            }
            lbaudio_PlayCancelSFX();
            s->cpu_edited = 1;
            s->slot_kind[cur] = 3;
            setStateTrialSetting(cur, 4, 1);
            if (s->mask & bit) {
                CitySelect_SetSelplyAbtnCtKind(cur, s->pkind[cur]);
            }
            CitySelect_DestroySelplyEntryCt(cur);
            s->ready[cur] = 0;
            return 1;
        }
        lbaudio_PlayCursorSFX();
        cur = s->cursor[port] = port;
        CitySelect_SetSelplyCursor0CtKind(port, s->pkind[cur]);
        CitySelect_SetSelplyCursor0CtPos(port, cur);
        if (s->pkind[cur] >= 4) {
            CitySelect_SetSelplyCursor6CtPos(port, cur, 1);
        } else {
            CitySelect_SetSelplyCursor6CtPos(port, cur, 0);
        }
        fn_CitySelect_StartSelplyCursor6Ct(port);
        CitySelect_PushCursorOrder(port);
        return 1;
    }
    return CitySelect_PanelCursorInput(port) != 0;
}

static inline s8 isAvailFree(s8 port)
{
    GmCitySel* g = gmGetCitySel();
    s8 ok = 0;
    s8 sel = g->sub_pad[port];
    s32 k;
    if (sel == -1) {
        s32 n = 0;
        for (k = 0; k < 4; k++) {
            if (subPad(g->port[port], k)->err == 0) {
                n++;
            }
        }
        if (n >= g->port_index[port] + 1) {
            for (k = 0; k < 4; k++) {
                s8 c = g->port[port];
                if (!(g->sub_pad_taken[c] & (1 << k)) && subPad(c, k)->err == 0) {
                    ok = 1;
                    break;
                }
            }
        }
    } else if (HSD_PadQueueStatus[(u8)g->port[port]][(u8)sel].err == 0) {
        ok = 1;
    }
    return ok;
}

static inline void updateImage2Free(s8 port, s8 raw, GmCitySel* s)
{
    s8 kind = s->pkind[port];
    if (s->screen == 0) {
        CitySelect_HideSelplySicon2Ct(raw);
    } else if (kind == 0 || kind == 1 || kind == 2) {
        CitySelect_SetSelplySicon2CtKind(raw, s->icon_ckind[s->icon[port]], gmGetColorAnimFrame(s->color[port]));
    } else {
        CitySelect_HideSelplySicon2Ct(raw);
    }
}

static inline void setState2Free(s8 port, s8 raw, s32 state)
{
    s32 j;
    GmCitySel* s = gmGetCitySel();
    if (s->pkind[port] != state) {
        s->pkind[port] = state;
        for (j = 0; j < 4; j++) {
            if (s->cursor[j] == port) {
                CitySelect_SetSelplyCursor0CtKind(j, state);
                CitySelect_SetSelplyCursor6CtPos(j, raw, state == 4);
            }
        }
        indicator2(port, raw, s->color[port], state);
        CitySelect_UpdateSelplyHandiCtLevel(raw, 0, 0);
        setKind2(port, raw);
        updateImage2Free(port, raw, gmGetCitySel());
    }
}

static inline void toFrameFree(s8 port)
    {
        GmCitySel* g = gmGetCitySel();
        s8 m = g->cursor[port];
        if (g->cursor_state[port] != 1) {
            CitySelect_ShowSelplyCursor1Ct(port);
            CitySelect_SetSelplyCursor1CtPosIcon(port, m, g->icon[m]);
            fn_CitySelect_RaiseSelplyCursor1Ct(port);
            CitySelect_PushStateOrder(port, 1);
            CitySelect_ShowSelplyCursor5Ct(port, m, g->icon[m]);
            CitySelect_PushIconOrder(port, g->icon[m]);
            CitySelect_AddIconRowSlot(port, g->icon[m], 1);
            CitySelect_SetSelplyCursor0CtTranslucent(port, 1);
            g->cursor_state[port] = 1;
        }
    }

s8 CitySelect_FreeJoinInput(s8 port)
{
    GmCitySel* s = gmGetCitySel();
    s8 ok = 0;
    s32 k;

    if (lbNetIsLinked()) {
        for (k = 0; k < 4; k++) {
            if (!(s->sub_pad_taken[s->port[port]] & (1 << k)) && (subPad(s->port[port], k)->trigger & 0x1160)) {
                HSD_PadState.port[port].a = s->port[port];
                HSD_PadState.port[port].b = k;
                s->sub_pad_taken[s->port[port]] |= 1 << k;
                s->sub_pad[port] = k;
                if (isAvailFree(port)) {
                    s->mask |= 1 << port;
                } else {
                    s->mask &= ~(1 << port);
                }
                ok = 1;
                break;
            }
        }
    } else if (padTrigger(port) & 0x1160) {
        ok = 1;
    }
    if (ok) {
        lbaudio_PlayKetteiPreSFX();
        s->cursor[port] = port;
        s->prev_slot_kind[port] = s->slot_kind[port];
        s->slot_kind[port] = 0;
        s->icon[port] = s->icon_saved[port];
        s->ply_icon_ckind[port] = s->icon_ckind[s->icon[port]];
        setState2Free((s16)port, port, 0);
        setOutside(port, s->color[port]);
        selInit(port);
        toFrameFree(port);
        mnOpenSelplyWinCt(port, port, s->icon_ckind[s->icon[(s16)port]]);
        s->selecting_mask |= 1 << port;
        return 1;
    }
    return 0;
}

s8 CitySelect_FreeMachineInput(s8 port)
{
    GmCitySel* s = gmGetCitySel();
    s8 m = s->cursor[port];
    u32 btn = padTrigger(port);

    if (CitySelect_HandleColorInput(port)) {
        return 1;
    }
    if (btn & 0x1160) {
        lbaudio_PlayKetteiPreSFX();
        CitySelect_CreateSelplyEntryCtWithIntro(m);
        s->ready[m] = 1;
        cancelReady(port);
        fn_CitySelect_FinishCursor(port);
        mnCloseSelplyWinCt(m);
        s->selecting_mask &= ~(1 << m);
        return 1;
    }
    if (btn & 0x200) {
        lbaudio_PlayCancelSFX();
        s->slot_kind[m] = 3;
        setStateStadium(m, 4);
        cancelReady(port);
        if ((s32)lbNetIsLinked()) {
            HSD_PadState.port[port].a = -1;
            HSD_PadState.port[port].b = -1;
            s->sub_pad_taken[s->port[port]] &= ~(1 << s->sub_pad[port]);
            s->sub_pad[port] = -1;
            if (isAvail(port)) {
                s->mask |= 1 << port;
            } else {
                s->mask &= ~(1 << port);
            }
        }
        s->icon_saved[port] = s->icon[port];
        {
            GmCitySel* g = gmGetCitySel();
            if (g->cursor_state[port] != 0) {
                if (g->mask & (1 << port)) {
                    CitySelect_CreateSelplyAbtnCt(port, g->pkind[port]);
                }
                CitySelect_DeactivateSelplyCursor0Ct(port);
                g->cursor_state[port] = 0;
            }
        }
        mnCloseSelplyWinCt(m);
        s->selecting_mask &= ~(1 << m);
        return 1;
    }
    return CitySelect_MoveMachineCursor(port) != 0;
}

s8 CitySelect_FreeReadyInput(s8 port)
{
    GmCitySel* s;
    s8 cur;
    u32 btn;
    GmGlobal* g;

    s = gmGetCitySel();
    cur = s->cursor[port];
    btn = padTriggerStadium(port);
    if (CitySelect_HandleColorInput(port)) {
        return 1;
    }
    if (btn & 0x200) {
        lbaudio_PlayCancelSFX();
        s->selecting_mask |= 1 << cur;
        CitySelect_DestroySelplyEntryCt(cur);
        s->ready[cur] = 0;
        g = gmGetGlobalP();
        if ((s32)g->city_sel.cursor_state[port] == 3) {
            CitySelect_HideSelplyCursor6Ct(port);
        }
        toFrameStadium(port);
        mnOpenSelplyWinCt(cur, port, s->icon_ckind[s->icon[cur]]);
        return 1;
    }
    return 0;
}

s8 CitySelect_IsReadyToStart(void)
{
    GmCitySel* s;
    s8 a;
    s8 b;
    s8 c;
    s8 ret;
    s32 i;

    gmGetGlobalP();
    s = &gmGetGlobalP()->city_sel;
    a = 0;
    b = 0;
    c = 0;
    ret = 0;
    for (i = 0; i < 4; i++) {
        if (s->ready[i] == 1) {
            a++;
        } else if (s->ready[i] == 2) {
            b++;
        }
        if (s->cursor_state[i] == 1) {
            c++;
        }
    }
    switch (s->screen) {
    case 0:
        if (c == 0 && a >= 1 && a + b > 1) {
            ret = 1;
        }
        break;
    case 1:
        if ((s32)s->var_stadium_group == 6) {
            if (c == 0 && a >= 1 && a + b > 1) {
                ret = 1;
            }
        } else if (c == 0 && a >= 1) {
            ret = 1;
        }
        break;
    case 2:
        if (c == 0 && a >= 1) {
            ret = 1;
        }
        break;
    }
    return ret;
}

/* CitySelect_Think: the City Trial character-select frame update (4,528 B). forceQuit writes setStateThink's steps out,
 * because the call compiles to other registers. */

#define PADS HSD_PadCopyStatus
#define PADS4 HSD_PadCopyStatusRows

static inline void setStateThink(s8 port, s32 state, s32 flag)
{
    GmCitySel* s = gmGetCitySel();
    s32 j;
    if (s->pkind[port] != state) {
        s->pkind[port] = state;
        for (j = 0; j < 4; j++) {
            if (s->cursor[j] == port) {
                CitySelect_SetSelplyCursor0CtKind(j, state);
                CitySelect_SetSelplyCursor6CtPos(j, port, flag);
            }
        }
        CitySelect_SetBoardKind(port, state, s->color[port]);
        CitySelect_UpdateSelplyHandiCtLevel(port, 0, 0);
        setKindG(port);
        CitySelect_UpdatePlayerIcon(port);
    }
}

static inline GmCitySel* getGP(s8 p)
{
    return (GmCitySel*)((u8*)&gmGetGlobalP()->city_sel + p);
}

static inline GmCitySel* at(GmCitySel* g, s32 i)
{
    return (GmCitySel*)((u8*)g + i);
}

static inline s8 canSelectThink(s8 p)
{
    GmCitySel* g;
    s8 r;
    s32 i;
    s32 n;
    g = &gmGetGlobalP()->city_sel;
    r = 0;
    if (g->sub_pad[p] == -1) {
        n = 0;
        for (i = 0; i < 4; i++) {
            if (PADS4[(u8)g->port[p] + 1][(u8)i].err == 0) {
                n++;
            }
        }
        if (n >= g->port_index[p] + 1) {
            for (i = 0; i < 4; i++) {
                if (!(g->sub_pad_taken[g->port[p]] & (1 << i)) &&
                    PADS4[(u8)g->port[p] + 1][(u8)i].err == 0) {
                    r = 1;
                    break;
                }
            }
        }
    } else if (PADS4[(u8)g->port[p] + 1][(u8)g->sub_pad[p]].err == 0) {
        r = 1;
    }
    return r;
}

static inline void resetSel(s8 p)
{
    GmCitySel* g = &gmGetGlobalP()->city_sel;
    s8 o = g->cursor[p];
    if (g->cursor_state[p] == 1) {
        CitySelect_RemoveIconRowSlot(p, g->icon[o]);
        fn_CitySelect_LowerSelplyCursor1Ct(p);
        CitySelect_HideSelplyCursor1Ct(p);
        CitySelect_HideSelplyCursor5Ct(p);
        CitySelect_SetSelplyCursor0CtTranslucent(p, 0);
    }
}

static inline void setKindAt(s8 port, s32 pp)
{
    GmGlobal* g = gmGetGlobalP();
    s8 kind = g->city_sel.pkind[pp];
    s8 v = g->city_sel.cpu_level[pp];
    if (kind == 1 || kind == 2) {
        CitySelect_SetSelplyHandiCtLevel(port, 1, v);
        CitySelect_DestroySelplyHnumCt(port, 1);
    } else {
        CitySelect_HideSelplyHandiCt(port, 1);
        CitySelect_DestroySelplyHnumCt(port, 1);
    }
}

static inline void updateIconAt(s8 port, s32 pp)
{
    GmCitySel* s = gmGetCitySel();
    s8 kind = s->pkind[pp];
    if (s->screen == 0) {
        CitySelect_HideSelplySicon2Ct(port);
    } else if (kind == 0 || kind == 1 || kind == 2) {
        CitySelect_SetSelplySicon2CtKind(port, s->icon_ckind[s->icon[pp]], gmGetColorAnimFrame(s->color[pp]));
    } else {
        CitySelect_HideSelplySicon2Ct(port);
    }
}

static inline void forceQuit(GmCitySel* g, s8 p)
{
    s32 i;
    GmCitySel* s;
    g->slot_kind[(int)(s8)p] = 3;
    s = &gmGetGlobalP()->city_sel;
    if (s->pkind[(s8)p] != 4) {
        s->pkind[(s8)p] = 4;
        for (i = 0; i < 4; i++) {
            if (s->cursor[i] == p) {
                CitySelect_SetSelplyCursor0CtKind(i, 4);
                CitySelect_SetSelplyCursor6CtPos(i, p, 1);
            }
        }
        CitySelect_SetBoardKind(p, 4, s->color[(s8)p]);
        CitySelect_UpdateSelplyHandiCtLevel(p, 0, 0);
        setKindAt(p, (int)(s8)p);
        updateIconAt(p, (int)(s8)p);
    }
    CitySelect_DestroySelplyEntryCt(p);
    g->ready[(int)(s8)p] = 0;
    g->selecting_mask &= ~(1 << p);
    CitySelect_RemoveCpuPlayers(p);
}

static inline void refresh(GmCitySel* g, s8 p)
{
    GmCitySel* q;
    s8 kind;
    s8 color;
    q = (GmCitySel*)((u8*)g + (s8)p);
    if (q->slot_kind[0] == 3 && g->screen == 2) {
        color = q->color[0];
        kind = q->pkind[0];
        CitySelect_SetBoardKind(p, kind, color);
    }
}

void CitySelect_Think(void)
{
    GmGlobal* gp;
    GmCitySel* g;
    GmCitySel* q;
    s8 prev;
    s32 bit;
    s8 o;
    s8 mask;
    s8 i;
    s32 ii;
    s8 k;
    s8 i0;
    s8 i3;
    EntSet buf;

    gp = gmGetGlobalP();
    g = &gp->city_sel;
    mask = 0;
    if ((s32)gp->city_sel.loading_leave == 1) {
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
    prev = g->mask;
    if (lbNetIsLinked() != 0) {
        for (i0 = 0; i0 < 4; i0++) {
            if (canSelectThink(i0)) {
                mask |= 1 << i0;
            }
        }
    } else {
        for (i0 = 0; i0 < 4; i0++) {
            if (PADS[(u8)i0].err == 0) {
                mask |= 1 << i0;
            }
        }
    }
    g->mask = mask;
    for (k = 0; k < 4; k++) {
        ii = k;
        q = at(g, ii);
        o = q->cursor[0];
        if (g->mask & (bit = 1 << ii)) {
            if (!(prev & bit)) {
                CitySelect_CreateSelplyAbtnCt(o, g->pkind[o]);
                lbaudio_PlayKetteiPreSFX();
                if (g->screen == 2) {
                    CitySelect_SetBoardKind(o, g->pkind[o], g->color[o]);
                }
            }
        } else if (prev & bit) {
            lbaudio_PlayCancelSFX();
            switch (q->cursor_state[0]) {
            case 0:
                break;
            case 3:
                if (getGP(ii)->cursor_state[0] == 3) {
                    CitySelect_HideSelplyCursor6Ct(k);
                }
                break;
            case 2:
                if (o != k) {
                    setStateThink(o, 2, 0);
                    g->selecting_mask &= ~(1 << o);
                } else {
                    CitySelect_DestroySelplyEntryCt(o);
                    g->ready[o] = 0;
                }
                if (getGP(ii)->cursor_state[0] == 2) {
                    CitySelect_HideSelplyCursor1Ct(k);
                    CitySelect_SetSelplyCursor0CtTranslucent(k, 0);
                    CitySelect_DestroySelplyCursor3Ct(k);
                }
                break;
            case 1:
                if (o != k) {
                    setStateThink(o, 2, 0);
                    g->selecting_mask &= ~(1 << o);
                    g->ready[o] = 2;
                }
                mnCloseSelplyWinCt(o);
                resetSel(k);
                break;
            }
            q->cursor[0] = k;
            if (q->slot_kind[0] == 0) {
                o = k;
                forceQuit(g, k);
            } else {
                o = k;
                refresh(g, o);
            }
            if (lbNetIsLinked() != 0 && q->sub_pad[0] != -1) {
                HSD_PadState.port[k].a = -1;
                HSD_PadState.port[k].b = -1;
                g->sub_pad_taken[q->port[0]] &= ~(1 << q->sub_pad[0]);
                q->sub_pad[0] = -1;
                if (canSelectThink(k)) {
                    g->mask |= bit;
                } else {
                    g->mask &= ~bit;
                }
            }
            q->icon_saved[0] = q->icon[0];
            CitySelect_DestroySelplyAbtnCt(o);
            {
                GmCitySel* s = gmGetCitySel();
                if (s->cursor_state[ii] != 0) {
                    if (s->mask & bit) {
                        CitySelect_CreateSelplyAbtnCt(k, s->pkind[ii]);
                    }
                    CitySelect_DeactivateSelplyCursor0Ct(k);
                    s->cursor_state[ii] = 0;
                }
            }
        }
    }
    if ((s8)g->all_ready != 0) {
        for (i = 0; i < 4; i++) {
            if ((PADS[(u8)i].trigger & 0x1000) && g->ready[i] == 1) {
                gmGetGlobalP();
                lbaudio_PlayKetteiSFX();
                CitySelect_StorePlayers();
                gmStoreDirectionPort(i);
                if (g->screen != 1) {
                    MnLoading_CreateLeaveAnim(9, gmGetCurrentStageKind(), 0);
                    gmSetMinorExitTimer(0x1E);
                } else {
                    gmStoreDirection(0x1000);
                    gmExitMinor();
                }
                lbaudio_StopBGM();
                g->started = 1;
                return;
            }
        }
    }
    for (i = 0; i < 0x14; i++) {
        HSD_PadStatus* p = &PADS[(u8)i];
        u32 b = p->trigger;
        if (p->button & 0x200) {
            s32 x = i;
            if ((s8)++g->hold_b_timer[x] > 0x2D) {
                lbaudio_PlayCancelSFX();
                gmStoreDirectionPort(x);
                gmStoreDirection(0x200);
                gmExitMinor();
            }
        } else {
            g->hold_b_timer[i] = 0;
        }
        if ((b & 0x10) && g->screen == 0) {
            lbaudio_PlayKetteiSFX();
            gmStoreDirectionPort(i);
            gmStoreDirection(0x10);
            gmExitMinor();
            g->resume = 1;
            return;
        }
    }
    for (i3 = 0; i3 < 4; i3++) {
        if (g->mask & (bit = 1 << i3)) {
            s8 r = 0;
            switch (g->screen) {
            case 0:
                switch (g->cursor_state[i3]) {
                case 3:
                    r = CitySelect_InputUpdate(i3);
                    break;
                case 2:
                    r = CitySelect_TrialSettingInput(i3);
                    break;
                case 0:
                    r = CitySelect_TrialJoinInput(i3);
                    break;
                }
                break;
            case 1:
                switch (g->cursor_state[i3]) {
                case 3:
                    r = CitySelect_StadiumReadyInput(i3);
                    break;
                case 2:
                    r = CitySelect_StadiumSettingInput(i3);
                    break;
                case 1:
                    r = CitySelect_StadiumMachineInput(i3);
                    break;
                case 0:
                    r = CitySelect_StadiumJoinInput(i3);
                    break;
                }
                break;
            case 2:
                switch (g->cursor_state[i3]) {
                case 2:
                    break;
                case 3:
                    r = CitySelect_FreeReadyInput(i3);
                    break;
                case 1:
                    r = CitySelect_FreeMachineInput(i3);
                    break;
                case 0:
                    r = CitySelect_FreeJoinInput(i3);
                    break;
                }
                break;
            }
            if (!(g->var_acted_mask & bit) && r != 0) {
                g->var_acted_mask |= bit;
            }
        }
    }
    if (CitySelect_IsReadyToStart() != 0) {
        if ((s8)g->all_ready == 0) {
            lbaudio_PlayMenuSFX(SFX_info_start_ok);
            CitySelect_CreateSelplyPstartCt();
            g->all_ready = 1;
        }
    } else if ((s8)g->all_ready != 0) {
        CitySelect_DestroySelplyPstartCt();
        g->all_ready = 0;
    }
    if (gmGetCurrentCityMode() != 0) {
        s32 j;
        PreloadEntry_InitAll(buf.e);
        for (j = 0; j < 4; j++) {
            switch (g->ready[j]) {
            case 1:
            case 2: {
                CharacterDesc* c = Character_GetDesc(g->icon_ckind[g->icon[j]]);
                PreloadEntry_SetRiderKind(buf.e, j, c->rider_kind);
                PreloadEntry_SetVcKind(buf.e, j, c->is_bike);
                PreloadEntry_SetMachineKind(buf.e, j, c->machine_kind);
                PreloadEntry_SetWalkMotion(buf.e, j, 1);
            }
            }
        }
        Preload_CommitEntries(&buf);
    }
    lbDvd_PreloadUpdate();
}

void CitySelect_InitSelectData(void) {
    GmCitySel* g;
    s8 i;

    g = &gmGetGlobalP()->city_sel;
    memset(g, 0, 0x8C);
    for (i = 0; i < 4; i++) {
        g->cursor_state[i] = 0;
        g->cursor_order[i] = 0;
        g->state_order[i] = 0;
        g->icon_order[i] = 0;
        g->icon_row_slot[i] = 0;
        g->cursor[i] = i;
        g->hold_b_timer[i] = 0;
        g->ready[i] = 0;
        g->slot_kind[i] = 3;
        g->slot_kind[i] = 3;
        g->color[i] = i;
        g->hmn_handicap[i] = 8;
        g->cpu_handicap[i] = 8;
        g->cpu_level[i] = 2;
        g->icon[i] = 0;
        g->icon_saved[i] = 0;
        g->ply_icon_ckind[i] = 0;
    }
    g->var_stadium_group = -1;
    g->var_acted_mask = 0;
    g->started = 0;
    g->selecting_mask = 0;
    g->all_ready = 0;
    g->resume = 0;
    g->screen = -1;
    g->all_unlocked = 0;
    g->cpu_edited = 0;
}

void CitySelect_SetLoadingLeave(void) {
    GmGlobal* p = gmGetGlobalP();
    p->city_sel.loading_leave = 1;
}

void CitySelect_ClearLoadingLeave(void) {
    GmGlobal* p = gmGetGlobalP();
    p->city_sel.loading_leave = 0;
}

static inline s8 canSelectCity(s8 p) {
    GmCitySel* g;
    s8 r;
    s32 i;
    s32 n;
    g = &gmGetGlobalP()->city_sel;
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

static inline s8 countHumansCity(void) {
    GmCitySel* g;
    s8 i;
    s8 n;
    g = &gmGetGlobalP()->city_sel;
    n = 0;
    for (i = 0; i < 4; i++) {
        if (g->slot_kind[i] == 0) {
            n++;
        }
    }
    return n;
}

static inline void setNone(GmCitySel* g, u32 p) {
    u32 j;
    u32 pp = p;
    g->slot_kind[pp] = 3;
    g->pkind[pp] = 4;
    g->ready[pp] = 0;
    g->selecting_mask &= ~(1 << pp);
    if (countHumansCity() == 0) {
        for (j = 0; j < 4; j++) {
            if (g->slot_kind[j] == 2) {
                g->slot_kind[j] = 3;
                g->pkind[j] = 4;
                g->ready[j] = 0;
            }
        }
    }
}

static inline void updateColor(GmCitySel* g0, s8 p) {
    GmCitySel* g;
    s8 c;
    c = g0->color[p];
    g = &gmGetGlobalP()->city_sel;
    if (g->pkind[p] == 4) {
        CitySelect_SetSelplyCursor0CtColor(p, 8);
        CitySelect_SetSelplyCursor6CtColor(p, 0x14);
        CitySelect_SetSelplyCursor1CtColor(p, 0x14);
        if (g->screen) {
            CitySelect_SetSelplyCursor5CtColor(p, 8);
        }
    } else {
        CitySelect_SetSelplyCursor0CtColor(p, gmGetColorAnimFrame(c));
        CitySelect_SetSelplyCursor6CtColor(p, gmGetColorAnimFrame(c));
        CitySelect_SetSelplyCursor1CtColor(p, gmGetColorAnimFrame(c));
        if (g->screen) {
            CitySelect_SetSelplyCursor5CtColor(p, gmGetColorAnimFrame(c));
        }
        CitySelect_SetSelplySicon2CtColor(p, gmGetColorAnimFrame(c));
    }
}
static inline void updateColor3(s8 p, s8 c) {
    GmCitySel* g;
    g = &gmGetGlobalP()->city_sel;
    if (g->pkind[p] == 4) {
        CitySelect_SetSelplyCursor0CtColor(p, 8);
        CitySelect_SetSelplyCursor6CtColor(p, 0x14);
        CitySelect_SetSelplyCursor1CtColor(p, 0x14);
        if (g->screen) {
            CitySelect_SetSelplyCursor5CtColor(p, 8);
        }
    } else {
        CitySelect_SetSelplyCursor0CtColor(p, gmGetColorAnimFrame(c));
        CitySelect_SetSelplyCursor6CtColor(p, gmGetColorAnimFrame(c));
        CitySelect_SetSelplyCursor1CtColor(p, gmGetColorAnimFrame(c));
        if (g->screen) {
            CitySelect_SetSelplyCursor5CtColor(p, gmGetColorAnimFrame(c));
        }
        CitySelect_SetSelplySicon2CtColor(p, gmGetColorAnimFrame(c));
    }
}

static inline void updateColorW(GmCitySel* g0, s8 p) {
    updateColor3(p, g0->color[p]);
}

static inline s32 I(u8 x) {
    return x;
}

static inline void indicatorInside(s8 c, s8 state, s8 b) {
    GmGlobal* g2 = gmGetGlobalP();
    if (I(g2->city_sel.screen) == 2 && !(g2->city_sel.mask & (1 << c)) && state == 4) {
        CitySelect_SetSelplyBoardCtKind(c, 5, gmGetColorAnimFrame(b));
    } else {
        CitySelect_SetSelplyBoardCtKind(c, state, gmGetColorAnimFrame(b));
    }
}

static inline void update21D(s8 c) {
    GmGlobal* h = gmGetGlobalP();
    s8 x = h->city_sel.cpu_level[c];
    if (h->city_sel.pkind[c] == 1 || h->city_sel.pkind[c] == 2) {
        CitySelect_SetSelplyHandiCtLevel(c, 1, x);
        CitySelect_DestroySelplyHnumCt(c, 1);
    } else {
        CitySelect_HideSelplyHandiCt(c, 1);
        CitySelect_DestroySelplyHnumCt(c, 1);
    }
}

static inline void machineImage(s8 p) {
    GmCitySel* g = &gmGetGlobalP()->city_sel;
    s8 st = g->pkind[p];
    if (!g->screen) {
        CitySelect_HideSelplySicon2Ct(p);
    } else if ((u8)st <= 1 || st == 2) {
        CitySelect_SetSelplySicon2CtKind(p, g->icon_ckind[g->icon[p]], gmGetColorAnimFrame(g->color[p]));
    } else {
        CitySelect_HideSelplySicon2Ct(p);
    }
}

static inline void setTimer(void) {
    s8 t = gmGetMenuStadiumSelection();
    CitySelect_CreateSelplyScoreCt(gmGetCityTimer() / 60, t);
}

static inline void refreshB(s8 c, s8 st, s8 b) {
    indicatorInside(c, st, b);
    CitySelect_UpdateSelplyHandiCtLevel(c, 0, 0);
    update21D(c);
    machineImage(c);
}

void CitySelect_LoadCityTrial(void) {
    GmCitySel* g;
    u8 mask;
    s8 i;
    s8 old;
    s8 o;
    u8 prev;

    g = &gmGetGlobalP()->city_sel;
    old = g->screen;
    mask = 0;
    g->screen = 0;
    g->all_unlocked = 0;
    CitySelect_Init();
    CitySelect_CreatePlayers();
    mnInitSelplyCtSis();
    fn_CitySelect_HideSelplyPanelCtChildJobj();
    setTimer();
    prev = g->mask;
    if ((s32)lbNetIsLinked() != 0) {
        for (i = 0; i < 4; i++) {
            if (canSelectCity(i)) {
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
                case 3:
                    break;
                case 1:
                    break;
                case 2:
                    if (o != i) {
                        g->pkind[o] = 2;
                        g->selecting_mask &= ~(1 << o);
                    } else {
                        g->ready[o] = 0;
                    }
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
                    if (canSelectCity(i)) {
                        g->mask |= (1 << i);
                    } else {
                        g->mask &= ~(1 << i);
                    }
                }
                g->cursor_state[i] = 0;
            }
        }
        for (i = 0; i < 4; i++) {
            o = g->cursor[i];
            CitySelect_DeactivateSelplyCursor0Ct(i);
            CitySelect_HideSelplyCursor1Ct(i);
            CitySelect_HideSelplyCursor6Ct(i);
            CitySelect_HideSelplyCursor5Ct(i);
            CitySelect_SetSelplyCursor0CtPos(i, o);
            CitySelect_SetSelplyCursor0CtKind(i, g->pkind[o]);
            if (g->pkind[o] >= 4) {
                CitySelect_SetSelplyCursor6CtPos(i, o, 1);
            } else {
                CitySelect_SetSelplyCursor6CtPos(i, o, 0);
            }
            updateColorW(g, i);
            switch (g->cursor_state[i]) {
            case 0:
                if (g->mask & (1 << i)) {
                    CitySelect_CreateSelplyAbtnCt(i, g->pkind[i]);
                }
                break;
            case 2:
                CitySelect_ActivateSelplyCursor0Ct(i);
                CitySelect_ShowSelplyCursor1Ct(i);
                CitySelect_SetSelplyCursor1CtPosBar(i, o, g->bar[i]);
                CitySelect_CreateSelplyCursor3Ct(i, o, g->bar[i]);
                CitySelect_UpdateSelplyCursor3Ct(i, g->bar[i]);
                CitySelect_SetSelplyCursor0CtTranslucent(i, 1);
                break;
            case 3:
                CitySelect_ActivateSelplyCursor0Ct(i);
                CitySelect_ShowSelplyCursor6Ct(i);
                break;
            }
            refreshB(i, g->pkind[i], g->color[i]);
            if (g->ready[i] == 1) {
                CitySelect_CreateSelplyEntryCtNoIntro(i);
            }
        }
        CitySelect_RestoreCursorOrder();
        CitySelect_RestoreStateOrder(1);
        CitySelect_RestoreStateOrder(2);
    } else {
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
            g->icon[i] = 0;
        }
        if (old != g->screen) {
            for (i = 0; i < 4; i++) {
                g->color[i] = i;
                g->hmn_handicap[i] = 8;
                g->cpu_handicap[i] = 8;
                g->cpu_level[i] = 2;
                g->ply_icon_ckind[i] = 0;
            }
        }
        for (i = 0; i < 4; i++) {
            if (g->slot_kind[i] == 0 && !(g->mask & (1 << i))) {
                g->slot_kind[i] = 2;
            }
        }
        if (countHumansCity() == 0) {
            for (i = 0; i < 4; i++) {
                g->slot_kind[i] = 3;
            }
        }
        for (i = 0; i < 4; i++) {
            o = g->cursor[i];
            CitySelect_DeactivateSelplyCursor0Ct(i);
            CitySelect_HideSelplyCursor1Ct(i);
            CitySelect_HideSelplyCursor6Ct(i);
            CitySelect_SetSelplyCursor0CtPos(i, o);
            if (g->pkind[o] >= 4) {
                CitySelect_SetSelplyCursor6CtPos(i, o, 1);
            } else {
                CitySelect_SetSelplyCursor6CtPos(i, o, 0);
            }
            switch (g->slot_kind[i]) {
            case 0:
                g->prev_slot_kind[i] = 3;
                g->cursor_state[i] = 3;
                g->pkind[o] = 0;
                CitySelect_CreateSelplyEntryCtNoIntro(o);
                g->ready[o] = 1;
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
            indicatorInside(o, g->pkind[o], g->color[o]);
            update21D(o);
            machineImage(o);
            if (g->cursor_state[i] == 0) {
                if (g->mask & (1 << i)) {
                    CitySelect_CreateSelplyAbtnCt(i, g->pkind[i]);
                }
            } else if (g->cursor_state[i] == 3) {
                CitySelect_ActivateSelplyCursor0Ct(i);
                fn_CitySelect_StartSelplyCursor6Ct(i);
            }
            CitySelect_SetSelplyCursor0CtKind(i, g->pkind[o]);
            updateColor(g, i);
        }
        g->var_acted_mask = 0;
        g->selecting_mask = 0;
        g->cpu_edited = 0;
    }
    for (i = 0; i < 4; i++) {
        g->hold_b_timer[i] = 0;
    }
    g->started = 0;
    g->resume = 0;
    g->all_ready = 0;
    lbDvd_SetPreloadGrKind(9);
    lbDvd_PreloadUpdate();
    lbaudio_LoadStageFGM(stGetGroundId(gmGetMap()));
}

static inline GmCitySel* getCitySel(void) { return gmGetCitySel(); }
static inline s8 canSelectStadium(s8 p) {
    GmCitySel* g;
    s8 r;
    s32 i;
    s32 n;
    g = getCitySel();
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

static inline s8 __aw1(s8 v) { return v; }
static inline void indicatorInsideStadium(s8 c, s8 state, s8 b) {
    GmGlobal* g2 = gmGetGlobalP();
    if (g2->city_sel.screen == 2 && !(g2->city_sel.mask & (1 << c)) && state == 4) {
        CitySelect_SetSelplyBoardCtKind(c, 5, gmGetColorAnimFrame(b));
    } else {
        CitySelect_SetSelplyBoardCtKind(c, state,__aw1( gmGetColorAnimFrame(b)));
    }
}

static inline void update21DStadium(s8 c) {
    GmGlobal* h = gmGetGlobalP();
    s8 x = h->city_sel.cpu_level[c];
    s8 k = h->city_sel.pkind[c];
    if (k == 1 || k == 2) {
        CitySelect_SetSelplyHandiCtLevel(c, 1, x);
        CitySelect_DestroySelplyHnumCt(c, 1);
    } else {
        CitySelect_HideSelplyHandiCt(c, 1);
        CitySelect_DestroySelplyHnumCt(c, 1);
    }
}

static inline s8 find(s8 kind) {
    GmCitySel* g = &gmGetGlobalP()->city_sel;
    s32 i;

    for (i = 0; i < g->icon_num; i++) {
        if (g->icon_ckind[i] == kind) {
            return i;
        }
    }
    for (i = 0; i < g->icon_num; i++) {
        if (g->icon_ckind[i] == 0) {
            return i;
        }
    }
    return 0;
}

void CitySelect_LoadStadium(void) {
    GmCitySel* g;
    s8 o;
    s8 i;
    u8 mask;
    s8 old0;
    s8 old1;
    u8 sel[4];
    u8* sp;

    g = getCitySel();
    mask = 0;
    mnLoadLoadingCityArchives();
    CitySelect_CreateStadiumPlayers();
    mnInitSelplyCtSis();
    { old0 = g->screen; g->screen = 1;
    old1 = g->var_stadium_group;
    g->var_stadium_group = gmGetMenuStadiumGroup(StadiumSelect_GetStadiumIndex(gmGetCurrentStadiumKind()));
    if (lbNetIsLinked() != 0) {
        for (i = 0; i < 4; i++) {
            if (canSelectStadium(i)) {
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
    if (DbLevel >= 3 && (HSD_PadCopyStatusRows[0][0].button & 0x28) == 0x28) {
        g->all_unlocked = 1;
    } else {
        g->all_unlocked = 0;
    }
    CitySelect_CreateMachineIcons();
    for (i = 0; i < 4; i++) {
        sel[i] = g->slot_kind[i];
    }
    if (g->var_stadium_group != old1) {
        for (i = 0; i < 4; i++) {
            g->cursor_state[i] = 0;
            g->slot_kind[i] = 3;
        }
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
        g->hold_b_timer[i] = 0;
        g->ready[i] = 0;
        g->prev_slot_kind[i] = 3;
    }
    if (old0 != g->screen) {
        for (i = 0; i < 4; i++) {
            g->color[i] = i;
            g->hmn_handicap[i] = 8;
            g->cpu_handicap[i] = 8;
            g->cpu_level[i] = 2;
            g->ply_icon_ckind[i] = 0;
            sel[i] = 3;
        }
    } }
    for (i = 0; i < 4; i++) {
        if (g->slot_kind[i] == 0 && !(g->mask & (1 << i))) {
            g->slot_kind[i] = 2;
        }
    }
    if (countHumansCity() == 0) {
        for (i = 0; i < 4; i++) {
            g->slot_kind[i] = 3;
        }
    }
    for (i = 0; i < 4; i++) {
        o = g->cursor[i];
        CitySelect_DeactivateSelplyCursor0Ct(i);
        CitySelect_HideSelplyCursor1Ct(i);
        CitySelect_HideSelplyCursor6Ct(i);
        CitySelect_HideSelplyCursor5Ct(i);
        CitySelect_SetSelplyCursor0CtPos(i, o);
        if (g->pkind[o] >= 4) {
            CitySelect_SetSelplyCursor6CtPos(i, o, 1);
        } else {
            CitySelect_SetSelplyCursor6CtPos(i, o, 0);
        }
        g->icon[i] = find(g->ply_icon_ckind[i]);
        if ((s8)sel[i] == 0) {
            g->icon_saved[i] = g->icon[i];
        } else {
            g->icon_saved[i] = find(0);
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
        indicatorInsideStadium(o, g->pkind[o], g->color[o]);
        CitySelect_UpdateSelplyHandiCtLevel(o, 0, 0);
        update21DStadium(o);
        machineImage(o);
        if (g->cursor_state[i] == 0) {
            if (g->mask & (1 << i)) {
                CitySelect_CreateSelplyAbtnCt(i, (g->pkind[i]));
            }
        } else if (g->cursor_state[i] == 1) {
            CitySelect_ActivateSelplyCursor0Ct(i);
            CitySelect_ShowSelplyCursor1Ct(i);
            CitySelect_SetSelplyCursor1CtPosIcon(i, o, g->icon[o]);
            CitySelect_ShowSelplyCursor5Ct(i, o, g->icon[o]);
            mnOpenSelplyWinCt(o, i, g->icon_ckind[g->icon[o]]);
        }
        CitySelect_SetSelplyCursor0CtKind(i, g->pkind[o]);
        updateColor(g, i);
    }
    CitySelect_InitIconRowSlots();
    CitySelect_InitStateOrder(1);
    CitySelect_InitStateOrder(2);
    CitySelect_InitIconOrder();
    for (i = 0; i < 4; i++) {
        g->hold_b_timer[i] = 0;
    }
    g->var_acted_mask = 0;
    g->selecting_mask = 0;
    g->started = 0;
    g->resume = 0;
    g->all_ready = 0;
    g->cpu_edited = 0;
    gmLoadData();
    {
        GmStadiumDesc* t = gmGetDataAll()->stadium_desc;
        lbDvd_SetPreloadGrKind((s8)t[gmGetCurrentStadiumKind()].map);
    }
    lbDvd_PreloadUpdate();
    lbaudio_LoadStageFGM(stGetGroundId(gmGetMap()));
}

void CitySelect_LoadFree(void) {
    GmCitySel* g;
    s8 o;
    s8 i;
    u8 mask;
    s8 old0;
    u8 sel[4];

    g = getCitySel();
    mask = 0;
    lbDvd_SetPreloadGrKind(0x34);
    lbDvd_PreloadUpdate();
    lbaudio_LoadStageFGM(stGetGroundId(gmGetMap()));
    mnLoadLoadingCityArchives();
    CitySelect_CreateFreePlayers();
    mnInitSelplyCtSis();
    old0 = g->screen;
    g->screen = 2;
    if (lbNetIsLinked() != 0) {
        for (i = 0; i < 4; i++) {
            if (canSelectStadium(i)) {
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
    if (DbLevel >= 3 && (HSD_PadCopyStatus[0].button & 0x28) == 0x28) {
        g->all_unlocked = 1;
    } else {
        g->all_unlocked = 0;
    }
    CitySelect_CreateMachineIcons();
    fn_CitySelect_HideSelplyBoardCtHandicap();
    for (i = 0; i < 4; i++) {
        sel[i] = g->slot_kind[i];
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
        g->prev_slot_kind[i] = 3;
    }
    if (old0 != g->screen) {
        for (i = 0; i < 4; i++) {
            g->color[i] = i;
            g->hmn_handicap[i] = 8;
            g->cpu_handicap[i] = 8;
            g->cpu_level[i] = 2;
            g->ply_icon_ckind[i] = 0;
            sel[i] = 3;
        }
    }
    for (i = 0; i < 4; i++) {
        if (g->slot_kind[i] == 0 && !(g->mask & (1 << i))) {
            g->slot_kind[i] = 3;
        }
    }
    if (countHumansCity() == 0) {
        for (i = 0; i < 4; i++) {
            g->slot_kind[i] = 3;
        }
    }
    for (i = 0; i < 4; i++) {
        o = g->cursor[i];
        CitySelect_DeactivateSelplyCursor0Ct(i);
        CitySelect_HideSelplyCursor1Ct(i);
        CitySelect_HideSelplyCursor6Ct(i);
        CitySelect_HideSelplyCursor5Ct(i);
        CitySelect_SetSelplyCursor0CtPos(i, o);
        if (g->pkind[o] >= 4) {
            CitySelect_SetSelplyCursor6CtPos(i, o, 1);
        } else {
            CitySelect_SetSelplyCursor6CtPos(i, o, 0);
        }
        g->icon[i] = find(g->ply_icon_ckind[i]);
        if ((s8)sel[i] == 0) {
            g->icon_saved[i] = g->icon[i];
        } else {
            g->icon_saved[i] = find(0);
        }
        switch (g->slot_kind[i]) {
        case 0:
            g->prev_slot_kind[i] = 3;
            g->cursor_state[i] = 1;
            g->pkind[o] = 0;
            break;
        case 2:
            break;
        case 3:
            g->prev_slot_kind[i] = 3;
            g->cursor_state[i] = 0;
            g->pkind[o] = 4;
            break;
        }
        setInside(o, g->pkind[o], g->color[o]);
        machineImage(o);
        if (g->cursor_state[i] == 0) {
            if (g->mask & (1 << i)) {
                CitySelect_CreateSelplyAbtnCt(i, g->pkind[i]);
            }
        } else if (g->cursor_state[i] == 1) {
            CitySelect_ActivateSelplyCursor0Ct(i);
            CitySelect_ShowSelplyCursor1Ct(i);
            CitySelect_SetSelplyCursor1CtPosIcon(i, o, g->icon[o]);
            CitySelect_ShowSelplyCursor5Ct(i, o, g->icon[o]);
            mnOpenSelplyWinCt(o, i, g->icon_ckind[g->icon[o]]);
        }
        CitySelect_SetSelplyCursor0CtKind(i, g->pkind[o]);
        updateColor(g, i);
    }
    CitySelect_InitIconRowSlots();
    CitySelect_InitStateOrder(1);
    CitySelect_InitStateOrder(2);
    CitySelect_InitIconOrder();
    for (i = 0; i < 4; i++) {
        g->hold_b_timer[i] = 0;
    }
    g->var_acted_mask = 0;
    g->selecting_mask = 0;
    g->started = 0;
    g->resume = 0;
    g->all_ready = 0;
    g->cpu_edited = 0;
}

void CitySelect_MinorLoad(void) {
    GmCitySel* g = &gmGetGlobalP()->city_sel;
    if (g->resume == 0) {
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
                g->sub_pad_taken[0] = 0; g->port_index[0] = 0; g->port[0] = 0; g->sub_pad[0] = -1;
                g->sub_pad_taken[1] = 0; g->port_index[1] = 0; g->port[1] = 1; g->sub_pad[1] = -1;
                g->sub_pad_taken[2] = 0; g->port_index[2] = 0; g->port[2] = 2; g->sub_pad[2] = -1;
                g->sub_pad_taken[3] = 0; g->port_index[3] = 0; g->port[3] = 3; g->sub_pad[3] = -1;
            } else if (lbNetGetLinkMode() == 2) {
                g->sub_pad_taken[0] = 0; g->port_index[0] = 0; g->port[0] = 0; g->sub_pad[0] = -1;
                g->sub_pad_taken[1] = 0; g->port_index[1] = 1; g->port[1] = 0; g->sub_pad[1] = -1;
                g->sub_pad_taken[2] = 0; g->port_index[2] = 0; g->port[2] = 1; g->sub_pad[2] = -1;
                g->sub_pad_taken[3] = 0; g->port_index[3] = 1; g->port[3] = 1; g->sub_pad[3] = -1;
            }
        } else {
            g->sub_pad_taken[0] = 0; g->port_index[0] = 0; g->port[0] = 0; g->sub_pad[0] = -1;
            g->sub_pad_taken[1] = 0; g->port_index[1] = 1; g->port[1] = 0; g->sub_pad[1] = -1;
            g->sub_pad_taken[2] = 0; g->port_index[2] = 2; g->port[2] = 0; g->sub_pad[2] = -1;
            g->sub_pad_taken[3] = 0; g->port_index[3] = 3; g->port[3] = 0; g->sub_pad[3] = -1;
        }
    }
    switch (gmGetCityMode()) {
    case 0:
        CitySelect_LoadCityTrial();
        break;
    case 1:
        CitySelect_LoadStadium();
        break;
    case 2:
        CitySelect_LoadFree();
        break;
    }
    if ((s32)g->loading_leave == 1) {
        MnLoading_CreateLeaveAnim(5, -1, 2);
    }
    MainMenu_PlayBGM();
    lbMemCardReqSave();
}

void CitySelect_MinorExit(void) {
    mnExitSelplyCt();
}

void CitySelect_MinorThink(void) {
    CitySelect_Think();
}
