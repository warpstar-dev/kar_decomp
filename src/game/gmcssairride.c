#include "types.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/random.h"
#include "game/gmglobal.h"
#include "game/lbnet.h"
#include "game/mnlib.h"
#include "game/gmclearchecker.h"
#include "game/gmmain.h"
#include "game/gmlib.h"
#include "game/lbaudio.h"

static inline GmAirRideSel *getAirRideSel(GmGlobal *arg0)
{
  return &arg0->air_ride_sel;
}

void CSS_airRide_UpdateUraBGM(void)
{
  GmAirRideSel *s;
  u8 avail;
  u8 need;
  u8 have;
  s32 j;
  s = getAirRideSel(gmGetGlobalP());
  avail = 0;
  need = 0;
  have = 0;
  for (j = 0; j < 20; j++)
  {
    if (HSD_PadCopyStatus[(u8) j].button & 0xC00)
    {
      avail |= 1 << j;
    }
  }

  for (j = 0; j < 4; j++)
  {
    if (s->slot_kind[j] == 0)
    {
      need |= 1 << j;
    }
  }

  if ((s32)lbNetIsLinked())
  {
    for (j = 0; j < 4; j++)
    {
      if (s->slot_kind[j] == 0)
      {
        if ((1 << (s->sub_pad[j] + ((s->port[j] + 1) * 4))) & gmGetAirRideUraBGMPads())
        {
          have |= 1 << j;
        }
      }
    }

  }
  else
  {
    have = gmGetAirRideUraBGMPads();
  }
  if (((need & avail) == need) || ((need & have) == need))
  {
    gmSetAlwaysUraBGM(1);
  }
  else
  {
    gmSetAlwaysUraBGM(0);
  }
}

/* CSS_airRide_StorePlayers: the Air Ride CSS rows into the player config entries (CitySelect_StorePlayers is City Trial's twin): per player the
 * slot kind (human / CPU / none), the character of the chosen icon, colour, handicap and CPU level, and the view's b. */

void CSS_airRide_StorePlayers(void)
{
    u8* base;
    GmGlobal* g;
    GmGlobalEntryAC8* out;
    s32 off;
    GmAirRideSel* in;
    s32 i;
    s8 count;
    u8* arr;
    CharacterDesc* c;

    g = gmGetGlobalP();
    base = (u8*)&gmGetGlobalP()->air_ride_sel;
    out = g->ply_desc;
    arr = (u8*)g->views;
    count = 0;
    i = 0;
    off = 0;
    do {
        in = (GmAirRideSel*)(base + i);
        switch (in->slot_kind[0]) {
        case 0:
            out->p_kind = 0;
            break;
        case 2:
            out->p_kind = 1;
            break;
        case 3:
            out->p_kind = 4;
            break;
        default:
            out->p_kind = 4;
            break;
        }
        in->ply_icon_ckind[0] = ((GmAirRideSel*)base)->icon_ckind[in->icon[0]];
        c = Character_GetDesc(in->ply_icon_ckind[0]);
        out->rider_kind = c->rider_kind;
        out->is_bike = c->is_bike;
        out->machine_kind = c->machine_kind;
        out->color = in->color[0];
        out->ply = i;
        if (out->p_kind == 0) {
            out->handicap = in->hmn_handicap[0];
            out->cpu_level = -1;
        } else {
            out->handicap = in->cpu_handicap[0];
            out->cpu_level = in->cpu_level[0];
        }
        if (out->p_kind == 0 || out->p_kind == 1) {
            count++;
        }
        if (out->p_kind == 0) {
            ((GmGlobalEntryBB8*)(arr + off))->flag = 1;
        } else {
            ((GmGlobalEntryBB8*)(arr + off))->flag = 0;
        }
        out++;
        i++;
        off += 3;
    } while (i < 4);
    gmAssignLinkViews();
    gmSetBgmOverride(1);
    CSS_airRide_UpdateUraBGM();
    gmSetPlayerNum(count);
}

void CSS_airRide_UpdateSelplyCursor3(s8 player, s8 bar) {
    GmAirRideSel* sub = &gmGetGlobalP()->air_ride_sel;
    s8 k = sub->cursor[player];

    if (bar == 0) {
        if (sub->slot_kind[k] == 0) {
            if (sub->hmn_handicap[k] <= 0) {
                CSS_airRide_HideSelplyCursor3Prev(player);
            } else {
                CSS_airRide_ShowSelplyCursor3Prev(player);
            }
            if (sub->hmn_handicap[k] >= 8) {
                CSS_airRide_HideSelplyCursor3Next(player);
            } else {
                CSS_airRide_ShowSelplyCursor3Next(player);
            }
        } else if (sub->slot_kind[k] == 2) {
            if (sub->cpu_handicap[k] <= 0) {
                CSS_airRide_HideSelplyCursor3Prev(player);
            } else {
                CSS_airRide_ShowSelplyCursor3Prev(player);
            }
            if (sub->cpu_handicap[k] >= 8) {
                CSS_airRide_HideSelplyCursor3Next(player);
            } else {
                CSS_airRide_ShowSelplyCursor3Next(player);
            }
        }
    } else {
        if (sub->cpu_level[k] <= 0) {
            CSS_airRide_HideSelplyCursor3Prev(player);
        } else {
            CSS_airRide_ShowSelplyCursor3Prev(player);
        }
        if (sub->cpu_level[k] >= 8) {
            CSS_airRide_HideSelplyCursor3Next(player);
        } else {
            CSS_airRide_ShowSelplyCursor3Next(player);
        }
    }
}

