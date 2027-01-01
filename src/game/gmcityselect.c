#include "types.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/random.h"
#include "game/gmglobal.h"
#include "game/mnlib.h"
#include "game/gmclearchecker.h"
#include "game/lbnet.h"
#include "game/gmmain.h"
#include "game/gmlib.h"
#include "game/mnmenu.h"
#include "game/gmcityselect.h"
#include "game/lbaudio.h"

static inline GmCitySel* getSelSub(GmGlobal* g)
{
    return &g->city_sel;
}

/* Same pad check as CSS_airRide_UpdateUraBGM, inlined; its locals share one zero register. */
static inline void checkPads(void)
{
    GmCitySel* s = getSelSub(gmGetGlobalP());
    s32 j;
    u8 avail;
    u8 need;

    avail = 0;
    need = 0;
    for (j = 0; j < 20; j++) {
        if (HSD_PadCopyStatus[(u8) j].button & 0xC00) {
            avail |= 1 << j;
        }
    }
    for (j = 0; j < 4; j++) {
        if (s->slot_kind[j] == 0) {
            need |= 1 << j;
        }
    }
    if ((need & avail) == need) {
        gmSetAlwaysUraBGM(1);
    } else {
        gmSetAlwaysUraBGM(0);
    }
}

void CitySelect_StorePlayers(void) {
    GmCitySettings* pb;
    u8* a;
    GmGlobalEntryAC8* e;
    CharacterDesc* r;
    s32 j;
    GmCitySel* pa;
    GmGlobal* gp;
    u8* b;
    s32 i;
    s8 count;
    u8* f;

    gp = gmGetGlobalP();
    a = (u8*)&gmGetGlobalP()->city_sel;
    b = (u8*)&gmGetGlobalP()->city;
    e = gp->ply_desc;
    f = (u8*)gp->views;
    count = 0;
    i = 0;
    j = 0;

    do {
        pa = (GmCitySel*)(a + i);
        switch (pa->slot_kind[0]) {
        case 0:
            e->p_kind = 0;
            break;
        case 2:
            e->p_kind = 1;
            break;
        case 3:
            e->p_kind = 4;
            break;
        default:
            e->p_kind = 4;
            break;
        }
        if (((GmCitySel*)a)->screen == 0) {
            pa->ply_icon_ckind[0] = 0;
        } else {
            pa->ply_icon_ckind[0] = ((GmCitySel*)a)->icon_ckind[pa->icon[0]];
        }
        r = Character_GetDesc(pa->ply_icon_ckind[0]);
        pb = (GmCitySettings*)(b + i);
        e->rider_kind = r->rider_kind;
        pb->is_bike[0] = e->is_bike = r->is_bike;
        pb->machine_kind[0] = e->machine_kind = r->machine_kind;
        e->color = pa->color[0];
        e->ply = i;
        if (e->p_kind == 0) {
            e->handicap = pa->hmn_handicap[0];
            e->cpu_level = -1;
        } else {
            e->handicap = pa->cpu_handicap[0];
            e->cpu_level = pa->cpu_level[0];
        }
        if (e->p_kind == 0 || e->p_kind == 1) {
            count++;
        }
        if (e->p_kind == 0) {
            ((GmGlobalEntryBB8*)(f + j))->flag = 1;
        } else {
            ((GmGlobalEntryBB8*)(f + j))->flag = 0;
        }
        e++;
        j += 3;
        i++;
    } while (i < 4);
    gmAssignLinkViews();
    gmSetBgmOverride(1);
    if ((s32)((GmCitySel*)a)->screen != 1) {
        checkPads();
    }
    gmSetPlayerNum(count);
}

