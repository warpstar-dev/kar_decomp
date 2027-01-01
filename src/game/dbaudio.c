#include "types.h"
#include "game/lbaudio.h"
#include "game/dbposition.h"
#include "game/lbdebug.h"
#include "game/dbtext.h"
#include "game/lbnet.h"
#include "dolphin/os/OSInterrupt.h"
#include "game/axdriver.h"
#include "sysdolphin/baselib/synth.h"
#include "dolphin/gxcolor.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/state.h"
#include "sysdolphin/baselib/spline.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/lbspline.h"
#include "sysdolphin/baselib/gobj.h"
LbAudioDebug lbAudioDebug;

void dbAudioInit(void) {
    LbAudioDebug* s = &lbAudioDebug;
    s->page = 0;
    s->cursor = 0;
    s->frame = 0;
    s->bgm = 1;
    s->fgm = 1;
    s->x8 = 1;
    s->active = 0;
    s->win = 0;
    s->x10 = 0;
    s->gobj = 0;
    dbAudioCreateWindow();
}

void dbAudioInput(s32 port) {
    s32 trig;
    s32 rep;
    s32 held;
    s32 go;
    s32 go2;
    LbAudioDebug* d;

    if (dbIsModeAudio() != 0) {
        trig = db_ButtonsPressed(port);
        rep = db_ButtonsRepeat(port);
        held = db_ButtonsDown(port);
        d = &lbAudioDebug;
        if (d->active == 0) {
            d->active = 1;
            if (d->win != NULL) {
                d->win->flags &= ~0x40;
                d->win->flags &= ~0x80;
            }
        }
        if (held & 0x200) {
            d = &lbAudioDebug;
            if (d->holdTimer++ == 100) {
                d->holdTimer = 0;
                if (++d->page == 3) {
                    d->page = 0;
                }
                lbAudioDebug.scroll = 0;
                lbAudioDebug.row = 0;
                dbAudioCreateGObj();
            }
        }
        if (held & 0x40) {
            d = &lbAudioDebug;
            switch (d->page) {
            case 0:
                go = 0;
                if (rep & 4) {
                    d->cursor++;
                } else if (rep & 8) {
                    if (--d->cursor < 0) {
                        d->cursor = 0;
                    }
                } else if (trig & 0x100) {
                    go = 1;
                }
                if (go != 0) {
                    d = &lbAudioDebug;
                    switch (d->cursor) {
                    case 0:
                        d->bgm = !d->bgm;
                        lbaudio_SetBGMOn(d->bgm);
                        break;
                    case 1:
                        d->fgm = !d->fgm;
                        lbaudio_SetFGMOn(d->fgm);
                        break;
                    }
                }
                break;
            case 1:
                go2 = 0;
                if (rep & 8) {
                    if (--d->row < 0) {
                        d->row = 0;
                        if (--d->scroll < 0) {
                            d->scroll = 0;
                        }
                    }
                } else if (rep & 1) {
                    d->scroll -= 11;
                    if (d->scroll < 0) {
                        d->scroll = 0;
                    }
                } else if (rep & 4) {
                    d->row++;
                    if (d->row + d->scroll >= 0x200) {
                        d->row--;
                    }
                    if (d->row == 11) {
                        d->row--;
                        d->scroll++;
                    }
                } else if (rep & 2) {
                    d->scroll += 11;
                    if (d->scroll + 10 >= 0x200) {
                        d->scroll = 0x1F5;
                    }
                } else if (trig & 0x100) {
                    go2 = 1;
                }
                if (go2 != 0) {
                    s32 i = lbAudioDebug.row + lbAudioDebug.scroll;
                    lbAudioGlobal.groups[i].muted = !lbAudioGlobal.groups[i].muted;
                }
                break;
            case 2:
                break;
            }
        }
    } else {
        d = &lbAudioDebug;
        if (d->active != 0) {
            d->active = 0;
            if (d->win != NULL) {
                d->win->flags |= 0x40;
                d->win->flags |= 0x80;
            }
        }
    }
}

