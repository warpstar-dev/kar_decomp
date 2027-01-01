#include "types.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/cpdata.h"
#include "game/gmglobal.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "game/lbaudio.h"
#include "game/plwork.h"
#include "game/machine.h"
#include "game/rider.h"
#include "game/plclearchecker.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/cmlib.h"

CpCheerState cpCheerState;

void cpCheerInit(void)
{
    CpCheerState* g = &cpCheerState;
    s32 i;
    u32 j;

    for (i = 0; i < 3; i++) {
        g->slots[i].id = -1;
        g->slots[i].handle = -1;
        g->slots[i].timer = 10000;
    }
    g->player_num = gmGetPlayerNum();
    g->last_intro_state = -1;
    g->race_frames = 0;
    g->sfx_timer = 0;
    for (i = 0; i < 5; i++) {
        CpCheerPlayer* e = &g->pl[i];
        e->super_jump = 0;
        e->var_ko = 0;
        e->fall_death = 0;
        e->var_on_sky_garden = 0;
        e->var_on_kansei = 0;
        e->var_on_doyo = 0;
        for (j = 0; j < 16; j++) {
            e->hist[j].rank = -1;
            e->hist[j].time = 0;
        }
        e->idx = 0;
    }
    for (i = 0; i < 8; i++) {
        g->ent[i].window = 0;
        g->ent[i].count = 10;
        g->ent[i].players = 0;
    }
    HSD_GObj_SetupProc((void*)GObj_Create(0x20, 0x18, 0), (HSD_GObjEvent)cpCheerThink, 0x12);
}

static inline void initEntries(CpCheerSlot* e)
{
    s32 i;
    for (i = 0; i < 3; i++) {
        cpCheerTickSlotTimer((CpCheerSlot*)((u8*)e + i * sizeof(CpCheerSlot)));
    }
}

void cpCheerThink(void)
{
    initEntries(cpCheerState.slots);
    cpCheerUpdateGlobal();
    cpCheerUpdatePlayers();
}

void cpCheerTickSlotTimer(CpCheerSlot* p) {
    p->timer++;
    if (p->timer > 10000) {
        p->timer = 10000;
    }
}

static inline BOOL getPan(s32 port, s32* h, s32* v) {
    s32 idx;
    HSD_CObj* cobj;
    s32 ix;
    s32 iy;

    if (port != 5 && (idx = camGetNumberByPlayer(port)) != -1 && camIsActive(idx) != 0 &&
        (cobj = camGetCObj(idx)) != NULL) {
        ix = (cobj->viewport.xmin + cobj->viewport.xmax) / 2.0f;
        iy = (cobj->viewport.ymin + cobj->viewport.ymax) / 2.0f;
        if ((f32)ix < 256.0f) {
            *h = -1;
        } else if ((f32)ix > 384.0f) {
            *h = 1;
        } else {
            *h = 0;
        }
        if ((f32)iy < 192.0f) {
            *v = 1;
        } else if ((f32)iy > 288.0f) {
            *v = -1;
        } else {
            *v = 0;
        }
        return TRUE;
    }
    return FALSE;
}

SfxDef cpCheerSfxTable[] = {
    { 0x2009A, 1, 0, 0 },
    { 0x2009B, 1, 1, 0 },
    { 0x2009C, 2, 0, 0 },
    { 0x2009D, 2, 1, 0 },
    { 0x2009E, 0, 0, 0 },
    { 0x2009F, 0, 1, 0 },
    { 0x200A0, 0, 2, 0 },
};

static inline BOOL playSfxPan(s32 id, s32 flag, s32 port, s32 a, s32 b) {
    CpCheerSlot* s;
    s32 h;
    if (id == -1) {
        return FALSE;
    }
    s = &cpCheerState.slots[cpCheerSfxTable[id].slot];
    h = s->handle;
    if (h != -1) {
        if (cpCheerSfxTable[id].pri > cpCheerSfxTable[s->id].pri || s->timer > 0xF0) {
            lbaudio_StopTrackHandleChain(h);
        } else {
            return FALSE;
        }
    }
    if (flag) {
        s->handle = lbaudio_PlaySFXAtStartpos(cpCheerSfxTable[id].sfx, port);
    } else {
        s->handle = lbaudio_PlaySFXPanSurround(cpCheerSfxTable[id].sfx, a, b);
    }
    if (s->handle != -1) {
        s->id = id;
        s->timer = 0;
        return TRUE;
    }
    return FALSE;
}