s8 gmIsAirRideCKindUnlocked(s8 a) {
    s8 id;

    switch (a) {
    case 0:
        return 0;
    case 1:
        return 1;
    case 2:
        id = 0x1D;
        break;
    case 3:
        id = 0x19;
        break;
    case 4:
        id = 0x18;
        break;
    case 5:
        id = 0x15;
        break;
    case 6:
        id = 0x14;
        break;
    case 7:
        id = 0x16;
        break;
    case 8:
        id = 0x1A;
        break;
    case 9:
        id = 0x13;
        break;
    case 10:
        id = 0x1E;
        break;
    case 11:
        id = 0x1C;
        break;
    case 12:
        id = 0x1B;
        break;
    case 13:
        id = 0x17;
        break;
    case 14:
        id = 0x1F;
        break;
    case 15:
    case 16:
    case 17:
        return 0;
    case 18:
        id = 0x20;
        break;
    case 19:
        id = 0x21;
        break;
    }
    if ((s32)lbNetIsLinked()) {
        return gmIsAirRideRewardUnlocked(id);
    }
    return ClearChecker_CheckUnlocked(0, id);
}

static inline s8 isBalanced(s8 a, s8 b) {
    if (a == b || a == b + 1) {
        return 1;
    }
    return 0;
}

static inline s8 isSpecial(s8 x) {
    if ((u8)(x - 0xF) <= 1 || x == 0x12 || x == 0x13) {
        return 1;
    }
    return 0;
}

static inline void shiftLeft(s8* l, s8 n) {
    s32 k;
    for (k = 1; k < n; k++) {
        l[k - 1] = l[k];
    }
}

static inline void shiftRight(s8* l, s8 n) {
    s32 k;
    for (k = n - 1; k >= 0; k--) {
        l[k + 1] = l[k];
    }
}

