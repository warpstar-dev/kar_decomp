#include "types.h"
#include "msl/string.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/random.h"
#include "game/gmclearchecker.h"
#include "game/gmglobal.h"
#include "game/gmlib.h"
#include "game/mnlib.h"
#include "game/lbaudio.h"
#include "game/gmmain.h"
#include "game/lbdvd.h"
#include "game/lbmemcard.h"
#include "game/gmscene.h"

static inline s8 isColorAvailable(s8 color)
{
    s32 id;
    if (gmGetGlobalP()->top_ride_sel.all_colors == 1) {
        return 1;
    }
    switch (color) {
    case 0:
    case 1:
    case 2:
    case 3:
        return 1;
    case 4:
        id = 0x15;
        break;
    case 5:
        id = 0x16;
        break;
    case 6:
        id = 0x17;
        break;
    case 7:
        id = 0x18;
        break;
    }
    if (ClearChecker_CheckUnlocked(1, id)) {
        return 1;
    }
    return 0;
}

static inline s8 findPortWithColor(s32 port, s8 color)
{
    GmTopRideSel* g = &gmGetGlobalP()->top_ride_sel;
    s32 i;
    for (i = 0; i < 4; i++) {
        if (i != port && g->color[i] == color) {
            return i;
        }
    }
    return -1;
}

static inline void setBoardKind(s8 p, s8 kind, s8 color)
{
    CSS_topRide_SetSelplyBoardm2dKind(p, kind, gmGetColorAnimFrame(color));
}

s8 CSS_topRide_ChangeColor(s8 port, s8 dir)
{
    GmTopRideSel* css = gmGetTopRideSel();
    s8 step;
    s8 color;
    s8 old;
    s8 other;
    s8 kind;

    if (dir == 0) {
        step = 1;
    } else {
        step = -1;
    }
    color = css->color[port];
    old = color;
    while (1) {
        color += step;
        if (color > 7) {
            color = 0;
        }
        if (color < 0) {
            color = 7;
        }
        if (color == old) {
            return 0;
        }
        if (!isColorAvailable(color)) {
            continue;
        }
        other = findPortWithColor(port, color);
        if (other == -1) {
            break;
        }
        kind = css->slot_kind[other];
        if (kind == 2 || kind == 3) {
            css->color[other] = old;
            break;
        }
        if (kind == 1 && css->pkind[port] == 0) {
            css->color[other] = old;
            setBoardKind(other, css->slot_kind[other], css->color[other]);
            break;
        }
    }
    css->color[port] = color;
    return 1;
}

void CSS_topRide_PushCursorOrder(s8 player) {
    s8 count;
    s8 order[4];
    GmTopRideSel* g;
    s8 max;
    s8 maxi;
    s8 gap;
    s8 team;
    s32 i;

    g = &gmGetGlobalP()->top_ride_sel;
    team = g->cursor[player];
    order[0] = -1;
    order[1] = -1;
    maxi = -1;
    count = 0;
    max = -1;
    order[2] = -1;
    order[3] = -1;
    for (i = 0; i < 4; i++) {
        if (i != player && g->cursor_state[i] != 0) {
            if (g->cursor[i] == team) {
                count++;
                order[g->cursor_order[i]] = i;
                if (max < g->cursor_order[i]) {
                    max = g->cursor_order[i];
                    maxi = i;
                }
            }
        }
    }
    if (maxi == -1) {
        g->cursor_order[player] = 0;
        return;
    }
    gap = 0;
    for (i = 0; i < 4; i++) {
        if (order[i] == -1) {
            gap++;
        } else if (gap != 0) {
            order[i - gap] = order[i];
            order[i] = -1;
        }
    }
    order[count] = player;
    for (i = 0; i < 4; i++) {
        if (order[i] != -1) {
            g->cursor_order[order[i]] = i;
        }
    }
    CSS_topRide_GXLinkSelplyCursor0m2dBefore(player, maxi);
}

void CSS_topRide_RestoreCursorOrder(void) {
    GmTopRideSel* g = gmGetTopRideSel();
    s8 t;
    for (t = 0; t < 4; t++) {
        s8 order[4];
        s8 sorted[4];
        s8 n;
        s32 i;
        s32 j;
        s8 last;
        for (i = 0; i < 4; i++) {
            order[i] = -1;
            sorted[i] = -1;
        }
        n = 0;
        for (i = 0; i < 4; i++) {
            if (g->mask & (1 << i)) {
                if (g->cursor_state[i] != 0 && g->cursor[i] == t) {
                    n++;
                    order[g->cursor_order[i]] = i;
                }
            }
        }
        if (n > 1) {
            last = n - 1;
            for (i = 0; i <= last; i++) {
                if (order[i] != -1) {
                    sorted[last - i] = order[i];
                }
            }
            for (i = 1, j = 0; i < 4; i++) {
                if (sorted[j] == -1) {
                    j++;
                } else if (sorted[i] != -1) {
                    CSS_topRide_GXLinkSelplyCursor0m2dAfter(sorted[i], sorted[j]);
                    j = i;
                }
            }
        }
    }
}

void CSS_topRide_UpdateSelplyCursor1m2d(s8 player) {
    GmTopRideSel* p = &gmGetGlobalP()->top_ride_sel;
    s8 mode = p->panel_row[player];
    s8 owner = p->cursor[player];

    switch (mode) {
    case 0:
        if (player == owner) {
            if (p->pkind[owner] <= 0) {
                CSS_topRide_HideSelplyCursor1m2dPrev(owner);
            } else {
                CSS_topRide_ShowSelplyCursor1m2dPrev(owner);
            }
        } else {
            if (p->pkind[owner] <= 1) {
                CSS_topRide_HideSelplyCursor1m2dPrev(owner);
            } else {
                CSS_topRide_ShowSelplyCursor1m2dPrev(owner);
            }
        }
        if (p->pkind[owner] >= 2) {
            CSS_topRide_HideSelplyCursor1m2dNext(owner);
        } else {
            CSS_topRide_ShowSelplyCursor1m2dNext(owner);
        }
        break;
    case 1:
        if (p->machine[owner] <= 0) {
            CSS_topRide_HideSelplyCursor1m2dPrev(owner);
        } else {
            CSS_topRide_ShowSelplyCursor1m2dPrev(owner);
        }
        if (p->machine[owner] >= 1) {
            CSS_topRide_HideSelplyCursor1m2dNext(owner);
        } else {
            CSS_topRide_ShowSelplyCursor1m2dNext(owner);
        }
        break;
    case 2:
        if (p->pkind[owner] == 0) {
            if (p->handicap[owner] >= 4) {
                CSS_topRide_HideSelplyCursor1m2dPrev(owner);
            } else {
                CSS_topRide_ShowSelplyCursor1m2dPrev(owner);
            }
            if (p->handicap[owner] <= 0) {
                CSS_topRide_HideSelplyCursor1m2dNext(owner);
            } else {
                CSS_topRide_ShowSelplyCursor1m2dNext(owner);
            }
        } else if (p->pkind[owner] == 1) {
            if (p->cpu_level[owner] <= 0) {
                CSS_topRide_HideSelplyCursor1m2dPrev(owner);
            } else {
                CSS_topRide_ShowSelplyCursor1m2dPrev(owner);
            }
            if (p->cpu_level[owner] >= 4) {
                CSS_topRide_HideSelplyCursor1m2dNext(owner);
            } else {
                CSS_topRide_ShowSelplyCursor1m2dNext(owner);
            }
        }
        break;
    }
}

