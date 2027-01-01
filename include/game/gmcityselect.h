#ifndef _GAME_GMCITYSELECT_H_
#define _GAME_GMCITYSELECT_H_

/*
 * the player-panel steps of the City Trial select screens; the same bodies stood in up to nine of its units.
 */

#include "types.h"
#include "game/gmglobal.h"
#include "game/gmlib.h"
#include "sysdolphin/baselib/controller.h"
#include "game/lbaudio.h"
#include "game/mnlib.h"
#include "game/mnmenu.h"

static inline void CitySelect_SetBoardKind(s8 port, s8 kind, s8 color)
{
    GmGlobal* g = gmGetGlobalP();
    if ((s32)g->city_sel.screen == 2 && !(g->city_sel.mask & (1 << port)) && kind == 4) {
        CitySelect_SetSelplyBoardCtKind(port, 5, gmGetColorAnimFrame(color));
    } else {
        CitySelect_SetSelplyBoardCtKind(port, kind, gmGetColorAnimFrame(color));
    }
}

static inline void CitySelect_SetCursorColor(s8 port, s8 color)
{
    GmCitySel* s = gmGetCitySel();
    if (s->pkind[port] == 4) {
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

static inline void CitySelect_UpdateHandicap(s8 port)
{
    GmCitySel* s = gmGetCitySel();
    s8 kind = s->pkind[port];
    s8 v = s->cpu_level[port];
    if (kind == 1 || kind == 2) {
        CitySelect_SetSelplyHandiCtLevel(port, 1, v);
        CitySelect_DestroySelplyHnumCt(port, 1);
    } else {
        CitySelect_HideSelplyHandiCt(port, 1);
        CitySelect_DestroySelplyHnumCt(port, 1);
    }
}

static inline void CitySelect_UpdatePlayerIcon(s8 port)
{
    GmCitySel* s = gmGetCitySel();
    s8 kind = s->pkind[port];
    if (s->screen == 0) {
        CitySelect_HideSelplySicon2Ct(port);
    } else if (kind == 0 || kind == 1 || kind == 2) {
        CitySelect_SetSelplySicon2CtKind(port, s->icon_ckind[s->icon[port]], gmGetColorAnimFrame(s->color[port]));
    } else {
        CitySelect_HideSelplySicon2Ct(port);
    }
}

static inline s8 CitySelect_HandleColorInput(s32 port)
{
    GmCitySel* s = gmGetCitySel();
    s8 cur = s->cursor[port];
    u32 btn = HSD_PadCopyStatus[(u8)port].trigger;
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
                CitySelect_SetBoardKind(cur, s->pkind[cur], s->color[cur]);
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

static inline void fn_CitySelect_FinishCursor(s8 j)
{
    GmGlobal* g = gmGetGlobalP();
    if (g->city_sel.cursor_state[j] != 3) {
        fn_CitySelect_StartSelplyCursor6Ct(j);
        CitySelect_PushCursorOrder(j);
        g->city_sel.cursor_state[j] = 3;
    }
}

#endif