void AirRide_PopulateSelectIcons(void) {
    GmAirRideSel* g;
    s8* lp;
    s8 list[2][10];
    s8 save[4];
    s8* sv;
    s8 cnt[2];
    s8 total;
    int i;
    int j;
    s8 n;
    s8 b;
    s8 a;
    s8* end0;
    s8* end1;

    g = gmGetAirRideSel();
    for (i = 0; i < 2; i++) { for (j = 0; j < 10; j++) { list[i][j] = -1; } cnt[i] = 0; }

    if (g->all_unlocked && DbLevel >= 3) {
        total = g->icon_num = 20;
        CSS_airRide_SetSelplyIposIconNum(total);
        n = 0;
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 10; j++) {
                g->icon_ckind[n] = Icon_GetCKind(i, j);
                CSS_airRide_CreateSelplySicon(g->icon_ckind[n], n);
                n++;
            }
        }
        g->two_rows = 1;
        return;
    }
    for (i = 0, total = 0; i < 20; i++) {
        if (gmIsAirRideCKindUnlocked(i)) {
            total++;
        }
    }
    if (total < 10) {
        g->two_rows = 0;
        for (i = 0; i < 20; i++) {
            if (gmIsAirRideCKindUnlocked(Icon_GetCKindLinear(i))) {
                list[0][cnt[0]] = Icon_GetCKindLinear(i);
                cnt[0]++;
            }
        }
    } else {
        g->two_rows = 1;
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 10; j++) {
                if (gmIsAirRideCKindUnlocked(Icon_GetCKind(i, j))) {
                    list[i][cnt[i]] = Icon_GetCKind(i, j);
                    cnt[i]++;
                }
            }
        }
        if (!isBalanced(cnt[0], cnt[1])) {
            sv = save; for (i = 0; i < 4; i++) { *sv++ = -1; }
            a = cnt[0];
            b = cnt[1];
            if (isSpecial(list[0][0])) {
                save[0] = list[0][0];
                for (i = 1; i < a; i++) { list[0][i - 1] = list[0][i]; }
                a--;
            }
            end0 = list[0] - 1;
            if (isSpecial(end0[cnt[0]])) {
                save[1] = end0[a];
                a--;
            }
            if (isSpecial(list[1][0])) {
                save[2] = list[1][0];
                for (i = 1; i < b; i++) { list[1][i - 1] = list[1][i]; }
                b--;
            }
            end1 = list[1] - 1;
            if (isSpecial(end1[cnt[1]])) {
                save[3] = end1[cnt[1]];
                b--;
            }
            if (cnt[0] < cnt[1]) {
                while (1) {
                    shiftRight(list[0], a);
                    list[0][0] = list[1][0];
                    shiftLeft(list[1], b);
                    a++;
                    b--;
                    cnt[0]++;
                    cnt[1]--;
                    if (isBalanced(cnt[0], cnt[1]) == 1) break;
                    list[0][a] = list[1][b - 1];
                    a++;
                    b--;
                    cnt[0]++;
                    cnt[1]--;
                    if (isBalanced(cnt[0], cnt[1]) == 1) break;
                }
            } else {
                while (1) {
                    shiftRight(list[1], b);
                    list[1][0] = list[0][0];
                    shiftLeft(list[0], a);
                    a--;
                    b++;
                    cnt[0]--;
                    cnt[1]++;
                    if (isBalanced(cnt[0], cnt[1]) == 1) break;
                    list[1][b] = list[0][a - 1];
                    a++;
                    b--;
                    cnt[0]++;
                    cnt[1]--;
                    if (isBalanced(cnt[0], cnt[1]) == 1) break;
                }
            }
            if (save[0] != -1) {
                shiftRight(list[0], a);
                list[0][0] = save[0];
            }
            if (save[1] != -1) {
                end0[cnt[0]] = save[1];
            }
            if (save[2] != -1) {
                shiftRight(list[1], b);
                list[1][0] = save[2];
            }
            if (save[3] != -1) {
                end1[cnt[1]] = save[3];
            }
        }
    }
    g->icon_num = total;
    CSS_airRide_SetSelplyIposIconNum(total);
    if (g->two_rows == 0) {
        for (i = 0; i < g->icon_num; i++) {
            g->icon_ckind[i] = list[0][i];
        }
    } else {
        n = 0;
        for (i = 0; i < 2; i++) {
            for (j = 0; j < cnt[i]; j++) {
                g->icon_ckind[n] = list[i][j];
                n++;
            }
        }
    }
    for (i = 0; i < g->icon_num; i++) {
        CSS_airRide_CreateSelplySicon(g->icon_ckind[i], i);
    }
}

/* Air Ride twin of CitySelect_ChangeColor: step player's colour in direction dir to the next unlocked colour; a colour
 * held by a free (slot_kind == 3) or CPU (slot_kind == 2, while player is human) slot is swapped with player's old
 * one. */

static inline s8 isColorAvail(s8 color) {
    s8 id;
    if ((s32)gmGetGlobalP()->air_ride_sel.all_unlocked == 1) {
        return 1;
    }
    switch (color) {
    case 0:
    case 1:
    case 2:
    case 3:
        return 1;
    case 4:
        id = 0xF;
        break;
    case 5:
        id = 0x10;
        break;
    case 6:
        id = 0x11;
        break;
    case 7:
        id = 0x12;
        break;
    }
    if (lbNetIsLinked()) {
        return gmIsAirRideRewardUnlocked(id);
    }
    return ClearChecker_CheckUnlocked(0, id);
}

static inline s8 findColorOwner(s32 player, s8 color) {
    GmGlobal* gm = gmGetGlobalP();
    s32 i;
    for (i = 0; i < 4; i++) {
        if (i != player && gm->air_ride_sel.color[i] == color) {
            return i;
        }
    }
    return -1;
}

s8 CSS_airRide_ChangeColor(s8 player, s8 dir) {
    s8 k;
    GmAirRideSel* g;
    s8 c;
    s8 other;
    s8 delta;
    s8 color;
    s8 old;

    g = gmGetAirRideSel();
    if (dir == 0) {
        delta = 1;
    } else {
        delta = -1;
    }
    color = g->color[player];
    old = color;
    for (;;) {
        color += delta;
        if (color > 7) {
            color = 0;
        }
        if (color < 0) {
            color = 7;
        }
        if (color == old) {
            return 0;
        }
        if (!isColorAvail(color)) {
            continue;
        }
        other = findColorOwner(player, color);
        if (other == -1) {
            break;
        }
        if (g->slot_kind[other] == 3) {
            g->color[other] = old;
            break;
        }
        if (g->slot_kind[other] == 2 && g->slot_kind[player] == 0) {
            g->color[other] = old;
            k = g->pkind[other];
            CSS_airRide_SetSelplyBoardKind(other, k, gmGetColorAnimFrame(g->color[other]));
            c = g->color[other];
            /* pkind read unsigned here (the City Trial twin compares it signed) */
            if ((s32)((u8*)gmGetGlobalP()->air_ride_sel.pkind)[other] == 4) {
                CSS_airRide_SetSelplyCursor0Color(other, 8);
                CSS_airRide_SetSelplyCursor6Color(other, 0x14);
                CSS_airRide_SetSelplyCursor1Color(other, 0x14);
                CSS_airRide_SetSelplyCursor5Color(other, 8);
            } else {
                CSS_airRide_SetSelplyCursor0Color(other, gmGetColorAnimFrame(c));
                CSS_airRide_SetSelplyCursor6Color(other, gmGetColorAnimFrame(c));
                CSS_airRide_SetSelplyCursor1Color(other, gmGetColorAnimFrame(c));
                CSS_airRide_SetSelplyCursor5Color(other, gmGetColorAnimFrame(c));
                CSS_airRide_SetSelplySicon2Color(other, gmGetColorAnimFrame(c));
            }
            break;
        }
    }
    g->color[player] = color;
    return 1;
}