BOOL cpCheerRequestForPlayer(enum CpCheerId id, s32 port, s32 flag) {
    s32 h;
    s32 v;
    s32 a;
    s32 b;

    if (!getPan(port, &h, &v)) {
        return FALSE;
    }
    if (h == -1) {
        a = 0x6B;
    } else if (h == 1) {
        a = 0x93;
    } else {
        a = 0x7F;
    }
    if (v == -1) {
        b = 0xCC;
    } else if (v == 1) {
        b = 0;
    } else {
        b = 0x7F;
    }
    return playSfxPan(id, flag, port, a, b);
}

static inline BOOL playSfx(s32 id, s32 flag) {
    CpCheerSlot* s;
    s32 h;
    if (id == -1) {
        return FALSE;
    }
    s = &cpCheerState.slots[cpCheerSfxTable[id].slot];
    h = s->handle;
    if (h != -1) {
        if (cpCheerSfxTable[id].pri > cpCheerSfxTable[s->id].pri || s->timer > 0xF0) {
            lbaudio_StopTrackHandleChain(h);
        } else {
            return FALSE;
        }
    }
    if (flag) {
        s->handle = lbaudio_PlaySFXAtStartpos(cpCheerSfxTable[id].sfx, 5);
    } else {
        s->handle = lbaudio_PlaySFXPanSurround(cpCheerSfxTable[id].sfx, 0x7F, 0);
    }
    if (s->handle != -1) {
        s->id = id;
        s->timer = 0;
        return TRUE;
    }
    return FALSE;
}

BOOL cpCheerRequest(enum CpCheerId id, s32 flag) {
    return playSfx(id, flag);
}

void cpCheerUpdateGlobal(void) {
    CpCheerState* g = &cpCheerState;
    s32 r = gmGetIntroState();
    if (r == 0) {
        g->race_frames++;
    }
    if (g->sfx_timer > 0 && --g->sfx_timer == 0) {
        playSfx(Cp_Cheer_kansei_l, 0);
    }
    if (r == 1) {
        playSfx(Cp_Cheer_kansei_l, 0);
    }
    cpCheerState.last_intro_state = r;
}

static inline void resetEnt(s32 k) {
    cpCheerState.ent[k].count = 0;
    cpCheerState.ent[k].window = 10;
    cpCheerState.ent[k].players = 0;
}

static inline s32 chkF24(s32 i) {
    struct HSD_GObj* g;
    struct HSD_GObj* j;
    if ((g = plGetRiderGObj(i)) != NULL && (j = Rider_GetMachineGObj(g)) != NULL) {
        return MachineGObj_IsOnRail(j);
    }
    return 0;
}

static inline s32 chkED4(s32 i) {
    struct HSD_GObj* g;
    struct HSD_GObj* j;
    if ((g = plGetRiderGObj(i)) != NULL && (j = Rider_GetMachineGObj(g)) != NULL) {
        return MachineGObj_IsInSuperJump(j);
    }
    return 0;
}

static inline s32 chkBoost(s32 i) {
    struct HSD_GObj* g;
    struct HSD_GObj* j;
    s32 r;
    if ((g = plGetRiderGObj(i)) != NULL && (j = Rider_GetMachineGObj(g)) != NULL) {
        r = 0;
        if (MachineGObj_IsFlying(j) || MachineGObj_IsJumping(j)) {
            r = 1;
        }
    } else {
        r = 0;
    }
    return r;
}

static inline s32 chkCFC(s32 i) {
    struct HSD_GObj* g;
    if ((g = plGetRiderGObj(i)) != NULL) {
        return RiderGObj_IsFallDeath(g);
    }
    return 0;
}

static inline s32 minRank(CpCheerPlayer* p) {
    s32 ix;
    s32 k;
    s32 m;
    s32 t;
    s32 r;
    t = 0;
    k = 0;
    ix = p->idx;
    m = p->hist[ix].rank;
    for (; k < 16; k++) {
        r = p->hist[ix].rank;
        if (r == -1) {
            break;
        }
        if (m > r) {
            m = r;
        }
        t += p->hist[ix].time;
        if (t > 180) {
            break;
        }
        ix = (ix - 1) % 16;
    }
    return m;
}

static inline s32 maxRank(CpCheerPlayer* p) {
    s32 ix;
    s32 k;
    s32 m;
    s32 t;
    s32 r;
    t = 0;
    k = 0;
    ix = p->idx;
    m = p->hist[ix].rank;
    for (; k < 16; k++) {
        r = p->hist[ix].rank;
        if (r == -1) {
            break;
        }
        if (m < r) {
            m = r;
        }
        t += p->hist[ix].time;
        if (t > 180) {
            break;
        }
        ix = (ix - 1) % 16;
    }
    return m;
}