void dbAudioPrint(DbgWin* menu) {
    s32 a, b, c, d, e;
    s32 i;
    s32 idx;
    LbAudioGroup* en;
    LbAudioDebug* g;
    s32 n;
    s32 lvl;
    HSD_SM* v;

    lbAudioDebug.frame++;
    lbaudio_GetTrackStates(&a, &b, &c, &d, &e);
    dbEraseAllText(menu);
    dbSetCursor(menu, 0, 0);
    {
        dbPutString(menu, "audio  track f%d s%d m%d o%d r%d   voice v%2d p%2d  peak %d %d %d", a, c, b, d, e, axdriver_GetSoftwareVoiceCount(), axdriver_GetHardwareVoiceCount(),
                       lbAudioGlobal.play_stats[1], lbAudioGlobal.play_stats[2], lbAudioGlobal.play_stats[4]);
    }
    switch (lbAudioDebug.page) {
    case 0:
        dbSetCursor(menu, 0, 1);
        g = &lbAudioDebug;
        if (g->cursor != 0 || !(lbAudioDebug.frame & 0x20)) {
            dbPutString(menu, "%sbgm", lbAudioDebug.bgm != 0 ? "o" : "x");
        }
        dbSetCursor(menu, 0, 2);
        if (g->cursor != 1 || !(lbAudioDebug.frame & 0x20)) {
            dbPutString(menu, "%sfgm", lbAudioDebug.fgm != 0 ? "o" : "x");
        }
        break;
    case 1:
        dbSetCursor(menu, 0, 1);
        dbPutString(menu, "no  owner   sw flg ig sg v s d range  dist vol pan spa pitch pr mix");
        g = &lbAudioDebug;
        for (i = 0; i < 10; i++) {
            idx = g->scroll + i;
            en = &lbAudioGlobal.groups[idx];
            dbSetCursor(menu, 0, i + 2);
            if (g->row == i && (lbAudioDebug.frame & 0x10)) {
                continue;
            }
            dbPutString(menu, "%3d ", idx);
            switch (en->kind) {
            case LbAudioGroupKind_None:
                dbPutString(menu, "   -    ");
                continue;
            case LbAudioGroupKind_Player:
                if (en->instance != 5) {
                    dbPutString(menu, "pl%-5d ", en->instance);
                } else {
                    dbPutString(menu, "pl-     ");
                }
                break;
            case LbAudioGroupKind_Enemy:
                dbPutString(menu, "en%-5d ", en->instance);
                break;
            case LbAudioGroupKind_Item:
                dbPutString(menu, "it%-5d ", en->instance);
                break;
            case LbAudioGroupKind_Weapon:
                dbPutString(menu, "wp%-5d ", en->instance);
                break;
            case LbAudioGroupKind_Map:
                dbPutString(menu, "mp%-5d ", en->instance);
                break;
            case LbAudioGroupKind_Other:
                dbPutString(menu, "ot%-5d ", en->instance);
                break;
            case LbAudioGroupKind_Default:
                dbPutString(menu, "default ", en->instance);
                break;
            default:
                dbPutString(menu, "unknown ");
                break;
            }
            if (en->muted) {
                dbPutString(menu, " x ");
            } else {
                dbPutString(menu, " o ");
            }
            if (en->init) {
                dbPutString(menu, "i");
            } else {
                dbPutString(menu, "-");
            }
            if (en->req) {
                dbPutString(menu, "p");
            } else {
                dbPutString(menu, "-");
            }
            if (en->dist_kind == LbAudioDistKind_Release) {
                dbPutString(menu, "r");
            } else {
                dbPutString(menu, "-");
            }
            dbPutString(menu, " ");
            if (en->ig != -1) {
                dbPutString(menu, "%2d ", en->ig);
            } else {
                dbPutString(menu, " - ");
            }
            if (en->sg != -1) {
                dbPutString(menu, "%2d ", en->sg);
            } else {
                dbPutString(menu, " - ");
            }
            lvl = 0;
            if (en->ig != -1) {
                lvl = axdriver_CountPlayingOwnerVoices(en->ig);
            }
            if (en->sg != -1) {
                lvl += axdriver_CountPlayingOwnerVoices(en->sg);
            }
            dbPutString(menu, "%1d ", lvl);
            {
                s32 k;
                n = 0;
                for (k = 0; k < 4; k++) {
                    if (en->slots[k].sfx_id != -1) {
                        n++;
                    }
                }
            }
            dbPutString(menu, "%1d ", n);
            dbPutString(menu, "%1d ", en->queued_num);
            dbPutString(menu, "%5d ", (s32)en->range);
            dbPutString(menu, "%5d ", (s32)en->distance);
            dbPutString(menu, "%3d ", en->volume);
            dbPutString(menu, "%3d ", en->pan);
            dbPutString(menu, "%3d ", en->spa);
            dbPutString(menu, "%5d ", en->pitch);
            dbPutString(menu, "%2d ", en->pri);
            if (en->mix_on) {
                dbPutString(menu, "%3d ", en->mix);
            } else {
                dbPutString(menu, " -  ");
            }
        }
        {
            LbAudioGroup* ce = &lbAudioGlobal.groups[g->scroll + g->row];
            s32 intr;
            intr = (s32)OSDisableInterrupts();
            dbSetCursor(menu, 0, 12);
            if (ce->ig != -1 && axdriver_CountPlayingOwnerVoices(ce->ig) != 0) {
                for (v = axdriver_GetActiveVoices(); v != NULL; v = v->next) {
                    if ((v->flags & 0xC0000000) && v->channel == ce->ig && HSD_SynthSFXCheck(v->pid) != -1) {
                        dbPutString(menu, "%d:%d ", v->sound_id >> 16, v->sound_id & 0xFFFF);
                    }
                }
            }
            if (ce->sg != -1 && axdriver_CountPlayingOwnerVoices(ce->sg) != 0) {
                for (v = axdriver_GetActiveVoices(); v != NULL; v = v->next) {
                    if ((v->flags & 0xC0000000) && v->channel == ce->sg && HSD_SynthSFXCheck(v->pid) != -1) {
                        dbPutString(menu, "%d:%d ", v->sound_id >> 16, v->sound_id & 0xFFFF);
                    }
                }
            }
            OSRestoreInterrupts(intr);
        }
        break;
    case 2:
        break;
    }
}