void CitySelect_UpdateSelplyHandiCtLevel(s8 port, s32 a, s32 b)
{
    GmCitySel* g = gmGetCitySel();
    s8 kind = g->pkind[port];
    s8 c0 = g->hmn_handicap[port];
    s8 c1 = g->cpu_handicap[port];

    if (g->screen == 1) {
        switch (kind) {
        case 0:
            if (a != 0) {
                CitySelect_RaiseSelplyHandiCtLevel(port, 0, c0);
            } else {
                CitySelect_SetSelplyHandiCtLevel(port, 0, c0);
            }
            if (b != 0) {
                CitySelect_CreateSelplyHnumCt(port, 0, c0 + 1);
            } else {
                CitySelect_DestroySelplyHnumCt(port, 0);
            }
            break;
        case 1:
        case 2:
            if (a != 0) {
                CitySelect_RaiseSelplyHandiCtLevel(port, 0, c1);
            } else {
                CitySelect_SetSelplyHandiCtLevel(port, 0, c1);
            }
            if (b != 0) {
                CitySelect_CreateSelplyHnumCt(port, 0, c1 + 1);
            } else {
                CitySelect_DestroySelplyHnumCt(port, 0);
            }
            break;
        case 3:
        case 4:
        case 5:
            CitySelect_HideSelplyHandiCt(port, 0);
            CitySelect_DestroySelplyHnumCt(port, 0);
            break;
        }
    } else {
        CitySelect_HideSelplyHandiCt(port, 0);
        CitySelect_DestroySelplyHnumCt(port, 0);
    }
}

void CitySelect_UpdateSelplyCursor3Ct(s8 idx, s8 bar) {
    GmCitySel* s = &gmGetGlobalP()->city_sel;
    s8 j = s->cursor[idx];
    if (bar == 0) {
        s8 k = s->slot_kind[j];
        if (k == 0) {
            if (s->hmn_handicap[j] <= 0) {
                CitySelect_HideSelplyCursor3CtPrev(idx);
            } else {
                CitySelect_ShowSelplyCursor3CtPrev(idx);
            }
            if (s->hmn_handicap[j] >= 8) {
                CitySelect_HideSelplyCursor3CtNext(idx);
            } else {
                CitySelect_ShowSelplyCursor3CtNext(idx);
            }
        } else if (k == 2) {
            if (s->cpu_handicap[j] <= 0) {
                CitySelect_HideSelplyCursor3CtPrev(idx);
            } else {
                CitySelect_ShowSelplyCursor3CtPrev(idx);
            }
            if (s->cpu_handicap[j] >= 8) {
                CitySelect_HideSelplyCursor3CtNext(idx);
            } else {
                CitySelect_ShowSelplyCursor3CtNext(idx);
            }
        }
    } else {
        if (s->cpu_level[j] <= 0) {
            CitySelect_HideSelplyCursor3CtPrev(idx);
        } else {
            CitySelect_ShowSelplyCursor3CtPrev(idx);
        }
        if (s->cpu_level[j] >= 8) {
            CitySelect_HideSelplyCursor3CtNext(idx);
        } else {
            CitySelect_ShowSelplyCursor3CtNext(idx);
        }
    }
}

static inline s8 avail1(s8 m) {
    switch (m) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7:
    case 8: case 9: case 10: case 11: case 12: case 13: case 14:
        return 1;
    case 15:
        return 0;
    case 16:
        return 0;
    case 17: case 18: case 19:
        return 0;
    default:
        return 0;
    }
}
static inline s8 avail2(s8 m) {
    s8 id;
    switch (m) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7:
    case 8: case 9: case 10: case 11: case 12: case 13: case 14:
    case 17:
        return 1;
    case 15:
        id = 0x1E;
        break;
    case 16:
        id = 0x22;
        break;
    case 18:
        id = 0x23;
        break;
    case 19:
        id = 0x24;
        break;
    }
    if ((s32)lbNetIsLinked()) {
        return gmIsCityRewardUnlocked(id);
    }
    return ClearChecker_CheckUnlocked(2, id);
}
static inline s8 isSpecial(s8 m) {
    if (m == 15 || m == 16 || m == 18 || m == 19) {
        return 1;
    }
    return 0;
}
static inline s8 balanced(s8 a, s8 b) {
    if (a == b || a == b + 1) {
        return 1;
    }
    return 0;
}
static inline void shl(s8* l, s8 n) {
    int k;
    for (k = 1; k < n; k++) {
        l[k - 1] = l[k];
    }
}
static inline void shr(s8* l, s8 n) {
    int k;
    for (k = n - 1; k >= 0; k--) {
        l[k + 1] = l[k];
    }
}
static inline GmCitySel* getSel(void) {
    return gmGetCitySel();
}