static inline void icon(s8 port, s8 kind, s8 a, s8 b, s8 c, s8 d)
{
    s8 pp = port;
    switch (kind) {
    case 0:
        CSS_topRide_SetSelplyPlayer(pp, 1, a, -1, c, d);
        break;
    case 1:
        CSS_topRide_SetSelplyPlayer(pp, 0, -1, b, c, d);
        break;
    case 2:
    case 3:
        CSS_topRide_SetSelplyPlayer(pp, 0, -1, -1, -1, -1);
        break;
    }
}
static inline void color(GmTopRideSel* g, s8 port)
{
    s8 v = g->slot_kind[port];
    CSS_topRide_SetSelplyBoardm2dKind(port, v, gmGetColorAnimFrame(g->color[port]));
}
static inline void updateBoardKind(GmTopRideSel* g, s32 port)
{
    s8 v = g->slot_kind[port];
    CSS_topRide_SetSelplyBoardm2dKind(port, v, gmGetColorAnimFrame(g->color[port]));
}

void CSS_topRide_JoinThink(s8 p)
{
    GmTopRideSel* g;
    s8 owner;
    s32 i;

    g = gmGetTopRideSel();
    owner = g->cursor[p];
    if (HSD_PadCopyStatus[(u8)p].trigger & 0x1160) {
        
        if (g->selecting_mask & (1 << owner)) {
            for (i = 0; i < 4; i++) {
                if (i != p && g->cursor[i] == owner && g->cursor_state[i] == 2) {
                    g->slot_kind[owner] = g->pkind[owner];
                    color(g, owner);
                    icon(owner, g->slot_kind[owner], g->handicap[owner], g->cpu_level[owner], g->var_special[owner], g->machine[owner]);
                    CSS_topRide_CloseSelplyWinm2d(owner);
                    fn_CSS_topRide_StartSelplyEntrym2dIntro(owner);
                    g->selecting_mask &= ~(1 << owner);
                    g->cursor_state[i] = 1;
                    break;
                }
            }
        }
        lbaudio_PlayKetteiPreSFX();
        owner = g->cursor[p] = p;
        g->pkind[p] = 0;
        g->slot_kind[p] = 0;
        color(g, owner);
        icon(p, g->slot_kind[p], g->handicap[p], g->cpu_level[p], g->var_special[p], g->machine[p]);
        CSS_topRide_ShowSelplyPlayer(p);
        fn_CSS_topRide_SetSelplyCursor0m2dPanel(p, owner);
        CSS_topRide_ShowSelplyCursor0m2d(p);
        CSS_topRide_PushCursorOrder(p);
        if (g->color[p] == 0x14) {
            CSS_topRide_SetSelplyCursor0m2dColor(p, 0x14);
        } else {
            CSS_topRide_SetSelplyCursor0m2dColor(p, gmGetColorAnimFrame(g->color[p]));
        }
        CSS_topRide_DestroySelplyAbtnm2d(owner);
        fn_CSS_topRide_StartSelplyEntrym2dIntro(owner);
        g->cursor_state[p] = 1;
        g = gmGetTopRideSel();
        for (i = 0; i < 4; i++) {
            if (i != p && g->pkind[i] != 2) {
                return;
            }
        }
        for (i = 0; i < 4; i++) {
            if (i != p) {
                g->pkind[i] = 1;
                g->slot_kind[i] = 1;
                updateBoardKind(g, i);
                icon(i, g->slot_kind[i], g->handicap[i], g->cpu_level[i], g->var_special[i], g->machine[i]);
                CSS_topRide_ShowSelplyPlayer(i);
                if (g->mask & (1 << i)) {
                    s8 pp = i;
                    if (g->slot_kind[i] == 2) {
                        CSS_topRide_CreateSelplyAbtnm2d(pp, 0);
                    } else {
                        CSS_topRide_CreateSelplyAbtnm2d(pp, 1);
                    }
                }
                fn_CSS_topRide_StartSelplyEntrym2dIntro(i);
            }
        }
    }
}

static inline s8 countHumans(void)
{
    GmTopRideSel* s = &gmGetGlobalP()->top_ride_sel;
    s8 j;
    s8 n = 0;
    for (j = 0; j < 4; j++) {
        if (s->pkind[j] == 0) {
            n++;
        }
    }
    return n;
}

static inline void setBody(GmTopRideSel* s, s32 k, s8 i)
{
    s8 m = s->slot_kind[k];
    CSS_topRide_SetSelplyBoardm2dKind(i, m, gmGetColorAnimFrame(s->color[k]));
}

static inline void setLook(GmTopRideSel* s, s32 k, s8 i)
{
    s8 m;
    s8 a;
    s8 b;
    s8 c;
    s8 d;
    s8 p = i;
    m = s->slot_kind[k];
    d = s->machine[k];
    c = s->var_special[k];
    b = s->cpu_level[k];
    a = s->handicap[k];
    switch (m) {
    case 0:
        CSS_topRide_SetSelplyPlayer(p, 1, a, -1, c, d);
        break;
    case 1:
        CSS_topRide_SetSelplyPlayer(p, 0, -1, b, c, d);
        break;
    case 2:
    case 3:
        CSS_topRide_SetSelplyPlayer(p, 0, -1, -1, -1, -1);
        break;
    }
}

static inline void setLight(GmTopRideSel* s, s32 k, s8 i, s32 bit)
{
    if (s->mask & bit) {
        s8 p = i;
        if (s->slot_kind[k] == 2) {
            CSS_topRide_CreateSelplyAbtnm2d(p, 0);
        } else {
            CSS_topRide_CreateSelplyAbtnm2d(p, 1);
        }
    }
}

static inline void showSel(GmTopRideSel* s, s8 who, s8 j)
{
    s8 m;
    s8 a;
    s8 b;
        m = s->pkind[who];
    CSS_topRide_SetSelplyPmarkm2dKind(who, m, gmGetColorAnimFrame(s->color[who]));
    CSS_topRide_SetSelplyCursor1m2dPanelRow(who, s->panel_row[j]);
    CSS_topRide_UpdateSelplyCursor1m2d(j);
    m = s->pkind[who];
    b = s->cpu_level[who];
    a = s->handicap[who];
    switch (m) {
    case 0:
        CSS_topRide_SetSelplyHandim2dLevel(who, 4 - a, 0);
        break;
    case 1:
        CSS_topRide_SetSelplyHandim2dLevel(who, b, 1);
        break;
    case 2:
        CSS_topRide_SetSelplyHandim2dLevel(who, 0, -1);
        break;
    }
    CSS_topRide_SetSelplyStartypem2dKind(who, s->pkind[who]);
    fn_CSS_topRide_SkipSelplyStartypem2d(who, s->machine[who]);
    CSS_topRide_OpenSelplyWinm2d(who);
    CSS_topRide_DestroySelplyAbtnm2d(who);
}

static inline u32 gT(HSD_PadStatus* in) { return in->trigger; }
static inline u32 gR(HSD_PadStatus* in) { return in->repeat; }

