#include "types.h"
#include "msl/string.h"
#include "sysdolphin/baselib/controller.h"
#include "game/gmglobal.h"
#include "game/lbaudio.h"
#include "game/lbnet.h"
#include "game/mnlib.h"
#include "game/gmclearchecker.h"
#include "game/gmlib.h"
#include "game/gmmain.h"
#include "game/machine.h"
#include "game/gmscene.h"

GmStadiumSel* gmGetStadiumSel(void) {
    return &gmGetGlobalP()->stadium_sel;
}

static inline void drawList(s8 sel, s8 scroll) {
    GmStadiumSel* q = gmGetStadiumSel();
    s32 mask = 0;
    s32 n = q->count - 8;
    f32 f;
    s8 a[8];
    s8 b[8];
    s32 i;
    s8 off;

    if (n <= 0) {
        f = 0.0f;
    } else {
        f = (f32)(s8)(sel - scroll) / (f32)n;
    }
    off = sel - scroll;
    for (i = 0; i < 8; i++) {
        if (q->entries[off + i].kind != -1) {
            a[i] = q->entries[off + i].kind + 1;
            b[i] = q->entries[off + i].kind;
            if (q->entries[off + i].is_new == 1) {
                mask |= 1 << i;
            }
        } else {
            a[i] = -1;
            b[i] = -1;
        }
    }
    StadiumSelect_SetSelstadiumRows(a, b, mask, f);
}

static inline void showRecord(GmStadiumSel* p) {
    s8 id = p->cur;
    GmStadiumRecord* m = &gmGetGlobalP()->clearchecker.stadium_records[id];
    if (m->valid == -1) {
        StadiumSelect_InitSelstadiumRecordIcons(-1, -1, 0);
        StadiumSelect_CreateSelstadiumRecordText(gmGetStadiumResultKind(p->cur), 0.0f, -1, 0);
    } else {
        s8 icon;
        if (m->valid == 0) {
            icon = Machine_GetCKind(m->is_bike, m->machine_kind);
        } else {
            icon = -1;
        }
        StadiumSelect_SetSelstadiumRecordIcons(icon, m->valid, gmGetColorAnimFrame(m->color));
        StadiumSelect_CreateSelstadiumRecordText(gmGetStadiumResultKind(p->cur), m->value.f, m->value.i, m->value.i);
    }
}

static inline void selectEntry(s8 sel, s8 scroll) {
    GmStadiumSel* p = gmGetStadiumSel();

    drawList(sel, scroll);
    p->cur = p->entries[sel].kind;
    StadiumSelect_SetSelstadiumWindowKind(p->cur);
    showRecord(p);
}

void StadiumSelect_Think(void)
{
    GmGlobal* gm;
    GmGlobal* g;
    u64 held;
    u64 pressed;

    gm = gmGetGlobalP();
    g = gmGetGlobalP();

    if (g->stadium_sel.loading_leave == 1) {
        if (gmIsBeforeMinorFrame(30) == 1) {
            return;
        }
    } else if (gmIsBeforeMinorFrame(10) == 1) {
        return;
    }
    if (gmGetMinorExitTimer() != 0xFFFFFFFF) {
        if (gmTickMinorExitTimer() == 1) {
            gmStoreDirection(0x100);
            gmExitMinor();
        }
        return;
    }
    held = Pad_GetDown(20);
    Pad_GetRepeat(20);
    pressed = Pad_GetRapidHeld(20);
    if (held & 0x200) {
        lbaudio_PlayCancelSFX();
        gmStoreDirectionPort(0);
        gmStoreDirection(0x200);
        gmExitMinor();
        return;
    }
    if (g->stadium_sel.count <= 0) {
        return;
    }
    if (held & 0x1160) {
        lbaudio_PlayKetteiSFX();
        gmStoreDirectionPort(0);
        MnLoading_CreateLeaveAnim(5, -1, 0);
        gmSetMinorExitTimer(4);
        gm->stadium.kind = StadiumSelect_GetStadiumKind(g->stadium_sel.cur);
    }
    if ((s32)(u8)g->stadium_sel.count == 1) {
        return;
    }
    if (g->stadium_sel.wrap != 0) {
        if (++g->stadium_sel.wrap_timer < 8) {
            return;
        }
        if ((s32)(u8)g->stadium_sel.wrap == 1) {
            g->stadium_sel.sel = g->stadium_sel.count - 1;
            if (g->stadium_sel.count < 8) {
                g->stadium_sel.scroll = g->stadium_sel.count - 1;
            } else {
                g->stadium_sel.scroll = 7;
            }
        } else {
            g->stadium_sel.sel = 0;
            g->stadium_sel.scroll = 0;
        }
        StadiumSelect_SetSelstadiumCursorRow(g->stadium_sel.scroll);
        selectEntry(g->stadium_sel.sel, g->stadium_sel.scroll);
        g->stadium_sel.wrap = 0;
        lbaudio_PlayCursorSFX();
        return;
    }
    if (pressed & 0x10008) {
        if (g->stadium_sel.sel > 0) {
            lbaudio_PlayCursorSFX();
            g->stadium_sel.sel--;
            if (g->stadium_sel.scroll > 0) {
                g->stadium_sel.scroll--;
                StadiumSelect_SetSelstadiumCursorRow(g->stadium_sel.scroll);
            }
            selectEntry(g->stadium_sel.sel, g->stadium_sel.scroll);
        } else {
            g->stadium_sel.wrap_timer = 0;
            g->stadium_sel.wrap = 1;
        }
    }
    if (pressed & 0x20004) {
        if (g->stadium_sel.sel < g->stadium_sel.count - 1) {
            lbaudio_PlayCursorSFX();
            g->stadium_sel.sel++;
            if (g->stadium_sel.scroll < 7) {
                g->stadium_sel.scroll++;
                StadiumSelect_SetSelstadiumCursorRow(g->stadium_sel.scroll);
            }
            selectEntry(g->stadium_sel.sel, g->stadium_sel.scroll);
        } else {
            g->stadium_sel.wrap_timer = 0;
            g->stadium_sel.wrap = 2;
        }
    }
}