static inline s32 updEnts(void) {
    s32 k;
    s32 flag;
    CpCheerState* g2;
    flag = 0;
    g2 = &cpCheerState;
    k = 0;
    for (; k < 8; k++) {
        if (g2->ent[k].window != 0) {
            if (g2->ent[k].count >= 2) {
                resetEnt(k);
                flag = 1;
            }
        } else {
            resetEnt(k);
        }
        if (g2->ent[k].count != 0) {
            g2->ent[k].window--;
        }
    }
    return flag;
}

void cpCheerUpdatePlayers(void) {
    CpCheerState* G = &cpCheerState;
    s32 i;
    CpCheerPlayer* p;
    s32 prev;
    s32 time;
    s32 cur;
    s32 m;
    s32 flag;
    Vec3 vel;

    i = 0;
    do {
        p = &G->pl[i];
        if (plGetRiderGObj(i) != 0) {
            if (gmGetRule() == 0) {
                prev = p->hist[p->idx].rank;
                time = p->hist[p->idx].time;
                cur = gmGetRaceRank(i);
                if (prev != -1 && cur != prev) {
                    if (cur < prev) {
                        if (chkF24(i)) {
                            cpCheerRequestForPlayer(Cp_Cheer_kansei_m, i, 0);
                        }
                    } else if (cur > prev) {
                        if (prev == 0) {
                            if (time > 600) {
                                cpCheerRequestForPlayer(Cp_Cheer_kansei_m, gmGetPlayerAtRank(0), 0);
                            } else if (time > 240) {
                                cpCheerRequestForPlayer(Cp_Cheer_appl_s, gmGetPlayerAtRank(0), 0);
                            }
                        } else if (prev == 1) {
                            if (time > 1200) {
                                cpCheerRequestForPlayer(Cp_Cheer_appl_l, gmGetPlayerAtRank(1), 0);
                            } else if (time > 600) {
                                cpCheerRequestForPlayer(Cp_Cheer_appl_s, gmGetPlayerAtRank(1), 0);
                            }
                        }
                    }
                }
                if (G->player_num >= 3 && G->race_frames > 300) {
                    if (cur < prev) {
                        if (prev == G->player_num - 1) {
                            p->from_last_frames = 1;
                        }
                        if (cur == 0 && p->from_last_frames > 0) {
                            if (p->from_last_frames < 240) {
                                cpCheerRequestForPlayer(Cp_Cheer_appl_l, i, 0);
                            }
                            p->from_last_frames = 0;
                        }
                    } else if (cur > prev) {
                        p->from_last_frames = 0;
                    } else if (p->from_last_frames > 0) {
                        p->from_last_frames++;
                    }
                }
                if (prev != cur) {
                    if (time > 5) {
                        p->idx = (p->idx + 1) % 16;
                    }
                    p->hist[p->idx].rank = cur;
                    p->hist[p->idx].time = 0;
                    if (G->race_frames > 600) {
                        m = minRank(p);
                        if (cur - m >= 2) {
                            cpCheerRequestForPlayer(Cp_Cheer_doyo_s, i, 0);
                        }
                        m = maxRank(p);
                        if (m - cur >= 2) {
                            cpCheerRequestForPlayer(Cp_Cheer_kansei_s, i, 0);
                        }
                    }
                } else {
                    p->hist[p->idx].time++;
                }
            }
            if (chkBoost(i)) {
                if (p->air_frames == 0) {
                    plGetMoveDelta(i, &vel);
                    if (PSVECMag(&vel) > 2.2280092f) {
                        cpCheerRequestForPlayer(Cp_Cheer_kansei_m, i, 0);
                    }
                }
                p->air_frames++;
            } else {
                p->air_frames = 0;
                p->super_jump = 0;
            }
            if (chkED4(i)) {
                p->super_jump = 1;
            }
            if (chkCFC(i)) {
                if (!p->fall_death) {
                    cpCheerRequestForPlayer(Cp_Cheer_doyo_l, i, 0);
                }
                p->fall_death = 1;
            }
        }
        i++;
    } while (i < 5);

    flag = updEnts();
    if (flag) {
        playSfx(Cp_Cheer_kansei_s, 0);
    }
}

void fn_cpCheerSetup(void) {
    cpCheerInit();
}