void CSS_topRide_CursorThink(s8 port)
{
  GmTopRideSel *s = &gmGetGlobalP()->top_ride_sel;
  int new_var2;
  s8 c;
  HSD_PadStatus *in = &HSD_PadCopyStatusRows[0][(u8) port];
  u32 trg = gT(in);
  s32 bit;
  s32 bit2;
  s8 r;
  s8 found;
  s8 dir;
  s8 *new_var;
  u32 rpt = gR(in);
  s32 k;
  s8 t = s->cursor[port];
  new_var2 = trg & 0x160;
  if (new_var2)
  {
    bit = 1 << t;
    if ((s->selecting_mask & bit) || ((t != port) && (s->slot_kind[t] == 0)))
    {
      lbaudio_PlayBeepSFX();
    }
    else
    {
      lbaudio_PlayKetteiPreSFX();
      if (s->slot_kind[t] == 2)
      {
        s->pkind[t] = 1;
        s->slot_kind[t] = 1;
        setBody(s, t, t);
        setLook(s, t, t);
        CSS_topRide_ShowSelplyPlayer(t);
        setLight(s, t, t, 1 << t);
        fn_CSS_topRide_StartSelplyEntrym2dIntro(t);
        CSS_topRide_PushCursorOrder(port);
        return;
      }
      {
        s->panel_row[port] = 0;
        showSel(s, t, port);
        s->cursor_state[port] = 2;
        CSS_topRide_PushCursorOrder(port);
        s->selecting_mask |= 1 << t;
        return;
      }
    }
  }
  if ((trg & 0x200) && (!(s->selecting_mask & (bit2 = 1 << t))))
  {
    if (t == port)
    {
      GmTopRideSel *s2;
      lbaudio_PlayCancelSFX();
      s->pkind[t] = 2;
      s->slot_kind[t] = s->pkind[t];
      setLook(s, t, t);
      setBody(s, t, t);
      CSS_topRide_ShowSelplyPlayer(t);
      CSS_topRide_HideSelplyCursor0m2d(port);
      setLight(s, t, t, bit2);
      s->cursor_state[port] = 0;
      s2 = &gmGetGlobalP()->top_ride_sel;
      if (countHumans() == 0)
      {
        for (k = 0; k < 4; k++)
        {
          s2->pkind[k] = 2;
          s2->slot_kind[k] = 2;
          setBody(s2, k, k);
          setLook(s2, k, k);
          CSS_topRide_ShowSelplyPlayer(k);
          setLight(s2, k, k, 1 << k);
        }

      }
    }
    else
      if (s->slot_kind[t] != 1)
    {
      lbaudio_PlayCursorSFX();
      s->cursor[port] = port;
      CSS_topRide_PushCursorOrder(port);
      fn_CSS_topRide_SetSelplyCursor0m2dPanel(port, s->cursor[port]);
    }
    else
    {
      lbaudio_PlayCancelSFX();
      s->pkind[t] = 2;
      s->slot_kind[t] = s->pkind[t];
      setLook(s, t, t);
      setBody(s, t, t);
      CSS_topRide_ShowSelplyPlayer(t);
      setLight(s, t, t, bit2);
      CSS_topRide_PushCursorOrder(port);
    }
    return;
  }
  if (trg & 0xC00)
  {
    r = 0;
    if ((!(s->selecting_mask & (1 << t))) && (((s->pkind[t] == 0) && (t == port)) || (s->pkind[t] == 1)))
    {
      if (trg & 0x400)
      {
        r = CSS_topRide_ChangeColor(t, 0);
      }
      else
        if (trg & 0x800)
      {
        r = CSS_topRide_ChangeColor(t, 1);
      }
    }
    if (r)
    {
      lbaudio_PlayCountSFX();
      setBody(s, t, t);
      if (s->color[t] == 20)
      {
        CSS_topRide_SetSelplyCursor0m2dColor(t, 20);
      }
      else
      {
        CSS_topRide_SetSelplyCursor0m2dColor(t, gmGetColorAnimFrame(s->color[t]));
      }
    }
    else
    {
      lbaudio_PlayBeepSFX();
    }
  }
  if (rpt & 0xC0003)
  {
    c = s->cursor[port];
    found = 0;
    if (rpt & 0x80002)
    {
      dir = 1;
      for (;;)
      {
        c++;
        if (c > 3)
        {
          break;
        }
        if (c == s->cursor[port])
        {
          break;
        }
        if (!(s->selecting_mask & (1 << c)))
        {
          found = 1;
          break;
        }
      }

    }
    else
      if (rpt & 0x40001)
    {
      dir = 0;
      for (;;)
      {
        c--;
        if (c < 0)
        {
          break;
        }
        if (c == s->cursor[port])
        {
          break;
        }
        if (!(s->selecting_mask & (1 << c)))
        {
          found = 1;
          break;
        }
      }

    }
    if (found)
    {
      lbaudio_PlayCursorSFX();
      s->cursor[port] = c;
      CSS_topRide_PushCursorOrder(port);
      new_var = s->cursor;
      fn_CSS_topRide_MoveSelplyCursor0m2d(port, new_var[port], dir);
    }
  }
}

static inline void arrows(GmTopRideSel* g, s32 i)
{
    s8 p = i;
    s8 a = g->machine[i];
    s8 b = g->var_special[i];
    s8 c = g->cpu_level[i];
    s8 d = g->handicap[i];
    switch ((s8)g->slot_kind[i]) {
    case 0:
        CSS_topRide_SetSelplyPlayer(p, 1, d, -1, b, a);
        break;
    case 1:
        CSS_topRide_SetSelplyPlayer(p, 0, -1, c, b, a);
        break;
    case 2:
    case 3:
        CSS_topRide_SetSelplyPlayer(p, 0, -1, -1, -1, -1);
        break;
    }
}
static inline u32 getPadRepeat(s8 port) { return HSD_PadCopyStatus[(u8)port].repeat; }
static inline u32 getPadTrigger(s8 port) { return HSD_PadCopyStatus[(u8)port].trigger; }
/* Clears a bit of *f from its already loaded value and returns the mask (load before the shift). */
static inline u32 clrBit(u8* f, u8 old, u32 v) { *f = old & ~v; return v; }
static inline void refresh(GmTopRideSel* g, s8 i, s8 port)
{
    u32 mask;
    s8 st;
    g->slot_kind[i] = g->pkind[i];
    {
        s8 a = g->machine[i];
        s8 b = g->var_special[i];
        s8 c = g->cpu_level[i];
        s8 d = g->handicap[i];
        switch ((s8)g->slot_kind[i]) {
        case 0:
            CSS_topRide_SetSelplyPlayer(i, 1, d, -1, b, a);
            break;
        case 1:
            CSS_topRide_SetSelplyPlayer(i, 0, -1, c, b, a);
            break;
        case 2:
        case 3:
            CSS_topRide_SetSelplyPlayer(i, 0, -1, -1, -1, -1);
            break;
        }
    }
    CSS_topRide_CloseSelplyWinm2d(i);
    fn_CSS_topRide_StartSelplyEntrym2dIntro(i);
    mask = clrBit(&g->selecting_mask, g->selecting_mask, 1 << i);
    {
        s8 mode = g->slot_kind[i];
        CSS_topRide_SetSelplyBoardm2dKind(i, mode, gmGetColorAnimFrame(g->color[i]));
    }
    if ((s8)(st = g->slot_kind[i]) != 0 && (g->mask & mask)) {
        if ((s8)st == 2) {
            CSS_topRide_CreateSelplyAbtnm2d(i, 0);
        } else {
            CSS_topRide_CreateSelplyAbtnm2d(i, 1);
        }
    }
    if (i == port && (s8)g->slot_kind[i] != 0) {
        g->cursor_state[port] = 0;
        CSS_topRide_HideSelplyCursor0m2d(port);
    } else {
        g->cursor_state[port] = 1;
    }
}
static inline s8 countHumansPanel(void)
{
    GmTopRideSel* g = &gmGetGlobalP()->top_ride_sel;
    s8 j;
    s8 n = 0;
    for (j = 0; j < 4; j++) {
        if ((s8)g->pkind[j] == 0) {
            n++;
        }
    }
    return n;
}