void StadiumSelect_InitSelectData(void) {
    GmStadiumSel* p = gmGetStadiumSel();
    memset(p, 0, sizeof(GmStadiumSel));
    p->wrap_timer = 0;
    p->wrap = 0;
    p->scroll = 0;
    p->sel = 0;
    p->loading_leave = 0;
    p->cur = 0;
}

void StadiumSelect_SetLoadingLeave(void) {
    GmGlobal* g = gmGetGlobalP();
    g->stadium_sel.loading_leave = 1;
}

void StadiumSelect_ClearLoadingLeave(void) {
    GmGlobal* g = gmGetGlobalP();
    g->stadium_sel.loading_leave = 0;
}

static inline GmStadiumSel *getStadiumSel(GmGlobal *gm)
{
  return &gm->stadium_sel;
}
s8 var_StadiumSelect_UnlockRewards[] = {
    -1, -1, -1, 37, -1, -1, -1, -1, 38, -1, -1, 39, 40, 41, -1, -1, -1, -1, -1, -1, -1, -1, 42, -1,
};
static void StadiumSelect_BuildList(void)
{
  GmStadiumSel *work;
  GmStadiumSelEntry *ptr;
  s32 count;
  s32 offset;
  s32 i;
  work = getStadiumSel(gmGetGlobalP());
  count = 0;
  offset = 0;
  if ((DbLevel >= 3) && ((HSD_PadCopyStatus[0].button & 0x28) == 0x28))
  {
    for (i = 0; i < 0x18; i++)
    {
      if (gmIsStadiumOpen(i) == 0)
      {
        gmSetStadiumOpen(i, 1);
        gmSetStadiumNew(i, 1);
      }
    }

  }
  for (i = 0; i < 24; i += 8)
  {
    work->entries[i + 0].kind = -1; work->entries[i + 0].is_new = 0; work->entries[i + 0].var_listed = 0;
    work->entries[i + 1].kind = -1; work->entries[i + 1].is_new = 0; work->entries[i + 1].var_listed = 0;
    work->entries[i + 2].kind = -1; work->entries[i + 2].is_new = 0; work->entries[i + 2].var_listed = 0;
    work->entries[i + 3].kind = -1; work->entries[i + 3].is_new = 0; work->entries[i + 3].var_listed = 0;
    work->entries[i + 4].kind = -1; work->entries[i + 4].is_new = 0; work->entries[i + 4].var_listed = 0;
    work->entries[i + 5].kind = -1; work->entries[i + 5].is_new = 0; work->entries[i + 5].var_listed = 0;
    work->entries[i + 6].kind = -1; work->entries[i + 6].is_new = 0; work->entries[i + 6].var_listed = 0;
    work->entries[i + 7].kind = -1; work->entries[i + 7].is_new = 0; work->entries[i + 7].var_listed = 0;
  }

  for (i = 0; i < 0x18; i++)
  {
    if (gmIsStadiumOpen(i) != 0)
    {
      if (i == work->cur)
      {
        work->sel = count;
      }
      ptr = (GmStadiumSelEntry *) ((u8 *) work->entries + offset);
      ptr->kind = i;
      ptr->var_listed = 1;
      if (gmIsStadiumNew(i) != 0)
      {
        ptr->is_new = 1;
      }
      count++;
      offset += sizeof(GmStadiumSelEntry);
    }
    else
      if (var_StadiumSelect_UnlockRewards[i] != -1)
    {
      if (((lbNetIsLinked() != 0) && (gmIsCityRewardUnlocked(var_StadiumSelect_UnlockRewards[i]) != 0)) || ((lbNetIsLinked() == 0) && (ClearChecker_CheckUnlocked(2, var_StadiumSelect_UnlockRewards[i]) != 0)))
      {
        ptr = (GmStadiumSelEntry *) ((u8 *) work->entries + offset);
        ptr->kind = i;
        ptr->var_listed = 1;
        ptr->is_new = 1;
        gmSetStadiumOpen(i, 1);
        gmSetStadiumNew(i, 1);
        count++;
        offset += sizeof(GmStadiumSelEntry);
      }
    }
  }

  work->count = count;
}