void CitySelect_CreateMachineIcons(void) {
    GmCitySel* g;
    s8 list[2][10];
    s8 save[4];
    s8* sv;
    s8 cnt[2];
    s8 total;
    s32 i;
    int j;
    s8 n;
    s8 b;
    s8 a;
    s8* end0;
    s8* end1;

    g = getSel();
    for (i = 0; i < 2; i++) { for (j = 0; j < 10; j++) { list[i][j] = -1; } cnt[i] = 0; }
    if (g->all_unlocked && DbLevel >= 3) {
        total = g->icon_num = 20;
        CitySelect_SetSelplyIposCtIconNum(total);
        n = 0;
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 10; j++) {
                g->icon_ckind[n] = Icon_GetCKind(i, j);
                CitySelect_CreateSelplySiconCt(g->icon_ckind[n], n);
                n++;
            }
        }
        return;
    }
    if (g->screen == 1) {
        for (i = 0, total = 0; i < 20; i++) {
            if (avail1(i)) {
                total++;
            }
        }
    } else if (g->screen == 2) {
        for (i = 0, total = 0; i < 20; i++) {
            if (avail2(i)) {
                total++;
            }
        }
    } else {
        return;
    }
    if (g->screen == 1) {
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 10; j++) {
                if (avail1(Icon_GetCKind(i, j))) {
                    list[i][cnt[i]] = Icon_GetCKind(i, j);
                    cnt[i]++;
                }
            }
        }
    } else {
        for (i = 0; i < 2; i++) {
            for (j = 0; j < 10; j++) {
                if (avail2(Icon_GetCKind(i, j))) {
                    list[i][cnt[i]] = Icon_GetCKind(i, j);
                    cnt[i]++;
                }
            }
        }
    }
    if (!balanced(cnt[0], cnt[1])) {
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
                shr(list[0], a);
                list[0][0] = list[1][0];
                shl(list[1], b);
                a++;
                b--;
                cnt[0]++;
                cnt[1]--;
                if (balanced(cnt[0], cnt[1]) == 1) break;
                list[0][a] = list[1][b - 1];
                a++;
                b--;
                cnt[0]++;
                cnt[1]--;
                if (balanced(cnt[0], cnt[1]) == 1) break;
            }
        } else {
            while (1) {
                shr(list[1], b);
                list[1][0] = list[0][0];
                shl(list[0], a);
                a--;
                b++;
                cnt[0]--;
                cnt[1]++;
                if (balanced(cnt[0], cnt[1]) == 1) break;
                list[1][b] = list[0][a - 1];
                a++;
                b--;
                cnt[0]++;
                cnt[1]--;
                if (balanced(cnt[0], cnt[1]) == 1) break;
            }
        }
        if (save[0] != -1) {
            shr(list[0], a);
            list[0][0] = save[0];
        }
        if (save[1] != -1) {
            end0[cnt[0]] = save[1];
        }
        if (save[2] != -1) {
            shr(list[1], b);
            list[1][0] = save[2];
        }
        if (save[3] != -1) {
            end1[cnt[1]] = save[3];
        }
    }
    g->icon_num = total;
    CitySelect_SetSelplyIposCtIconNum(total);
    n = 0;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < cnt[i]; j++) {
            g->icon_ckind[n] = list[i][j];
            n++;
        }
    }
    for (i = 0; i < g->icon_num; i++) {
        CitySelect_CreateSelplySiconCt(g->icon_ckind[i], i);
    }
}