static inline s8 getPKind(GmTopRideSel* g, s8 o) { return g->pkind[o]; }

void CSS_topRide_PanelThink(s8 port)
{
    GmTopRideSel* g = gmGetTopRideSel();
    u32 held = getPadTrigger(port);
    u32 pressed = getPadRepeat(port);
    s8 o = g->cursor[port];
    s8 a;

    if (CSS_topRide_IsSelplyWinm2dOpening(o) == 1) {
        return;
    }
    if (held & 0x360) {
        if (held & 0x160) {
            lbaudio_PlayKetteiPreSFX();
        } else {
            lbaudio_PlayCancelSFX();
        }
        refresh(g, o, port);
        {
            g = gmGetTopRideSel();
            if (countHumansPanel() == 0) {
                s32 i;
                for (i = 0; i < 4; i++) {
                    g->pkind[i] = 2;
                    g->slot_kind[i] = 2;
                    updateBoardKind(g, i);
                    arrows(g, i);
                    CSS_topRide_ShowSelplyPlayer(i);
                    if (g->mask & (1 << i)) {
                        s8 p = i;
                        if ((s32)g->slot_kind[i] == 2) {
                            CSS_topRide_CreateSelplyAbtnm2d(p, 0);
                        } else {
                            CSS_topRide_CreateSelplyAbtnm2d(p, 1);
                        }
                    }
                }
            }
        }
        return;
    }

    switch ((s8)g->panel_row[port]) {
    case 0:
        if (pressed & 0x20004) {
            s8 t;
            if (((s8)(t = g->pkind[o]) == 0 && o == port) || (s8)t == 1) {
                lbaudio_PlayCursorSFX();
                g->panel_row[port] = 1;
                CSS_topRide_SetSelplyCursor1m2dPanelRow(o, 1);
                CSS_topRide_UpdateSelplyCursor1m2d(port);
                return;
            }
        }
        if (pressed & 0xC0003) {
            s8 old = g->pkind[o];
            if (pressed & 0x80002) {
                if ((s8)old < 2) {
                    g->pkind[o] = old + 1;
                }
            } else if (pressed & 0x40001) {
                if (o == port) {
                    if ((s8)old > 0) {
                        g->pkind[o] = old - 1;
                    }
                } else if ((s8)old > 1) {
                    g->pkind[o] = old - 1;
                }
            }
            if ((s8)old != (s8)g->pkind[o]) {
                lbaudio_PlayCursorSFX();
                {
                    s8 c = g->cpu_level[o];
                    s8 d = g->handicap[o];
                    switch ((s8)g->pkind[o]) {
                    case 0:
                        CSS_topRide_SetSelplyHandim2dLevel(o, (s8)(4 - d), 0);
                        break;
                    case 1:
                        CSS_topRide_SetSelplyHandim2dLevel(o, c, 1);
                        break;
                    case 2:
                        CSS_topRide_SetSelplyHandim2dLevel(o, 0, -1);
                        break;
                    }
                }
                CSS_topRide_ShowSelplyHandim2d(o);
                if ((s32)g->pkind[o] == 2) {
                    fn_CSS_topRide_SkipSelplyStartypem2d(o, g->machine[o]);
                }
                CSS_topRide_SetSelplyStartypem2dKind(o, g->pkind[o]);
                CSS_topRide_ShowSelplyStartypem2d(o);
                {
                    s8 mode = getPKind(g, o);
                    CSS_topRide_SetSelplyPmarkm2dKind(o, mode, gmGetColorAnimFrame(g->color[o]));
                }
                CSS_topRide_UpdateSelplyCursor1m2d(port);
                return;
            }
        }
        break;
    case 1:
        if (pressed & 0x3000C) {
            if (pressed & 0x10008) {
                g->panel_row[port] = 0;
            } else if (pressed & 0x20004) {
                g->panel_row[port] = 2;
            }
            lbaudio_PlayCursorSFX();
            CSS_topRide_SetSelplyCursor1m2dPanelRow(o, g->panel_row[port]);
            CSS_topRide_UpdateSelplyCursor1m2d(port);
            return;
        }
        if (pressed & 0xC0003) {
            a = g->machine[o];
            if (pressed & 0x80002) {
                if ((s8)a < 1) {
                    g->machine[o] = a + 1;
                }
            } else if ((pressed & 0x40001) && (s8)a > 0) {
                g->machine[o] = a - 1;
            }
            if ((s8)a != (s8)g->machine[o]) {
                lbaudio_PlayKetteiPreSFX();
                CSS_topRide_SetSelplyStartypem2dKind(o, g->pkind[o]);
                fn_CSS_topRide_StartSelplyStartypem2d(o, g->machine[o]);
                CSS_topRide_UpdateSelplyCursor1m2d(port);
                return;
            }
        }
        break;
    case 2:
        if (pressed & 0x10008) {
            lbaudio_PlayCursorSFX();
            g->panel_row[port] = 1;
            CSS_topRide_SetSelplyCursor1m2dPanelRow(o, 1);
            CSS_topRide_UpdateSelplyCursor1m2d(port);
            return;
        }
        if (pressed & 0xC0003) {
            GmTopRideSel* q = (GmTopRideSel*)((u8*)g + o);
            s8 b;
            a = q->handicap[0];
            b = q->cpu_level[0];
            switch ((s8)q->pkind[0]) {
            case 0:
                if (pressed & 0x80002) {
                    if ((s8)a > 0) {
                        q->handicap[0] = a - 1;
                        CSS_topRide_RaiseSelplyHandim2dLevel(o, (s8)(4 - q->handicap[0]), 0);
                    }
                } else if ((pressed & 0x40001) && (s8)a < 4) {
                    q->handicap[0] = a + 1;
                    CSS_topRide_SetSelplyHandim2dLevel(o, (s8)(4 - q->handicap[0]), 0);
                }
                break;
            case 1:
                if (pressed & 0x80002) {
                    if ((s8)b < 4) {
                        q->cpu_level[0] = b + 1;
                        CSS_topRide_RaiseSelplyHandim2dLevel(o, q->cpu_level[0], 1);
                    }
                } else if ((pressed & 0x40001) && (s8)b > 0) {
                    q->cpu_level[0] = b - 1;
                    CSS_topRide_SetSelplyHandim2dLevel(o, q->cpu_level[0], 1);
                }
                break;
            case 2:
                break;
            }
            if ((s8)a != (s8)q->handicap[0] || (s8)b != (s8)q->cpu_level[0]) {
                lbaudio_PlayCursorSFX();
                CSS_topRide_UpdateSelplyCursor1m2d(port);
            }
        }
        break;
    }
}