static inline void drawList2(s8 off) {
    GmStadiumSel* q = gmGetStadiumSel();
    s32 mask = 0;
    s32 n = q->count - 8;
    f32 f;
    s8 a[8];
    s8 b[8];
    s32 i;

    if (n <= 0) {
        f = 0.0f;
    } else {
        f = (f32)off / (f32)n;
    }
    for (i = 0; i < 8; i++) {
        if (q->entries[off + i].kind != -1) {
            a[i] = q->entries[off + i].kind + 1;
            b[i] = q->entries[off + i].kind;
            if (q->entries[off + i].is_new == 1) {
                mask |= 1 << i;
            }
        } else {
            a[i] = -1;
            b[i] = -1;
        }
    }
    StadiumSelect_InitSelstadiumRows(a, b, mask, f);
}

static inline void initRecord(GmStadiumSel* p) {
    GmStadiumRecord* m;
    s8 id = p->cur;
    m = &gmGetGlobalP()->clearchecker.stadium_records[id];
    if (m->valid == -1) {
        StadiumSelect_InitSelstadiumRecordIcons(-1, -1, 0);
        StadiumSelect_CreateSelstadiumRecordText(gmGetStadiumResultKind(p->cur), 0.0f, -1, 0);
    } else {
        s8 icon;
        if (m->valid == 0) {
            icon = Machine_GetCKind(m->is_bike, m->machine_kind);
        } else {
            icon = -1;
        }
        StadiumSelect_InitSelstadiumRecordIcons(icon, m->valid, gmGetColorAnimFrame(m->color));
        StadiumSelect_CreateSelstadiumRecordText(gmGetStadiumResultKind(p->cur), m->value.f, m->value.i, m->value.i);
    }
}

void StadiumSelect_MinorLoad(void)
{
    GmStadiumSel* p = gmGetStadiumSel();

    p->sel = 0;
    mnInitSelstadium();
    mnCreateSelstadium();
    mnInitSelstadiumSis();
    StadiumSelect_BuildList();
    if (p->count == 0) {
        StadiumSelect_HideSelstadium();
    } else {
        if (p->count <= 8) {
            p->scroll = p->sel;
        } else {
            if (p->sel < 8 && p->scroll > p->sel) {
                p->scroll = p->sel;
            }
            if (p->sel >= p->count - 8) {
                if (p->scroll < 8 - (p->count - p->sel)) {
                    p->scroll = 8 - (p->count - p->sel);
                }
            }
        }
        p->cur = p->entries[p->sel].kind;
        initRecord(p);
        fn_StadiumSelect_InitSelstadiumCursorRow(p->scroll);
        drawList2(p->sel - p->scroll);
        StadiumSelect_InitSelstadiumWindowKind(p->cur);
    }
    p->wrap_timer = 0;
    p->wrap = 0;
    if ((s32)(u8)p->loading_leave == 1) {
        MnLoading_CreateLeaveAnim(6, -1, 2);
    }
    MainMenu_PlayBGM();
}

void StadiumSelect_MinorExit(void) {
    gmGetGlobalP();
    mnExitSelstadium();
}

void StadiumSelect_MinorThink(void) {
    StadiumSelect_Think();
}