void CSS_airRide_PushCursorOrder(s8 port)
{
    s8 order[4];
    s8 b[4];
    GmAirRideSel* s;
    s8 cnt;
    s8 maxi;
    s8 maxv;
    s8 gap;
    s8 v;
    s8 team;
    s32 i;
    s32 j;
    s32 k;

    s = gmGetAirRideSel();
    team = s->cursor[port];
    for (i = 0; i < 4; i++) {
        order[i] = -1;
        b[i] = -1;
    }
    maxv = -1;
    maxi = -1;
    cnt = 0;
    for (i = 0; i < 4; i++) {
        if (i != port && (s->mask & (1 << i)) && s->cursor[i] == team) {
            cnt++;
            order[s->cursor_order[i]] = i;
            if (maxv < s->cursor_order[i]) {
                v = s->cursor_order[i];
                maxv = v;
                maxi = i;
            }
        }
    }
    if (maxi == -1) {
        s->cursor_order[port] = 0;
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
    order[cnt] = port;
    for (i = 0; i <= cnt; i++) {
        if (order[i] != -1) {
            s->cursor_order[order[i]] = i;
            b[cnt - i] = order[i];
        }
    }
    CSS_airRide_GXLinkSelplyCursor6Before(port, maxi);
    for (k = 1, j = 0; k < 4; k++) {
        if (b[j] == -1) {
            j++;
        } else if (b[k] != -1) {
            CSS_airRide_GXLinkSelplyCursor0After(b[k], b[j]);
            j = k;
        }
    }
    CSS_airRide_SetSelplyBoardCursors(team, b, cnt);
}

void CSS_airRide_RestoreCursorOrder(void) {
    s8 order[4];
    s8 sorted[4];
    GmAirRideSel* g;
    s8 count;
    s32 n;
    s8 t;
    s32 i;
    s8 gap;
    s32 k;
    s32 j;

    g = gmGetAirRideSel();
    for (t = 0; t < 4; t++) {
        for (i = 0; i < 4; i++) {
            sorted[i] = -1;
        }
        for (i = 0; i < 4; i++) {
            order[i] = -1;
        }
        count = 0;
        for (i = 0; i < 4; i++) {
            if ((g->mask & (1 << i)) && g->cursor[i] == t) {
                count++;
                order[g->cursor_order[i]] = i;
            }
        }
        if (count > 1) {
            gap = 0;
            for (i = 0; i < 4; i++) {
                if (order[i] == -1) {
                    gap++;
                } else if (gap != 0) {
                    order[i - gap] = order[i];
                    order[i] = -1;
                }
            }
            n = count - 1;
            for (i = 0; i <= (s8)n; i++) {
                if (order[i] != -1) {
                    sorted[(s8)n - i] = order[i];
                }
            }
            for (k = 1, j = 0; k < 4; k++) {
                if (sorted[j] == -1) {
                    j++;
                } else if (sorted[k] != -1) {
                    CSS_airRide_GXLinkSelplyCursor0After(sorted[k], sorted[j]);
                    CSS_airRide_GXLinkSelplyCursor6After(sorted[k], sorted[j]);
                    j = k;
                }
            }
            CSS_airRide_SetSelplyBoardCursors(t, sorted, (s8)n);
        }
    }
}

void CSS_airRide_PushStateOrder(s8 player, s8 team) {
    s8 order[4];
    GmAirRideSel* g;
    s8 max;
    s8 maxi;
    s8 count;
    s8 gap;
    s32 i;

    g = &gmGetGlobalP()->air_ride_sel;
    order[0] = -1;
    max = -1;
    order[1] = -1;
    maxi = -1;
    count = 0;
    order[2] = -1;
    order[3] = -1;
    for (i = 0; i < 4; i++) {
        if (i != player && (g->mask & (1 << i))) {
            if (g->cursor_state[i] == team) {
                count++;
                order[g->state_order[i]] = i;
                if (max < g->state_order[i]) {
                    max = g->state_order[i];
                    maxi = i;
                }
            }
        }
    }
    if (maxi == -1) {
        g->state_order[player] = 0;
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
            g->state_order[order[i]] = i;
        }
    }
    CSS_airRide_GXLinkSelplyCursor1Before(player, maxi);
}