static inline s8 countHumansThink(void)
{
    GmTopRideSel* s = gmGetTopRideSel();
    s8 j;
    s8 n = 0;
    for (j = 0; j < 4; j++) {
        if (s->pkind[j] == 0) {
            n++;
        }
    }
    return n;
}
static inline void upd(GmTopRideSel* s, s8 i)
{
    s8 m = s->slot_kind[i];
    s8 a;
    s8 b;
    s8 c;
    s8 d;
    CSS_topRide_SetSelplyBoardm2dKind(i, m, gmGetColorAnimFrame(s->color[i]));
    m = s->slot_kind[i];
    d = s->machine[i];
    c = s->var_special[i];
    b = s->cpu_level[i];
    a = s->handicap[i];
    switch (m) {
    case 0:
        CSS_topRide_SetSelplyPlayer(i, 1, a, -1, c, d);
        break;
    case 1:
        CSS_topRide_SetSelplyPlayer(i, 0, -1, b, c, d);
        break;
    case 2:
    case 3:
        CSS_topRide_SetSelplyPlayer(i, 0, -1, -1, -1, -1);
        break;
    }
}
static inline void updJ(GmTopRideSel* s, s32 i)
{
    s8 m = s->slot_kind[i];
    s8 a;
    s8 b;
    s8 c;
    s8 d;
    s8 k;
    CSS_topRide_SetSelplyBoardm2dKind(i, m, gmGetColorAnimFrame(s->color[i]));
    m = s->slot_kind[i];
    k = i;
    d = s->machine[i];
    c = s->var_special[i];
    b = s->cpu_level[i];
    a = s->handicap[i];
    switch (m) {
    case 0:
        CSS_topRide_SetSelplyPlayer(k, 1, a, -1, c, d);
        break;
    case 1:
        CSS_topRide_SetSelplyPlayer(k, 0, -1, b, c, d);
        break;
    case 2:
    case 3:
        CSS_topRide_SetSelplyPlayer(k, 0, -1, -1, -1, -1);
        break;
    }
}
static inline void showMode(GmTopRideSel* s, s8 i)
{
    if (s->slot_kind[(s8)i] == 2) {
        CSS_topRide_CreateSelplyAbtnm2d(i, 0);
    } else {
        CSS_topRide_CreateSelplyAbtnm2d(i, 1);
    }
}

/* nobody is a human any more: every slot goes back to "none" */
static inline void resetAllSlots(GmTopRideSel* ta)
{
    s32 ja;
    s8 ma;
    s8 ka;
    for (ja = 0; ja < 4; ja++) {
        ta->pkind[ja] = 2;
        ta->slot_kind[ja] = 2;
        updJ(ta, ja);
        CSS_topRide_ShowSelplyPlayer(ja);
        if (ta->mask & (1 << ja)) {
            ma = ta->slot_kind[ja];
            ka = ja;
            if (ma == 2) {
                CSS_topRide_CreateSelplyAbtnm2d(ka, 0);
            } else {
                CSS_topRide_CreateSelplyAbtnm2d(ka, 1);
            }
        }
    }
}
u8 var_topRideCourseRewards[8] = { 26, 31, 27, 28, 32, 29, 30, 0 };
/* whether the course's other music (ura BGM) plays: never while the course's reward is locked; else when every human slot's pad holds X / Y now or did so before (gmGetTopRideUraBGMPads), and one time in 6 without that */
static inline void decideUraBGM(void)
{
    GmTopRideSel* u = gmGetTopRideSel();
    u8 padMask;
    u8 none;
    s32 mb;
    padMask = 0;
    none = padMask;
    if (ClearChecker_CheckUnlocked(1, var_topRideCourseRewards[gmGetTopRideCourse()]) == 0) {
        gmSetTopRideUraBGM(0);
    } else {
        for (mb = 0; mb < 20; mb++) {
            if (HSD_PadCopyStatus[(u8)mb].button & 0xC00) {
                padMask |= 1 << mb;
            }
        }
        for (mb = 0; mb < 4; mb++) {
            if (u->pkind[mb] == 0) {
                none |= 1 << mb;
            }
        }
        if (none == (none & padMask) || none == (none & gmGetTopRideUraBGMPads())) {
            gmSetTopRideUraBGM(1);
        } else if (HSD_Randi(6) == 0) {
            gmSetTopRideUraBGM(1);
        } else {
            gmSetTopRideUraBGM(0);
        }
    }
}
static inline void storeSelection(void)
{
    GmTopRideSel* tb;
    s32 jb;
    tb = gmGetTopRideSel();
    for (jb = 0; jb < 4; jb++) {
        switch (tb->pkind[jb]) {
        case 0:
            gmSetTopRidePlayerKind(jb, 0);
            gmSetTopRideRumble(jb, gmGetRumble(jb));
            break;
        case 1:
            gmSetTopRidePlayerKind(jb, 1);
            gmSetTopRideRumble(jb, 0);
            break;
        case 2:
        default:
            gmSetTopRidePlayerKind(jb, 2);
            gmSetTopRideRumble(jb, 0);
            break;
        }
        gmSetTopRideColor(jb, tb->color[jb]);
        gmSetTopRideHandicap(jb, tb->handicap[jb]);
        gmSetTopRidePort(jb, jb);
        gmSetTopRideCpuLevel(jb, tb->cpu_level[jb]);
        gmSetTopRideMachine(jb, tb->machine[jb]);
    }
    decideUraBGM();
    if (tb->all_colors == 1) {
        gmSetTopRideUnlockedItems(1, 1, 1);
    } else {
        gmSetTopRideUnlockedItems(ClearChecker_CheckUnlocked(1, 8), ClearChecker_CheckUnlocked(1, 9), ClearChecker_CheckUnlocked(1, 10));
    }
}