static inline s8 isColorAvail(s8 color) {
    s8 id;
    if ((s32)gmGetGlobalP()->city_sel.all_unlocked == 1) {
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
    if ((s32)lbNetIsLinked()) {
        return gmIsCityRewardUnlocked(id);
    }
    return ClearChecker_CheckUnlocked(2, id);
}

static inline s8 findColorOwner(s32 player, s8 color) {
    GmGlobal* gm = gmGetGlobalP();
    s32 i;
    for (i = 0; i < 4; i++) {
        if (i != player && gm->city_sel.color[i] == color) {
            return i;
        }
    }
    return -1;
}

s8 CitySelect_ChangeColor(s8 player, s8 dir) {
    s8 k;
    GmCitySel* g;
    GmCitySel* g2;
    s8 c;
    s8 other;
    s8 delta;
    s8 color;
    s8 old;
    GmGlobal* gm;

    g = gmGetCitySel();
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
            c = g->color[other];
            k = g->pkind[other];
            gm = gmGetGlobalP();
            if ((s32)gm->city_sel.screen == 2 && !(gm->city_sel.mask & (1 << other)) && k == 4) {
                CitySelect_SetSelplyBoardCtKind(other, 5, gmGetColorAnimFrame(c));
            } else {
                CitySelect_SetSelplyBoardCtKind(other, k, gmGetColorAnimFrame(c));
            }
            c = g->color[other];
            g2 = &gmGetGlobalP()->city_sel;
            if (g2->pkind[other] == 4) {
                CitySelect_SetSelplyCursor0CtColor(other, 8);
                CitySelect_SetSelplyCursor6CtColor(other, 0x14);
                CitySelect_SetSelplyCursor1CtColor(other, 0x14);
                if (g2->screen != 0) {
                    CitySelect_SetSelplyCursor5CtColor(other, 8);
                }
            } else {
                CitySelect_SetSelplyCursor0CtColor(other, gmGetColorAnimFrame(c));
                CitySelect_SetSelplyCursor6CtColor(other, gmGetColorAnimFrame(c));
                CitySelect_SetSelplyCursor1CtColor(other, gmGetColorAnimFrame(c));
                if (g2->screen != 0) {
                    CitySelect_SetSelplyCursor5CtColor(other, gmGetColorAnimFrame(c));
                }
                CitySelect_SetSelplySicon2CtColor(other, gmGetColorAnimFrame(c));
            }
            break;
        }
    }
    g->color[player] = color;
    return 1;
}

void CitySelect_PushCursorOrder(s8 port)
{
    s8 order[4];
    s8 b[4];
    GmCitySel* s;
    s8 cnt;
    s8 maxi;
    s8 maxv;
    s8 gap;
    s8 v;
    s8 team;
    s32 i;
    s32 j;
    s32 k;

    s = gmGetCitySel();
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
    CitySelect_GXLinkSelplyCursor6CtBefore(port, maxi);
    for (k = 1, j = 0; k < 4; k++) {
        if (b[j] == -1) {
            j++;
        } else if (b[k] != -1) {
            CitySelect_GXLinkSelplyCursor0CtAfter(b[k], b[j]);
            j = k;
        }
    }
    CitySelect_SetSelplyBoardCtCursors(team, b, cnt);
}

void CitySelect_RestoreCursorOrder(void) {
    s8 order[4];
    s8 sorted[4];
    GmCitySel* g;
    s8 count;
    s32 n;
    s8 t;
    s32 i;
    s8 gap;
    s32 k;
    s32 j;

    g = gmGetCitySel();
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
                    CitySelect_GXLinkSelplyCursor0CtAfter(sorted[k], sorted[j]);
                    CitySelect_GXLinkSelplyCursor6CtAfter(sorted[k], sorted[j]);
                    j = k;
                }
            }
            CitySelect_SetSelplyBoardCtCursors(t, sorted, (s8)n);
        }
    }
}

void CitySelect_PushStateOrder(s8 player, s8 team) {
    s8 order[4];
    GmCitySel* g;
    s8 max;
    s8 maxi;
    s8 count;
    s8 gap;
    s32 i;

    g = &gmGetGlobalP()->city_sel;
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
    CitySelect_GXLinkSelplyCursor1CtBefore(player, maxi);
}