void CSS_airRide_RestoreStateOrder(s8 state) {
    s8 tmp[4];
    s8 order[4];
    GmGlobal* g;
    GmAirRideSel* s;
    s32 k;
    s8 count;
    s32 i;
    s8 n;
    s32 j;

    g = gmGetGlobalP();
    s = &g->air_ride_sel;
    for (k = 0; k < 4; k++) {
        tmp[k] = -1;
        order[k] = -1;
    }
    count = 0;
    for (i = 0; i < 4; i++) {
        if ((s->mask & (1 << i)) && s->cursor_state[i] == state) {
            count++;
            tmp[s->state_order[i]] = i;
        }
    }
    if (count > 1) {
        n = count - 1;
        for (k = 0; k <= n; k++) {
            if (tmp[k] != -1) {
                order[n - k] = tmp[k];
            }
        }
        for (i = 1, j = 0; i < 4; i++) {
            if (order[j] == -1) {
                j++;
            } else if (order[i] != -1) {
                CSS_airRide_GXLinkSelplyCursor1After(order[i], order[j]);
                j = i;
            }
        }
    }
}

void CSS_airRide_InitStateOrder(s8 state)
{
    s8 order[4];
    s8 b[4];
    GmAirRideSel* s;
    s8 n;
    s32 i;
    s32 j;
    s32 k;

    s = gmGetAirRideSel();
    for (i = 0; i < 4; i++) {
        order[i] = -1;
        b[i] = -1;
    }
    n = 0;
    for (i = 3; i >= 0; i--) {
        if ((s->mask & (1 << i)) && s->cursor_state[i] == state) {
            order[n] = i;
            n++;
        }
    }
    if (n <= 1) {
        if (n == 1) {
            for (i = 0; i < 4; i++) {
                if (order[i] != -1) {
                    s->state_order[i] = 0;
                }
            }
        }
        return;
    }
    for (i = 0; i < n; i++) {
        if (order[i] != -1) {
            s->state_order[i] = order[i];
            b[n - 1 - i] = order[i];
        }
    }
    for (k = 1, j = 0; k < 4; k++) {
        if (b[j] == -1) {
            j++;
        } else if (b[k] != -1) {
            CSS_airRide_GXLinkSelplyCursor1After(b[k], b[j]);
            j = k;
        }
    }
}