void CSS_topRide_Think(void)
{
    GmTopRideSel* s = gmGetTopRideSel();
    u8 old = s->mask;
    u8 mask = 0;
    s8 i;
    s8 p;
    GmTopRideSel* ta;

    s8 kb;

    HSD_PadStatus* in;
    u32 trig;
    u32 held;
    s8 jc;
    u8 nNone;
    u8 nOne;

    for (i = 0; i < 4; i++) {
        if (HSD_PadCopyStatus[(u8)i].err == 0) {
            mask |= 1 << i;
        }
    }
    s->mask = mask;

    for (i = 0; i < 4; i++) {
        p = s->cursor[i];
        if (s->mask & (1 << i)) {
            if (!(old & (1 << i))) {
                s->cursor[i] = i;
                if (!(s->selecting_mask & (1 << i))) {
                    lbaudio_PlayKetteiPreSFX();
                    showMode(s, i);
                }
            }
        } else if (old & (1 << i)) {
            lbaudio_PlayCancelSFX();
            switch (s->cursor_state[i]) {
            case 0:
            case 1:
                break;
            case 2:
                s->slot_kind[p] = s->pkind[p];
                upd(s, p);
                CSS_topRide_CloseSelplyWinm2d(p);
                fn_CSS_topRide_StartSelplyEntrym2dIntro(p);
                if (p != i && (s->mask & (1 << p))) {
                    if (s->slot_kind[p] == 2) {
                        CSS_topRide_CreateSelplyAbtnm2d(p, 0);
                    } else {
                        CSS_topRide_CreateSelplyAbtnm2d(p, 1);
                    }
                }
                s->selecting_mask &= ~(1 << p);
                break;
            }
            s->cursor[i] = i;
            if (s->pkind[i] == 0) {
                s->pkind[i] = 1;
                s->slot_kind[i] = 1;
                upd(s, i);
                CSS_topRide_ShowSelplyPlayer(i);
                CSS_topRide_HideSelplyCursor0m2d(i);
                fn_CSS_topRide_StartSelplyEntrym2dIntro(i);
            }
            s->cursor_state[i] = 0;
            if (!(s->selecting_mask & (1 << i))) {
                CSS_topRide_DestroySelplyAbtnm2d(i);
            }
            {
                ta = gmGetTopRideSel();
                if (countHumansThink() == 0) {
                    resetAllSlots(ta);
                }
            }
        }
    }

    if (s->all_ready != 0) {
        for (kb = 0; kb < 4; kb++) {
            if ((HSD_PadCopyStatus[(u8)kb].trigger & 0x1000) && s->cursor_state[kb] == 1) {
                lbaudio_PlayKetteiSFX();
                storeSelection();
                gmInitTopRideRaceInfo(0);
                gmStoreDirectionPort(kb);
                MnLoading_CreateLeaveAnim(8, gmGetTopRideCourse(), 0);
                gmSetMinorExitTimer(0x1E);
                lbaudio_StopBGM();
                s->started = 1;
                gmSetTopRideLoserPort(-1);
                return;
            }
        }
    }

    for (i = 0; i < 4; i++) {
        in = &HSD_PadCopyStatus[(u8)i];
        trig = in->trigger;
        held = in->button;
        if (s->mask & (1 << i)) {
            if (held & 0x200) {
                if (++s->hold_b_timer[i] > 30) {
                    lbaudio_PlayCancelSFX();
                    gmStoreDirectionPort(i);
                    gmStoreDirection(0x200);
                    gmExitMinor();
                    return;
                }
            } else {
                s->hold_b_timer[i] = 0;
            }
            if (trig & 0x10) {
                lbaudio_PlayKetteiSFX();
                gmStoreDirectionPort(i);
                gmStoreDirection(0x10);
                gmExitMinor();
                s->resume = 1;
                return;
            }
        }
    }

    for (i = 0; i < 4; i++) {
        switch (s->cursor_state[i]) {
        case 0:
            CSS_topRide_JoinThink(i);
            break;
        case 1:
            CSS_topRide_CursorThink(i);
            break;
        case 2:
            CSS_topRide_PanelThink(i);
            break;
        }
    }

    {
        nNone = 0;
        nOne = 0;
        for (jc = 0; jc < 4; jc++) {
            if (s->pkind[jc] == 0) {
                nNone++;
            } else if (s->pkind[jc] == 1) {
                nOne++;
            }
        }
        if (s->selecting_mask == 0 && nNone != 0 && nNone + nOne > 1) {
            if (s->all_ready == 0) {
                lbaudio_PlayMenuSFX(SFX_info_start_ok);
                CSS_topRide_CreateSelplyPstartm2d();
                s->all_ready = 1;
            }
        } else if (s->all_ready != 0) {
            CSS_topRide_DestroySelplyPstartm2d();
            s->all_ready = 0;
        }
    }
}

void CSS_topRide_SoloPanelThink(s8 port) {
    GmTopRideSel* g = gmGetTopRideSel();
    HSD_PadStatus* in = &HSD_PadCopyStatus[(u8)port];
    s8 p = g->cursor[port];
    u32 held = in->trigger;
    u32 trig = in->repeat;
    s8 old;

    if (CSS_topRide_IsSelplyWin2m2dOpening(p) == 1) {
        return;
    }
    if (held & 0x360) {
        if (held & 0x160) {
            lbaudio_PlayKetteiPreSFX();
        } else {
            lbaudio_PlayCancelSFX();
        }
        {
        s8 v = g->slot_kind[p];
        s8 c = g->machine[p];
        s8 d = g->var_special[p];
        switch (v) {
        case 0:
            CSS_topRide_SetSelplySoloPlayer(p, 1, d, c);
            break;
        case 1:
        case 2:
        case 3:
            CSS_topRide_SetSelplySoloPlayer(p, 0, -1, -1);
            break;
        }
        }
        CSS_topRide_CloseSelplyWin2m2d(p);
        fn_CSS_topRide_StartSelplyEntrym2dIntro(p);
        g->selecting_mask &= ~(1 << p);
        g->cursor_state[port] = 1;
        return;
    }
    if (trig & 0xC0003) {
        old = g->machine[p];
        if (trig & 0x80002) {
            if (g->machine[p] < 1) {
                g->machine[p] = g->machine[p] + 1;
            }
        } else if (trig & 0x40001) {
            if (g->machine[p] > 0) {
                g->machine[p] = old - 1;
            }
        }
        if (old != g->machine[p]) {
            lbaudio_PlayKetteiPreSFX();
            CSS_topRide_SetSelplyStartypem2dKind(p, g->pkind[p]);
            fn_CSS_topRide_StartSelplyStartypem2d(p, g->machine[p]);
            CSS_topRide_UpdateSelplyCursor1m2d(port);
        }
    }
}

/* The caller saw gmSetTopRidePort with two s8 parameters (extsb once, mr for the second); the definition needs its u8. */

/* Show the machine / the colour of player p: the row values are read before the colour lookup. */
static inline void setRide(s8 p, s8 v, s8 color)
{
    CSS_topRide_SetSelplyPmark2m2dKind(p, v, gmGetColorAnimFrame(color));
}

static inline void cssStart(s8 port)
{
    GmTopRideSel* s = gmGetTopRideSel();
    s32 i;

    for (i = 0; i < 4; i++) {
        if (i == port) {
            gmSetTopRidePlayerKind(i, 0);
            gmSetTopRideColor(i, s->color[i]);
            gmSetTopRideHandicap(i, 0);
            gmSetTopRidePort(i, i);
            gmSetTopRideMachine(i, s->machine[i]);
            gmSetTopRideRumble(i, gmGetRumble(i));
        } else {
            gmSetTopRidePlayerKind(i, 2);
            gmSetTopRideRumble(i, 0);
        }
    }
    gmSetTopRideUraBGM(0);
    if (s->all_colors == 1) {
        gmSetTopRideUnlockedItems(1, 1, 1);
    } else {
        gmSetTopRideUnlockedItems(ClearChecker_CheckUnlocked(1, 8), ClearChecker_CheckUnlocked(1, 9),
                    ClearChecker_CheckUnlocked(1, 10));
    }
}

static inline void cssTopRide(s8 port, u32* in)
{
    GmTopRideSel* s;
    u32 trig;
    s8 p;
    s8 ok;

    s = gmGetTopRideSel();
    trig = *in;
    p = s->cursor[port];
    if (trig & 0x160) {
        lbaudio_PlayKetteiPreSFX();
        s->panel_row[port] = 1;
        setRide(p, s->pkind[p], s->color[p]);
        CSS_topRide_SetSelplyCursor1m2dPanelRow(p, s->panel_row[port]);
        CSS_topRide_UpdateSelplyCursor1m2d(port);
        CSS_topRide_SetSelplyStartypem2dKind(p, s->pkind[p]);
        fn_CSS_topRide_SkipSelplyStartypem2d(p, s->machine[p]);
        CSS_topRide_OpenSelplyWin2m2d(p);
        s->selecting_mask |= 1 << p;
        s->cursor_state[port] = 2;
    } else if (trig & 0xC00) {
        ok = 0;
        if (trig & 0x400) {
            ok = CSS_topRide_ChangeColor(p, 0);
        } else if (trig & 0x800) {
            ok = CSS_topRide_ChangeColor(p, 1);
        }
        if (ok) {
            lbaudio_PlayCountSFX();
            setBoardKind(p, s->slot_kind[p], s->color[p]);
        } else {
            lbaudio_PlayBeepSFX();
        }
    }
}