void dbAudioCreateWindow(void) {
    LbAudioDebug* s = &lbAudioDebug;
    DbgWin* menu;
    GXColor c1 = { 0x00, 0x00, 0x00, 0x80 };
    GXColor c2 = { 0xFF, 0xFF, 0xFF, 0xFF };

    if (s->win == NULL) {
        menu = dbCreateTextWindow(0, 0, 0x14, 0x48, 0xD, dbAudioPrint);
        s->win = menu;
        if (menu != NULL) {
            menu->flags &= ~0x10;
            dbSetBGColor(s->win, c1);
            dbSetTextColor(s->win, c2);
            dbSetCellSize(s->win, 9.0f, 16.0f);
            s->win->flags |= 0x40;
            s->win->flags |= 0x80;
        }
    }
}

void dbAudioDraw(HSD_GObj* gobj, u32 pass) {
    LbAudioDebug* s = &lbAudioDebug;
    GXColor c0 = { 0x40, 0x40, 0xFF, 0x80 };
    GXColor c1 = { 0xFF, 0x40, 0x40, 0x80 };
    LbAudioGroup* e;
    GXColor* color;
    f32 scale;
    s32 i;
    s32 n;
    Vec3 v0;
    Vec3 v1;

    if (s->active != 0 && pass == 2 && s->page == 1) {
        e = &lbAudioGlobal.groups[s->scroll + s->row];
        if (e->init) {
            return;
        }
        if (e->muted) {
            color = &c1;
        } else {
            color = &c0;
        }
        scale = e->range;
        if (scale < 1.0f) {
            scale = 1.0f;
        }
        if (e->dist_kind == LbAudioDistKind_Position) {
            dbDrawCapsule(e->prev_pos, e->cur_pos, color, color, scale);
        } else if (e->dist_kind == LbAudioDistKind_Spline) {
            n = e->spline->numcv - 1;
            for (i = 0; i < n; i++) {
                splGetCtPoint(e->spline, i, &v0);
                splGetCtPoint(e->spline, i + 1, &v1);
                dbDrawCapsule(v0, v1, color, color, scale);
            }
        }
        HSD_StateInvalidate(-1);
    }
}

void dbAudioCreateGObj(void) {
    LbAudioDebug* s = &lbAudioDebug;
    HSD_GObj* gobj;
    if (s->gobj == NULL) {
        gobj = (void*)GObj_Create(0x24, 0x3F, 0);
        if (gobj != NULL) {
            GObj_SetupGXLink(gobj, dbAudioDraw, 0x24, 1);
        }
        s->gobj = gobj;
    }
}