void CitySelect_RestoreStateOrder(s8 state)
{
    s8 order[4];
    s8 b[4];
    GmGlobal* g;
    GmCitySel* s;
    s8 n;
    s32 i;
    s32 j;
    s32 k;

    g = gmGetGlobalP();
    s = &g->city_sel;
    for (i = 0; i < 4; i++) {
        order[i] = -1;
        b[i] = -1;
    }
    n = 0;
    for (i = 0; i < 4; i++) {
        if ((s->mask & (1 << i)) && s->cursor_state[i] == state) {
            n++;
            order[s->state_order[i]] = i;
        }
    }
    if (n > 1) {
        for (i = 0; i <= (s8)(n - 1); i++) {
            if (order[i] != -1) {
                b[(s8)(n - 1) - i] = order[i];
            }
        }
        for (k = 1, j = 0; k < 4; k++) {
            if (b[j] == -1) {
                j++;
            } else if (b[k] != -1) {
                CitySelect_GXLinkSelplyCursor1CtAfter(b[k], b[j]);
                j = k;
            }
        }
    }
}

void CitySelect_InitStateOrder(s8 state)
{
    s8 order[4];
    s8 b[4];
    GmCitySel* s;
    s8 n;
    s32 i;
    s32 j;
    s32 k;

    s = gmGetCitySel();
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
            CitySelect_GXLinkSelplyCursor1CtAfter(b[k], b[j]);
            j = k;
        }
    }
}

void CitySelect_PushIconOrder(s8 port, s8 icon)
{
    s8 order[4];
    s8 b[4];
    GmCitySel* s;
    s8 cnt;
    s8 maxi;
    s8 maxv;
    s8 gap;
    s8 v;
    s32 i;
    s32 j;
    s32 k;

    s = gmGetCitySel();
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
            CitySelect_GXLinkSelplyCursor5CtAfter(b[k], b[j]);
            j = k;
        }
    }
    CitySelect_SetSelplySiconCtSlots(icon, b, cnt);
}

void CitySelect_InitIconOrder(void)
{
    s8 order[4];
    s8 b[4];
    GmCitySel* s;
    s8* p;
    s8 n;
    s8 gap;
    s8 t;
    s32 i;
    s32 j;
    s32 k;

    s = gmGetCitySel();
    for (t = 0; t < s->icon_num; t++) {
        for (i = 0; i < 4; i++) {
            order[i] = -1;
            b[i] = -1;
        }
        p = order;
        n = 0;
        for (i = 3; i >= 0; i--) {
            if ((s->mask & (1 << i)) && s->cursor_state[i] == 1 &&
                s->icon[s->cursor[i]] == t)
            {
                *p++ = i;
                n++;
            }
        }
        if (n > 1) {
            gap = 0;
            for (i = 0; i < 4; i++) {
                if (order[i] == -1) {
                    gap++;
                } else if (gap != 0) {
                    order[i - gap] = order[i];
                    order[i] = -1;
                }
            }
            for (i = 0; i <= (s8)(n - 1); i++) {
                if (order[i] != -1) {
                    s->icon_order[order[i]] = i;
                    b[(s8)(n - 1) - i] = order[i];
                }
            }
            for (k = 1, j = 0; k < 4; k++) {
                if (b[j] == -1) {
                    j++;
                } else if (b[k] != -1) {
                    CitySelect_GXLinkSelplyCursor5CtAfter(b[k], b[j]);
                    j = k;
                }
            }
            CitySelect_SetSelplySiconCtSlots(t, b, n - 1);
        }
    }
}