void CSS_topRide_SoloThink(s8 port)
{
    GmTopRideSel* g = gmGetTopRideSel();
    u32 held = *(u32*)((u8*)HSD_PadCopyStatus + (u8)port * 0x44);
    u32* in = (u32*)&HSD_PadCopyStatus[(u8)port];
    u32 trig = *(in += 2);

    if (g->all_ready != 0 && (trig & 0x1000)) {
        lbaudio_PlayKetteiSFX();
        cssStart(port);
        if (gmGetTopRideMode() == 1) {
            gmInitTopRideRaceInfo(1);
        } else {
            gmInitTopRideRaceInfo(2);
        }
        gmStoreDirectionPort(port);
        MnLoading_CreateLeaveAnim(8, gmGetTopRideCourse(), 0);
        gmSetMinorExitTimer(0x1E);
        lbaudio_StopBGM();
        g->started = 1;
        gmSetTopRideLoserPort(-1);
        return;
    }
    if (held & 0x200) {
        if (++g->hold_b_timer[port] > 0x1E) {
            lbaudio_PlayCancelSFX();
            gmStoreDirectionPort(port);
            gmStoreDirection(0x200);
            gmExitMinor();
            return;
        }
    } else {
        g->hold_b_timer[port] = 0;
    }
    if (g->cursor_state[port] == 1) {
        cssTopRide(port, in);
    } else {
        CSS_topRide_SoloPanelThink(port);
    }
    if (!(g->selecting_mask & (1 << port))) {
        if (g->all_ready == 0) {
            lbaudio_PlayMenuSFX(SFX_info_start_ok);
            CSS_topRide_CreateSelplyPstartm2d();
            g->all_ready = 1;
        }
    } else if (g->all_ready != 0) {
        CSS_topRide_DestroySelplyPstartm2d();
        g->all_ready = 0;
    }
}

void CSS_topRide_InitSelectData(void) {
    GmTopRideSel* p;
    s8 i;

    p = &gmGetGlobalP()->top_ride_sel;
    memset(p, 0, 0x39);
    p->port = 0;
    p->screen = -1;
    p->all_ready = 0;
    for (i = 0; i < 4; i++) {
        p->cursor[i] = i;
        p->pkind[i] = 2;
        p->slot_kind[i] = 2;
        p->cursor_order[i] = 0;
        p->color[i] = i;
        p->handicap[i] = 0;
        p->cpu_level[i] = 2;
        p->var_special[i] = -1;
        p->machine[i] = 0;
        p->cursor_state[i] = 1;
        p->panel_row[i] = 0;
        p->hold_b_timer[i] = 0;
    }
    p->selecting_mask = 0;
    p->started = 0;
    p->resume = 0;
    p->loading_leave = 1;
    p->all_colors = 1;
}

void CSS_topRide_SetLoadingLeave(void) {
    GmGlobal* g = gmGetGlobalP();
    g->top_ride_sel.loading_leave = 1;
}

void CSS_topRide_ClearLoadingLeave(void) {
    GmGlobal* g = gmGetGlobalP();
    g->top_ride_sel.loading_leave = 0;
}

static inline void refreshInit(GmTopRideSel* s, s8 i)
{
    s8 m = s->slot_kind[i];
    s8 a;
    s8 b;
    s8 c;
    s8 d;
    CSS_topRide_SetSelplyBoardm2dKind(i, m, gmGetColorAnimFrame(s->color[i]));
    m = s->slot_kind[i];
    d = s->machine[i];
    c = s->var_special[i];
    b = s->cpu_level[i];
    a = s->handicap[i];
    switch (m) {
    case 0:
        CSS_topRide_SetSelplyPlayer(i, 1, a, -1, c, d);
        break;
    case 1:
        CSS_topRide_SetSelplyPlayer(i, 0, -1, b, c, d);
        break;
    case 2:
    case 3:
        CSS_topRide_SetSelplyPlayer(i, 0, -1, -1, -1, -1);
        break;
    }
    if (s->color[i] == 20) {
        CSS_topRide_SetSelplyCursor0m2dColor(i, 20);
    } else {
        CSS_topRide_SetSelplyCursor0m2dColor(i, gmGetColorAnimFrame(s->color[i]));
    }
    CSS_topRide_ShowSelplyPlayer(i);
    CSS_topRide_HideSelplyWinItems(i);
}

static inline void showSelInit(GmTopRideSel* s, s8 who, s8 j)
{
    s8 m;
    s8 a;
    s8 b;

    m = s->pkind[who];
    CSS_topRide_SetSelplyPmarkm2dKind(who, m, gmGetColorAnimFrame(s->color[who]));
    CSS_topRide_SetSelplyCursor1m2dPanelRow(who, s->panel_row[j]);
    CSS_topRide_UpdateSelplyCursor1m2d(j);
    m = s->pkind[who];
    b = s->cpu_level[who];
    a = s->handicap[who];
    switch (m) {
    case 0:
        CSS_topRide_SetSelplyHandim2dLevel(who, 4 - a, 0);
        break;
    case 1:
        CSS_topRide_SetSelplyHandim2dLevel(who, b, 1);
        break;
    case 2:
        CSS_topRide_SetSelplyHandim2dLevel(who, 0, -1);
        break;
    }
    CSS_topRide_SetSelplyStartypem2dKind(who, s->pkind[who]);
    fn_CSS_topRide_SkipSelplyStartypem2d(who, s->machine[who]);
    CSS_topRide_HideSelplyPlayer(who);
    CSS_topRide_ShowSelplyWinItems(who);
    fn_CSS_topRide_SkipSelplyWinm2dOpening(who);
}