void CSS_airRide_PushIconOrder(s8 port, s8 icon)
{
    s8 order[4];
    s8 b[4];
    GmAirRideSel* s;
    s8 cnt;
    s8 maxi;
    s8 maxv;
    s8 gap;
    s8 v;
    s32 i;
    s32 j;
    s32 k;

    s = gmGetAirRideSel();
    for (i = 0; i < 4; i++) {
        order[i] = -1;
        b[i] = -1;
    }
    maxv = -1;
    maxi = -1;
    cnt = 0;
    for (i = 0; i < 4; i++) {
        if (i != port && (s->mask & (1 << i)) && s->cursor_state[i] == 1 &&
            s->icon[s->cursor[i]] == icon)
        {
            cnt++;
            order[s->icon_order[i]] = i;
            if (maxv < s->icon_order[i]) {
                v = s->icon_order[i];
                maxv = v;
                maxi = i;
            }
        }
    }
    if (maxi == -1) {
        s->icon_order[port] = 0;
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
    order[cnt] = port;
    for (i = 0; i <= cnt; i++) {
        if (order[i] != -1) {
            s->icon_order[order[i]] = i;
            b[cnt - i] = order[i];
        }
    }
    for (k = 1, j = 0; k < 4; k++) {
        if (b[j] == -1) {
            j++;
        } else if (b[k] != -1) {
            CSS_airRide_GXLinkSelplyCursor5After(b[k], b[j]);
            j = k;
        }
    }
    CSS_airRide_SetSelplySiconSlots(icon, b, cnt);
}

void CSS_airRide_RestoreIconOrder(void) {
    s8 tmp[4];
    s8 order[4];
    s32 k;
    s8 count;
    s32 i;
    s32 j;
    s8 v;
    GmAirRideSel* s;
    s32 n;
    s8 r;
    s8 shift;
    s8* p;

    s = gmGetAirRideSel();
    for (r = 0; r < s->icon_num; r++) {
        for (k = 0; k < 4; k++) {
            tmp[k] = -1;
            order[k] = -1;
        }
        count = 0;
        for (i = 0; i < 4; i++) {
            if ((s->mask & (1 << i)) && (s32)(u8)s->cursor_state[i] == 1 &&
                s->icon[s->cursor[i]] == r) {
                count++;
                tmp[s->icon_order[i]] = i;
            }
        }
        if (count > 1) {
            shift = 0;
            for (k = 0; k < 4; k++) {
                v = tmp[k];
                if (v == -1) {
                    shift++;
                } else if (shift != 0) {
                    tmp[k - shift] = v;
                    tmp[k] = -1;
                }
            }
            n = count - 1;
            for (k = 0; k <= (s8)n; k++) {
                if (tmp[k] != -1) {
                    
                    order[(s8)n - k] = tmp[k];
                }
            }
            for (i = 1, j = 0; i < 4; i++) {
                if (order[j] == -1) {
                    j++;
                } else if (order[i] != -1) {
                    CSS_airRide_GXLinkSelplyCursor5After(order[i], order[j]);
                    j = i;
                }
            }
            CSS_airRide_SetSelplySiconSlots(r, order, n);
        }
    }
}

void CSS_airRide_InitIconOrder(void) {
    s8 tmp[4];
    s8 order[4];
    s8* p;
    GmAirRideSel* s;
    s32 k;
    s32 i;
    s32 j;
    s8 v;
    s8 count;
    s32 n;
    s8 r;
    s8 shift;

    s = gmGetAirRideSel();
    for (r = 0; r < s->icon_num; r++) {
        for (k = 0; k < 4; k++) {
            tmp[k] = -1;
            order[k] = -1;
        }
        count = 0;
        p = tmp;
        for (i = 3; i >= 0; i--) {
            if ((s->mask & (1 << i)) && (s32)(u8)s->cursor_state[i] == 1 &&
                s->icon[s->cursor[i]] == r) {
                *p++ = i;
                count++;
            }
        }
        if (count > 1) {
            shift = 0;
            for (k = 0; k < 4; k++) {
                v = tmp[k];
                if (v == -1) {
                    shift++;
                } else if (shift != 0) {
                    tmp[k - shift] = v;
                    tmp[k] = -1;
                }
            }
            n = count - 1;
            for (k = 0; k <= (s8)n; k++) {
                if (tmp[k] != -1) {
                    s->icon_order[tmp[k]] = k;
                    order[(s8)n - k] = tmp[k];
                }
            }
            for (i = 1, j = 0; i < 4; i++) {
                if (order[j] == -1) {
                    j++;
                } else if (order[i] != -1) {
                    CSS_airRide_GXLinkSelplyCursor5After(order[i], order[j]);
                    j = i;
                }
            }
            CSS_airRide_SetSelplySiconSlots(r, order, n);
        }
    }
}

void CSS_airRide_AddIconRowSlot(s8 port, s8 icon, s8 mode) {
    s8 tmp[4];
    GmAirRideSel* s;
    s32 k;
    s32 count;
    s32 i;
    s32 pos;

    s = gmGetAirRideSel();
    for (k = 0; k < 4; k++) {
        tmp[k] = -1;
    }
    count = 0;
    for (i = 0; i < 4; i++) {
        if (i != port && (s->mask & (1 << i)) && (s32)(u8)s->cursor_state[i] == 1 &&
            s->icon[s->cursor[i]] == icon) {
            count++;
            tmp[s->icon_row_slot[i]] = i;
        }
    }
    if (count >= 4) {
        return;
    }
    if (count == 0) {
        s->icon_row_slot[port] = 0;
        return;
    }
    switch (mode) {
    case 0:
        for (k = 3; k > 0; k--) {
            tmp[k] = tmp[k - 1];
        }
        tmp[0] = port;
        break;
    case 2:
        count = 3;
        pos = (count != 0) + 1;
        for (k = 3; k > (s8)pos; k--) {
            tmp[k] = tmp[k - 1];
        }
        tmp[(s8)pos] = port;
        break;
    case 1:
        tmp[count] = port;
        break;
    }
    count++;
    for (k = 0; k < count; k++) {
        if (tmp[k] != -1) {
            s->icon_row_slot[tmp[k]] = k;
            fn_CSS_airRide_ShiftSelplyCursor1(tmp[k], s->cursor[tmp[k]], count, k);
        }
    }
}

void CSS_airRide_RemoveIconRowSlot(s8 port, s8 icon) {
    s8 tmp[4];
    GmAirRideSel* s;
    s32 k;
    s32 count;
    s32 i;
    s8 v;
    s32 shift;

    s = gmGetAirRideSel();
    for (k = 0; k < 4; k++) {
        tmp[k] = -1;
    }
    count = 0;
    for (i = 0; i < 4; i++) {
        if (i != port && (s->mask & (1 << i)) && (s32)(u8)s->cursor_state[i] == 1 &&
            s->icon[s->cursor[i]] == icon) {
            count++;
            tmp[s->icon_row_slot[i]] = i;
        }
    }
    if (count > 0) {
        shift = 0;
        for (k = 0; k < 4; k++) {
            v = tmp[k];
            if (v == -1) {
                shift++;
            } else if (shift != 0) {
                tmp[k - shift] = v;
                tmp[k] = -1;
            }
        }
        for (k = 0; k < count; k++) {
            if (tmp[k] != -1) {
                s->icon_row_slot[tmp[k]] = k;
                fn_CSS_airRide_ShiftSelplyCursor1(tmp[k], s->cursor[tmp[k]], count, k);
            }
        }
    }
}

void CSS_airRide_RestoreIconRowSlots(void) {
    s8 tmp[4];
    GmAirRideSel* s;
    s8 r;
    s32 k;
    s32 count;
    s32 i;

    s = gmGetAirRideSel();
    for (r = 0; r < s->icon_num; r++) {
        for (k = 0; k < 4; k++) {
            tmp[k] = -1;
        }
        count = 0;
        for (i = 0; i < 4; i++) {
            if ((s->mask & (1 << i)) && (s32)(u8)s->cursor_state[i] == 1 &&
                s->icon[s->cursor[i]] == r) {
                count++;
                tmp[s->icon_row_slot[i]] = i;
            }
        }
        if (count > 1) {
            for (k = 0; k < count; k++) {
                if (tmp[k] != -1) {
                    fn_CSS_airRide_ShiftSelplyCursor1(tmp[k], s->cursor[tmp[k]], count, k);
                }
            }
        }
    }
}

void CSS_airRide_InitIconRowSlots(void) {
    s8 tmp[4];
    GmAirRideSel* s;
    s8 r;
    s32 k;
    s32 count;
    s8* p;
    s32 i;

    s = gmGetAirRideSel();
    for (k = 0; k < 4; k++) {
        s->icon_row_slot[k] = 0;
    }
    for (r = 0; r < s->icon_num; r++) {
        for (k = 0; k < 4; k++) {
            tmp[k] = -1;
        }
        p = tmp;
        count = 0;
        for (i = 0; i < 4; i++) {
            if ((s->mask & (1 << i)) && (s32)(u8)s->cursor_state[i] == 1 &&
                s->icon[s->cursor[i]] == r) {
                *p++ = i;
                count++;
            }
        }
        if (count >= 1) {
            for (k = 0; k < count; k++) {
                if (tmp[k] != -1) {
                    s->icon_row_slot[tmp[k]] = k;
                    fn_CSS_airRide_ShiftSelplyCursor1(tmp[k], s->cursor[tmp[k]], count, k);
                }
            }
        }
    }
}

static inline void updateIcons(s8 p)
{
    GmGlobal* g = gmGetGlobalP();
    s8 a;
    s8 b;
    s8 st;
    st = g->air_ride_sel.pkind[p];
    a = g->air_ride_sel.hmn_handicap[p];
    b = g->air_ride_sel.cpu_handicap[p];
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
    g = gmGetGlobalP();
    st = g->air_ride_sel.pkind[p];
    a = g->air_ride_sel.cpu_level[p];
    if (st == 1 || st == 2) {
        CSS_airRide_SetSelplyHandiLevel(p, 1, a);
        CSS_airRide_DestroySelplyHnum(p, 1);
    } else {
        CSS_airRide_HideSelplyHandi(p, 1);
        CSS_airRide_DestroySelplyHnum(p, 1);
    }
}

static inline void updateName(s8 p)
{
    GmAirRideSel* s = &gmGetGlobalP()->air_ride_sel;
    u8 v = s->pkind[p];
    if (v <= 1 || (s8)v == 2) {
        CSS_airRide_SetSelplySicon2Kind(p, s->icon_ckind[s->icon[p]], gmGetColorAnimFrame(s->color[p]));
    } else {
        CSS_airRide_HideSelplySicon2(p);
    }
}

static inline void setState(s8 p, u8 state, s32 flag)
{
    GmAirRideSel* s = &gmGetGlobalP()->air_ride_sel;
    s32 j;
    if (s->pkind[p] != state) {
        s->pkind[p] = state;
        for (j = 0; j < 4; j++) {
            if (s->cursor[j] == p) {
                CSS_airRide_SetSelplyCursor0Kind(j, state);
                CSS_airRide_SetSelplyCursor6Pos(j, p, flag);
            }
        }
        CSS_airRide_SetSelplyBoardKind(p, state, gmGetColorAnimFrame(s->color[p]));
        updateIcons(p);
        updateName(p);
    }
}

void CSS_airRide_FillCpuPlayers(s8 port)
{
    GmAirRideSel* s = gmGetAirRideSel();
    s32 i;
    s32 j;

    for (j = 0; j < 4; j++) {
        if (j != port && s->slot_kind[j] != 3) {
            return;
        }
    }
    for (i = 0; i < 4; i++) {
        if (i == port) {
            s->prev_slot_kind[i] = 2;
        } else {
            s->slot_kind[i] = 2;
            s->icon[i] = HSD_Randi(s->icon_num);
            s->ply_icon_ckind[i] = s->icon_ckind[s->icon[i]];
            setState(i, 2, 0);
            if (s->mask & (1 << i)) {
                CSS_airRide_SetSelplyAbtnKind(i, s->pkind[i]);
            }
            s->ready[i] = 2;
        }
    }
}

static inline s8 countHumans(void)
{
    GmAirRideSel* s = &gmGetGlobalP()->air_ride_sel;
    s8 j;
    s8 n = 0;
    for (j = 0; j < 4; j++) {
        if (s->slot_kind[j] == 0) {
            n++;
        }
    }
    return n;
}

void CSS_airRide_RemoveCpuPlayers(s8 port)
{
    GmAirRideSel* s = gmGetAirRideSel();
    s32 i;

    if (countHumans() != 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (s->slot_kind[i] == 2) {
            s->slot_kind[i] = 3;
            setState(i, 4, 1);
            if (s->mask & (1 << i)) {
                CSS_airRide_SetSelplyAbtnKind(i, s->pkind[i]);
            }
            CSS_airRide_DestroySelplyEntry(i);
            s->ready[i] = 0;
        }
    }
    s->cpu_edited = 0;
}

static inline void updateImage(s8 m, s32 i)
{
    GmAirRideSel* g = &gmGetGlobalP()->air_ride_sel;
    u8 v = g->pkind[i];
    if (v <= 1 || (s8)v == 2) {
        CSS_airRide_SetSelplySicon2Kind(m, g->icon_ckind[g->icon[i]], gmGetColorAnimFrame(g->color[i]));
    } else {
        CSS_airRide_HideSelplySicon2(m);
    }
}

s8 CSS_airRide_MoveMachineCursor(s8 player)
{
    GmAirRideSel* s;
    s32 n;
    s32 mi;
    s8 m;
    s8 newv;
    s8 cur;
    s32 half;
    s8 flag;
    u32 btn;

    s = gmGetAirRideSel();
    m = s->cursor[player];
    mi = m;
    btn = HSD_PadCopyStatus[(u8)player].repeat;
    cur = s->icon[mi];
    n = s->icon_num;
    newv = cur;
    if (n > 9) {
        half = (n + 1) / 2;
        if (btn & 0x10008) {
            if (newv >= half) {
                newv -= half;
                flag = 1;
            } else {
                newv += half - 1;
                if (newv < half) {
                    if (half * 2 - 1 >= n) {
                        newv = half - 1;
                    } else {
                        newv = n - 1;
                    }
                }
                flag = 1;
            }
        } else if (btn & 0x20004) {
            if (newv < half) {
                newv += half;
                if (newv >= n) {
                    newv = 0;
                    flag = 0;
                } else {
                    flag = 0;
                }
            } else {
                newv -= half - 1;
                if (newv >= half) {
                    newv = 0;
                }
                flag = 0;
            }
        } else if (btn & 0x40001) {
            if (newv < half) {
                if (newv <= 0) {
                    newv = half - 1;
                } else {
                    newv--;
                }
            } else if (newv <= half) {
                newv = n - 1;
            } else {
                newv--;
            }
            flag = 1;
        } else if (btn & 0x80002) {
            if (newv < half) {
                if (newv >= half - 1) {
                    newv = 0;
                } else {
                    newv++;
                }
            } else if (newv >= n - 1) {
                newv = half;
            } else {
                newv++;
            }
            flag = 0;
        }
    } else {
        if (btn & 0x40001) {
            if (newv <= 0) {
                newv = s->icon_num - 1;
            } else {
                newv--;
            }
            flag = 1;
        } else if (btn & 0x80002) {
            if (newv >= n - 1) {
                newv = 0;
            } else {
                newv++;
            }
            flag = 0;
        }
    }
    if (newv != cur) {
        lbaudio_PlayCursorSFX();
        CSS_airRide_RemoveIconRowSlot(player, s->icon[mi]);
        CSS_airRide_SetSelplyCursor1PosIcon(player, m, newv);
        CSS_airRide_ShowSelplyCursor5(player, m, newv);
        CSS_airRide_PushIconOrder(player, newv);
        CSS_airRide_AddIconRowSlot(player, newv, flag);
        s->icon[mi] = newv;
        s->ply_icon_ckind[mi] = s->icon_ckind[s->icon[mi]];
        updateImage(m, mi);
        mnOpenSelplyWin(m, player, s->icon_ckind[newv]);
        CSS_airRide_PushStateOrder(player, 1);
        return 1;
    }
    return 0;
}