void CitySelect_AddIconRowSlot(s8 port, s8 icon, s8 mode)
{
    s8 order[4];
    GmCitySel* s;
    s32 cnt;
    s32 i;
    s32 k;
    s32 pos;

    s = gmGetCitySel();
    for (i = 0; i < 4; i++) {
        order[i] = -1;
    }
    cnt = 0;
    for (i = 0; i < 4; i++) {
        if (i != port && (s->mask & (1 << i)) && s->cursor_state[i] == 1 &&
            s->icon[s->cursor[i]] == icon)
        {
            cnt++;
            order[s->icon_row_slot[i]] = i;
        }
    }
    if (cnt >= 4) {
        return;
    }
    if (cnt == 0) {
        s->icon_row_slot[port] = 0;
        return;
    }
    switch (mode) {
    case 0:
        for (k = 3; k > 0; k--) {
            order[k] = order[k - 1];
        }
        order[0] = port;
        break;
    case 2:
        cnt = 3;
        pos = (cnt != 0) + 1;
        for (k = 3; k > (s8)pos; k--) {
            order[k] = order[k - 1];
        }
        order[(s8)pos] = port;
        break;
    case 1:
        order[cnt] = port;
        break;
    }
    cnt++;
    for (i = 0; i < cnt; i++) {
        if (order[i] != -1) {
            s->icon_row_slot[order[i]] = i;
            fn_CitySelect_ShiftSelplyCursor1Ct(order[i], s->cursor[order[i]], cnt, i);
        }
    }
}

void CitySelect_RemoveIconRowSlot(s8 port, s8 icon)
{
    s8 order[4];
    GmCitySel* s;
    s32 cnt;
    s32 i;
    s32 gap;

    s = gmGetCitySel();
    for (i = 0; i < 4; i++) {
        order[i] = -1;
    }
    cnt = 0;
    for (i = 0; i < 4; i++) {
        if (i != port && (s->mask & (1 << i)) && s->cursor_state[i] == 1 &&
            s->icon[s->cursor[i]] == icon)
        {
            cnt++;
            order[s->icon_row_slot[i]] = i;
        }
    }
    if (cnt > 0) {
        gap = 0;
        for (i = 0; i < 4; i++) {
            if (order[i] == -1) {
                gap++;
            } else if (gap != 0) {
                order[i - gap] = order[i];
                order[i] = -1;
            }
        }
        for (i = 0; i < cnt; i++) {
            if (order[i] != -1) {
                s->icon_row_slot[order[i]] = i;
                fn_CitySelect_ShiftSelplyCursor1Ct(order[i], s->cursor[order[i]], cnt, i);
            }
        }
    }
}

void CitySelect_InitIconRowSlots(void)
{
    s8 order[4];
    GmCitySel* s;
    s32 i;
    s8 t;
    s32 cnt;

    s = gmGetCitySel();
    for (i = 0; i < 4; i++) {
        s->icon_row_slot[i] = 0;
    }
    for (t = 0; t < s->icon_num; t++) {
        for (i = 0; i < 4; i++) {
            order[i] = -1;
        }
        cnt = 0;
        for (i = 0; i < 4; i++) {
            if ((s->mask & (1 << i)) && s->cursor_state[i] == 1 &&
                s->icon[s->cursor[i]] == t)
            {
                order[cnt] = i;
                cnt++;
            }
        }
        if (cnt >= 1) {
            for (i = 0; i < cnt; i++) {
                if (order[i] != -1) {
                    s->icon_row_slot[order[i]] = i;
                    fn_CitySelect_ShiftSelplyCursor1Ct(order[i], s->cursor[order[i]], cnt, i);
                }
            }
        }
    }
}

static inline void setKind(s8 port)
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

static inline void setState(s8 port, s32 state)
{
    GmCitySel* s = &gmGetGlobalP()->city_sel;
    s32 j;
    if (s->pkind[port] != state) {
        s->pkind[port] = state;
        for (j = 0; j < 4; j++) {
            if (s->cursor[j] == port) {
                CitySelect_SetSelplyCursor0CtKind(j, state);
                CitySelect_SetSelplyCursor6CtPos(j, port, 0);
            }
        }
        {
            s8 c = s->color[port];
            gmGetGlobalP();
            CitySelect_SetSelplyBoardCtKind(port, state, gmGetColorAnimFrame(c));
        }
        CitySelect_UpdateSelplyHandiCtLevel(port, 0, 0);
        setKind(port);
        CitySelect_UpdatePlayerIcon(port);
    }
}