void CSS_topRide_Init(void)
{
    u8* gp = (u8*)gmGetGlobalP();
    GmTopRideSel* s = &((GmGlobal*)gp)->top_ride_sel;
    s8 prev = s->screen;
    u8 mask = 0;
    s8 m;
    s8 k;
    s8 cur;
    s8 who;
    s8 b;
    u8 old;
    s32 r;
    s8 a;
    int i;
    s8 j;

    s->screen = 0;
    mnInitSelplym2d();
    CSS_topRide_CreateSelplyPlayers();
    mnInitSelplym2dSis();
    if (gmGetTopRideLaps() == 0) {
        r = gmGetTopRideCourseLaps();
    } else {
        r = gmGetTopRideLaps();
    }
    CSS_topRide_SetSelplyScorem2dVisible(1, r, gmGetTopRideCameraKind());
    if (s->resume == 0) {
        if (DbLevel >= 3 &&
            (HSD_PadCopyStatusRows[0][0].button & 0x28) == 0x28) {
            s->all_colors = 1;
        } else {
            s->all_colors = 0;
        }
    }
    old = s->mask;
    for (i = 0; i < 4; i++) {
        if (HSD_PadCopyStatusRows[0][(u8)i].err == 0) {
            mask |= 1 << i;
        }
    }
    s->mask = mask;
    if (s->resume != 0) {
        for (j = 0; j < 4; j++) {
            cur = s->cursor[j];
            if (s->mask & (1 << j)) {
                if (!(old & (1 << j))) {
                    s->cursor[j] = j;
                }
            } else if (old & (1 << j)) {
                switch (s->cursor_state[j]) {
                case 0:
                case 1:
                    break;
                case 2:
                    s->slot_kind[cur] = s->pkind[cur];
                    s->selecting_mask &= ~(1 << cur);
                    break;
                }
                s->cursor[j] = j;
                if (s->pkind[j] == 0) {
                    s->pkind[j] = 1;
                    s->slot_kind[j] = 1;
                }
                s->cursor_state[j] = 0;
                if (countHumans() == 0) {
                    s8 k;
                    for (k = 0; k < 4; k++) {
                        s->pkind[k] = 2;
                        s->slot_kind[k] = 2;
                    }
                }
            }
        }
        for (k = 0; k < 4; k++) {
            fn_CSS_topRide_SetSelplyCursor0m2dPanel(k, s->cursor[k]);
            refreshInit(s, k);
        }
        for (j = 0; j < 4; j++) {
            who = s->cursor[j];
            switch (s->cursor_state[j]) {
            case 0:
                CSS_topRide_HideSelplyCursor0m2d(j);
                if ((s->mask & (1 << j)) && !(s->selecting_mask & (1 << j))) {
                    if (s->slot_kind[j] == 2) {
                        CSS_topRide_CreateSelplyAbtnm2d(j, 0);
                    } else {
                        CSS_topRide_CreateSelplyAbtnm2d(j, 1);
                    }
                }
                break;
            case 1:
                CSS_topRide_ShowSelplyCursor0m2d(j);
                break;
            case 2:
                CSS_topRide_ShowSelplyCursor0m2d(j);
                showSelInit(s, who, j);
                break;
            }
        }
        CSS_topRide_RestoreCursorOrder();
    } else {
        if (s->started != 0) {
            for (j = 0; j < 4; j++) {
                s->pkind[j] = 2;
                s->slot_kind[j] = 2;
            }
        }
        for (j = 0; j < 4; j++) {
            s->pkind[j] = 2;
            s->slot_kind[j] = 2;
        }
        for (j = 0; j < 4; j++) {
            s->cursor[i] = i;
            s->cursor_order[j] = 0;
            s->panel_row[j] = 0;
        }
        if (prev != s->screen) {
            for (j = 0; j < 4; j++) {
                s->color[j] = j;
                s->handicap[j] = 0;
                s->cpu_level[j] = 2;
                s->var_special[j] = -1;
                s->machine[j] = 0;
            }
        }
        for (j = 0; j < 4; j++) {
            if (s->pkind[j] == 0 && !(s->mask & (1 << j))) {
                s->pkind[j] = 1;
            }
        }
        if (countHumans() == 0) {
            for (j = 0; j < 4; j++) {
                s->pkind[j] = 2;
            }
        }
        for (j = 0; j < 4; j++) {
            s->cursor[j] = j;
            fn_CSS_topRide_SetSelplyCursor0m2dPanel(j, s->cursor[j]);
            switch (s->pkind[j]) {
            case 0:
                s->slot_kind[j] = 0;
                s->cursor_state[j] = 1;
                CSS_topRide_ShowSelplyCursor0m2d(j);
                break;
            case 1:
                s->slot_kind[j] = 1;
                s->cursor_state[j] = 0;
                CSS_topRide_HideSelplyCursor0m2d(j);
                if (s->mask & (1 << j)) {
                    if (s->slot_kind[j] == 2) {
                        CSS_topRide_CreateSelplyAbtnm2d(j, 0);
                    } else {
                        CSS_topRide_CreateSelplyAbtnm2d(j, 1);
                    }
                }
                break;
            case 2:
                s->slot_kind[j] = 2;
                s->cursor_state[j] = 0;
                CSS_topRide_HideSelplyCursor0m2d(j);
                if (s->mask & (1 << j)) {
                    if (s->slot_kind[j] == 2) {
                        CSS_topRide_CreateSelplyAbtnm2d(j, 0);
                    } else {
                        CSS_topRide_CreateSelplyAbtnm2d(j, 1);
                    }
                }
                break;
            }
            refreshInit(s, j);
        }
        s->selecting_mask = 0;
    }
    s->hold_b_timer[0] = 0;
    s->hold_b_timer[1] = 0;
    s->hold_b_timer[2] = 0;
    s->hold_b_timer[3] = 0;
    s->started = 0;
    s->resume = 0;
    s->all_ready = 0;
}

static inline void init1(GmTopRideSel* g, s32 i)
{
    s8 a;
    s8 b;
    s8 mode;
    g->cursor[i] = i;
    mode = g->slot_kind[i];
    CSS_topRide_SetSelplyBoardm2dKind(i, mode, gmGetColorAnimFrame(g->color[i]));
    CSS_topRide_HideSelplyCursor0m2d(i);
    g->handicap[i] = 0;
    g->cpu_level[i] = 2;
    g->var_special[i] = -1;
    a = g->machine[i];
    b = g->var_special[i];
    switch (g->slot_kind[i]) {
    case 0:
        CSS_topRide_SetSelplySoloPlayer(i, 1, b, a);
        break;
    case 1:
    case 2:
    case 3:
        CSS_topRide_SetSelplySoloPlayer(i, 0, -1, -1);
        break;
    }
    CSS_topRide_ShowSelplySoloPlayer(i);
    CSS_topRide_HideSelplySoloWinItems(i);
    g->panel_row[i] = 1;
    g->hold_b_timer[i] = 0;
}

void CSS_topRide_SoloInit(s8 port)
{
    GmGlobal* gm = gmGetGlobalP();
    GmTopRideSel* g = &gm->top_ride_sel;
    s8 oldCur = g->port;
    s8 oldCur2;
    s32 i;

    g->port = port;
    oldCur2 = g->screen;
    g->screen = 2;
    mnInitSelplym2d();
    CSS_topRide_CreateSelplySoloPlayer(port);
    mnInitSelplym2dSis();
    if (g->resume == 0) {
        if (DbLevel >= 3 &&
            (HSD_PadCopyStatus[(u8)port].button & 0x28) == 0x28) {
            g->all_colors = 1;
        } else {
            g->all_colors = 0;
        }
    }
    for (i = 0; i < 4; i++) {
        if (i == port) {
            g->pkind[i] = 0;
            g->slot_kind[i] = 0;
            g->cursor_state[i] = 1;
        } else {
            g->pkind[i] = 2;
            g->slot_kind[i] = 3;
            g->cursor_state[i] = 0;
        }
    }
    if (oldCur2 != g->screen || oldCur != g->port) {
        for (i = 0; i < 4; i++) {
            g->color[i] = i;
            g->machine[i] = 0;
        }
    }
    for (i = 0; i < 4; i++) {
        init1(g, i);
    }
    g->selecting_mask = 0;
    g->started = 0;
    g->all_ready = 0;
}

void gmPreloadTopRideCourse(void) {
    lbDvd_SetPreloadTopRideCourse(gmGetTopRideCourse());
    lbDvd_PreloadUpdate();
}

void CSS_topRide_MinorLoad(void) {
    GmGlobal* g = gmGetGlobalP();
    if (gmGetTopRideMode() == 0) {
        CSS_topRide_Init();
    } else {
        CSS_topRide_SoloInit(gmGetTopRideMenuPort());
    }
    if (g->top_ride_sel.loading_leave == 1) {
        MnLoading_CreateLeaveAnim(4, -1, 2);
    }
    MainMenu_PlayBGM();
    lbMemCardReqSave();
    lbDvd_SetPreloadTopRideCourse(gmGetTopRideCourse());
    lbDvd_PreloadUpdate();
}

void CSS_topRide_MinorExit(void) {
    mnExitSelplym2d();
}

void CSS_topRide_MinorThink(void) {
    GmGlobal* g = gmGetGlobalP();
    if (g->top_ride_sel.loading_leave == 1) {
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
    } else if (g->top_ride_sel.screen == 0) {
        CSS_topRide_Think();
    } else {
        CSS_topRide_SoloThink(g->top_ride_sel.port);
    }
}