void CitySelect_AddCpuPlayers(s8 port)
{
    GmCitySel* s;
    s32 i;

    s = gmGetCitySel();
    for (i = 0; i < 4; i++) {
        if (i != port && s->slot_kind[i] != 3) {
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
            setState(i, 2);
            if (s->mask & (1 << i)) {
                CitySelect_CreateSelplyAbtnCt(i, s->pkind[i]);
            }
            s->ready[i] = 2;
        }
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

static inline void setStateRemove(s8 port, s32 state)
{
    GmCitySel* s = &gmGetGlobalP()->city_sel;
    s32 j;
    if (s->pkind[port] != state) {
        s->pkind[port] = state;
        for (j = 0; j < 4; j++) {
            if (s->cursor[j] == port) {
                CitySelect_SetSelplyCursor0CtKind(j, state);
                CitySelect_SetSelplyCursor6CtPos(j, port, 1);
            }
        }
        {
            s8 color = s->color[port];
            GmGlobal* g = gmGetGlobalP();
            if (g->city_sel.screen == 2 && !(g->city_sel.mask & (1 << port)) && state == 4) {
                CitySelect_SetSelplyBoardCtKind(port, 5, gmGetColorAnimFrame(color));
            } else {
                CitySelect_SetSelplyBoardCtKind(port, state, gmGetColorAnimFrame(color));
            }
        }
        CitySelect_UpdateSelplyHandiCtLevel(port, 0, 0);
        setKind(port);
        CitySelect_UpdatePlayerIcon(port);
    }
}

void CitySelect_RemoveCpuPlayers(s8 port)
{
    GmCitySel* s;
    s32 i;

    s = gmGetCitySel();
    if (countHumans() != 0) {
        return;
    }
    for (i = 0; i < 4; i++) {
        if (s->slot_kind[i] == 2) {
            s->slot_kind[i] = 3;
            setStateRemove(i, 4);
            if (s->mask & (1 << i)) {
                CitySelect_CreateSelplyAbtnCt(i, s->pkind[i]);
            }
            CitySelect_DestroySelplyEntryCt(i);
            s->ready[i] = 0;
        }
    }
    s->cpu_edited = 0;
}

static inline void updateImage(s8 m, s32 i)
{
    GmCitySel* g = &gmGetGlobalP()->city_sel;
    s8 v = g->pkind[i];
    if (g->screen == 0) {
        CitySelect_HideSelplySicon2Ct(m);
    } else if (v == 0 || v == 1 || v == 2) {
        CitySelect_SetSelplySicon2CtKind(m, g->icon_ckind[g->icon[i]], gmGetColorAnimFrame(g->color[i]));
    } else {
        CitySelect_HideSelplySicon2Ct(m);
    }
}

s8 CitySelect_MoveMachineCursor(s8 player)
{
    GmCitySel* s;
    s32 n;
    s32 mi;
    s8 m;
    s8 newv;
    s8 cur;
    s32 half;
    s8 flag;
    u32 btn;

    s = gmGetCitySel();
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
        CitySelect_RemoveIconRowSlot(player, s->icon[mi]);
        CitySelect_SetSelplyCursor1CtPosIcon(player, m, newv);
        CitySelect_ShowSelplyCursor5Ct(player, m, newv);
        CitySelect_PushIconOrder(player, newv);
        CitySelect_AddIconRowSlot(player, newv, flag);
        s->icon[mi] = newv;
        s->ply_icon_ckind[mi] = s->icon_ckind[s->icon[mi]];
        updateImage(m, mi);
        mnOpenSelplyWinCt(m, player, s->icon_ckind[newv]);
        CitySelect_PushStateOrder(player, 1);
        return 1;
    }
    return 0;
}
